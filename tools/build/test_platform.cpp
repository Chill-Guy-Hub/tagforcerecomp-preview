#include "platform_library.h"
#include "util.h"
#include <cstring>
#include <filesystem>
#include <iostream>

static bool check(bool ok, const char* message) {
    if (!ok) std::cerr << "FAIL: " << message << '\n';
    return ok;
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    bool ok = true;
    const auto directory = exe_dir();
    ok &= check(!directory.empty() &&
        std::filesystem::is_directory(std::filesystem::u8path(to_utf8(directory))),
        "executable directory exists");
    const std::string utf8 = "test-\xC3\xA9-\xE6\x97\xA5-\xF0\x9F\x99\x82";
    ok &= check(to_utf8(to_wide(utf8)) == utf8, "UTF-8 round trip");
    ok &= check(app_ini_path() == L"portable-test.ini", "configuration override");

    tf::platform::Library library;
    ok &= check(!library.open(std::filesystem::u8path("missing-library-9283")), "missing library fails");
    ok &= check(!library.symbol("anything"), "symbol without library fails");
    if (!check(library.open(std::filesystem::u8path(argv[1])), "load fixture library")) return 1;
    auto* symbol = library.symbol("tf_test_value");
    int (*function)() = nullptr;
    static_assert(sizeof function == sizeof symbol, "function pointer size");
    std::memcpy(&function, &symbol, sizeof symbol);
    ok &= check(function && function() == 42, "call exported fixture symbol");
    ok &= check(!library.symbol("missing_symbol_9283"), "missing symbol fails");
    library.close();
    ok &= check(!library && !library.symbol("tf_test_value"), "close resets handle");
#ifdef _WIN32
    ok &= check(tf::platform::versioned_library_name("avcodec", 63) == "avcodec-63.dll", "library filename");
#elif defined(__APPLE__)
    ok &= check(tf::platform::versioned_library_name("avcodec", 63) == "libavcodec.63.dylib", "library filename");
#else
    ok &= check(tf::platform::versioned_library_name("avcodec", 63) == "libavcodec.so.63", "library filename");
#endif
    return ok ? 0 : 1;
}
