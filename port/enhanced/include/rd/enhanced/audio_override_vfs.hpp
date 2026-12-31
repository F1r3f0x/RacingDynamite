#ifndef RD_ENHANCED_AUDIO_OVERRIDE_VFS_HPP
#define RD_ENHANCED_AUDIO_OVERRIDE_VFS_HPP

#include <rd/core/hal/vfs.hpp>
#include <rd/core/types.hpp>

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace rd::enhanced {

// Non-destructive IFileSystem wrapper that serves validated in-memory 8-bit mono
// RIFF .WAV SFX replacements without modifying retail files or mounting arbitrary
// raw files. Directory listings substitute the overridden file's extension to .WAV
// while preserving retail slot order and entry count.
class AudioOverrideVfs final : public hal::IFileSystem {
  public:
    explicit AudioOverrideVfs(hal::IFileSystem& base) : base_(base) {}

    void clear_overrides();
    void set_override(std::string_view retail_dir, std::string_view retail_file,
                      std::vector<u8> wav_bytes);
    std::size_t override_count() const noexcept { return files_.size(); }

    bool exists(std::string_view rel_path) const override;
    bool read_file(std::string_view rel_path, std::vector<u8>& out) const override;
    bool file_size(std::string_view path, std::size_t& size) const override;
    bool write_user_file(std::string_view rel_path, std::span<const u8> data) override;
    std::vector<std::string> list_dir(std::string_view rel_dir) const override;
    std::vector<hal::DirEntry> list_dir_entries(std::string_view rel_dir) const override;

  private:
    struct OverrideEntry {
        std::string dir_upper;
        std::string retail_file_upper;
        std::string override_file_upper;
        std::vector<u8> wav_bytes;
    };

    static std::string normalize_key(std::string_view rel_path);
    static std::string normalize_dir(std::string_view rel_dir);
    static std::string replace_ext_with_wav(std::string_view filename_upper);

    hal::IFileSystem& base_;
    // Map normalized "DIR/OVERRIDE_FILE.WAV" -> entry index in entries_.
    std::unordered_map<std::string, std::size_t> files_;
    // Map normalized "DIR/RETAIL_FILE.EXT" -> entry index in entries_.
    std::unordered_map<std::string, std::size_t> by_retail_;
    std::vector<OverrideEntry> entries_;
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_AUDIO_OVERRIDE_VFS_HPP
