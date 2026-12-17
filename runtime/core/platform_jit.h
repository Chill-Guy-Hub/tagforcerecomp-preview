#pragma once
#include <filesystem>
#include <string>

namespace tf::platform::jit {
namespace fs = std::filesystem;

// Paths passed to the existing TinyCC C API use its host narrow encoding.
fs::path host_path(const std::wstring& path);
fs::path env_path(const char* name, const fs::path& fallback);
std::string tcc_path(const fs::path& path);
fs::path library_path(const fs::path& directory);
fs::path cache_path(const fs::path& generated);
bool file_exists(const fs::path& path);
bool prepare_cache(const fs::path& directory);
fs::path temporary_object(const fs::path& object);
bool publish_object(const fs::path& temporary, const fs::path& object);
void remove_file(const fs::path& path);
void drop_stale(const fs::path& directory, const std::string& module,
                const fs::path& keep);
std::string read_all(const fs::path& path);
} // namespace tf::platform::jit
