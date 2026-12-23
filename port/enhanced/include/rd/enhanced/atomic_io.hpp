#ifndef RD_ENHANCED_ATOMIC_IO_HPP
#define RD_ENHANCED_ATOMIC_IO_HPP

#include <rd/core/types.hpp>

#include <cerrno>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

#include <fcntl.h>
#include <unistd.h>

namespace rd::enhanced {

inline void atomic_write_bytes(const std::filesystem::path& path, std::span<const u8> bytes) {
    const auto parent = path.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent);
    }
    std::string temp = path.string() + ".tmp.XXXXXX";
    const int fd = mkstemp(temp.data());
    if (fd < 0) {
        throw std::runtime_error("Cannot create temporary file for " + path.string());
    }
    std::size_t offset = 0;
    while (offset < bytes.size()) {
        const ssize_t written = write(fd, bytes.data() + offset, bytes.size() - offset);
        if (written < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (written == 0) break;
        offset += static_cast<std::size_t>(written);
    }
    const int close_rc = close(fd);
    if (close_rc != 0 || offset != bytes.size() || rename(temp.c_str(), path.c_str()) != 0) {
        unlink(temp.c_str());
        throw std::runtime_error("Cannot save " + path.string());
    }
}

inline void atomic_write_text(const std::filesystem::path& path, std::string_view text) {
    atomic_write_bytes(path,
                       std::span<const u8>(reinterpret_cast<const u8*>(text.data()), text.size()));
}

} // namespace rd::enhanced

#endif // RD_ENHANCED_ATOMIC_IO_HPP
