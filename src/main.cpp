#include "server.hpp"
#include <iostream>
#include <filesystem>
#include <algorithm> 

int main(int argc, char** argv) {
    ServerConfig cfg;

    // Parse minimal CLI
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if ((a == "-p" || a == "--port") && i + 1 < argc) {
            cfg.port = static_cast<uint16_t>(std::stoi(argv[++i]));
        } else if ((a == "-w" || a == "--www") && i + 1 < argc) {
            cfg.www_root = argv[++i];
        } else if ((a == "-t" || a == "--threads") && i + 1 < argc) {
            cfg.max_workers = (std::max)(1, std::stoi(argv[++i]));
        } else if (a == "--timeout" && i + 1 < argc) {
            cfg.client_read_timeout_ms = std::stoi(argv[++i]);
        } else if (a == "-h" || a == "--help") {
            std::cout <<
              "Usage: http_server [-p|--port PORT] [-w|--www ROOT] [-t|--threads N] [--timeout MS]\n"
              "Defaults: port=8080, www=public, threads=8, timeout=5000ms\n";
            return 0;
        }
    }

    // Ensure www_root exists
    if (!std::filesystem::exists(cfg.www_root)) {
        std::filesystem::create_directories(cfg.www_root);
    }

    HttpServer server(cfg);
    if (!server.start()) return 1;

    // Keep running until Ctrl+C
    std::cout << "Press Ctrl+C to stop.\n";
    // Simple sleep loop (since accept runs in detached thread)
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(60));
    }
    return 0;
}
