#include "platform_jit.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

namespace j = tf::platform::jit;
namespace fs = std::filesystem;

static bool check(bool result, const char* message) {
    if (!result) std::fprintf(stderr, "FAIL: %s\n", message);
    return result;
}

int main() {
    // A process-specific directory avoids collisions across concurrent test runs.
    const auto root = j::temporary_object(fs::temp_directory_path() / "tf-jit-test");
    struct Cleanup {
        fs::path path;
        ~Cleanup() { std::error_code ec; fs::remove_all(path, ec); }
    } cleanup{root};
    const auto cache = j::cache_path(root);
    if (!check(j::prepare_cache(cache), "create cache") ||
        !check(j::prepare_cache(cache), "reuse cache") ||
        !check(!j::library_path(root).empty(), "native library name") ||
        !check(j::env_path("TF_JIT_TEST_MISSING", root) == root, "environment fallback")) return 1;
#ifdef _WIN32
    if (!check(j::library_path(root).filename() == "libtcc.dll", "Windows library name") ||
        !check(cache.filename() == "jitcache", "established Windows cache")) return 1;
    _putenv_s("TF_JIT_TEST_PATH", "override dir");
#elif defined(__APPLE__)
    if (!check(j::library_path(root).filename() == "libtcc.dylib", "macOS library name") ||
        !check(cache.filename().string().find("jitcache-macos-") == 0, "macOS cache isolation")) return 1;
    setenv("TF_JIT_TEST_PATH", "override dir", 1);
#else
    if (!check(j::library_path(root).filename() == "libtcc.so", "Linux library name") ||
        !check(cache.filename().string().find("jitcache-linux-") == 0, "Linux cache isolation")) return 1;
    setenv("TF_JIT_TEST_PATH", "override dir", 1);
#endif
    if (!check(j::env_path("TF_JIT_TEST_PATH", root) == fs::path("override dir"), "environment override")) return 1;
    const auto keep = cache / "sample_0123456789abcdef.o";
    const auto old = cache / "sample_0000000000000000.o";
    const auto other = cache / "sample_suffix_0000000000000000.o";
    const auto invalid = cache / "sample_000000000000000g.o";
    const auto directory = cache / "sample_1111111111111111.o";
    const auto temporary = j::temporary_object(keep);
    for (const auto& file : {keep, old, other, invalid, temporary}) {
        std::ofstream out(file, std::ios::binary);
        out << (file == temporary ? "new bytes" : "old bytes");
        if (!check(bool(out), "write fixture")) return 1;
    }
    fs::create_directory(directory);
    if (!check(j::publish_object(temporary, keep), "atomic replace") ||
        !check(j::read_all(keep) == "new bytes", "published bytes") ||
        !check(!j::file_exists(temporary), "temporary renamed") ||
        !check(!j::publish_object(temporary, keep), "failed publish preserves existing object") ||
        !check(j::read_all(keep) == "new bytes", "old object preserved on failure")) return 1;
    j::drop_stale(cache, "sample", keep);
    if (!check(!j::file_exists(old), "stale object removed") ||
        !check(j::file_exists(keep), "current object preserved") ||
        !check(j::file_exists(other), "distinct module preserved") ||
        !check(j::file_exists(invalid), "unexpected name preserved") ||
        !check(fs::is_directory(directory), "directory preserved") ||
        !check(!j::file_exists(directory), "directory not a file") ||
        !check(!j::prepare_cache(keep), "regular file cannot become cache")) return 1;
    const auto unicode = root / fs::u8path(u8"caffè.txt");
    { std::ofstream out(unicode, std::ios::binary); out << "UTF-8"; }
    if (!check(j::read_all(unicode) == "UTF-8", "native Unicode file access") ||
        !check(!j::tcc_path(root).empty(), "compiler narrow path")) return 1;
    j::remove_file(keep);
    if (!check(!j::file_exists(keep), "file removal") ||
        !check(j::read_all(keep).empty(), "missing file read")) return 1;
    std::puts("JIT host services checks passed");
    return 0;
}
