#include <rd/enhanced/track_overlay_vfs.hpp>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace rd::enhanced {
namespace {

constexpr std::array<std::string_view, 7> kTrackNames = {
    "CANADA", "USA", "CARIB", "BRAZIL", "AUSTRIA", "ICELAND", "JAPAN",
};

constexpr std::array<std::string_view, 5> kOverridableExts = {
    ".PLC", ".MSH", ".SRF", ".TRI", ".POS",
};

std::string ascii_upper(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (char ch : s) {
        out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
    }
    return out;
}

bool read_disk_file(const std::filesystem::path& p, std::vector<u8>& out) {
    const int fd = ::open(p.c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) return false;
    struct stat st{};
    if (::fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size < 0) {
        ::close(fd);
        return false;
    }
    const std::size_t expected = static_cast<std::size_t>(st.st_size);
    std::vector<u8> buf(expected);
    std::size_t offset = 0;
    while (offset < expected) {
        const ssize_t n = ::read(fd, buf.data() + offset, expected - offset);
        if (n < 0) {
            if (errno == EINTR) continue;
            ::close(fd);
            return false;
        }
        if (n == 0) break;
        offset += static_cast<std::size_t>(n);
    }
    ::close(fd);
    if (offset != expected) return false;
    out = std::move(buf);
    return true;
}

} // namespace

