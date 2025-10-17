cmake_minimum_required(VERSION 3.20)
project(cpp_http_server LANGUAGES CXX)

# Require C++20 (filesystem, etc.)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Make sure we target modern Windows sockets
add_definitions(-D_WIN32_WINNT=0x0A00) # Windows 10
# Add NOMINMAX to stop Windows from defining min/max macros
add_definitions(-D_WIN32_WINNT=0x0A00 -DNOMINMAX)


add_executable(http_server
    src/main.cpp
    src/server.cpp
    src/http.cpp
    src/thread_pool.cpp
    src/util.cpp
)

target_include_directories(http_server PRIVATE include)

# Link WinSock2
if (WIN32)
  target_link_libraries(http_server ws2_32)
endif()

# Speed/Warnings for MSVC
if (MSVC)
  target_compile_options(http_server PRIVATE /W4 /permissive- /bigobj)
else()
  target_compile_options(http_server PRIVATE -Wall -Wextra -Wpedantic -O3)
endif()
