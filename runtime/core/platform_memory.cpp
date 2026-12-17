#include "platform_memory.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif (defined(__linux__) || defined(__APPLE__)) && !defined(__EMSCRIPTEN__)
#include <sys/mman.h>
#include <unistd.h>
#endif

namespace tf::platform {

VirtualMemory::~VirtualMemory() { release(); }

size_t VirtualMemory::page_size() {
#ifdef _WIN32
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    return info.dwPageSize;
#elif (defined(__linux__) || defined(__APPLE__)) && !defined(__EMSCRIPTEN__)
    const long result = sysconf(_SC_PAGESIZE);
    return result > 0 ? static_cast<size_t>(result) : 0;
#else
    // Browser linear memory has no host page protection equivalent.
    return 0;
#endif
}

bool VirtualMemory::valid_range(size_t offset, size_t bytes) const {
    const auto page = page_size();
    return base_ && page && bytes && offset % page == 0 && bytes % page == 0 &&
           offset <= size_ && bytes <= size_ - offset;
}

bool VirtualMemory::reserve(size_t bytes) {
    const auto page = page_size();
    if (base_ || !page || !bytes || bytes % page) return false;
#ifdef _WIN32
    void* mapping = VirtualAlloc(nullptr, bytes, MEM_RESERVE, PAGE_READWRITE);
    if (!mapping) return false;
#elif (defined(__linux__) || defined(__APPLE__)) && !defined(__EMSCRIPTEN__)
    void* mapping = mmap(nullptr, bytes, PROT_NONE,
                         MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mapping == MAP_FAILED) return false;
#else
    return false;
#endif
#if defined(_WIN32) || ((defined(__linux__) || defined(__APPLE__)) && !defined(__EMSCRIPTEN__))
    base_ = static_cast<uint8_t*>(mapping);
    size_ = bytes;
    return true;
#endif
}

bool VirtualMemory::commit(size_t offset, size_t bytes) {
    if (!valid_range(offset, bytes)) return false;
#ifdef _WIN32
    return VirtualAlloc(base_ + offset, bytes, MEM_COMMIT, PAGE_READWRITE) != nullptr;
#elif (defined(__linux__) || defined(__APPLE__)) && !defined(__EMSCRIPTEN__)
    return mprotect(base_ + offset, bytes, PROT_READ | PROT_WRITE) == 0;
#else
    return false;
#endif
}

bool VirtualMemory::decommit(size_t offset, size_t bytes) {
    if (!valid_range(offset, bytes)) return false;
#ifdef _WIN32
    return VirtualFree(base_ + offset, bytes, MEM_DECOMMIT) != 0;
#elif (defined(__linux__) || defined(__APPLE__)) && !defined(__EMSCRIPTEN__)
    // Replace only the validated subrange of our owned mapping. Anonymous
    // mappings start zero-filled; PROT_NONE retains the virtual reservation.
    void* address = base_ + offset;
    return mmap(address, bytes, PROT_NONE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == address;
#else
    return false;
#endif
}

bool VirtualMemory::protect(size_t offset, size_t bytes, MemoryAccess access) {
    if (!valid_range(offset, bytes)) return false;
#ifdef _WIN32
    DWORD protection;
    switch (access) {
        case MemoryAccess::none: protection = PAGE_NOACCESS; break;
        case MemoryAccess::read_only: protection = PAGE_READONLY; break;
        case MemoryAccess::read_write: protection = PAGE_READWRITE; break;
        default: return false;
    }
    DWORD old;
    return VirtualProtect(base_ + offset, bytes, protection, &old) != 0;
#elif (defined(__linux__) || defined(__APPLE__)) && !defined(__EMSCRIPTEN__)
    int protection;
    switch (access) {
        case MemoryAccess::none: protection = PROT_NONE; break;
        case MemoryAccess::read_only: protection = PROT_READ; break;
        case MemoryAccess::read_write: protection = PROT_READ | PROT_WRITE; break;
        default: return false;
    }
    return mprotect(base_ + offset, bytes, protection) == 0;
#else
    (void)access;
    return false;
#endif
}

bool VirtualMemory::release() {
    if (!base_) return true;
#ifdef _WIN32
    if (!VirtualFree(base_, 0, MEM_RELEASE)) return false;
#elif (defined(__linux__) || defined(__APPLE__)) && !defined(__EMSCRIPTEN__)
    if (munmap(base_, size_) != 0) return false;
#else
    return false;
#endif
    base_ = nullptr;
    size_ = 0;
    return true;
}

} // namespace tf::platform
