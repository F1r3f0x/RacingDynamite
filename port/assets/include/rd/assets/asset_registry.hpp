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

class AssetRegistry {
  public:
    void load(const PackOptions& options);
    // The registry owns the returned pixels and font bytes until the next load.
    const RgbaImage* find(std::string_view id) const;
    const FontOverride* find_font(std::string_view id) const;
    const std::vector<std::string>& diagnostics() const { return diagnostics_; }

  private:
    std::map<std::string, RgbaImage, std::less<>> images_;
    std::map<std::string, FontOverride, std::less<>> fonts_;
    std::vector<std::string> diagnostics_;
};

} // namespace rd::assets

#endif // RD_ASSETS_ASSET_REGISTRY_HPP
