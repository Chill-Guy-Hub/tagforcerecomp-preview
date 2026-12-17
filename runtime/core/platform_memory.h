#pragma once
#include <cstddef>
#include <cstdint>

namespace tf::platform {

enum class MemoryAccess { none, read_only, read_write };

// A contiguous virtual address reservation. Operations use page-aligned
// byte ranges within the reservation; callers synchronize concurrent access.
// This class owns the mapping and never relocates it.
class VirtualMemory {
public:
    VirtualMemory() = default;
    ~VirtualMemory();
    VirtualMemory(const VirtualMemory&) = delete;
    VirtualMemory& operator=(const VirtualMemory&) = delete;

    static size_t page_size();
    bool reserve(size_t bytes);
    // Commit fresh/decommitted pages for reading and writing.
    bool commit(size_t offset, size_t bytes);
    // Discard pages while retaining their addresses; recommit yields zeros.
    bool decommit(size_t offset, size_t bytes);
    // Change the access permissions of already committed pages.
    bool protect(size_t offset, size_t bytes, MemoryAccess access);
    bool release();

    uint8_t* data() const { return base_; }
    size_t size() const { return size_; }

private:
    bool valid_range(size_t offset, size_t bytes) const;
    uint8_t* base_ = nullptr;
    size_t size_ = 0;
};

} // namespace tf::platform
