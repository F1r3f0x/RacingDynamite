#include <rd/enhanced/enhanced_config.hpp>

#include <rd/enhanced/atomic_io.hpp>
#include <rd/enhanced/track_overlay_vfs.hpp>

#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string_view>

namespace rd::enhanced {
namespace {

std::string_view to_string(DisplayMode mode) noexcept {
    switch (mode) {
    case DisplayMode::windowed: return "windowed";
    case DisplayMode::borderless: return "borderless";
    case DisplayMode::fullscreen: return "fullscreen";
    }
    return "windowed";
}

DisplayMode parse_display_mode(std::string_view s) noexcept {
    if (s == "borderless") return DisplayMode::borderless;
    if (s == "fullscreen") return DisplayMode::fullscreen;
    return DisplayMode::windowed;
}

std::string_view to_string(ResolutionMode mode) noexcept {
    switch (mode) {
    case ResolutionMode::match_window: return "match_window";
    case ResolutionMode::custom: return "custom";
    }
    return "match_window";
}

ResolutionMode parse_resolution_mode(std::string_view s) noexcept {
    if (s == "custom") return ResolutionMode::custom;
    return ResolutionMode::match_window;
}

std::string_view to_string(AspectMode mode) noexcept {
    switch (mode) {
    case AspectMode::hor_plus: return "hor_plus";
    case AspectMode::aspect_4_3: return "4:3";
    }
    return "hor_plus";
}

AspectMode parse_aspect_mode(std::string_view s) noexcept {
    if (s == "4:3") return AspectMode::aspect_4_3;
    return AspectMode::hor_plus;
}

std::string_view to_string(HudScale scale) noexcept {
    switch (scale) {
    case HudScale::auto_scale: return "auto";
    case HudScale::x1: return "1x";
    case HudScale::x2: return "2x";
    case HudScale::x3: return "3x";
    case HudScale::x4: return "4x";
    }
    return "auto";
}

HudScale parse_hud_scale(std::string_view s) noexcept {
    if (s == "1x") return HudScale::x1;
    if (s == "2x") return HudScale::x2;
    if (s == "3x") return HudScale::x3;
    if (s == "4x") return HudScale::x4;
    return HudScale::auto_scale;
}

std::string_view to_string(FpsLimit limit) noexcept {
    switch (limit) {
    case FpsLimit::fps_36: return "36";
    case FpsLimit::fps_60: return "60";
    case FpsLimit::fps_90: return "90";
    case FpsLimit::fps_120: return "120";
    case FpsLimit::fps_144: return "144";
    case FpsLimit::fps_165: return "165";
    case FpsLimit::fps_240: return "240";
    case FpsLimit::match_display: return "match_display";
    case FpsLimit::unlimited: return "unlimited";
    }
    return "match_display";
}

FpsLimit parse_fps_limit(std::string_view s) noexcept {
    if (s == "36") return FpsLimit::fps_36;
    if (s == "60") return FpsLimit::fps_60;
    if (s == "90") return FpsLimit::fps_90;
    if (s == "120") return FpsLimit::fps_120;
    if (s == "144") return FpsLimit::fps_144;
    if (s == "165") return FpsLimit::fps_165;
    if (s == "240") return FpsLimit::fps_240;
    if (s == "unlimited") return FpsLimit::unlimited;
    return FpsLimit::match_display;
}

std::string_view to_string(VsyncMode mode) noexcept {
    switch (mode) {
    case VsyncMode::off: return "off";
    case VsyncMode::on: return "on";
    case VsyncMode::adaptive: return "adaptive";
    }
    return "on";
}

VsyncMode parse_vsync_mode(std::string_view s) noexcept {
    if (s == "off") return VsyncMode::off;
    if (s == "adaptive") return VsyncMode::adaptive;
    return VsyncMode::on;
}

std::string_view to_string(MenuFilter filter) noexcept {
    switch (filter) {
    case MenuFilter::nearest: return "nearest";
    case MenuFilter::linear: return "linear";
    }
    return "nearest";
}

MenuFilter parse_menu_filter(std::string_view s) noexcept {
    if (s == "linear") return MenuFilter::linear;
    return MenuFilter::nearest;
}

std::string_view to_string(MenuBackdropAspect aspect) noexcept {
    switch (aspect) {
    case MenuBackdropAspect::cover: return "cover";
    case MenuBackdropAspect::aspect_4_3: return "4_3";
    }
    return "cover";
}

MenuBackdropAspect parse_menu_backdrop_aspect(std::string_view s) noexcept {
    if (s == "4_3" || s == "4:3") return MenuBackdropAspect::aspect_4_3;
    return MenuBackdropAspect::cover;
}

std::string_view to_string(HdFonts fonts) noexcept {
    switch (fonts) {
    case HdFonts::auto_select: return "auto";
    case HdFonts::lft: return "lft";
    case HdFonts::beveled_ttf: return "beveled_ttf";
    }
    return "auto";
}

HdFonts parse_hd_fonts(std::string_view s) noexcept {
    if (s == "lft") return HdFonts::lft;
    if (s == "beveled_ttf") return HdFonts::beveled_ttf;
    return HdFonts::auto_select;
}

std::string_view to_string(TfxEffectsMode mode) noexcept {
    switch (mode) {
    case TfxEffectsMode::auto_select: return "auto";
    case TfxEffectsMode::on: return "on";
    case TfxEffectsMode::off: return "off";
    }
    return "auto";
}

TfxEffectsMode parse_tfx_effects(std::string_view s) noexcept {
    if (s == "on") return TfxEffectsMode::on;
    if (s == "off") return TfxEffectsMode::off;
    return TfxEffectsMode::auto_select;
}

std::string_view to_string(TextureFilter3D filter) noexcept {
    switch (filter) {
    case TextureFilter3D::auto_select: return "auto";
    case TextureFilter3D::nearest: return "nearest";
    case TextureFilter3D::bilinear: return "bilinear";
    }
    return "auto";
}

TextureFilter3D parse_texture_filter_3d(std::string_view s) noexcept {
    if (s == "nearest") return TextureFilter3D::nearest;
    if (s == "bilinear") return TextureFilter3D::bilinear;
    return TextureFilter3D::auto_select;
}

std::string_view to_string(ClassicResolution res) noexcept {
    switch (res) {
    case ClassicResolution::res_320x200: return "320x200";
    case ClassicResolution::res_640x480: return "640x480";
    case ClassicResolution::res_800x600: return "800x600";
    }
    return "320x200";
}

ClassicResolution parse_classic_resolution(std::string_view s) noexcept {
    if (s == "640x480") return ClassicResolution::res_640x480;
    if (s == "800x600") return ClassicResolution::res_800x600;
    return ClassicResolution::res_320x200;
}

bool is_valid_pack_segment(std::string_view s) noexcept {
    if (s.empty() || s.size() > 64u || s == "." || s == "..") return false;
    for (char ch : s) {
        const unsigned char u = static_cast<unsigned char>(ch);
        const bool ok = (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') ||
                        (u >= '0' && u <= '9') || u == '_' || u == '-' || u == '.';
        if (!ok) return false;
    }
    return true;
}

} // namespace

bool is_valid_content_selector(std::string_view selector) noexcept {
    if (selector.empty() || selector == "@retail") return true;
    const auto colon = selector.find(':');
    if (colon == std::string_view::npos) {
        return is_valid_track_override_id(selector);
    }
    const auto pack_part = selector.substr(0, colon);
    const auto item_part = selector.substr(colon + 1);
    if (item_part.find(':') != std::string_view::npos) return false;
    return is_valid_pack_segment(pack_part) && is_valid_pack_segment(item_part);
}

void sanitize(EnhancedConfig& cfg) noexcept {
    cfg.schema_version = 1;
    cfg.custom_width = std::clamp<u32>(cfg.custom_width, 320u, 16384u) & ~1u;
    cfg.custom_height = std::clamp<u32>(cfg.custom_height, 200u, 16384u) & ~1u;
    for (auto& id : cfg.track_overrides) {
        if (!id.empty() && !is_valid_content_selector(id)) {
            id.clear();
        }
    }
    for (auto& id : cfg.car_overrides) {
        if (!id.empty() && !is_valid_content_selector(id)) {
            id.clear();
        }
    }
}

bool load_enhanced_config(const std::filesystem::path& path, EnhancedConfig& out,
                          std::string* error) {
    out = EnhancedConfig{};
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) {
        return true;
    }
    std::ifstream input(path);
    if (!input) {
        if (error) *error = "Cannot open enhanced config: " + path.string();
        return false;
    }
    try {
        const auto doc = nlohmann::json::parse(input);
        if (!doc.is_object()) {
            if (error) *error = "Enhanced config must be a JSON object: " + path.string();
            return false;
        }
        EnhancedConfig cfg{};
        if (doc.contains("schema_version") && doc["schema_version"].is_number_integer()) {
            cfg.schema_version = doc["schema_version"].get<int>();
        }
        if (doc.contains("display_mode") && doc["display_mode"].is_string()) {
            cfg.display_mode = parse_display_mode(doc["display_mode"].get<std::string>());
        }
        if (doc.contains("resolution_mode") && doc["resolution_mode"].is_string()) {
            cfg.resolution_mode = parse_resolution_mode(doc["resolution_mode"].get<std::string>());
        }
        if (doc.contains("custom_width") && doc["custom_width"].is_number_unsigned()) {
            cfg.custom_width = doc["custom_width"].get<u32>();
        } else if (doc.contains("custom_width") && doc["custom_width"].is_number_integer()) {
            const auto v = doc["custom_width"].get<i64>();
            cfg.custom_width = v <= 0 ? 0u : static_cast<u32>(std::min<i64>(v, 16384));
        }
        if (doc.contains("custom_height") && doc["custom_height"].is_number_unsigned()) {
            cfg.custom_height = doc["custom_height"].get<u32>();
        } else if (doc.contains("custom_height") && doc["custom_height"].is_number_integer()) {
            const auto v = doc["custom_height"].get<i64>();
            cfg.custom_height = v <= 0 ? 0u : static_cast<u32>(std::min<i64>(v, 16384));
        }
        if (doc.contains("aspect_mode") && doc["aspect_mode"].is_string()) {
            cfg.aspect_mode = parse_aspect_mode(doc["aspect_mode"].get<std::string>());
        }
        if (doc.contains("hud_scale") && doc["hud_scale"].is_string()) {
            cfg.hud_scale = parse_hud_scale(doc["hud_scale"].get<std::string>());
        }
        if (doc.contains("fps_limit") && doc["fps_limit"].is_string()) {
            cfg.fps_limit = parse_fps_limit(doc["fps_limit"].get<std::string>());
        }
        if (doc.contains("vsync") && doc["vsync"].is_string()) {
            cfg.vsync = parse_vsync_mode(doc["vsync"].get<std::string>());
        }
        if (doc.contains("interpolation") && doc["interpolation"].is_boolean()) {
            cfg.interpolation = doc["interpolation"].get<bool>();
        }
        if (doc.contains("menu_filter") && doc["menu_filter"].is_string()) {
            cfg.menu_filter = parse_menu_filter(doc["menu_filter"].get<std::string>());
        }
        if (doc.contains("menu_backdrop_aspect") && doc["menu_backdrop_aspect"].is_string()) {
            cfg.menu_backdrop_aspect =
                parse_menu_backdrop_aspect(doc["menu_backdrop_aspect"].get<std::string>());
        }
        if (doc.contains("procedural_chrome") && doc["procedural_chrome"].is_boolean()) {
            cfg.procedural_chrome = doc["procedural_chrome"].get<bool>();
        }
        if (doc.contains("hd_fonts") && doc["hd_fonts"].is_string()) {
            cfg.hd_fonts = parse_hd_fonts(doc["hd_fonts"].get<std::string>());
        }
        if (doc.contains("hd_textures") && doc["hd_textures"].is_boolean()) {
            cfg.hd_textures = doc["hd_textures"].get<bool>();
        }
        if (doc.contains("tfx_effects") && doc["tfx_effects"].is_string()) {
            cfg.tfx_effects = parse_tfx_effects(doc["tfx_effects"].get<std::string>());
        }
        if (doc.contains("texture_filter_3d") && doc["texture_filter_3d"].is_string()) {
            cfg.texture_filter_3d =
                parse_texture_filter_3d(doc["texture_filter_3d"].get<std::string>());
        }
        if (doc.contains("classic_resolution") && doc["classic_resolution"].is_string()) {
            cfg.classic_resolution =
                parse_classic_resolution(doc["classic_resolution"].get<std::string>());
        }
        if (doc.contains("repair_track_seams") && doc["repair_track_seams"].is_boolean()) {
            cfg.repair_track_seams = doc["repair_track_seams"].get<bool>();
        }
        if (doc.contains("perf_overlay") && doc["perf_overlay"].is_boolean()) {
            cfg.perf_overlay = doc["perf_overlay"].get<bool>();
        }
        if (doc.contains("enabled_packs") && doc["enabled_packs"].is_array()) {
            for (const auto& id : doc["enabled_packs"]) {
                if (id.is_string()) cfg.enabled_packs.push_back(id.get<std::string>());
            }
        }
        if (doc.contains("track_overrides") && doc["track_overrides"].is_array()) {
            for (std::size_t i = 0; i < 7 && i < doc["track_overrides"].size(); ++i) {
                if (doc["track_overrides"][i].is_string()) {
                    cfg.track_overrides[i] = doc["track_overrides"][i].get<std::string>();
                }
            }
        }
        if (doc.contains("car_overrides") && doc["car_overrides"].is_array()) {
            for (std::size_t i = 0; i < 11 && i < doc["car_overrides"].size(); ++i) {
                if (doc["car_overrides"][i].is_string()) {
                    cfg.car_overrides[i] = doc["car_overrides"][i].get<std::string>();
                }
            }
        }
        sanitize(cfg);
        out = cfg;
        return true;
    } catch (const nlohmann::json::exception& e) {
        if (error) *error = std::string("Invalid enhanced config JSON: ") + e.what();
        return false;
    }
}

bool save_enhanced_config(const std::filesystem::path& path, const EnhancedConfig& cfg,
                          std::string* error) {
    EnhancedConfig clean = cfg;
    sanitize(clean);
    nlohmann::ordered_json doc;
    doc["schema_version"] = clean.schema_version;
    doc["display_mode"] = to_string(clean.display_mode);
    doc["resolution_mode"] = to_string(clean.resolution_mode);
    doc["custom_width"] = clean.custom_width;
    doc["custom_height"] = clean.custom_height;
    doc["aspect_mode"] = to_string(clean.aspect_mode);
    doc["hud_scale"] = to_string(clean.hud_scale);
    doc["fps_limit"] = to_string(clean.fps_limit);
    doc["vsync"] = to_string(clean.vsync);
    doc["interpolation"] = clean.interpolation;
    doc["menu_filter"] = to_string(clean.menu_filter);
    doc["menu_backdrop_aspect"] = to_string(clean.menu_backdrop_aspect);
    doc["procedural_chrome"] = clean.procedural_chrome;
    doc["hd_fonts"] = to_string(clean.hd_fonts);
    doc["hd_textures"] = clean.hd_textures;
    doc["tfx_effects"] = to_string(clean.tfx_effects);
    doc["texture_filter_3d"] = to_string(clean.texture_filter_3d);
    doc["classic_resolution"] = to_string(clean.classic_resolution);
    doc["repair_track_seams"] = clean.repair_track_seams;
    doc["perf_overlay"] = clean.perf_overlay;
    doc["enabled_packs"] = clean.enabled_packs;
    doc["track_overrides"] = clean.track_overrides;
    doc["car_overrides"] = clean.car_overrides;
    try {
        atomic_write_text(path, doc.dump(2) + "\n");
        return true;
    } catch (const std::exception& e) {
        if (error) *error = e.what();
        return false;
    }
}

EnhancedConfig make_classic_3dfx_config() noexcept {
    EnhancedConfig cfg{};
    cfg.display_mode = DisplayMode::windowed;
    cfg.resolution_mode = ResolutionMode::custom;
    cfg.custom_width = 640;
    cfg.custom_height = 480;
    cfg.aspect_mode = AspectMode::aspect_4_3;
    cfg.hud_scale = HudScale::x1;
    cfg.fps_limit = FpsLimit::fps_36;
    cfg.vsync = VsyncMode::on;
    cfg.interpolation = false;
    cfg.menu_filter = MenuFilter::nearest;
    cfg.menu_backdrop_aspect = MenuBackdropAspect::aspect_4_3;
    cfg.procedural_chrome = false;
    cfg.hd_fonts = HdFonts::lft;
    cfg.hd_textures = false;
    cfg.tfx_effects = TfxEffectsMode::on;
    cfg.texture_filter_3d = TextureFilter3D::bilinear;
    cfg.classic_resolution = ClassicResolution::res_640x480;
    cfg.repair_track_seams = false;
    cfg.perf_overlay = false;
    return cfg;
}

} // namespace rd::enhanced
