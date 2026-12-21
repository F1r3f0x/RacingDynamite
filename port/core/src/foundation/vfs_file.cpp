#include <rd/core/foundation/vfs_file.hpp>

#include <algorithm>
#include <cstring>

namespace rd {

bool normalize_vfs_path(std::string_view raw, std::string& out) {
    out.clear();
    if (raw.empty()) return false;
    std::string cur;
    std::size_t i = 0;
    while (i < raw.size() && (raw[i] == '\\' || raw[i] == '/')) {
        return false; // Reject absolute paths.
    }
    while (i < raw.size()) {
        while (i < raw.size() && (raw[i] == '\\' || raw[i] == '/')) ++i;
        if (i >= raw.size()) break;
        cur.clear();
        while (i < raw.size() && raw[i] != '\\' && raw[i] != '/') {
            const char ch = raw[i++];
            if (ch == '\0' || ch == ':') return false;
            cur.push_back(ch);
        }
        if (cur == ".." || cur == ".") return false;
        if (!out.empty()) out.push_back('/');
        out.append(cur);
    }
    return !out.empty();
}

i32 FileService::check_readable(std::string_view path) {
    std::string norm;
    if (!vfs_ || !normalize_vfs_path(path, norm) || !vfs_->exists(norm)) {
        return 2031;
    }
    return 1;
}

bool FileService::get_size(std::string_view path, std::size_t& out_size) {
    std::string norm;
    out_size = 0;
    if (!vfs_ || !normalize_vfs_path(path, norm)) return false;
    std::vector<u8> buf;
    if (!vfs_->read_file(norm, buf)) return false;
    out_size = buf.size();
    return true;
}

bool FileService::load_to_memory(std::string_view path, std::vector<u8>& out) {
    std::string norm;
    out.clear();
    if (!vfs_ || !normalize_vfs_path(path, norm) || !vfs_->exists(norm)) {
        error_line_ = 2030;
        return false;
    }
    if (!vfs_->read_file(norm, out)) {
        error_line_ = 2000;
        return false;
    }
    if (out.empty()) {
        error_line_ = 2040;
        return false;
    }
    return true;
}

i32 FileService::read_at(std::string_view path, std::span<u8> dst, std::size_t offset, std::size_t* out_read) {
    if (out_read) *out_read = 0;
    std::string norm;
    if (!vfs_ || !normalize_vfs_path(path, norm)) {
        return 2000;
    }
    std::vector<u8> buf;
    if (!vfs_->read_file(norm, buf)) {
        return 2000;
    }
    if (offset >= buf.size()) {
        return dst.empty() ? 1 : 2010;
    }
    const std::size_t avail = buf.size() - offset;
    const std::size_t count = std::min(avail, dst.size());
    if (count > 0) {
        std::memcpy(dst.data(), buf.data() + offset, count);
    }
    if (out_read) *out_read = count;
    return (count == dst.size()) ? 1 : 2010;
}

i32 FileService::write_all(std::string_view path, std::span<const u8> data) {
    std::string norm;
    if (!vfs_ || !normalize_vfs_path(path, norm)) {
        return 2000;
    }
    return vfs_->write_user_file(norm, data) ? 1 : 2020;
}

} // namespace rd
