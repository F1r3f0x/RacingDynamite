#ifndef RD_ASSETS_ASSET_REGISTRY_HPP
#define RD_ASSETS_ASSET_REGISTRY_HPP

#include <rd/assets/custom_content.hpp>

#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rd::assets {

struct ImageSpec {
    std::string id;
    int width, height;
};

struct SfxSpec {
    std::string_view id;
    std::string_view retail_dir;
    std::string_view retail_file;
    int slot_index = 0;
    bool default_looped = false;
};

struct IntroClipSpec {
    std::string_view id;
    std::string_view name;
    int frame_count = 0;
};

struct TexturePageSpec {
    std::string_view id;
    std::string_view retail_tex;
    std::string_view retail_palette;
    int page_index = 0;
};

struct TexturePatchSource {
    std::filesystem::path pack_root;
    std::string relative_path;
    int x = 0; // [0..255] in retail 256x256 page coords
    int y = 0;
    int w = 0;
    int h = 0;
    int width = 0;  // PNG pixel width
    int height = 0; // PNG pixel height
};

struct TexturePageOverride {
    std::filesystem::path base_pack_root;
    std::string base_relative_path;
    int base_width = 0;  // >0 iff whole-page override is present
    int base_height = 0;
    std::filesystem::path tfx_pack_root;
    std::string tfx_relative_path;
    int tfx_width = 0;   // >0 iff 3Dfx whole-page variant is present
    int tfx_height = 0;
    bool mipmaps = true;
    bool linear_filter = true;
    int anisotropy = 8;
    std::vector<TexturePatchSource> patches;
};

struct MusicOverride {
    std::filesystem::path file_path;
    std::filesystem::path pack_root;
    std::string relative_path;
    int sample_rate = 0;
    int channels = 0;
    std::int64_t frames = 0;
};

struct SfxOverride {
    std::vector<std::uint8_t> wav_bytes;
    int sample_rate = 0;
    int length = 0;
    int loop_start = 0;
    int loop_length = 0;
    bool looped = false;
};

struct IntroVideoOverride {
    std::filesystem::path dir_path;
    std::filesystem::path pack_root;
    std::string relative_dir;
    std::string pattern;
    int frame_count = 0;
    double fps = 18.0;
};

std::span<const ImageSpec> menu_images();
std::span<const std::string_view> menu_fonts();
std::span<const std::string_view> music_tracks();
std::span<const SfxSpec> sfx_samples();
std::span<const IntroClipSpec> intro_clips();
std::span<const TexturePageSpec> texture_pages();
bool format_intro_frame_name(std::string_view pattern, int index, std::string& out);

struct FontBevelColors {
    std::array<std::uint8_t, 3> face{};
    std::array<std::uint8_t, 3> shine{};
    std::array<std::uint8_t, 3> shade{};
};

struct FontOverride {
    std::vector<std::uint8_t> ttf_bytes;
    std::optional<FontBevelColors> bevel_colors;
};

struct AssetOrigin {
    std::string pack_id;
    std::filesystem::path pack_path;
    std::string relative_path;
};

struct RgbaImage {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> pixels;
};

// Opens a regular file inside pack_root without following symbolic links at any path component.
// Returns an owned POSIX file descriptor (>= 0) on success, or -1 on error.
int open_pack_file_nofollow(const std::filesystem::path& pack_root,
                            std::string_view relative_path, std::uintmax_t max_bytes,
                            std::string* error = nullptr);

// Symlink-safe regular-file PNG decoder for 3D texture pages and sub-rect patches.
bool decode_texture_image(const std::filesystem::path& pack_root,
                          const std::string& relative_path, RgbaImage& out,
                          std::string* error = nullptr);

struct PackOptions {
    std::filesystem::path app_packs;
    std::filesystem::path profile_packs;
    std::vector<std::string> enabled_packs;
    std::vector<std::filesystem::path> cli_packs;
};

enum class PackSource {
    app = 0,
    profile = 1,
    cli = 2,
};

struct DiscoveredPack {
    std::string id;
    std::string name; // optional manifest "name", falls back to id
    PackSource source = PackSource::app;
    std::filesystem::path path;
    std::size_t override_count = 0;
};

// Discover valid installed packs under app_packs and profile_packs (profile overrides app
// on duplicate ID), plus any valid cli_packs. Does not decode PNGs or TTFs.
std::vector<DiscoveredPack> discover_packs(const PackOptions& options,
                                           std::vector<std::string>* diagnostics = nullptr);

class AssetRegistry {
  public:
    void load(const PackOptions& options);
    // The registry owns the returned pixels, fonts, audio and video metadata until the next load.
    const RgbaImage* find(std::string_view id) const;
    const FontOverride* find_font(std::string_view id) const;
    const MusicOverride* find_music(std::string_view id) const;
    const SfxOverride* find_sfx(std::string_view id) const;
    const IntroVideoOverride* find_intro_video(std::string_view id) const;
    const TexturePageOverride* find_texture(std::string_view id) const;
    const AssetOrigin* find_origin(std::string_view id) const;
    std::span<const CustomTrackBundle> custom_tracks() const noexcept { return custom_tracks_; }
    std::span<const CustomCarBundle> custom_cars() const noexcept { return custom_cars_; }
    const CustomTrackBundle* find_custom_track(std::string_view qualified_or_id) const;
    const CustomCarBundle* find_custom_car(std::string_view qualified_or_id) const;
    const std::vector<std::string>& diagnostics() const { return diagnostics_; }
    std::size_t failed_pack_count() const noexcept { return failed_pack_count_; }

  private:
    std::map<std::string, RgbaImage, std::less<>> images_;
    std::map<std::string, FontOverride, std::less<>> fonts_;
    std::map<std::string, MusicOverride, std::less<>> music_;
    std::map<std::string, SfxOverride, std::less<>> sfx_;
    std::map<std::string, IntroVideoOverride, std::less<>> intro_videos_;
    std::map<std::string, TexturePageOverride, std::less<>> textures_;
    std::vector<CustomTrackBundle> custom_tracks_;
    std::vector<CustomCarBundle> custom_cars_;
    std::map<std::string, AssetOrigin, std::less<>> origins_;
    std::vector<std::string> diagnostics_;
    std::size_t failed_pack_count_ = 0;
};

} // namespace rd::assets

#endif // RD_ASSETS_ASSET_REGISTRY_HPP
