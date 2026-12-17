#include "platform_file.h"
#include "gameid.h"
#include "raster_pool.h"
#include <atomic>
#include <filesystem>
#include <fstream>
#include <unistd.h>
#include <vector>

struct Rows {
    std::atomic<int> hits[300]{};
};
static void visit(void* data, int first, int end) {
    auto& rows = *static_cast<Rows*>(data);
    for (int i = first; i < end; ++i) ++rows.hits[i];
}
int main() {
    if (raster_threads() != std::atoi(std::getenv("TF_RASTER_THREADS"))) return 1;
    for (int n = 0; n < 3000; ++n) {
        Rows rows{};
        int end = 7 + n % 287;
        raster_parallel(7, end, visit, &rows);
        for (int i = 0; i < 300; ++i)
            if (rows.hits[i] != int(i >= 7 && i < end)) return 2;
    }
    namespace fs = std::filesystem;
    auto dir = fs::temp_directory_path() / ("tf-è-" + std::to_string(getpid()));
    if (!fs::create_directory(dir)) return 3;
    struct Cleanup {
        fs::path path;
        ~Cleanup() { std::error_code ec; fs::remove_all(path, ec); }
    } cleanup{dir};
    std::ofstream(dir / "UMD_DATA.BIN") << "TEST-12345|fixture";
    if (game_id_dir(to_wide(dir.string())) != "TEST-12345") return 4;
    auto iso = dir / "fixture.iso";
    std::vector<unsigned char> data(20 * 2048);
    auto* volume = data.data() + 16 * 2048;
    std::copy_n("CD001", 5, volume + 1);
    volume[158] = 17;
    volume[167] = 8;
    auto* record = volume + 2048;
    record[0] = 46; record[2] = 18; record[32] = 12;
    std::copy_n("UMD_DATA.BIN", 12, record + 33);
    std::copy_n("TEST-12345|", 11, record + 2048);
    auto write = [&] { std::ofstream(iso, std::ios::binary).write(
        reinterpret_cast<char*>(data.data()), data.size()); };
    write();
    if (game_id_iso(to_wide(iso.string())) != "TEST-12345") return 5;
    record[0] = 2;
    write();
    if (!game_id_iso(to_wide(iso.string())).empty()) return 6;
    std::puts("Linux host checks passed");
}
