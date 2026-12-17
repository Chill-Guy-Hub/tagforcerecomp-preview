#include "platform_library.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif !defined(__EMSCRIPTEN__)
#include <dlfcn.h>
#endif

namespace tf::platform {

Library::~Library() { close(); }

bool Library::open(const std::filesystem::path& path, bool local_dependencies) {
    close();
    if (path.empty()) return false;
#ifdef _WIN32
    handle_ = local_dependencies
        ? LoadLibraryExW(path.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH)
        : LoadLibraryW(path.c_str());
#elif defined(__EMSCRIPTEN__)
    // Browser builds need a separately designed static/side-module strategy.
    (void)local_dependencies;
#else
    (void)local_dependencies;
    handle_ = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
#endif
    return handle_ != nullptr;
}

void* Library::symbol(const char* name) const {
    if (!handle_ || !name) return nullptr;
#ifdef _WIN32
    return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(handle_), name));
#elif defined(__EMSCRIPTEN__)
    return nullptr;
#else
    return dlsym(handle_, name);
#endif
}

void Library::close() {
    if (!handle_) return;
#ifdef _WIN32
    FreeLibrary(static_cast<HMODULE>(handle_));
#elif !defined(__EMSCRIPTEN__)
    dlclose(handle_);
#endif
    handle_ = nullptr;
}

std::string versioned_library_name(const char* stem, int major) {
#ifdef _WIN32
    return std::string(stem) + "-" + std::to_string(major) + ".dll";
#elif defined(__APPLE__)
    return std::string("lib") + stem + "." + std::to_string(major) + ".dylib";
#elif defined(__EMSCRIPTEN__)
    (void)stem;
    (void)major;
    return {};
#else
    return std::string("lib") + stem + ".so." + std::to_string(major);
#endif
}

} // namespace tf::platform
