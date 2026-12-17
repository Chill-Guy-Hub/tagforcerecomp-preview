#pragma once
#include "util.h"
#include <cstdio>
#include <cwchar>
#include <cstdint>
#include <algorithm>
namespace tf::platform {
inline std::wstring native_path(std::wstring path) {
#ifndef _WIN32
    std::replace(path.begin(), path.end(), L'\\', L'/');
#endif
    return path;
}
inline FILE* open_read(const std::wstring& path) {
#ifdef _WIN32
    return _wfopen(path.c_str(), L"rb");
#else
    return std::fopen(to_utf8(native_path(path)).c_str(), "rb");
#endif
}
inline int seek_file(FILE* file, int64_t offset, int origin) {
#ifdef _WIN32
    return _fseeki64(file, offset, origin);
#else
    static_assert(sizeof(off_t) >= 8, "large file support required");
    return fseeko(file, offset, origin);
#endif
}
inline int64_t tell_file(FILE* file) {
#ifdef _WIN32
    return _ftelli64(file);
#else
    return ftello(file);
#endif
}
inline int compare_prefix(const wchar_t* a, const wchar_t* b, size_t count) {
#ifdef _WIN32
    return _wcsnicmp(a, b, count);
#else
    return wcsncasecmp(a, b, count);
#endif
}
}
