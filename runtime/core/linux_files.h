#pragma once
#ifdef __linux__
#include "platform_file.h"
#include <filesystem>
#include <fstream>
#include <charconv>
#include <vector>
#include <strings.h>
#include <unistd.h>
#include <mutex>
#include <sys/stat.h>

namespace linux_files {
namespace fs = std::filesystem;
inline fs::path path(const std::wstring& name) {
    return fs::u8path(to_utf8(tf::platform::native_path(name)));
}
inline FILE* open(const wchar_t* name, const wchar_t* mode) {
    return std::fopen(path(name).c_str(), to_utf8(mode).c_str());
}
inline bool exists(const std::wstring& name) {
    std::error_code ec;
    return fs::exists(path(name), ec);
}
inline std::string trim(const std::string& value) {
    auto first = value.find_first_not_of(" \t\r");
    if (first == std::string::npos) return {};
    return value.substr(first, value.find_last_not_of(" \t\r") - first + 1);
}
inline bool equal(const std::string& a, const std::string& b) {
    return strcasecmp(a.c_str(), b.c_str()) == 0;
}
inline int read_int(const wchar_t* section, const wchar_t* key, int fallback, const wchar_t* name) {
    std::ifstream input(path(name));
    std::string line;
    bool active = false;
    while (std::getline(input, line)) {
        line = trim(line);
        if (line.empty()) continue;
        if (line.front() == '[') {
            active = equal(line, "[" + to_utf8(section) + "]");
            continue;
        }
        auto pos = line.find('=');
        if (!active || pos == std::string::npos || !equal(trim(line.substr(0, pos)), to_utf8(key))) continue;
        auto raw = trim(line.substr(pos + 1));
        int result = 0;
        auto parsed = std::from_chars(raw.data(), raw.data() + raw.size(), result);
        return parsed.ec == std::errc{} && parsed.ptr == raw.data() + raw.size() ? result : fallback;
    }
    return fallback;
}
// Update just one key, retaining comments and unrelated sections.
inline bool write_value(const wchar_t* section, const wchar_t* key, const wchar_t* value, const wchar_t* name) {
    static std::mutex mutex;
    std::lock_guard<std::mutex> guard(mutex);
    const auto file = path(name);
    std::ifstream input(file);
    if (!input && errno != ENOENT) return false;
    const auto header = "[" + to_utf8(section) + "]";
    const auto field = to_utf8(key);
    std::string line, output;
    bool active = false, found = false;
    auto insert = [&] {
        if (!found && value) output += field + "=" + to_utf8(value) + "\n";
        found = true;
    };
    while (std::getline(input, line)) {
        auto trimmed = trim(line);
        if (!trimmed.empty() && trimmed[0] == '[') {
            if (active) insert();
            active = equal(trimmed, header);
        }
        auto pos = trimmed.find('=');
        if (active && pos != std::string::npos && equal(trim(trimmed.substr(0, pos)), field)) {
            insert();
            continue;
        }
        output += line + "\n";
    }
    if (input.bad()) return false;
    if (!found && !active && value) output += header + "\n";
    insert();
    auto pattern = file.string() + ".XXXXXX";
    int fd = mkstemp(pattern.data());
    if (fd < 0) return false;
    size_t offset = 0;
    while (offset < output.size()) {
        auto n = ::write(fd, output.data() + offset, output.size() - offset);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        offset += size_t(n);
    }
    const bool ok = offset == output.size() && fsync(fd) == 0;
    if (close(fd) == 0 && ok && rename(pattern.c_str(), file.c_str()) == 0) return true;
    unlink(pattern.c_str());
    return false;
}
}
#endif
