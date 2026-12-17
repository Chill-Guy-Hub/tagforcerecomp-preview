#include "platform_jit.h"
#include "util.h"
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <system_error>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif !defined(__EMSCRIPTEN__)
#include <unistd.h>
#endif

namespace tf::platform::jit {

fs::path host_path(const std::wstring& path) {
#ifdef _WIN32
    return fs::path(path);
#else
    return fs::u8path(to_utf8(path));
#endif
}

fs::path env_path(const char* name, const fs::path& fallback) {
#ifdef _WIN32
    if (const wchar_t* value = _wgetenv(to_wide(name).c_str())) return fs::path(value);
#else
    if (const char* value = std::getenv(name)) return fs::u8path(value);
#endif
    return fallback;
}

std::string tcc_path(const fs::path& path) {
#ifdef _WIN32
    const auto& w = path.native();
    int n = WideCharToMultiByte(CP_ACP, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (n <= 1) return {};
    std::string s(n, '\0');
    if (!WideCharToMultiByte(CP_ACP, 0, w.c_str(), -1, s.data(), n, nullptr, nullptr))
        return {};
    s.pop_back();
    return s;
#else
    return path.u8string();
#endif
}

fs::path library_path(const fs::path& directory) {
#ifdef _WIN32
    return directory / "libtcc.dll";
#elif defined(__APPLE__)
    return directory / "libtcc.dylib";
#elif defined(__linux__) && !defined(__EMSCRIPTEN__)
    return directory / "libtcc.so";
#else
    (void)directory;
    return {};
#endif
}

fs::path cache_path(const fs::path& generated) {
#ifdef _WIN32
    // Preserve the established Windows x86-64 cache directory.
    return generated / "jitcache";
#else
    // Never link a Windows object or objects from another host architecture.
#if defined(__APPLE__)
    const char* os = "macos";
#elif defined(__linux__) && !defined(__EMSCRIPTEN__)
    const char* os = "linux";
#else
    const char* os = "unsupported";
#endif
#if defined(__x86_64__)
    const char* arch = "x86_64";
#elif defined(__aarch64__)
    const char* arch = "aarch64";
#elif defined(__i386__)
    const char* arch = "x86";
#elif defined(__arm__)
    const char* arch = "arm";
#else
    const char* arch = "unknown";
#endif
    return generated / (std::string("jitcache-") + os + "-" + arch);
#endif
}

bool file_exists(const fs::path& path) {
    std::error_code ec;
    return fs::is_regular_file(path, ec);
}

bool prepare_cache(const fs::path& directory) {
    const auto narrow = tcc_path(directory);
    if (narrow.empty() || narrow.find('?') != std::string::npos) return false;
    std::error_code ec;
    fs::create_directories(directory, ec);
    return !ec && fs::is_directory(directory, ec) && !ec;
}

fs::path temporary_object(const fs::path& object) {
#ifdef _WIN32
    auto pid = GetCurrentProcessId();
#elif !defined(__EMSCRIPTEN__)
    auto pid = getpid();
#else
    int pid = 0;
#endif
    auto result = object;
    result += "." + std::to_string(pid) + ".tmp";
    return result;
}

bool publish_object(const fs::path& temporary, const fs::path& object) {
#ifdef _WIN32
    return MoveFileExW(temporary.c_str(), object.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
    std::error_code ec;
    fs::rename(temporary, object, ec);
    return !ec;
#endif
}

void remove_file(const fs::path& path) {
    std::error_code ec;
    // Do not remove directories even if their names resemble objects.
    if (fs::is_regular_file(path, ec)) fs::remove(path, ec);
}

void drop_stale(const fs::path& directory, const std::string& module,
                const fs::path& keep) {
    const std::string prefix = module + "_";
    std::error_code ec;
    for (fs::directory_iterator it(directory, ec), end; !ec && it != end; it.increment(ec)) {
        const auto& path = it->path();
        const auto name = path.filename().u8string();
        if (path == keep || name.size() != prefix.size() + 18 ||
            name.compare(0, prefix.size(), prefix) != 0 ||
            name.compare(name.size() - 2, 2, ".o") != 0 ||
            name.find_first_not_of("0123456789abcdef", prefix.size()) != prefix.size() + 16)
            continue;
        remove_file(path);
    }
}

std::string read_all(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) return {};
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

} // namespace tf::platform::jit
