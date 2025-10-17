#include "http.hpp"
#include "util.hpp"
#include <sstream>
#include <iomanip>
#include <ctime>
#include <ws2tcpip.h>

std::string HttpResponse::serialize() const {
    std::ostringstream oss;
    oss << "HTTP/1.1 " << status_code << ' ' << reason << "\r\n";
    for (auto& [k,v] : headers) {
        oss << k << ": " << v << "\r\n";
    }
    oss << "Content-Length: " << body.size() << "\r\n";
    oss << "\r\n";
    oss << body;
    return oss.str();
}

bool recv_with_timeout(SOCKET s, std::string& out, int timeout_ms, size_t limit_bytes, size_t& bytes_in) {
    out.clear();
    bytes_in = 0;
    char buf[8192];

    // We'll loop until headers are received, then possibly read body up to limit
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    while (std::chrono::steady_clock::now() < deadline) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(s, &readfds);
        timeval tv{};
        tv.tv_sec = 0;
        tv.tv_usec = 200 * 1000; // 200ms poll

        int sel = select(0, &readfds, nullptr, nullptr, &tv);
        if (sel > 0 && FD_ISSET(s, &readfds)) {
            int n = recv(s, buf, (int)sizeof(buf), 0);
            if (n == 0) return true;     // orderly shutdown
            if (n < 0) {
                int err = WSAGetLastError();
                if (err == WSAEWOULDBLOCK) continue;
                return false;
            }
            out.append(buf, buf + n);
            bytes_in += (size_t)n;
            if (bytes_in >= limit_bytes) return true;
            // heuristic: if headers present and content-length satisfied, let caller parse further.
        } else if (sel < 0) {
            return false;
        }
        // else timeout slice -> loop
    }
    return !out.empty();
}

bool parse_http_request(const std::string& data, HttpRequest& req, size_t& header_end_pos) {
    // Find header end
    size_t pos = data.find("\r\n\r\n");
    if (pos == std::string::npos) return false;
    header_end_pos = pos + 4;

    std::istringstream head(data.substr(0, pos));
    std::string request_line;
    if (!std::getline(head, request_line)) return false;
    if (!request_line.empty() && request_line.back() == '\r') request_line.pop_back();

    // Parse request line
    {
        std::istringstream rl(request_line);
        if (!(rl >> req.method >> req.path >> req.version)) return false;
    }

    // Parse headers
    std::string line;
    while (std::getline(head, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto colon = line.find(':');
        if (colon == std::string::npos) continue;
        std::string key = to_lower(trim(line.substr(0, colon)));
        std::string val = trim(line.substr(colon + 1));
        req.headers[key] = val;
    }

    // Body (if any) will be set by caller after reading Content-Length bytes
    return true;
}

std::string guess_mime_type(const std::string& path) {
    auto dot = path.find_last_of('.');
    std::string ext = (dot == std::string::npos) ? "" : to_lower(path.substr(dot + 1));
    if (ext == "html" || ext == "htm") return "text/html; charset=utf-8";
    if (ext == "css")  return "text/css; charset=utf-8";
    if (ext == "js")   return "application/javascript; charset=utf-8";
    if (ext == "json") return "application/json; charset=utf-8";
    if (ext == "png")  return "image/png";
    if (ext == "jpg" || ext == "jpeg") return "image/jpeg";
    if (ext == "gif")  return "image/gif";
    if (ext == "svg")  return "image/svg+xml";
    if (ext == "txt")  return "text/plain; charset=utf-8";
    return "application/octet-stream";
}

std::string http_now_date() {
    std::time_t t = std::time(nullptr);
    std::tm gmt{}; gmtime_s(&gmt, &t);
    char buf[128];
    std::strftime(buf, sizeof(buf), "%a, %d %b %Y %H:%M:%S GMT", &gmt);
    return std::string(buf);
}
