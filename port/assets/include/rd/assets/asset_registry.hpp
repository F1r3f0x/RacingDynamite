#ifndef RD_ASSETS_ASSET_REGISTRY_HPP
#define RD_ASSETS_ASSET_REGISTRY_HPP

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

std::span<const ImageSpec> menu_images();
std::span<const std::string_view> menu_fonts();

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
    // The registry owns the returned pixels and font bytes until the next load.
    const RgbaImage* find(std::string_view id) const;
    const FontOverride* find_font(std::string_view id) const;
    const AssetOrigin* find_origin(std::string_view id) const;
    const std::vector<std::string>& diagnostics() const { return diagnostics_; }
    std::size_t failed_pack_count() const noexcept { return failed_pack_count_; }

  private:
    std::map<std::string, RgbaImage, std::less<>> images_;
    std::map<std::string, FontOverride, std::less<>> fonts_;
    std::map<std::string, AssetOrigin, std::less<>> origins_;
    std::vector<std::string> diagnostics_;
    std::size_t failed_pack_count_ = 0;
};

} // namespace rd::assets

#endif // RD_ASSETS_ASSET_REGISTRY_HPP
