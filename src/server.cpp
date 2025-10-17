#include "server.hpp"
#include "thread_pool.hpp"
#include "http.hpp"
#include "util.hpp"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
#include <thread>
#include <atomic>  

#pragma comment(lib, "Ws2_32.lib")

// static void send_all(SOCKET s, const std::string& data, uint64_t& sent_counter) {
//     size_t total = 0;
//     while (total < data.size()) {
//         int n = send(s, data.data() + total, (int)(data.size() - total), 0);
//         if (n <= 0) break;
//         total += (size_t)n;
//         sent_counter += (uint64_t)n;
//     }
// }

static void send_all(SOCKET s, const std::string& data, std::atomic<uint64_t>& sent_counter) {
    size_t total = 0;
    while (total < data.size()) {
        int n = send(s, data.data() + total, (int)(data.size() - total), 0);
        if (n <= 0) break;
        total += (size_t)n;
        sent_counter.fetch_add((uint64_t)n, std::memory_order_relaxed);
    }
}


static void handle_api(const HttpRequest& req, HttpResponse& res, const HttpServer::Stats& stats) {
    if (req.path == "/api/hello") {
        res.headers["Content-Type"] = "application/json; charset=utf-8";
        res.body = R"({"message":"Hello from C++ HTTP server!"})";
        return;
    }
    if (req.path == "/api/status") {
        using namespace std::chrono;
        auto uptime = duration_cast<seconds>(steady_clock::now() - stats.start_time).count();
        std::ostringstream oss;
        oss << "{"
            << "\"uptime_sec\":" << uptime << ","
            << "\"total_connections\":" << stats.total_connections.load() << ","
            << "\"total_requests\":" << stats.total_requests.load() << ","
            << "\"active_workers\":" << stats.active_workers.load() << ","
            << "\"bytes_sent\":" << stats.bytes_sent.load() << ","
            << "\"bytes_received\":" << stats.bytes_received.load()
            << "}";
        res.headers["Content-Type"] = "application/json; charset=utf-8";
        res.body = oss.str();
        return;
    }
    res.status_code = 404; res.reason = "Not Found";
    res.headers["Content-Type"] = "application/json; charset=utf-8";
    res.body = R"({"error":"Not Found"})";
}

static void handle_static(const HttpRequest& req, HttpResponse& res, const std::filesystem::path& root) {
    std::filesystem::path target = safe_join_under_root(root, req.path.empty() ? "/" : req.path);
    if (std::filesystem::is_directory(target)) {
        target /= "index.html";
    }
    if (!std::filesystem::exists(target) || !std::filesystem::is_regular_file(target)) {
        res.status_code = 404; res.reason = "Not Found";
        res.headers["Content-Type"] = "text/plain; charset=utf-8";
        res.body = "Not Found";
        return;
    }
    std::ifstream ifs(target, std::ios::binary);
    std::ostringstream oss;
    oss << ifs.rdbuf();
    res.body = oss.str();
    res.headers["Content-Type"] = guess_mime_type(target.string());
    res.headers["Last-Modified"] = http_now_date();
}

static void respond_bad_request(SOCKET client, HttpResponse& res, HttpServer::Stats& stats) {
    res.status_code = 400; res.reason = "Bad Request";
    res.headers["Content-Type"] = "text/plain; charset=utf-8";
    res.body = "Bad Request";
    auto payload = res.serialize();
    send_all(client, payload, stats.bytes_sent);
}

static void worker_handle_client(SOCKET client, HttpServer::Stats& stats, const ServerConfig& cfg) {
    size_t bytes_in = 0;
    std::string buffer;
    if (!recv_with_timeout(client, buffer, cfg.client_read_timeout_ms, 8 * 1024 * 1024, bytes_in)) {
        // timeout or error
        HttpResponse res;
        res.status_code = 408; res.reason = "Request Timeout";
        res.headers["Content-Type"] = "text/plain; charset=utf-8";
        res.body = "Request Timeout";
        auto payload = res.serialize();
        send_all(client, payload, stats.bytes_sent);
        closesocket(client);
        return;
    }
    stats.bytes_received += bytes_in;

    HttpRequest req;
    size_t header_end = 0;
    if (!parse_http_request(buffer, req, header_end)) {
        HttpResponse res;
        respond_bad_request(client, res, stats);
        closesocket(client);
        return;
    }

    // Read body if Content-Length present (basic; no chunked handling here)
    auto it = req.headers.find("content-length");
    if (it != req.headers.end()) {
        size_t expected = (size_t)std::stoul(it->second);
        if (buffer.size() - header_end < expected) {
            // Need to read more
            std::string rest;
            size_t extra_in = 0;
            if (!recv_with_timeout(client, rest, 2000, expected - (buffer.size() - header_end), extra_in)) {
                HttpResponse res;
                respond_bad_request(client, res, stats);
                closesocket(client);
                return;
            }
            stats.bytes_received += extra_in;
            buffer.append(rest);
        }
        req.body = buffer.substr(header_end, expected);
    }

    stats.total_requests.fetch_add(1);

    // Route
    HttpResponse res;
    res.headers["Date"] = http_now_date();
    res.headers["Server"] = "cpp-http/0.1";
    res.headers["Connection"] = "close";

    // REST endpoints take precedence
    if (starts_with(req.path, "/api/")) {
        handle_api(req, res, stats);
    } else {
        // Basic POST echo demo (for forms/testing)
        if (iequals(req.method, "POST") && req.path == "/echo") {
            res.headers["Content-Type"] = "application/json; charset=utf-8";
            std::ostringstream oss;
            oss << "{"
                << "\"received_bytes\":" << req.body.size() << ","
                << "\"body\":\"";
            for (char c : req.body) {
                if (c == '\"') oss << "\\\"";
                else if (c == '\\') oss << "\\\\";
                else if (c == '\n') oss << "\\n";
                else oss << c;
            }
            oss << "\"}";
            res.body = oss.str();
        } else {
            handle_static(req, res, cfg.www_root);
        }
    }

    auto payload = res.serialize();
    send_all(client, payload, stats.bytes_sent);
    closesocket(client);
}

