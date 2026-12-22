#ifndef RD_CORE_HAL_VFS_HPP
#define RD_CORE_HAL_VFS_HPP

#include <rd/core/types.hpp>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rd::hal {

struct DirEntry {
    std::string name;
    bool is_directory = false;
};

class IFileSystem {
public:
    virtual ~IFileSystem() = default;

    // Resolve DOS-style relative paths ('\' -> '/', case-insensitive) and read complete file.
    virtual bool exists(std::string_view rel_path) const = 0;
    virtual bool read_file(std::string_view rel_path, std::vector<u8>& out) const = 0;
    virtual bool file_size(std::string_view path, std::size_t& size) const {
        std::vector<u8> bytes;
        if (!read_file(path, bytes)) return false;
        size = bytes.size();
        return true;
    }
    virtual bool write_user_file(std::string_view rel_path, std::span<const u8> data) = 0;
    virtual std::vector<std::string> list_dir(std::string_view rel_dir) const = 0;
    virtual std::vector<DirEntry> list_dir_entries(std::string_view rel_dir) const {
        std::vector<DirEntry> out;
        for (auto& name : list_dir(rel_dir)) {
            out.push_back(DirEntry{std::move(name), false});
        }
        return out;
    }
};

} // namespace rd::hal

#endif // RD_CORE_HAL_VFS_HPP
