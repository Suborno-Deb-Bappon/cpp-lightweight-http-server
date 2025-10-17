#include "util.hpp"
#include <winsock2.h>
#include <cwctype>
#include <cctype>
#include <algorithm>
#include <sstream>

bool set_nonblocking(unsigned long nonBlocking, unsigned long &prev, SOCKET s) {
    int r = ioctlsocket(s, FIONBIO, &nonBlocking);
    if (r != 0) return false;
    prev = nonBlocking;  // Note: WinSock doesn't provide the previous mode here.
    return true;
}


std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c){ return std::tolower(c); });
    return s;
}

std::string trim(std::string s) {
    auto notsp = [](unsigned char c){ return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), notsp));
    s.erase(std::find_if(s.rbegin(), s.rend(), notsp).base(), s.end());
    return s;
}

bool iequals(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower((unsigned char)a[i]) != std::tolower((unsigned char)b[i])) return false;
    }
    return true;
}

bool starts_with(std::string_view s, std::string_view prefix) {
    return s.size() >= prefix.size() && std::equal(prefix.begin(), prefix.end(), s.begin());
}

static int from_hex(unsigned char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

std::string url_decode(const std::string& s) {
    std::string out; out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size()) {
            int hi = from_hex((unsigned char)s[i+1]);
            int lo = from_hex((unsigned char)s[i+2]);
            if (hi != -1 && lo != -1) {
                out.push_back((char)((hi<<4) | lo));
                i += 2;
            } else out.push_back(s[i]);
        } else if (s[i] == '+') out.push_back(' ');
        else out.push_back(s[i]);
    }
    return out;
}

std::filesystem::path safe_join_under_root(const std::filesystem::path& root, const std::string& req_path) {
    std::string p = req_path.empty() ? "/" : req_path;
    auto decoded = url_decode(p);
    if (decoded.empty() || decoded[0] != '/') decoded.insert(decoded.begin(), '/');
    // prevent traversal
    std::filesystem::path target = std::filesystem::weakly_canonical(root / decoded.substr(1));
    std::filesystem::path canon_root = std::filesystem::weakly_canonical(root);
    // Ensure target is under root
    auto mismatch_pair = std::mismatch(canon_root.begin(), canon_root.end(), target.begin());
    if (mismatch_pair.first != canon_root.end()) {
        // Not a prefix => fallback to root/index.html
        return canon_root / "index.html";
    }
    return target;
}