bool is_valid_track_override_id(std::string_view id) noexcept {
    if (id.empty() || id.size() > 96u) return false;
    if (id == "." || id == "..") return false;
    for (char ch : id) {
        const unsigned char u = static_cast<unsigned char>(ch);
        const bool ok = (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') ||
                        (u >= '0' && u <= '9') || u == '_' || u == '-';
        if (!ok) return false;
    }
    return true;
}

bool TrackOverlayVfs::is_overlay_active_for_track(i32 track_index) const noexcept {
    if (!enabled_ || track_index < 0 || track_index >= 7) return false;
    const auto idx = static_cast<std::size_t>(track_index);
    if (!track_dirs_[idx].empty() || pack_track_active_[idx]) return true;
    const std::string name(kTrackNames[idx]);
    const std::string prefix = "LEVELS/" + name + "/" + name + ".";
    for (const auto& [key, _] : memory_files_) {
        if (key.starts_with(prefix)) return true;
    }
    return false;
}

bool TrackOverlayVfs::has_car_bank_overrides() const noexcept {
    return enabled_ && !car_bank_files_.empty();
}

bool TrackOverlayVfs::has_any_active_override() const noexcept {
    if (!enabled_) return false;
    if (!car_bank_files_.empty() || !memory_files_.empty() || !pack_track_files_.empty()) {
        return true;
    }
    for (const auto& dir : track_dirs_) {
        if (!dir.empty()) return true;
    }
    return false;
}

std::string TrackOverlayVfs::normalize_key(std::string_view rel_path) {
    std::string out;
    out.reserve(rel_path.size());
    for (char ch : rel_path) {
        if (ch == '\\') ch = '/';
        out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
    }
    while (!out.empty() && out.front() == '/') out.erase(out.begin());
    return out;
}

void TrackOverlayVfs::clear_memory_overrides() {
    memory_files_.clear();
}

void TrackOverlayVfs::set_memory_override(std::string_view rel_path, std::vector<u8> bytes) {
    memory_files_[normalize_key(rel_path)] = std::move(bytes);
}

void TrackOverlayVfs::clear_track_dir_overrides() {
    track_dirs_.fill({});
}

void TrackOverlayVfs::clear_pack_track_overrides() {
    pack_track_files_.clear();
    pack_track_active_.fill(false);
}

bool TrackOverlayVfs::set_pack_track_override(i32 track_index, std::vector<u8> plc,
                                              std::vector<u8> msh, std::vector<u8> srf,
                                              std::vector<u8> tri, std::vector<u8> pos) {
    if (track_index < 0 || track_index >= 7) return false;
    if (plc.empty() || msh.empty() || srf.empty() || tri.empty() || pos.empty()) return false;
    const std::string name(kTrackNames[static_cast<std::size_t>(track_index)]);
    const std::string prefix = "LEVELS/" + name + "/" + name;
    pack_track_files_[prefix + ".PLC"] = std::move(plc);
    pack_track_files_[prefix + ".MSH"] = std::move(msh);
    pack_track_files_[prefix + ".SRF"] = std::move(srf);
    pack_track_files_[prefix + ".TRI"] = std::move(tri);
    pack_track_files_[prefix + ".POS"] = std::move(pos);
    pack_track_active_[static_cast<std::size_t>(track_index)] = true;
    return true;
}

void TrackOverlayVfs::clear_car_bank_overrides() {
    car_bank_files_.clear();
}

void TrackOverlayVfs::set_car_bank_overrides(std::vector<u8> cars_plc, std::vector<u8> cars_msh,
                                             std::vector<u8> menucar_plc,
                                             std::vector<u8> menucar_msh) {
    car_bank_files_.clear();
    if (!cars_plc.empty() && !cars_msh.empty()) {
        car_bank_files_["CARS/CARS.PLC"] = std::move(cars_plc);
        car_bank_files_["CARS/CARS.MSH"] = std::move(cars_msh);
    }
    if (!menucar_plc.empty() && !menucar_msh.empty()) {
        car_bank_files_["BALTAZAR/DATA/MENUCAR.PLC"] = std::move(menucar_plc);
        car_bank_files_["BALTAZAR/DATA/MENUCAR.MSH"] = std::move(menucar_msh);
    }
}

bool TrackOverlayVfs::set_track_dir_override(i32 track_index,
                                             const std::filesystem::path& overlay_dir) {
    if (track_index < 0 || track_index >= 7) return false;
    std::error_code ec;
    if (overlay_dir.empty()) {
        track_dirs_[static_cast<std::size_t>(track_index)].clear();
        return true;
    }
    const auto st = std::filesystem::symlink_status(overlay_dir, ec);
    if (ec || std::filesystem::is_symlink(st) || !std::filesystem::is_directory(st)) return false;
    track_dirs_[static_cast<std::size_t>(track_index)] = overlay_dir;
    return true;
}

bool TrackOverlayVfs::find_disk_override(const std::string& norm_key,
                                         std::filesystem::path& out_path) const {
    for (std::size_t i = 0; i < 7; ++i) {
        const auto& dir = track_dirs_[i];
        if (dir.empty()) continue;
        const std::string name(kTrackNames[i]);
        const std::string prefix = "LEVELS/" + name + "/" + name;
        for (std::string_view ext : kOverridableExts) {
            const std::string target_file = name + std::string(ext);
            if (norm_key == prefix + std::string(ext)) {
                const auto candidate = dir / target_file;
                std::error_code ec;
                const auto st = std::filesystem::symlink_status(candidate, ec);
                if (!ec && !std::filesystem::is_symlink(st) &&
                    std::filesystem::is_regular_file(st)) {
                    out_path = candidate;
                    return true;
                }
                const auto upper_target = ascii_upper(target_file);
                ec.clear();
                for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
                    if (ec) break;
                    const auto est = entry.symlink_status(ec);
                    if (ec || std::filesystem::is_symlink(est) ||
                        !std::filesystem::is_regular_file(est)) {
                        ec.clear();
                        continue;
                    }
                    if (ascii_upper(entry.path().filename().string()) == upper_target) {
                        out_path = entry.path();
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool TrackOverlayVfs::exists(std::string_view rel_path) const {
    if (enabled_) {
        const auto key = normalize_key(rel_path);
        if (memory_files_.contains(key) || car_bank_files_.contains(key) ||
            pack_track_files_.contains(key)) {
            return true;
        }
        std::filesystem::path disk;
        if (find_disk_override(key, disk)) return true;
    }
    return base_.exists(rel_path);
}

bool TrackOverlayVfs::read_file(std::string_view rel_path, std::vector<u8>& out) const {
    if (enabled_) {
        const auto key = normalize_key(rel_path);
        if (auto it = memory_files_.find(key); it != memory_files_.end()) {
            out = it->second;
            return true;
        }
        if (auto it = car_bank_files_.find(key); it != car_bank_files_.end()) {
            out = it->second;
            return true;
        }
        if (auto it = pack_track_files_.find(key); it != pack_track_files_.end()) {
            out = it->second;
            return true;
        }
        std::filesystem::path disk;
        if (find_disk_override(key, disk)) {
            return read_disk_file(disk, out);
        }
    }
    return base_.read_file(rel_path, out);
}

bool TrackOverlayVfs::file_size(std::string_view path, std::size_t& size) const {
    if (enabled_) {
        const auto key = normalize_key(path);
        if (auto it = memory_files_.find(key); it != memory_files_.end()) {
            size = it->second.size();
            return true;
        }
        if (auto it = car_bank_files_.find(key); it != car_bank_files_.end()) {
            size = it->second.size();
            return true;
        }
        if (auto it = pack_track_files_.find(key); it != pack_track_files_.end()) {
            size = it->second.size();
            return true;
        }
        std::filesystem::path disk;
        if (find_disk_override(key, disk)) {
            std::error_code ec;
            const auto sz = std::filesystem::file_size(disk, ec);
            if (!ec) {
                size = static_cast<std::size_t>(sz);
                return true;
            }
        }
    }
    return base_.file_size(path, size);
}

bool TrackOverlayVfs::write_user_file(std::string_view rel_path, std::span<const u8> data) {
    if (has_any_active_override()) return false;
    return base_.write_user_file(rel_path, data);
}

std::vector<std::string> TrackOverlayVfs::list_dir(std::string_view rel_dir) const {
    return base_.list_dir(rel_dir);
}

std::vector<hal::DirEntry> TrackOverlayVfs::list_dir_entries(std::string_view rel_dir) const {
    return base_.list_dir_entries(rel_dir);
}

} // namespace rd::enhanced
