#include "pacing.h"
#include "hle.h"
#include "util.h"
#include <filesystem>
#include <fstream>
#include <cstring>
#include <unistd.h>

using Progress = void (*)(double, const wchar_t*, void*);
bool iso_install(const wchar_t*, const wchar_t*, Progress, void*, std::wstring*);
bool iso_verify(const wchar_t*, const wchar_t*, Progress, void*, std::wstring*);

int main() {
    const auto deadline = pace_now() + pace_ticks(2.0);
    pace_wait_until(deadline);
    if (pace_now() < deadline || pace_ms(pace_ticks(1000)) != 1000.0) return 7;
    namespace fs = std::filesystem;
    const auto root = fs::temp_directory_path() / ("tf-disc-è-" + std::to_string(getpid()));
    if (!fs::create_directory(root)) return 1;
    struct Cleanup {
        fs::path path;
        ~Cleanup() { iso_close(); std::error_code ec; fs::remove_all(path, ec); }
    } cleanup{root};
    const auto image = root / "test.iso";
    const auto dir = root / "installazione";
    const auto src = to_wide(image.string()), dst = to_wide(dir.string());
    std::vector<uint8_t> bytes(24 * 2048);
    auto sector = [&](int n) { return bytes.data() + n * 2048; };
    auto record = [](uint8_t* p, const char* name, int lba, int size, bool directory) {
        const auto length = std::strlen(name);
        p[0] = (34 + length) & ~1u;
        p[2] = lba;
        p[10] = size & 255;
        p[11] = size >> 8;
        p[25] = directory ? 2 : 0;
        p[32] = length;
        std::memcpy(p + 33, name, length);
    };
    std::memcpy(sector(16) + 1, "CD001", 5);
    record(sector(16) + 156, ".", 17, 2048, true);
    record(sector(17), "PSP_GAME", 18, 2048, true);
    record(sector(18), "USRDIR", 19, 2048, true);
    record(sector(19), "TEST.DAT;1", 20, 3000, false);
    for (int i = 0; i < 3000; ++i) sector(20)[i] = i % 251;
    sector(23)[200] = 77;
    std::ofstream(image, std::ios::binary).write(reinterpret_cast<char*>(bytes.data()), bytes.size());
    std::wstring error;
    if (!iso_install(src.c_str(), dst.c_str(), nullptr, nullptr, &error)) return 2;
    if (!iso_verify(src.c_str(), dst.c_str(), nullptr, nullptr, &error)) return 3;
    if (iso_install(src.c_str(), dst.c_str(), nullptr, nullptr, &error)) return 4;
    const auto file = dir / "PSP_GAME/USRDIR/TEST.DAT";
    if (fs::file_size(file) != 3000) return 5;
    std::ofstream(file, std::ios::binary | std::ios::in).put('X');
    if (iso_verify(src.c_str(), dst.c_str(), nullptr, nullptr, &error)) return 6;
    std::puts("Linux disc round trip and corruption checks passed");
}
