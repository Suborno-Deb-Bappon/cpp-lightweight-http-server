# 🚀 C++ Lightweight HTTP Server

A **minimal, multithreaded HTTP server** written in modern **C++20**, designed to demonstrate socket programming, concurrency, and HTTP protocol handling — all from scratch, without external frameworks.

---

## 🧠 Overview

This project implements a custom HTTP/1.1 server that can:

- 🧩 Handle **multiple concurrent connections** using a thread pool  
- 🌐 Serve **static files** from a local directory  
- 🔁 Support basic **GET** and **POST** requests  
- ⚡ Expose simple **REST API endpoints** (`/api/hello`, `/api/status`)  
- ⏱️ Collect and display **runtime statistics** (uptime, connections, bytes sent/received)  
- 🧱 Use **non-blocking WinSock sockets** for efficient I/O  

> Ideal for learning low-level networking, multithreading, and HTTP fundamentals in modern C++.

---

## 🗂️ Project Structure

    cpp-lightweight-http-server/
    ├─ CMakeLists.txt
    ├─ include/
    │ ├─ server.hpp
    │ ├─ http.hpp
    │ ├─ thread_pool.hpp
    │ └─ util.hpp
    ├─ src/
    │ ├─ main.cpp
    │ ├─ server.cpp
    │ ├─ http.cpp
    │ ├─ thread_pool.cpp
    │ └─ util.cpp
    ├─ public/
    │ └─ index.html
    └─ README.md

---

## ⚙️ Features

| Feature | Description |
|----------|--------------|
| **Multithreaded** | Uses a custom C++ thread pool for handling multiple clients simultaneously |
| **Event-driven I/O** | Non-blocking sockets with `select()` for efficient readiness detection |
| **Static file serving** | Serves HTML, CSS, JS, images, and other assets from the `public/` folder |
| **REST APIs** | `/api/hello` and `/api/status` implemented manually using HTTP parsing |
| **Statistics tracking** | Tracks total connections, requests, uptime, and data throughput |
| **Cross-platform ready** | Written with minimal dependencies, can be adapted for Linux (replace WinSock with BSD sockets) |

---

## 🛠️ Build Instructions

### 🔹 Prerequisites

- Windows 10/11  
- [CMake ≥ 3.20](https://cmake.org/download/)  
- Visual Studio 2022 (or Build Tools) with C++ support  
- [VS Code](https://code.visualstudio.com/) + CMake Tools extension *(optional but recommended)*

---

### 🔹 Build (Command Line)

```powershell
# From project root
Remove-Item -Recurse -Force build   # PowerShell
cmake -S . -B build -A x64
cmake --build build --config Release
```

### 🔹 Run the Server
```powershell
.\build\Release\http_server.exe --port 8080 --www .\public --threads 8
```
Then open your browser:

👉 http://localhost:8080
👉 http://localhost:8080/api/hello
👉 http://localhost:8080/api/status

---

### 🧭 Example Output

**/api/hello**

```json
{"message": "Hello from C++ HTTP server!"}
```

**/api/status**
```json
{
  "uptime_sec": 45,
  "total_connections": 7,
  "total_requests": 12,
  "active_workers": 0,
  "bytes_sent": 29401,
  "bytes_received": 1256
}
```

**/echo (POST)**
```json
{"received_bytes": 11, "body": "hello server"}
```
---

### 🧩 Implementation Highlights

| Module              | Responsibility                                                            |
| ------------------- | ------------------------------------------------------------------------- |
| **server.cpp**      | Socket setup, non-blocking `select()`, client acceptance, worker dispatch |
| **thread_pool.cpp** | Thread-safe job queue and worker thread management                        |
| **http.cpp**        | Request parsing, response serialization, and MIME type detection          |
| **util.cpp**        | Utility functions for string ops, URL decoding, and path safety           |

---

### 🧠 Learning Value

This project is excellent for understanding:
    - Socket-level networking (TCP/IP)
    - HTTP request/response format
    - Concurrency using std::thread, std::mutex, and condition variables
    - Basic REST API handling
    - Efficient resource management in C++

---

### 🧱 Future Improvements

- Add HTTPS (OpenSSL)
- Implement Keep-Alive connections
- Add request logging (timestamp + IP)
- Cross-platform refactor for Linux using POSIX sockets
- Add unit tests for HTTP parsing

---

🧑‍💻 Author

Suborno Deb Bappon