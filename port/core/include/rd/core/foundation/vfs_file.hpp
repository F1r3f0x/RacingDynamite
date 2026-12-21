#ifndef RD_CORE_FOUNDATION_VFS_FILE_HPP
#define RD_CORE_FOUNDATION_VFS_FILE_HPP

#include <rd/core/hal/vfs.hpp>
#include <rd/core/types.hpp>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rd {

// Converts '\' -> '/', collapses duplicate slashes, rejects absolute/parent-traversal paths.
bool normalize_vfs_path(std::string_view raw, std::string& out);

// Portable file helper preserving Ignition error codes while avoiding null-FILE* UB.
class FileService {
public:
    explicit FileService(hal::IFileSystem* vfs = nullptr) noexcept : vfs_(vfs) {}

    void set_vfs(hal::IFileSystem* vfs) noexcept { vfs_ = vfs; }
    i32 error_line() const noexcept { return error_line_; }
    void clear_error() noexcept { error_line_ = 0; }

    i32 check_readable(std::string_view path);
    bool get_size(std::string_view path, std::size_t& out_size);
    bool load_to_memory(std::string_view path, std::vector<u8>& out);
    i32 read_at(std::string_view path, std::span<u8> dst, std::size_t offset, std::size_t* out_read = nullptr);
    i32 write_all(std::string_view path, std::span<const u8> data);

private:
    hal::IFileSystem* vfs_ = nullptr;
    i32 error_line_ = 0;
};

} // namespace rd

#endif // RD_CORE_FOUNDATION_VFS_FILE_HPP
