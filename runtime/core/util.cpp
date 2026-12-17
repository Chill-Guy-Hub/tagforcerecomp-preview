/* Utilitarios do runtime (ver util.h). */
#include "util.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <codecvt>
#include <filesystem>
#include <locale>
#include <stdexcept>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#elif defined(__linux__)
#include <unistd.h>
#endif
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

std::wstring exe_dir(void) {
#ifdef _WIN32
    std::vector<wchar_t> path(MAX_PATH);
    for (;;) {
        const DWORD n = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (!n) return {};
        if (n < path.size()) {
            const std::wstring s(path.data(), n);
            const size_t k = s.find_last_of(L"\\/");
            return k == std::wstring::npos ? L"" : s.substr(0, k + 1);
        }
        if (path.size() >= 32768) return {};
        path.resize(path.size() * 2);
    }
#else
    std::string path;
#if defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    if (!size) return {};
    std::vector<char> buf(size);
    if (_NSGetExecutablePath(buf.data(), &size) != 0) return {};
    path = buf.data();
#elif defined(__linux__) && !defined(__EMSCRIPTEN__)
    std::vector<char> buf(256);
    for (;;) {
        const auto n = readlink("/proc/self/exe", buf.data(), buf.size());
        if (n < 0) return {};
        if (static_cast<size_t>(n) < buf.size()) {
            path.assign(buf.data(), static_cast<size_t>(n));
            break;
        }
        if (buf.size() >= 1024 * 1024) return {};
        buf.resize(buf.size() * 2);
    }
#else
    // No executable file exists in a browser process.
    return {};
#endif
    const auto k = path.find_last_of('/');
    return k == std::string::npos ? L"" : to_wide(path.substr(0, k + 1));
#endif
}

static FILE* open_diagnostics(const std::wstring& path) {
#ifdef _WIN32
    return _wfopen(path.c_str(), L"rb");
#else
    return fopen(to_utf8(path).c_str(), "rb");
#endif
}

static bool diagnostic_file_exists(const std::wstring& path) {
#ifdef _WIN32
    return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
#else
    std::error_code ec;
    return std::filesystem::exists(std::filesystem::u8path(to_utf8(path)), ec);
#endif
}
int tf_diag_opt(const char *key, int def) {
    static std::vector<std::pair<std::string, int>> opts; static bool loaded;
    if (!loaded) {
        loaded = true;
        if (FILE *f = open_diagnostics(exe_dir() + L"diag.txt")) {
            char line[256];
            while (fgets(line, sizeof line, f)) {
                char *eq = strchr(line, '=');
                if (eq && line[0] != '#') { *eq = 0; std::string k = line; while (!k.empty() && (k.back() == ' ' || k.back() == 9)) k.pop_back(); opts.push_back({k, atoi(eq + 1)}); }
            }
            fclose(f);
        }
    }
    for (const auto &o : opts) if (o.first == key) return o.second;
    return def;
}
bool tf_lat_debug(void) {
    static const bool on = getenv("TF_LAT_DEBUG") != nullptr || diagnostic_file_exists(exe_dir() + L"diag.txt");
    return on;
}
std::wstring app_ini_path(void) {   /* TF_INI=arquivo: os testes usam um .ini proprio (nunca leem nem gravam as configuracoes do jogador) */
#ifdef _WIN32
    if (const wchar_t *e = _wgetenv(L"TF_INI")) if (*e) return e;
#else
    if (const char* e = getenv("TF_INI")) if (*e) return to_wide(e);
#endif
    return exe_dir() + L"tagforce_recomp.ini";
}
std::string to_utf8(const std::wstring &w) {
#ifdef _WIN32
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(n > 0 ? n - 1 : 0, '\0');
    if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, nullptr, nullptr);
    return s;
#else
    try { return std::wstring_convert<std::codecvt_utf8<wchar_t>>{}.to_bytes(w.c_str()); }
    catch (const std::range_error&) { return {}; }
#endif
}
std::wstring to_wide(const std::string &s) {
#ifdef _WIN32
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring w(n > 0 ? n - 1 : 0, L'\0');
    if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n);
    return w;
#else
    try { return std::wstring_convert<std::codecvt_utf8<wchar_t>>{}.from_bytes(s.c_str()); }
    catch (const std::range_error&) { return {}; }
#endif
}

bool quadro_na_lista(const char *lista, uint64_t quadro) {
    for (const char *q = lista; q && *q;) {
        char *e; const unsigned long long fr = strtoull(q, &e, 10); if (e == q) break;
        if (fr == quadro) return true;
        q = *e == ',' ? e + 1 : e;
    }
    return false;
}

bool write_bmp24(const char *fn, int w, int h, const std::function<void(int, uint8_t *)> &fill) {
    FILE *f = fopen(fn, "wb"); if (!f) return false;
    const uint32_t stride = ((uint32_t)w * 3 + 3) & ~3u;   /* linhas do BMP em multiplos de 4 bytes (larguras de hoje ja sao: 480*n) */
    uint32_t sz = 54 + stride * (uint32_t)h; uint8_t fh[14] = {'B', 'M'}; memcpy(fh + 2, &sz, 4); fh[10] = 54;
    int32_t ih[10] = {40, w, -h, 0x00180001, 0, (int32_t)(stride * (uint32_t)h), 0, 0, 0, 0};
    fwrite(fh, 1, 14, f); fwrite(ih, 4, 10, f);
    std::vector<uint8_t> row(stride, 0);   /* uma linha por fwrite (a 8x sao 8 milhoes de pixels) */
    for (int y = 0; y < h; y++) { fill(y, row.data()); fwrite(row.data(), 1, row.size(), f); }
    fclose(f); return true;
}
