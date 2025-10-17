#pragma once
#include <winsock2.h>     // must be first among Windows headers
#include <string>
#include <string_view>
#include <filesystem>


bool set_nonblocking(unsigned long nonBlocking, unsigned long &prev, SOCKET s);
std::string to_lower(std::string s);
std::string trim(std::string s);
bool iequals(std::string_view a, std::string_view b);
bool starts_with(std::string_view s, std::string_view prefix);
std::string url_decode(const std::string& s);
std::filesystem::path safe_join_under_root(const std::filesystem::path& root, const std::string& req_path);