HttpServer::HttpServer(ServerConfig cfg) : cfg_(std::move(cfg)) {}

HttpServer::~HttpServer() {
    stop();
}

bool HttpServer::init_winsock() {
    WSADATA wsa;
    int r = WSAStartup(MAKEWORD(2,2), &wsa);
    return (r == 0);
}

bool HttpServer::setup_listen_socket() {
    addrinfo hints{};
    hints.ai_family = AF_INET; // v4 to keep it simple (can set AF_UNSPEC)
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;

    addrinfo* res = nullptr;
    std::string port_s = std::to_string(cfg_.port);
    int r = getaddrinfo(nullptr, port_s.c_str(), &hints, &res);
    if (r != 0) return false;

    listen_sock_ = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (listen_sock_ == INVALID_SOCKET) {
        freeaddrinfo(res);
        return false;
    }

    // SO_REUSEADDR
    BOOL opt = TRUE;
    setsockopt(listen_sock_, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    if (bind(listen_sock_, res->ai_addr, (int)res->ai_addrlen) == SOCKET_ERROR) {
        freeaddrinfo(res);
        closesocket(listen_sock_);
        listen_sock_ = INVALID_SOCKET;
        return false;
    }
    freeaddrinfo(res);

    if (listen(listen_sock_, cfg_.backlog) == SOCKET_ERROR) {
        closesocket(listen_sock_);
        listen_sock_ = INVALID_SOCKET;
        return false;
    }

    // non-blocking accept socket
    u_long prev = 0, nonb = 1;
    set_nonblocking(nonb, prev, listen_sock_);
    return true;
}

bool HttpServer::start() {
    if (running_.load()) return true;
    if (!init_winsock()) {
        std::cerr << "WSAStartup failed\n";
        return false;
    }
    if (!setup_listen_socket()) {
        std::cerr << "Failed to set up listening socket\n";
        WSACleanup();
        return false;
    }

    pool_ = new ThreadPool(cfg_.max_workers);
    running_.store(true);

    // Launch accept loop in a detached thread so start() returns promptly.
    std::thread([this]{ event_loop(); }).detach();

    std::cout << "Server listening on " << cfg_.host << ":" << cfg_.port
              << " (www_root=" << cfg_.www_root << ", workers=" << cfg_.max_workers << ")\n";
    return true;
}

void HttpServer::stop() {
    if (!running_.exchange(false)) return;
    if (listen_sock_ != INVALID_SOCKET) {
        closesocket(listen_sock_);
        listen_sock_ = INVALID_SOCKET;
    }
    delete pool_; pool_ = nullptr;
    WSACleanup();
}

void HttpServer::event_loop() {
    while (running_.load()) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(listen_sock_, &readfds);

        timeval tv{};
        tv.tv_sec = 0;
        tv.tv_usec = 250000; // 250ms tick

        int sel = select(0, &readfds, nullptr, nullptr, &tv);
        if (sel < 0) {
            int err = WSAGetLastError();
            if (err == WSAEINTR) continue;
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }
        if (sel == 0) {
            // tick: update active_workers count for /api/status
            if (pool_) stats_.active_workers.store(pool_->active());
            continue;
        }

        if (FD_ISSET(listen_sock_, &readfds)) {
            while (true) {
                sockaddr_in addr{};
                int addrlen = sizeof(addr);
                SOCKET client = accept(listen_sock_, (sockaddr*)&addr, &addrlen);
                if (client == INVALID_SOCKET) {
                    int err = WSAGetLastError();
                    if (err == WSAEWOULDBLOCK) break; // no more
                    break;
                }
                stats_.total_connections.fetch_add(1);

                // Keep client as blocking (default) — worker does timed select() per socket for reads
                pool_->enqueue([this, client]{
                    worker_handle_client(client, this->stats_, this->cfg_);
                });
            }
        }

        if (pool_) stats_.active_workers.store(pool_->active());
    }
}
