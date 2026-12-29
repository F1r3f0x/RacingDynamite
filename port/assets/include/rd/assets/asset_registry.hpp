#ifndef RD_ASSETS_ASSET_REGISTRY_HPP
#define RD_ASSETS_ASSET_REGISTRY_HPP

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace rd::assets {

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
    // The registry owns the returned pixels until the next load.
    const RgbaImage* find(std::string_view id) const;
    const std::vector<std::string>& diagnostics() const { return diagnostics_; }

  private:
    struct ImageEntry {
        std::size_t order;
        RgbaImage image;
    };
    std::map<std::string, ImageEntry, std::less<>> images_;
    std::vector<std::string> diagnostics_;
};

} // namespace rd::assets

#endif // RD_ASSETS_ASSET_REGISTRY_HPP
