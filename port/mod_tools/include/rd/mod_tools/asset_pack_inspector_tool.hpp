#ifndef RD_MOD_TOOLS_ASSET_PACK_INSPECTOR_TOOL_HPP
#define RD_MOD_TOOLS_ASSET_PACK_INSPECTOR_TOOL_HPP

#include <rd/assets/asset_registry.hpp>
#include <rd/enhanced/gl_api.hpp>
#include <rd/enhanced/gl_artwork_store.hpp>
#include <rd/mod_tools/mod_tool.hpp>

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace rd::mod_tools {

class AssetPackInspectorTool final : public IModTool {
  public:
    ~AssetPackInspectorTool() override { shutdown(); }

    std::string_view id() const noexcept override { return "asset_pack_inspector"; }
    std::string_view title() const noexcept override { return "Asset Pack Inspector"; }

    void init(const enhanced::GlApi& gl, const assets::PackOptions& options);
    void shutdown();

    void set_pack_options(const assets::PackOptions& options);
    const assets::PackOptions& pack_options() const noexcept { return options_; }

    // Rediscovers packs, loads manifests/images/fonts into a staged store, and swaps
    // atomically. When keep_previous_on_error is true, any pack/asset diagnostic or GL upload
    // failure keeps the previous valid registry and preview textures untouched.
    bool reload(bool keep_previous_on_error = true);

    void draw_ui(ModToolContext& ctx) override;

    const std::vector<assets::DiscoveredPack>& discovered_packs() const noexcept {
        return discovered_packs_;
    }
    const assets::AssetRegistry& registry() const noexcept { return registry_; }
    const std::vector<std::string>& diagnostics() const noexcept { return diagnostics_; }
    bool last_reload_ok() const noexcept { return last_reload_ok_; }
    std::string_view last_status() const noexcept { return last_status_; }
    GLuint preview_texture(std::string_view asset_id) const noexcept {
        return preview_store_.find(asset_id);
    }
    std::size_t active_image_count() const noexcept { return active_image_count_; }
    std::size_t active_font_count() const noexcept { return active_font_count_; }
    std::size_t active_music_count() const noexcept { return active_music_count_; }
    std::size_t active_sfx_count() const noexcept { return active_sfx_count_; }
    std::size_t active_video_count() const noexcept { return active_video_count_; }
    std::size_t active_texture_count() const noexcept { return active_texture_count_; }
    std::size_t active_custom_track_count() const noexcept { return active_custom_track_count_; }
    std::size_t active_custom_car_count() const noexcept { return active_custom_car_count_; }

  private:
    const enhanced::GlApi* gl_ = nullptr;
    assets::PackOptions options_{};
    std::vector<assets::DiscoveredPack> discovered_packs_;
    assets::AssetRegistry registry_;
    enhanced::GlArtworkStore preview_store_;
    std::vector<std::string> diagnostics_;
    std::size_t active_image_count_ = 0;
    std::size_t active_font_count_ = 0;
    std::size_t active_music_count_ = 0;
    std::size_t active_sfx_count_ = 0;
    std::size_t active_video_count_ = 0;
    std::size_t active_texture_count_ = 0;
    std::size_t active_custom_track_count_ = 0;
    std::size_t active_custom_car_count_ = 0;
    bool last_reload_ok_ = true;
    std::string last_status_ = "Not loaded";

    std::array<char, 64> filter_buf_{};
    bool overrides_only_ = false;
    std::string selected_asset_id_;
    std::string tex_preview_id_;
    std::string tex_preview_error_;
    int tex_preview_w_ = 0;
    int tex_preview_h_ = 0;
};

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_ASSET_PACK_INSPECTOR_TOOL_HPP
