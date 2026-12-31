#ifndef RD_ENHANCED_TRACK_OVERLAY_VFS_HPP
#define RD_ENHANCED_TRACK_OVERLAY_VFS_HPP

#include <rd/core/hal/vfs.hpp>
#include <rd/core/types.hpp>

#include <array>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace rd::enhanced {

bool is_valid_track_override_id(std::string_view id) noexcept;

// Non-destructive IFileSystem wrapper serving in-memory compiled track buffers
// (for live Editor playtest) and/or on-disk <profile>/tracks/<id>/ overrides
// over the read-only retail VFS.
class TrackOverlayVfs final : public hal::IFileSystem {
  public:
    explicit TrackOverlayVfs(hal::IFileSystem& base) : base_(base) {}

    void clear_memory_overrides();
    void set_memory_override(std::string_view rel_path, std::vector<u8> bytes);

    void clear_track_dir_overrides();
    bool set_track_dir_override(i32 track_index, const std::filesystem::path& overlay_dir);
    void set_enabled(bool enabled) noexcept { enabled_ = enabled; }
    bool enabled() const noexcept { return enabled_; }
    bool is_overlay_active_for_track(i32 track_index) const noexcept;

    bool exists(std::string_view rel_path) const override;
    bool read_file(std::string_view rel_path, std::vector<u8>& out) const override;
    bool file_size(std::string_view path, std::size_t& size) const override;
    bool write_user_file(std::string_view rel_path, std::span<const u8> data) override;
    std::vector<std::string> list_dir(std::string_view rel_dir) const override;
    std::vector<hal::DirEntry> list_dir_entries(std::string_view rel_dir) const override;

  private:
    static std::string normalize_key(std::string_view rel_path);
    bool find_disk_override(const std::string& norm_key,
                            std::filesystem::path& out_path) const;

    hal::IFileSystem& base_;
    bool enabled_ = true;
    std::unordered_map<std::string, std::vector<u8>> memory_files_;
    std::array<std::filesystem::path, 7> track_dirs_{};
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_TRACK_OVERLAY_VFS_HPP
