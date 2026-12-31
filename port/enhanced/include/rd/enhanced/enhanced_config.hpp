#ifndef RD_ENHANCED_CONFIG_HPP
#define RD_ENHANCED_CONFIG_HPP

#include <rd/core/types.hpp>

#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace rd::enhanced {

enum class DisplayMode {
    windowed,
    borderless,
    fullscreen,
};

enum class ResolutionMode {
    match_window,
    custom,
};

enum class AspectMode {
    hor_plus,
    aspect_4_3,
};

enum class HudScale {
    auto_scale,
    x1,
    x2,
    x3,
    x4,
};

enum class FpsLimit {
    fps_36,
    fps_60,
    fps_90,
    fps_120,
    fps_144,
    fps_165,
    fps_240,
    match_display,
    unlimited,
};

enum class VsyncMode {
    off,
    on,
    adaptive,
};

enum class MenuFilter {
    nearest,
    linear,
};

enum class MenuBackdropAspect {
    cover = 0,
    aspect_4_3 = 1,
};

enum class HdFonts {
    auto_select,
    lft,
    beveled_ttf,
};

enum class TfxEffectsMode {
    auto_select = 0,
    on = 1,
    off = 2,
};

enum class TextureFilter3D {
    auto_select = 0,
    nearest = 1,
    bilinear = 2,
};

enum class ClassicResolution {
    res_320x200 = 0,
    res_640x480 = 1,
    res_800x600 = 2,
};

constexpr i32 to_core_resolution_mode(ClassicResolution res) noexcept {
    return static_cast<i32>(res);
}

constexpr ClassicResolution classic_resolution_from_core_mode(i32 mode) noexcept {
    if (mode == 1) return ClassicResolution::res_640x480;
    if (mode == 2) return ClassicResolution::res_800x600;
    return ClassicResolution::res_320x200;
}

struct EnhancedConfig {
    int schema_version = 1;
    DisplayMode display_mode = DisplayMode::windowed;
    ResolutionMode resolution_mode = ResolutionMode::match_window;
    u32 custom_width = 1920;
    u32 custom_height = 1080;
    AspectMode aspect_mode = AspectMode::hor_plus;
    HudScale hud_scale = HudScale::auto_scale;
    FpsLimit fps_limit = FpsLimit::match_display;
    VsyncMode vsync = VsyncMode::on;
    bool interpolation = true;
    MenuFilter menu_filter = MenuFilter::nearest;
    MenuBackdropAspect menu_backdrop_aspect = MenuBackdropAspect::cover;
    bool procedural_chrome = true;
    HdFonts hd_fonts = HdFonts::auto_select;
    bool hd_textures = true;
    TfxEffectsMode tfx_effects = TfxEffectsMode::auto_select;
    TextureFilter3D texture_filter_3d = TextureFilter3D::auto_select;
    ClassicResolution classic_resolution = ClassicResolution::res_320x200;
    bool repair_track_seams = true;
    bool perf_overlay = false;
    std::vector<std::string> enabled_packs;
    std::array<std::string, 7> track_overrides{};
    std::array<std::string, 11> car_overrides{};

    bool use_hd_fonts() const noexcept {
        if (hd_fonts == HdFonts::auto_select) return procedural_chrome;
        return hd_fonts == HdFonts::beveled_ttf;
    }

    bool use_3dfx_effects(bool tfx_available) const noexcept {
        return tfx_available && tfx_effects != TfxEffectsMode::off;
    }

    bool use_3d_bilinear(bool tfx_available) const noexcept {
        if (texture_filter_3d == TextureFilter3D::bilinear) return true;
        if (texture_filter_3d == TextureFilter3D::nearest) return false;
        return use_3dfx_effects(tfx_available);
    }

    bool operator==(const EnhancedConfig&) const = default;
};

bool is_valid_content_selector(std::string_view selector) noexcept;
void sanitize(EnhancedConfig& cfg) noexcept;
EnhancedConfig make_classic_3dfx_config() noexcept;

bool load_enhanced_config(const std::filesystem::path& path, EnhancedConfig& out,
                          std::string* error = nullptr);

bool save_enhanced_config(const std::filesystem::path& path, const EnhancedConfig& cfg,
                          std::string* error = nullptr);

} // namespace rd::enhanced

#endif // RD_ENHANCED_CONFIG_HPP
