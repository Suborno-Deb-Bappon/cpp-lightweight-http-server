#pragma once
#include <string>
#include <atomic>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <mutex>
#include <winsock2.h>

class ThreadPool;

struct ServerConfig {
    std::string host = "0.0.0.0";
    uint16_t port = 8080;
    std::string www_root = "public";
    int backlog = 512;
    int max_workers = 8;
    int client_read_timeout_ms = 5000;
};

class HttpServer {
public:
    explicit HttpServer(ServerConfig cfg);
    ~HttpServer();

    bool start();
    void stop();

    // Stats for /api/status
    struct Stats {
        std::atomic<uint64_t> total_connections{0};
        std::atomic<uint64_t> total_requests{0};
        std::atomic<uint64_t> active_workers{0};
        std::atomic<uint64_t> bytes_sent{0};
        std::atomic<uint64_t> bytes_received{0};
        std::chrono::steady_clock::time_point start_time = std::chrono::steady_clock::now();
    };

    const Stats& stats() const { return stats_; }
    const ServerConfig& config() const { return cfg_; }

private:
    ServerConfig cfg_;
    SOCKET listen_sock_ = INVALID_SOCKET;
    std::atomic<bool> running_{false};
    ThreadPool* pool_ = nullptr;
    Stats stats_;

    bool init_winsock();
    bool setup_listen_socket();
    void event_loop(); // Accept loop (non-blocking select on listening socket)

    // no copy
    HttpServer(const HttpServer&) = delete;
    HttpServer& operator=(const HttpServer&) = delete;
};
