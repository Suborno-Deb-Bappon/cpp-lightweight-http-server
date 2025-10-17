#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include <winsock2.h>

struct HttpRequest {
    std::string method;
    std::string path;
    std::string version;
    std::unordered_map<std::string, std::string> headers;
    std::string body;
    std::string raw; // optional (debug)
};

struct HttpResponse {
    int status_code = 200;
    std::string reason = "OK";
    std::unordered_map<std::string, std::string> headers;
    std::string body;

    std::string serialize() const; // builds HTTP/1.1 response string
};

bool recv_with_timeout(SOCKET s, std::string& out, int timeout_ms, size_t limit_bytes, size_t& bytes_in);
bool parse_http_request(const std::string& data, HttpRequest& req, size_t& header_end_pos);
std::string guess_mime_type(const std::string& path);
std::string http_now_date();
