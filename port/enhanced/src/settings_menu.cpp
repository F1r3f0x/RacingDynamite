#include <rd/enhanced/settings_menu.hpp>

#include <array>
#include <cctype>
#include <charconv>

namespace rd::enhanced {
namespace {

struct ResPreset {
    const char* label;
    bool match_window;
    u32 w;
    u32 h;
};

constexpr std::array<ResPreset, 10> kPresets = {{
    {"Match Window", true, 0, 0},
    {"640x480", false, 640, 480},
    {"800x600", false, 800, 600},
    {"1280x720", false, 1280, 720},
    {"1600x900", false, 1600, 900},
    {"1920x1080", false, 1920, 1080},
    {"2560x1080", false, 2560, 1080},
    {"2560x1440", false, 2560, 1440},
    {"3840x2160", false, 3840, 2160},
    {"Custom", false, 0, 0},
}};

constexpr int kCustomPresetIndex = static_cast<int>(kPresets.size()) - 1;

template <typename Enum>
Enum cycle_enum(Enum value, int count, int delta) noexcept {
    const int cur = static_cast<int>(value);
    return static_cast<Enum>((cur + delta + count) % count);
}

const char* display_mode_label(DisplayMode m) noexcept {
    switch (m) {
    case DisplayMode::windowed: return "Windowed";
    case DisplayMode::borderless: return "Borderless";
    case DisplayMode::fullscreen: return "Fullscreen";
    }
    return "Windowed";
}

const char* aspect_mode_label(AspectMode m) noexcept {
    switch (m) {
    case AspectMode::hor_plus: return "Auto (Hor+)";
    case AspectMode::aspect_4_3: return "4:3";
    }
    return "Auto (Hor+)";
}

const char* hud_scale_label(HudScale s) noexcept {
    switch (s) {
    case HudScale::auto_scale: return "Auto";
    case HudScale::x1: return "1x";
    case HudScale::x2: return "2x";
    case HudScale::x3: return "3x";
    case HudScale::x4: return "4x";
    }
    return "Auto";
}

const char* fps_limit_label(FpsLimit f) noexcept {
    switch (f) {
    case FpsLimit::fps_36: return "36 (Original)";
    case FpsLimit::fps_60: return "60";
    case FpsLimit::fps_90: return "90";
    case FpsLimit::fps_120: return "120";
    case FpsLimit::fps_144: return "144";
    case FpsLimit::fps_165: return "165";
    case FpsLimit::fps_240: return "240";
    case FpsLimit::match_display: return "Match Display";
    case FpsLimit::unlimited: return "Unlimited";
    }
    return "Match Display";
}

const char* vsync_label(VsyncMode v) noexcept {
    switch (v) {
    case VsyncMode::off: return "Off";
    case VsyncMode::on: return "On";
    case VsyncMode::adaptive: return "Adaptive";
    }
    return "On";
}

const char* menu_filter_label(MenuFilter f) noexcept {
    switch (f) {
    case MenuFilter::nearest: return "Nearest";
    case MenuFilter::linear: return "Linear";
    }
    return "Nearest";
}

const char* menu_backdrop_aspect_label(MenuBackdropAspect a) noexcept {
    switch (a) {
    case MenuBackdropAspect::cover: return "Cover";
    case MenuBackdropAspect::aspect_4_3: return "4:3";
    }
    return "Cover";
}

const char* classic_resolution_label(ClassicResolution res) noexcept {
    switch (res) {
    case ClassicResolution::res_320x200: return "320x200";
    case ClassicResolution::res_640x480: return "640x480";
    case ClassicResolution::res_800x600: return "800x600";
    }
    return "320x200";
}

} // namespace

int EnhancedSettingsMenu::compute_preset_index(const EnhancedConfig& cfg) const noexcept {
    if (cfg.resolution_mode == ResolutionMode::match_window) return 0;
    for (int i = 1; i < kCustomPresetIndex; ++i) {
        if (kPresets[i].w == cfg.custom_width && kPresets[i].h == cfg.custom_height) {
            return i;
        }
    }
    return kCustomPresetIndex;
}

void EnhancedSettingsMenu::apply_preset(int idx) noexcept {
    preset_index_ = (idx + static_cast<int>(kPresets.size())) % static_cast<int>(kPresets.size());
    const auto& p = kPresets[preset_index_];
    if (p.match_window) {
        cfg_.resolution_mode = ResolutionMode::match_window;
    } else if (preset_index_ == kCustomPresetIndex) {
        cfg_.resolution_mode = ResolutionMode::custom;
        sanitize(cfg_);
    } else {
        cfg_.resolution_mode = ResolutionMode::custom;
        cfg_.custom_width = p.w;
        cfg_.custom_height = p.h;
    }
}

void EnhancedSettingsMenu::open(const EnhancedConfig& current) {
    cfg_ = current;
    sanitize(cfg_);
    selected_ = 0;
    dirty_ = false;
    editing_number_ = false;
    edit_buf_.clear();
    preset_index_ = compute_preset_index(cfg_);
}

bool EnhancedSettingsMenu::row_enabled(int index) const noexcept {
    if (index < 0 || index >= row_count()) return false;
    const auto row = static_cast<SettingsRow>(index);
    if (row == SettingsRow::custom_width || row == SettingsRow::custom_height) {
        return cfg_.resolution_mode == ResolutionMode::custom;
    }
    return true;
}

bool EnhancedSettingsMenu::row_has_arrows(int index) const noexcept {
    if (index < 0 || index >= row_count()) return false;
    switch (static_cast<SettingsRow>(index)) {
    case SettingsRow::apply:
    case SettingsRow::reset_defaults:
    case SettingsRow::back:
        return false;
    default:
        return row_enabled(index);
    }
}

std::string EnhancedSettingsMenu::row_label(int index) const {
    if (index < 0 || index >= row_count()) return {};
    switch (static_cast<SettingsRow>(index)) {
    case SettingsRow::display_mode: return "Display Mode";
    case SettingsRow::resolution_preset: return "Race Resolution";
    case SettingsRow::custom_width: return "Custom Width";
    case SettingsRow::custom_height: return "Custom Height";
    case SettingsRow::aspect_mode: return "Aspect / FOV";
    case SettingsRow::hud_scale: return "HUD Scale";
    case SettingsRow::fps_limit: return "Frame Rate Limit";
    case SettingsRow::vsync: return "VSync";
    case SettingsRow::interpolation: return "Frame Interpolation";
    case SettingsRow::menu_filter: return "Menu Scaling Filter";
    case SettingsRow::menu_backdrop_aspect: return "Backdrop Framing";
    case SettingsRow::classic_resolution: return "Classic Resolution";
    case SettingsRow::repair_track_seams: return "3D Seam Repair";
    case SettingsRow::perf_overlay: return "Performance Overlay";
    case SettingsRow::apply: return "Apply";
    case SettingsRow::reset_defaults: return "Reset Defaults";
    case SettingsRow::back: return "Back";
    case SettingsRow::count: break;
    }
    return {};
}

std::string EnhancedSettingsMenu::row_value(int index) const {
    if (index < 0 || index >= row_count()) return {};
    const auto row = static_cast<SettingsRow>(index);
    if (editing_number_ && index == selected_) {
        return edit_buf_ + "_";
    }
    switch (row) {
    case SettingsRow::display_mode: return display_mode_label(cfg_.display_mode);
    case SettingsRow::resolution_preset:
        if (preset_index_ == kCustomPresetIndex) {
            return "Custom (" + std::to_string(cfg_.custom_width) + "x" +
                   std::to_string(cfg_.custom_height) + ")";
        }
        return kPresets[preset_index_].label;
    case SettingsRow::custom_width: return std::to_string(cfg_.custom_width);
    case SettingsRow::custom_height: return std::to_string(cfg_.custom_height);
    case SettingsRow::aspect_mode: return aspect_mode_label(cfg_.aspect_mode);
    case SettingsRow::hud_scale: return hud_scale_label(cfg_.hud_scale);
    case SettingsRow::fps_limit: return fps_limit_label(cfg_.fps_limit);
    case SettingsRow::vsync: return vsync_label(cfg_.vsync);
    case SettingsRow::interpolation: return cfg_.interpolation ? "On" : "Off";
    case SettingsRow::menu_filter: return menu_filter_label(cfg_.menu_filter);
    case SettingsRow::menu_backdrop_aspect:
        return menu_backdrop_aspect_label(cfg_.menu_backdrop_aspect);
    case SettingsRow::classic_resolution:
        return classic_resolution_label(cfg_.classic_resolution);
    case SettingsRow::repair_track_seams: return cfg_.repair_track_seams ? "On" : "Off";
    case SettingsRow::perf_overlay: return cfg_.perf_overlay ? "On" : "Off";
    case SettingsRow::apply:
    case SettingsRow::reset_defaults:
    case SettingsRow::back:
    case SettingsRow::count:
        break;
    }
    return {};
}

void EnhancedSettingsMenu::select_row(int index) {
    if (index >= 0 && index < row_count() && row_enabled(index)) {
        if (editing_number_ && index != selected_) {
            editing_number_ = false;
            edit_buf_.clear();
        }
        selected_ = index;
    }
}

void EnhancedSettingsMenu::move_selection(int delta) {
    const int n = row_count();
    for (int i = 0; i < n; ++i) {
        selected_ = (selected_ + delta + n) % n;
        if (row_enabled(selected_)) return;
    }
}

void EnhancedSettingsMenu::begin_number_edit() {
    editing_number_ = true;
    const auto row = static_cast<SettingsRow>(selected_);
    edit_buf_ = std::to_string(row == SettingsRow::custom_width ? cfg_.custom_width
                                                                : cfg_.custom_height);
}

MenuStepResult EnhancedSettingsMenu::commit_number_edit() {
    editing_number_ = false;
    u32 parsed = 0;
    const char* end = edit_buf_.data() + edit_buf_.size();
    const auto rc = std::from_chars(edit_buf_.data(), end, parsed);
    edit_buf_.clear();
    if (rc.ec != std::errc{} || rc.ptr != end) {
        return {};
    }
    if (static_cast<SettingsRow>(selected_) == SettingsRow::custom_width) {
        cfg_.custom_width = parsed;
    } else {
        cfg_.custom_height = parsed;
    }
    sanitize(cfg_);
    preset_index_ = compute_preset_index(cfg_);
    dirty_ = true;
    return {true, false, false};
}

MenuStepResult EnhancedSettingsMenu::adjust_row(int index, int delta) {
    if (!row_enabled(index)) return {};
    MenuStepResult res{};
    switch (static_cast<SettingsRow>(index)) {
    case SettingsRow::display_mode:
        cfg_.display_mode = cycle_enum(cfg_.display_mode, 3, delta);
        res.live_apply = true;
        dirty_ = true;
        break;
    case SettingsRow::resolution_preset:
        apply_preset(preset_index_ + delta);
        res.live_apply = true;
        dirty_ = true;
        break;
    case SettingsRow::custom_width: {
        const i64 next = static_cast<i64>(cfg_.custom_width) + i64(delta) * 16;
        cfg_.custom_width = next < 320 ? 320u : (next > 16384 ? 16384u : static_cast<u32>(next));
        sanitize(cfg_);
        preset_index_ = compute_preset_index(cfg_);
        res.live_apply = true;
        dirty_ = true;
        break;
    }
    case SettingsRow::custom_height: {
        const i64 next = static_cast<i64>(cfg_.custom_height) + i64(delta) * 16;
        cfg_.custom_height = next < 200 ? 200u : (next > 16384 ? 16384u : static_cast<u32>(next));
        sanitize(cfg_);
        preset_index_ = compute_preset_index(cfg_);
        res.live_apply = true;
        dirty_ = true;
        break;
    }
    case SettingsRow::aspect_mode:
        cfg_.aspect_mode = cycle_enum(cfg_.aspect_mode, 2, delta);
        res.live_apply = true;
        dirty_ = true;
        break;
    case SettingsRow::hud_scale:
        cfg_.hud_scale = cycle_enum(cfg_.hud_scale, 5, delta);
        res.live_apply = true;
        dirty_ = true;
        break;
    case SettingsRow::fps_limit:
        cfg_.fps_limit = cycle_enum(cfg_.fps_limit, 9, delta);
        res.live_apply = true;
        dirty_ = true;
        break;
    case SettingsRow::vsync:
        cfg_.vsync = cycle_enum(cfg_.vsync, 3, delta);
        res.live_apply = true;
        dirty_ = true;
        break;
    case SettingsRow::interpolation:
        cfg_.interpolation = !cfg_.interpolation;
        res.live_apply = true;
        dirty_ = true;
        break;
    case SettingsRow::menu_filter:
        cfg_.menu_filter = cycle_enum(cfg_.menu_filter, 2, delta);
        res.live_apply = true;
        dirty_ = true;
        break;
    case SettingsRow::menu_backdrop_aspect:
        cfg_.menu_backdrop_aspect = cycle_enum(cfg_.menu_backdrop_aspect, 2, delta);
        res.live_apply = true;
        dirty_ = true;
        break;
    case SettingsRow::classic_resolution:
        cfg_.classic_resolution = cycle_enum(cfg_.classic_resolution, 3, delta);
        res.live_apply = true;
        dirty_ = true;
        break;
    case SettingsRow::repair_track_seams:
        cfg_.repair_track_seams = !cfg_.repair_track_seams;
        res.live_apply = true;
        dirty_ = true;
        break;
    case SettingsRow::perf_overlay:
        cfg_.perf_overlay = !cfg_.perf_overlay;
        res.live_apply = true;
        dirty_ = true;
        break;
    case SettingsRow::apply:
    case SettingsRow::reset_defaults:
    case SettingsRow::back:
    case SettingsRow::count:
        break;
    }
    return res;
}

MenuStepResult EnhancedSettingsMenu::handle_digit(char digit) {
    if (!editing_number_) return {};
    if (std::isdigit(static_cast<unsigned char>(digit)) && edit_buf_.size() < 5) {
        edit_buf_.push_back(digit);
    }
    return {};
}

MenuStepResult EnhancedSettingsMenu::handle_input(MenuInput input) {
    if (editing_number_) {
        switch (input) {
        case MenuInput::backspace:
            if (!edit_buf_.empty()) edit_buf_.pop_back();
            return {};
        case MenuInput::confirm:
            return commit_number_edit();
        case MenuInput::cancel:
            editing_number_ = false;
            edit_buf_.clear();
            return {};
        default:
            return {};
        }
    }

    switch (input) {
    case MenuInput::up:
        move_selection(-1);
        return {};
    case MenuInput::down:
        move_selection(1);
        return {};
    case MenuInput::left:
        return adjust_row(selected_, -1);
    case MenuInput::right:
        return adjust_row(selected_, 1);
    case MenuInput::confirm: {
        const auto row = static_cast<SettingsRow>(selected_);
        if (row == SettingsRow::custom_width || row == SettingsRow::custom_height) {
            if (row_enabled(selected_)) begin_number_edit();
            return {};
        }
        if (row == SettingsRow::apply) {
            return {true, true, false};
        }
        if (row == SettingsRow::reset_defaults) {
            cfg_ = EnhancedConfig{};
            preset_index_ = compute_preset_index(cfg_);
            dirty_ = false;
            return {true, true, false};
        }
        if (row == SettingsRow::back) {
            return {false, dirty_, true};
        }
        return adjust_row(selected_, 1);
    }
    case MenuInput::cancel:
        return {false, dirty_, true};
    case MenuInput::backspace:
        return {};
    }
    return {};
}

} // namespace rd::enhanced
