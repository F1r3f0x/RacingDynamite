#include <rd/enhanced/settings_menu.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace rd::enhanced {
namespace {

struct ResPreset {
    const char* label;
    bool match_window;
    u32 w;
    u32 h;
};

constexpr std::array<ResPreset, 10> kPresets = {{
    {"MATCH WINDOW", true, 0, 0},
    {"640X480", false, 640, 480},
    {"800X600", false, 800, 600},
    {"1280X720", false, 1280, 720},
    {"1600X900", false, 1600, 900},
    {"1920X1080", false, 1920, 1080},
    {"2560X1080", false, 2560, 1080},
    {"2560X1440", false, 2560, 1440},
    {"3840X2160", false, 3840, 2160},
    {"CUSTOM", false, 0, 0},
}};

constexpr int kCustomPresetIndex = static_cast<int>(kPresets.size()) - 1;

rd::ui::MenuItem make_subpage(std::string id, std::string label, std::string target,
                              std::string tooltip = {}) {
    rd::ui::MenuItem it{};
    it.id = std::move(id);
    it.label = std::move(label);
    it.tooltip = std::move(tooltip);
    it.kind = rd::ui::MenuItemKind::subpage;
    it.target_page_id = std::move(target);
    return it;
}

rd::ui::MenuItem make_action(std::string id, std::string label, std::string tooltip = {}) {
    rd::ui::MenuItem it{};
    it.id = std::move(id);
    it.label = std::move(label);
    it.tooltip = std::move(tooltip);
    it.kind = rd::ui::MenuItemKind::action;
    return it;
}

rd::ui::MenuItem make_confirm(std::string id, std::string label, std::string prompt,
                              std::string tooltip = {}) {
    rd::ui::MenuItem it{};
    it.id = std::move(id);
    it.label = std::move(label);
    it.tooltip = std::move(tooltip);
    it.kind = rd::ui::MenuItemKind::confirm_action;
    it.confirm_prompt = std::move(prompt);
    return it;
}

rd::ui::MenuItem make_cycler(std::string id, std::string label,
                             std::vector<std::string> options, i32 selected = 0,
                             std::string tooltip = {}) {
    rd::ui::MenuItem it{};
    it.id = std::move(id);
    it.label = std::move(label);
    it.tooltip = std::move(tooltip);
    it.kind = rd::ui::MenuItemKind::cycler;
    it.options = std::move(options);
    it.selected_option = selected;
    return it;
}

rd::ui::MenuItem make_toggle(std::string id, std::string label, bool value,
                             std::string tooltip = {}) {
    rd::ui::MenuItem it{};
    it.id = std::move(id);
    it.label = std::move(label);
    it.tooltip = std::move(tooltip);
    it.kind = rd::ui::MenuItemKind::toggle;
    it.bool_value = value;
    it.on_label = "ON";
    it.off_label = "OFF";
    return it;
}

rd::ui::MenuItem make_reorderable_toggle(std::string id, std::string label, bool value,
                                         std::string tooltip = {}) {
    rd::ui::MenuItem it{};
    it.id = std::move(id);
    it.label = std::move(label);
    it.tooltip = std::move(tooltip);
    it.kind = rd::ui::MenuItemKind::reorderable_toggle;
    it.bool_value = value;
    it.on_label = "ON";
    it.off_label = "OFF";
    return it;
}

std::string format_pack_label(std::string_view raw) {
    std::string out;
    out.reserve(std::min<std::size_t>(raw.size(), 20u));
    for (char ch : raw) {
        if (out.size() >= 20u) break;
        const unsigned char u = static_cast<unsigned char>(ch);
        if (u >= 'a' && u <= 'z') out.push_back(static_cast<char>(u - 'a' + 'A'));
        else if (u == '_' || u == '-') out.push_back(' ');
        else if (u >= 32 && u <= 126) out.push_back(ch);
    }
    return out.empty() ? "PACK" : out;
}

rd::ui::MenuItem make_number(std::string id, std::string label, i32 val, i32 lo, i32 hi, i32 step,
                             std::string tooltip = {}) {
    rd::ui::MenuItem it{};
    it.id = std::move(id);
    it.label = std::move(label);
    it.tooltip = std::move(tooltip);
    it.kind = rd::ui::MenuItemKind::number_field;
    it.int_value = val;
    it.int_min = lo;
    it.int_max = hi;
    it.int_step = step;
    it.max_length = 5;
    it.digits_only = true;
    return it;
}

rd::ui::MenuItem* find_item(rd::ui::IgnitionMenuController& ctrl, std::string_view page_id,
                            std::string_view item_id) noexcept {
    auto* page = ctrl.find_page(page_id);
    if (!page) return nullptr;
    for (auto& it : page->items) {
        if (it.id == item_id) return &it;
    }
    return nullptr;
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

void EnhancedSettingsMenu::build_pages() {
    rd::ui::MenuPage hub{};
    hub.id = "hub";
    hub.title = "ENHANCED OPTIONS";
    hub.two_column = false;
    hub.show_logo = true;
    hub.max_visible_rows = 8;
    hub.items = {
        make_subpage("nav_display", "DISPLAY", "display",
                     "WINDOW MODE / RESOLUTION / ASPECT RATIO"),
        make_subpage("nav_graphics", "GRAPHICS", "graphics",
                     "HUD / BACKDROP / SEAMS / HD CHROME / FONTS / TEXTURES / 3DFX"),
        make_subpage("nav_performance", "PERFORMANCE", "performance",
                     "FPS LIMIT / VSYNC / INTERPOLATION / PERF HUD"),
        make_subpage("nav_classic", "CLASSIC / DEBUG", "classic_debug",
                     "ORIGINAL 1997 GRAPHICS MODE AND F11 DEBUG HUD"),
        make_subpage("nav_packs", "ASSET PACKS", "asset_packs",
                     "ENABLE, REORDER AND RELOAD ENHANCED ARTWORK & FONT PACKS"),
        make_subpage("nav_tracks", "CUSTOM TRACKS", "custom_tracks",
                     "SELECT SAVED TRACK EDITOR OVERLAYS PER TRACK SLOT"),
        make_confirm("reset_defaults", "RESET DEFAULTS", "RESET ALL ENHANCED SETTINGS?",
                     "RESTORE ALL ENHANCED OPTIONS TO DEFAULT VALUES"),
        make_action("close", "BACK",
                    "SAVE CHANGES TO ENHANCED.JSON AND RETURN"),
    };

    std::vector<std::string> res_opts;
    res_opts.reserve(kPresets.size());
    for (const auto& p : kPresets) res_opts.emplace_back(p.label);

    rd::ui::MenuPage display{};
    display.id = "display";
    display.title = "DISPLAY";
    display.two_column = true;
    display.items = {
        make_cycler("display_mode", "DISPLAY MODE", {"WINDOWED", "BORDERLESS", "FULLSCREEN"}, 0,
                    "SWITCH BETWEEN WINDOWED / BORDERLESS / FULLSCREEN"),
        make_cycler("resolution_preset", "RESOLUTION", std::move(res_opts), 0,
                    "SELECT RENDER RESOLUTION OR MATCH CURRENT WINDOW"),
        make_number("custom_width", "CUSTOM WIDTH", static_cast<i32>(cfg_.custom_width), 320, 16384,
                    16, "CUSTOM RENDER WIDTH WHEN RESOLUTION IS CUSTOM"),
        make_number("custom_height", "CUSTOM HEIGHT", static_cast<i32>(cfg_.custom_height), 200,
                    16384, 16, "CUSTOM RENDER HEIGHT WHEN RESOLUTION IS CUSTOM"),
        make_cycler("aspect_mode", "ASPECT / FOV", {"AUTO HOR+", "4:3"}, 0,
                    "WIDESCREEN HOR+ FIELD OF VIEW OR CLASSIC 4:3"),
        make_action("back", "BACK", "RETURN TO ENHANCED OPTIONS"),
    };

    rd::ui::MenuPage graphics{};
    graphics.id = "graphics";
    graphics.title = "GRAPHICS";
    graphics.two_column = true;
    graphics.max_visible_rows = 7;
    graphics.items = {
        make_cycler("hud_scale", "HUD SCALE", {"AUTO", "1X", "2X", "3X", "4X"}, 0,
                    "INTEGER SCALE FACTOR FOR THE IN-RACE HUD OVERLAY"),
        make_cycler("menu_backdrop_aspect", "BACKDROP", {"COVER", "4:3"}, 0,
                    "FILL FULL WIDESCREEN OR KEEP 4:3 MENU BACKDROP"),
        make_cycler("menu_filter", "MENU FILTER", {"NEAREST", "LINEAR"}, 0,
                    "SHARP NEAREST PIXELS OR SMOOTH LINEAR SCALING"),
        make_toggle("repair_track_seams", "3D SEAM REPAIR", cfg_.repair_track_seams,
                    "STITCH MICROSCOPIC CRACKS BETWEEN 3D TRACK SECTORS"),
        make_toggle("procedural_chrome", "HD CHROME", cfg_.procedural_chrome,
                    "SHARP VECTOR MENU BANDS / ROUNDED CORNERS / IRIS WAVE"),
        make_cycler("hd_fonts", "HD FONTS", {"AUTO", "OFF", "ON"}, 0,
                    "BEVELED MENU TEXT / AUTO FOLLOWS HD CHROME"),
        make_toggle("hd_textures", "HD TEXTURES", cfg_.hd_textures,
                    "USE HD 3D SCENE TEXTURE PACKS WHEN AVAILABLE"),
        make_cycler("tfx_effects", "3DFX EFFECTS", {"AUTO", "ON", "OFF"}, 0,
                    tfx_available_ ? "3DFX GLIDE TRANSPARENCY, ADDITIVE GLOW & SMOOTH SHADOWS"
                                   : "REQUIRES 3DFX .TFX PATCH (IMPORT VIA SETUP OR --3DFX-DIR)"),
        make_cycler("texture_filter_3d", "3D TEX FILTER", {"AUTO", "NEAREST", "BILINEAR"}, 0,
                    "3D TEXTURE FILTERING / AUTO FOLLOWS 3DFX EFFECTS"),
        make_action("back", "BACK", "RETURN TO ENHANCED OPTIONS"),
    };

    rd::ui::MenuPage perf{};
    perf.id = "performance";
    perf.title = "PERFORMANCE";
    perf.two_column = true;
    perf.items = {
        make_cycler("fps_limit", "FPS LIMIT",
                    {"36", "60", "90", "120", "144", "165", "240", "MATCH DISPLAY", "UNLIMITED"}, 0,
                    "MAXIMUM RENDER FRAME RATE WHILE SIM STAYS 36 HZ"),
        make_cycler("vsync", "VSYNC", {"OFF", "ON", "ADAPTIVE"}, 0,
                    "VERTICAL SYNC: OFF / ON / ADAPTIVE TEAR CONTROL"),
        make_toggle("interpolation", "INTERPOLATION", cfg_.interpolation,
                    "SMOOTH HIGH FPS MOTION BETWEEN 36 HZ PHYSICS TICKS"),
        make_toggle("perf_overlay", "PERF OVERLAY", cfg_.perf_overlay,
                    "SHOW F3 FRAME TIME GRAPH / FPS / GPU STATS"),
        make_action("back", "BACK", "RETURN TO ENHANCED OPTIONS"),
    };

    rd::ui::MenuPage classic{};
    classic.id = "classic_debug";
    classic.title = "CLASSIC / DEBUG";
    classic.two_column = true;
    classic.items = {
        make_cycler("classic_resolution", "CLASSIC RES", {"320X200", "640X480", "800X600"}, 0,
                    "RESOLUTION USED IN ORIGINAL 1997 GRAPHICS MODE"),
        make_cycler("graphics_mode", "GRAPHICS MODE", {"ENHANCED", "ORIGINAL"}, 0,
                    "SWAP LIVE BETWEEN ENHANCED HD AND ORIGINAL 1997 GFX"),
        make_toggle("debug_overlay", "DEBUG OVERLAY", debug_overlay_,
                    "SHOW F11 CAR / CAMERA / TICK / GEOMETRY TELEMETRY"),
        make_action("back", "BACK", "RETURN TO ENHANCED OPTIONS"),
    };

    rd::ui::MenuPage packs = build_asset_packs_page();
    rd::ui::MenuPage custom_tracks = build_custom_tracks_page();
    rd::ui::MenuPage custom_cars = build_custom_cars_page();

    ctrl_.set_pages({std::move(hub), std::move(display), std::move(graphics), std::move(perf),
                     std::move(classic), std::move(packs), std::move(custom_tracks),
                     std::move(custom_cars)},
                    "hub");
    sync_items_from_config();
}

rd::ui::MenuPage EnhancedSettingsMenu::build_custom_tracks_page() const {
    static constexpr const char* kSlotNames[7] = {
        "CANADA", "USA", "CARIB", "BRAZIL", "AUSTRIA", "ICELAND", "JAPAN",
    };
    rd::ui::MenuPage page{};
    page.id = "custom_tracks";
    page.title = "CUSTOM TRACKS";
    page.two_column = true;
    page.max_visible_rows = 11;
    page.footer_hint = "LEFT/RIGHT: SELECT TRACK (BYPASSED IN LAN/CLI GHOSTS)";
    for (int slot = 0; slot < 7; ++slot) {
        std::vector<std::string> opts{"RETAIL"};
        int selected = 0;
        int auto_idx = 0;
        const auto& cur = cfg_.track_overrides[static_cast<std::size_t>(slot)];
        for (const auto& e : available_tracks_) {
            if (e.base_track != slot) continue;
            const int opt_idx = static_cast<int>(opts.size());
            if (cur == e.id) {
                selected = opt_idx;
            }
            if (e.auto_mounted) {
                auto_idx = opt_idx;
            }
            opts.push_back(e.id);
        }
        if (cur == "@retail") {
            selected = 0;
        } else if (cur.empty()) {
            selected = auto_idx;
        } else if (selected == 0) {
            selected = static_cast<int>(opts.size());
            opts.push_back(cur + " (MISSING)");
        }
        page.items.push_back(make_cycler("track_slot:" + std::to_string(slot), kSlotNames[slot],
                                         std::move(opts), selected,
                                         "SELECT CUSTOM TRACK FOR THIS TRACK SLOT"));
    }
    page.items.push_back(make_action("apply_fixed_tracks", "APPLY FIXED STANDARD",
                                     "ACTIVATE SAVED FIXED VERSIONS FOR ALL 7 STANDARD TRACKS"));
    page.items.push_back(make_confirm("reset_custom_tracks", "RESET ALL TO RETAIL",
                                      "RESET ALL 7 TRACKS TO RETAIL?",
                                      "CLEAR ALL ACTIVE CUSTOM TRACK OVERRIDES BACK TO RETAIL"));
    page.items.push_back(make_subpage("nav_custom_cars", "CUSTOM CARS", "custom_cars",
                                      "SELECT CUSTOM CAR BUNDLES PER VEHICLE SLOT"));
    page.items.push_back(make_action("back", "BACK", "RETURN TO ENHANCED OPTIONS"));
    return page;
}

rd::ui::MenuPage EnhancedSettingsMenu::build_custom_cars_page() const {
    static constexpr const char* kCarSlotNames[11] = {
        "COOPER",     "MONSTER", "PICKUP", "POLICE",    "PORSCHE", "REDNECK",
        "SCHOOL BUS", "TRUCK",   "BUG",    "AMBULANCE", "BANANA",
    };
    rd::ui::MenuPage page{};
    page.id = "custom_cars";
    page.title = "CUSTOM CARS";
    page.two_column = true;
    page.max_visible_rows = 8;
    page.footer_hint = "LEFT/RIGHT: SELECT CAR BUNDLE (USES BASE SLOT HANDLING)";
    for (int slot = 0; slot < 11; ++slot) {
        std::vector<std::string> opts{"RETAIL"};
        int selected = 0;
        int auto_idx = 0;
        const auto& cur = cfg_.car_overrides[static_cast<std::size_t>(slot)];
        for (const auto& e : available_cars_) {
            if (e.base_slot != slot) continue;
            const int opt_idx = static_cast<int>(opts.size());
            if (cur == e.selector) {
                selected = opt_idx;
            }
            if (e.auto_mounted) {
                auto_idx = opt_idx;
            }
            opts.push_back(e.selector);
        }
        if (cur == "@retail") {
            selected = 0;
        } else if (cur.empty()) {
            selected = auto_idx;
        } else if (selected == 0) {
            selected = static_cast<int>(opts.size());
            opts.push_back(cur + " (MISSING)");
        }
        page.items.push_back(make_cycler("car_slot:" + std::to_string(slot), kCarSlotNames[slot],
                                         std::move(opts), selected,
                                         "SELECT CUSTOM CAR BUNDLE FOR THIS SLOT"));
    }
    page.items.push_back(make_confirm("reset_custom_cars", "RESET ALL CARS TO RETAIL",
                                      "RESET ALL 11 CARS TO RETAIL?",
                                      "CLEAR ALL ACTIVE CUSTOM CAR OVERRIDES BACK TO RETAIL"));
    page.items.push_back(make_action("back", "BACK", "RETURN TO CUSTOM TRACKS"));
    return page;
}

rd::ui::MenuPage EnhancedSettingsMenu::build_asset_packs_page() const {
    rd::ui::MenuPage page{};
    page.id = "asset_packs";
    page.title = "ASSET PACKS";
    page.two_column = true;
    page.max_visible_rows = 6;
    page.footer_hint = "ENTER TOGGLE / LEFT-RIGHT REORDER / LATER WINS";

    std::unordered_map<std::string, const PackMenuEntry*> installed_by_id;
    std::vector<const PackMenuEntry*> installed_list;
    std::vector<const PackMenuEntry*> cli_list;
    for (const auto& entry : available_packs_) {
        if (entry.cli_override) {
            cli_list.push_back(&entry);
        } else {
            installed_by_id[entry.id] = &entry;
            installed_list.push_back(&entry);
        }
    }

    auto make_pack_tooltip = [](const PackMenuEntry& e) {
        std::string tip = e.from_profile ? "PROFILE PACK (" : "APP PACK (";
        tip += std::to_string(e.override_count);
        tip += " ASSETS) - ENTER TOGGLE / LEFT-RIGHT REORDER";
        return tip;
    };

    std::unordered_set<std::string> emitted;
    // 1. Enabled packs first in exact cfg_.enabled_packs priority order (keeping last occurrence).
    std::vector<std::string> dedup_enabled;
    dedup_enabled.reserve(cfg_.enabled_packs.size());
    for (std::size_t i = 0; i < cfg_.enabled_packs.size(); ++i) {
        const auto& id = cfg_.enabled_packs[i];
        bool seen_later = false;
        for (std::size_t j = i + 1; j < cfg_.enabled_packs.size(); ++j) {
            if (cfg_.enabled_packs[j] == id) {
                seen_later = true;
                break;
            }
        }
        if (!seen_later) dedup_enabled.push_back(id);
    }
    for (const auto& id : dedup_enabled) {
        if (!emitted.insert(id).second) continue;
        if (const auto it = installed_by_id.find(id); it != installed_by_id.end()) {
            const auto& e = *it->second;
            const std::string_view raw = e.display_name.empty() ? std::string_view(e.id)
                                                                : std::string_view(e.display_name);
            page.items.push_back(make_reorderable_toggle("pack:" + e.id, format_pack_label(raw),
                                                         true, make_pack_tooltip(e)));
        } else {
            page.items.push_back(make_reorderable_toggle(
                "pack:" + id, format_pack_label(id), true,
                "NOT FOUND IN PACKS/ - ENTER TO REMOVE"));
        }
    }
    // 2. Remaining discovered installed packs in sorted order, disabled.
    std::sort(installed_list.begin(), installed_list.end(),
              [](const PackMenuEntry* a, const PackMenuEntry* b) { return a->id < b->id; });
    for (const auto* e : installed_list) {
        if (!emitted.insert(e->id).second) continue;
        const std::string_view raw = e->display_name.empty() ? std::string_view(e->id)
                                                             : std::string_view(e->display_name);
        page.items.push_back(make_reorderable_toggle("pack:" + e->id, format_pack_label(raw),
                                                     false, make_pack_tooltip(*e)));
    }
    // 3. Active --pack CLI overrides shown read-only.
    for (const auto* e : cli_list) {
        const std::string_view raw = e->display_name.empty() ? std::string_view(e->id)
                                                             : std::string_view(e->display_name);
        auto it = make_toggle("cli:" + e->id, format_pack_label(raw), true,
                              "CLI --PACK OVERRIDE (ACTIVE ON TOP, NOT SAVED)");
        it.on_label = "CLI";
        it.enabled = false;
        page.items.push_back(std::move(it));
    }

    if (page.items.empty()) {
        page.top_banner = "NO PACKS FOUND";
    }
    page.items.push_back(make_action("reload_packs", "RELOAD PACKS",
                                     "RESCAN PACKS/ FOLDERS AND RELOAD ACTIVE PACKS LIVE"));
    page.items.push_back(make_action("back", "BACK", "RETURN TO ENHANCED OPTIONS"));
    return page;
}

void EnhancedSettingsMenu::sync_enabled_packs_from_page() {
    const auto* page = ctrl_.find_page("asset_packs");
    if (!page) return;
    std::vector<std::string> next;
    for (const auto& item : page->items) {
        if (item.kind == rd::ui::MenuItemKind::reorderable_toggle && item.bool_value &&
            item.id.starts_with("pack:")) {
            next.push_back(item.id.substr(5));
        }
    }
    cfg_.enabled_packs = std::move(next);
}

void EnhancedSettingsMenu::sync_items_from_config() {
    preset_index_ = compute_preset_index(cfg_);
    const bool custom_res = (cfg_.resolution_mode == ResolutionMode::custom);

    if (auto* it = find_item(ctrl_, "display", "display_mode")) {
        it->selected_option = static_cast<i32>(cfg_.display_mode);
    }
    if (auto* it = find_item(ctrl_, "display", "resolution_preset")) {
        it->selected_option = preset_index_;
    }
    if (auto* it = find_item(ctrl_, "display", "custom_width")) {
        it->int_value = static_cast<i32>(cfg_.custom_width);
        it->enabled = custom_res;
    }
    if (auto* it = find_item(ctrl_, "display", "custom_height")) {
        it->int_value = static_cast<i32>(cfg_.custom_height);
        it->enabled = custom_res;
    }
    if (auto* it = find_item(ctrl_, "display", "aspect_mode")) {
        it->selected_option = static_cast<i32>(cfg_.aspect_mode);
    }

    if (auto* it = find_item(ctrl_, "graphics", "hud_scale")) {
        it->selected_option = static_cast<i32>(cfg_.hud_scale);
    }
    if (auto* it = find_item(ctrl_, "graphics", "menu_backdrop_aspect")) {
        it->selected_option = static_cast<i32>(cfg_.menu_backdrop_aspect);
    }
    if (auto* it = find_item(ctrl_, "graphics", "menu_filter")) {
        it->selected_option = static_cast<i32>(cfg_.menu_filter);
    }
    if (auto* it = find_item(ctrl_, "graphics", "repair_track_seams")) {
        it->bool_value = cfg_.repair_track_seams;
    }
    if (auto* it = find_item(ctrl_, "graphics", "procedural_chrome")) {
        it->bool_value = cfg_.procedural_chrome;
    }
    if (auto* it = find_item(ctrl_, "graphics", "hd_fonts")) {
        it->selected_option = static_cast<i32>(cfg_.hd_fonts);
    }
    if (auto* it = find_item(ctrl_, "graphics", "hd_textures")) {
        it->bool_value = cfg_.hd_textures;
    }
    if (auto* it = find_item(ctrl_, "graphics", "tfx_effects")) {
        it->selected_option = static_cast<i32>(cfg_.tfx_effects);
    }
    if (auto* it = find_item(ctrl_, "graphics", "texture_filter_3d")) {
        it->selected_option = static_cast<i32>(cfg_.texture_filter_3d);
    }

    if (auto* it = find_item(ctrl_, "performance", "fps_limit")) {
        it->selected_option = static_cast<i32>(cfg_.fps_limit);
    }
    if (auto* it = find_item(ctrl_, "performance", "vsync")) {
        it->selected_option = static_cast<i32>(cfg_.vsync);
    }
    if (auto* it = find_item(ctrl_, "performance", "interpolation")) {
        it->bool_value = cfg_.interpolation;
    }
    if (auto* it = find_item(ctrl_, "performance", "perf_overlay")) {
        it->bool_value = cfg_.perf_overlay;
    }

    if (auto* it = find_item(ctrl_, "classic_debug", "classic_resolution")) {
        it->selected_option = static_cast<i32>(cfg_.classic_resolution);
    }
    if (auto* it = find_item(ctrl_, "classic_debug", "graphics_mode")) {
        it->selected_option = classic_graphics_ ? 1 : 0;
    }
    if (auto* it = find_item(ctrl_, "classic_debug", "debug_overlay")) {
        it->bool_value = debug_overlay_;
    }
}

void EnhancedSettingsMenu::open(const EnhancedConfig& current, bool classic_graphics,
                                bool debug_overlay, std::vector<PackMenuEntry> available_packs,
                                std::vector<TrackOverrideMenuEntry> available_tracks,
                                std::vector<CarOverrideMenuEntry> available_cars,
                                bool tfx_available) {
    cfg_ = current;
    sanitize(cfg_);
    classic_graphics_ = classic_graphics;
    debug_overlay_ = debug_overlay;
    tfx_available_ = tfx_available;
    available_packs_ = std::move(available_packs);
    available_tracks_ = std::move(available_tracks);
    available_cars_ = std::move(available_cars);
    dirty_ = false;
    build_pages();
}

void EnhancedSettingsMenu::set_available_tracks(
    std::vector<TrackOverrideMenuEntry> available_tracks) {
    available_tracks_ = std::move(available_tracks);
    auto* page = ctrl_.find_page("custom_tracks");
    if (!page) return;
    const bool on_tracks = (current_page_id() == "custom_tracks");
    const i32 prev_sel = on_tracks ? ctrl_.selected_index() : 0;
    *page = build_custom_tracks_page();
    if (on_tracks && !page->items.empty()) {
        const i32 clamped = std::clamp<i32>(prev_sel, 0, static_cast<i32>(page->items.size()) - 1);
        ctrl_.select_index(clamped);
    }
}

void EnhancedSettingsMenu::set_available_cars(std::vector<CarOverrideMenuEntry> available_cars) {
    available_cars_ = std::move(available_cars);
    auto* page = ctrl_.find_page("custom_cars");
    if (!page) return;
    const bool on_cars = (current_page_id() == "custom_cars");
    const i32 prev_sel = on_cars ? ctrl_.selected_index() : 0;
    *page = build_custom_cars_page();
    if (on_cars && !page->items.empty()) {
        const i32 clamped = std::clamp<i32>(prev_sel, 0, static_cast<i32>(page->items.size()) - 1);
        ctrl_.select_index(clamped);
    }
}

void EnhancedSettingsMenu::set_available_packs(std::vector<PackMenuEntry> available_packs) {
    available_packs_ = std::move(available_packs);
    auto* page = ctrl_.find_page("asset_packs");
    if (!page) return;
    const bool on_packs = (current_page_id() == "asset_packs");
    const i32 prev_sel = on_packs ? ctrl_.selected_index() : 0;
    *page = build_asset_packs_page();
    if (on_packs && !page->items.empty()) {
        const i32 clamped = std::clamp<i32>(prev_sel, 0, static_cast<i32>(page->items.size()) - 1);
        ctrl_.select_index(clamped);
    }
}

void EnhancedSettingsMenu::sync_session_flags(bool classic_graphics, bool debug_overlay) noexcept {
    classic_graphics_ = classic_graphics;
    debug_overlay_ = debug_overlay;
    sync_items_from_config();
}

std::string_view EnhancedSettingsMenu::current_page_id() const noexcept {
    const auto* page = ctrl_.current_page();
    return page ? std::string_view(page->id) : std::string_view{};
}

int EnhancedSettingsMenu::row_count() const noexcept {
    if (ctrl_.in_confirm_prompt()) return 2;
    const auto* page = ctrl_.current_page();
    return page ? static_cast<int>(page->items.size()) : 0;
}

bool EnhancedSettingsMenu::row_enabled(int index) const noexcept {
    if (ctrl_.in_confirm_prompt()) return index == 0 || index == 1;
    const auto* page = ctrl_.current_page();
    if (!page || index < 0 || index >= static_cast<int>(page->items.size())) return false;
    return page->items[static_cast<std::size_t>(index)].enabled;
}

std::string EnhancedSettingsMenu::row_label(int index) const {
    if (ctrl_.in_confirm_prompt()) return index == 0 ? "YES" : (index == 1 ? "NO" : "");
    const auto* page = ctrl_.current_page();
    if (!page || index < 0 || index >= static_cast<int>(page->items.size())) return {};
    return page->items[static_cast<std::size_t>(index)].label;
}

std::string EnhancedSettingsMenu::row_value(int index) const {
    if (ctrl_.in_confirm_prompt()) return {};
    const auto* page = ctrl_.current_page();
    if (!page || index < 0 || index >= static_cast<int>(page->items.size())) return {};
    const auto& it = page->items[static_cast<std::size_t>(index)];
    if (ctrl_.is_editing() && index == ctrl_.selected_index()) {
        return ctrl_.edit_buffer() + "_";
    }
    return it.display_value();
}

bool EnhancedSettingsMenu::row_has_arrows(int index) const noexcept {
    if (ctrl_.in_confirm_prompt()) return false;
    const auto* page = ctrl_.current_page();
    if (!page || index < 0 || index >= static_cast<int>(page->items.size())) return false;
    const auto& it = page->items[static_cast<std::size_t>(index)];
    return it.enabled && it.has_value_band();
}

void EnhancedSettingsMenu::select_row(int index) {
    ctrl_.select_index(index);
}

bool EnhancedSettingsMenu::enter_page(std::string_view page_id) {
    if (ctrl_.push_page(page_id)) {
        sync_items_from_config();
        return true;
    }
    return false;
}

MenuStepResult EnhancedSettingsMenu::apply_event(const rd::ui::MenuStepEvent& ev) {
    MenuStepResult res{};
    res.sound = ev.sound;
    res.page_changed = ev.page_changed;
    res.notice_text = ev.notice_text;

    if (ev.closed) {
        res.save_requested = dirty_;
        res.close_requested = true;
        return res;
    }

    if (ev.action_triggered) {
        if (ev.action_id == "reload_packs") {
            res.reload_packs_requested = true;
            return res;
        }
        if (ev.action_id == "apply_fixed_tracks") {
            int applied = 0;
            for (int slot = 0; slot < 7; ++slot) {
                for (const auto& e : available_tracks_) {
                    if (e.base_track == slot && e.is_fixed) {
                        cfg_.track_overrides[static_cast<std::size_t>(slot)] = e.id;
                        ++applied;
                        break;
                    }
                }
            }
            if (applied > 0) {
                if (auto* page = ctrl_.find_page("custom_tracks")) {
                    const bool on_tracks = (current_page_id() == "custom_tracks");
                    const i32 prev_sel = on_tracks ? ctrl_.selected_index() : 0;
                    *page = build_custom_tracks_page();
                    if (on_tracks && !page->items.empty()) {
                        const i32 clamped = std::clamp<i32>(
                            prev_sel, 0, static_cast<i32>(page->items.size()) - 1);
                        ctrl_.select_index(clamped);
                    }
                }
                dirty_ = true;
                res.live_apply = true;
                res.save_requested = true;
                res.track_overrides_changed = true;
                res.notice_text = "APPLIED " + std::to_string(applied) + " FIXED TRACK(S)";
            } else {
                res.notice_text = "NO FIXED TRACKS SAVED";
            }
            return res;
        }
        if (ev.action_id == "reset_custom_tracks") {
            for (int slot = 0; slot < 7; ++slot) {
                const bool has_auto = std::any_of(
                    available_tracks_.begin(), available_tracks_.end(),
                    [slot](const TrackOverrideMenuEntry& e) {
                        return e.base_track == slot && e.auto_mounted;
                    });
                cfg_.track_overrides[static_cast<std::size_t>(slot)] = has_auto ? "@retail" : "";
            }
            if (auto* page = ctrl_.find_page("custom_tracks")) {
                const bool on_tracks = (current_page_id() == "custom_tracks");
                const i32 prev_sel = on_tracks ? ctrl_.selected_index() : 0;
                *page = build_custom_tracks_page();
                if (on_tracks && !page->items.empty()) {
                    const i32 clamped =
                        std::clamp<i32>(prev_sel, 0, static_cast<i32>(page->items.size()) - 1);
                    ctrl_.select_index(clamped);
                }
            }
            dirty_ = true;
            res.live_apply = true;
            res.save_requested = true;
            res.track_overrides_changed = true;
            res.notice_text = "ALL TRACKS RESET TO RETAIL";
            return res;
        }
        if (ev.action_id == "reset_custom_cars") {
            for (int slot = 0; slot < 11; ++slot) {
                const bool has_auto = std::any_of(
                    available_cars_.begin(), available_cars_.end(),
                    [slot](const CarOverrideMenuEntry& e) {
                        return e.base_slot == slot && e.auto_mounted;
                    });
                cfg_.car_overrides[static_cast<std::size_t>(slot)] = has_auto ? "@retail" : "";
            }
            if (auto* page = ctrl_.find_page("custom_cars")) {
                const bool on_cars = (current_page_id() == "custom_cars");
                const i32 prev_sel = on_cars ? ctrl_.selected_index() : 0;
                *page = build_custom_cars_page();
                if (on_cars && !page->items.empty()) {
                    const i32 clamped =
                        std::clamp<i32>(prev_sel, 0, static_cast<i32>(page->items.size()) - 1);
                    ctrl_.select_index(clamped);
                }
            }
            dirty_ = true;
            res.live_apply = true;
            res.save_requested = true;
            res.car_overrides_changed = true;
            res.notice_text = "ALL CARS RESET TO RETAIL";
            return res;
        }
        if (ev.action_id == "reset_defaults") {
            // The settings pages do not manage installed pack or custom track/car selections.
            EnhancedConfig defaults;
            defaults.enabled_packs = std::move(cfg_.enabled_packs);
            defaults.track_overrides = std::move(cfg_.track_overrides);
            defaults.car_overrides = std::move(cfg_.car_overrides);
            cfg_ = std::move(defaults);
            dirty_ = false;
            sync_items_from_config();
            res.live_apply = true;
            res.save_requested = true;
            res.notice_text = "DEFAULTS RESTORED";
            return res;
        }
        if (ev.action_id == "back") {
            if (ctrl_.pop_page()) {
                res.page_changed = true;
            } else {
                res.save_requested = dirty_;
                res.close_requested = true;
            }
            return res;
        }
        if (ev.action_id == "close") {
            res.save_requested = dirty_;
            res.close_requested = true;
            return res;
        }
    }

    if (ev.value_changed) {
        const std::string_view page_id = current_page_id();
        if (page_id == "asset_packs" && ev.item_id.starts_with("pack:")) {
            sync_enabled_packs_from_page();
            dirty_ = true;
            res.live_apply = true;
            res.save_requested = true;
            res.packs_changed = true;
            return res;
        }
        if (page_id == "custom_tracks" && ev.item_id.starts_with("track_slot:")) {
            const int slot = std::stoi(ev.item_id.substr(11));
            if (slot >= 0 && slot < 7) {
                if (auto* it = find_item(ctrl_, page_id, ev.item_id)) {
                    if (it->selected_option <= 0 ||
                        static_cast<std::size_t>(it->selected_option) >= it->options.size()) {
                        const bool has_auto = std::any_of(
                            available_tracks_.begin(), available_tracks_.end(),
                            [slot](const TrackOverrideMenuEntry& e) {
                                return e.base_track == slot && e.auto_mounted;
                            });
                        cfg_.track_overrides[static_cast<std::size_t>(slot)] =
                            has_auto ? "@retail" : "";
                    } else {
                        std::string chosen =
                            it->options[static_cast<std::size_t>(it->selected_option)];
                        constexpr std::string_view kMissingSuffix = " (MISSING)";
                        if (chosen.ends_with(kMissingSuffix)) {
                            chosen.resize(chosen.size() - kMissingSuffix.size());
                        }
                        cfg_.track_overrides[static_cast<std::size_t>(slot)] = std::move(chosen);
                    }
                    dirty_ = true;
                    res.live_apply = true;
                    res.save_requested = true;
                    res.track_overrides_changed = true;
                }
            }
            return res;
        }
        if (page_id == "custom_cars" && ev.item_id.starts_with("car_slot:")) {
            const int slot = std::stoi(ev.item_id.substr(9));
            if (slot >= 0 && slot < 11) {
                if (auto* it = find_item(ctrl_, page_id, ev.item_id)) {
                    if (it->selected_option <= 0 ||
                        static_cast<std::size_t>(it->selected_option) >= it->options.size()) {
                        const bool has_auto = std::any_of(
                            available_cars_.begin(), available_cars_.end(),
                            [slot](const CarOverrideMenuEntry& e) {
                                return e.base_slot == slot && e.auto_mounted;
                            });
                        cfg_.car_overrides[static_cast<std::size_t>(slot)] =
                            has_auto ? "@retail" : "";
                    } else {
                        std::string chosen =
                            it->options[static_cast<std::size_t>(it->selected_option)];
                        constexpr std::string_view kMissingSuffix = " (MISSING)";
                        if (chosen.ends_with(kMissingSuffix)) {
                            chosen.resize(chosen.size() - kMissingSuffix.size());
                        }
                        cfg_.car_overrides[static_cast<std::size_t>(slot)] = std::move(chosen);
                    }
                    dirty_ = true;
                    res.live_apply = true;
                    res.save_requested = true;
                    res.car_overrides_changed = true;
                }
            }
            return res;
        }
        auto* it = find_item(ctrl_, page_id, ev.item_id);
        if (it) {
            if (ev.item_id == "display_mode") {
                cfg_.display_mode = static_cast<DisplayMode>(it->selected_option);
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "resolution_preset") {
                apply_preset(it->selected_option);
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "custom_width") {
                cfg_.custom_width = static_cast<u32>(std::max<i32>(320, it->int_value));
                sanitize(cfg_);
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "custom_height") {
                cfg_.custom_height = static_cast<u32>(std::max<i32>(200, it->int_value));
                sanitize(cfg_);
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "aspect_mode") {
                cfg_.aspect_mode = static_cast<AspectMode>(it->selected_option);
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "hud_scale") {
                cfg_.hud_scale = static_cast<HudScale>(it->selected_option);
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "menu_backdrop_aspect") {
                cfg_.menu_backdrop_aspect = static_cast<MenuBackdropAspect>(it->selected_option);
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "menu_filter") {
                cfg_.menu_filter = static_cast<MenuFilter>(it->selected_option);
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "repair_track_seams") {
                cfg_.repair_track_seams = it->bool_value;
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "procedural_chrome") {
                cfg_.procedural_chrome = it->bool_value;
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "hd_fonts") {
                cfg_.hd_fonts = static_cast<HdFonts>(it->selected_option);
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "hd_textures") {
                cfg_.hd_textures = it->bool_value;
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "tfx_effects") {
                cfg_.tfx_effects = static_cast<TfxEffectsMode>(it->selected_option);
                dirty_ = true;
                res.live_apply = true;
                if (cfg_.tfx_effects == TfxEffectsMode::on && !tfx_available_) {
                    res.notice_text = "NO .TFX PATCH INSTALLED - USING SOFTWARE SHADING";
                }
            } else if (ev.item_id == "texture_filter_3d") {
                cfg_.texture_filter_3d = static_cast<TextureFilter3D>(it->selected_option);
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "fps_limit") {
                cfg_.fps_limit = static_cast<FpsLimit>(it->selected_option);
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "vsync") {
                cfg_.vsync = static_cast<VsyncMode>(it->selected_option);
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "interpolation") {
                cfg_.interpolation = it->bool_value;
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "perf_overlay") {
                cfg_.perf_overlay = it->bool_value;
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "classic_resolution") {
                cfg_.classic_resolution = static_cast<ClassicResolution>(it->selected_option);
                dirty_ = true;
                res.live_apply = true;
            } else if (ev.item_id == "graphics_mode") {
                classic_graphics_ = (it->selected_option == 1);
                res.classic_graphics_changed = true;
            } else if (ev.item_id == "debug_overlay") {
                debug_overlay_ = it->bool_value;
                res.debug_overlay_changed = true;
            }
            sync_items_from_config();
        }
    }
    return res;
}

MenuStepResult EnhancedSettingsMenu::handle_input(MenuInput input) {
    rd::ui::MenuCommand cmd = rd::ui::MenuCommand::confirm;
    switch (input) {
    case MenuInput::up: cmd = rd::ui::MenuCommand::up; break;
    case MenuInput::down: cmd = rd::ui::MenuCommand::down; break;
    case MenuInput::left: cmd = rd::ui::MenuCommand::left; break;
    case MenuInput::right: cmd = rd::ui::MenuCommand::right; break;
    case MenuInput::confirm: cmd = rd::ui::MenuCommand::confirm; break;
    case MenuInput::cancel: cmd = rd::ui::MenuCommand::back; break;
    case MenuInput::backspace: cmd = rd::ui::MenuCommand::backspace; break;
    case MenuInput::page_prev: cmd = rd::ui::MenuCommand::page_prev; break;
    case MenuInput::page_next: cmd = rd::ui::MenuCommand::page_next; break;
    }
    return apply_event(ctrl_.handle_command(cmd));
}

MenuStepResult EnhancedSettingsMenu::handle_digit(char digit) {
    return apply_event(ctrl_.handle_text_char(digit));
}

MenuStepResult EnhancedSettingsMenu::handle_char(char ch) {
    return apply_event(ctrl_.handle_text_char(ch));
}

MenuStepResult EnhancedSettingsMenu::handle_mouse_click(const rd::ui::MenuHitResult& hit) {
    if (hit.item_index < 0) return {};
    ctrl_.select_index(hit.item_index);
    if (!ctrl_.in_confirm_prompt()) {
        if (const auto* page = ctrl_.current_page();
            page && hit.item_index < static_cast<i32>(page->items.size())) {
            const auto& it = page->items[static_cast<std::size_t>(hit.item_index)];
            if (it.kind == rd::ui::MenuItemKind::slider) {
                return apply_event(ctrl_.set_slider_normalized(hit.item_index, hit.slider_t));
            }
            if (it.kind == rd::ui::MenuItemKind::cycler ||
                it.kind == rd::ui::MenuItemKind::toggle) {
                if (hit.zone == rd::ui::MenuHitZone::value_left) {
                    return handle_input(MenuInput::left);
                }
                return handle_input(MenuInput::right);
            }
            if (it.kind == rd::ui::MenuItemKind::number_field ||
                it.kind == rd::ui::MenuItemKind::text_field) {
                if (hit.zone == rd::ui::MenuHitZone::value_left ||
                    hit.zone == rd::ui::MenuHitZone::value_right) {
                    return handle_input(MenuInput::confirm);
                }
                return handle_input(MenuInput::right);
            }
        }
    }
    return handle_input(MenuInput::confirm);
}

} // namespace rd::enhanced
