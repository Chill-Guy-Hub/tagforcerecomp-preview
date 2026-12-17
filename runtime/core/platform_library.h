#pragma once
#include <filesystem>
#include <string>

namespace tf::platform {

// Owns a dynamically loaded host library. Not part of the guest ABI.
class Library {
public:
    Library() = default;
    ~Library();
    Library(const Library&) = delete;
    Library& operator=(const Library&) = delete;

    bool open(const std::filesystem::path& path, bool local_dependencies = false);
    void* symbol(const char* name) const;
    void close();
    explicit operator bool() const { return handle_ != nullptr; }

    // Some runtime services intentionally keep their successfully loaded
    // libraries resident throughout the process lifetime.
    void keep_loaded() { handle_ = nullptr; }

private:
    void* handle_ = nullptr;
};

std::string versioned_library_name(const char* stem, int major);

} // namespace tf::platform
