#include <rd/core/gfx/menu_widgets.h>
#include <rd/core/gfx/menu_records.h>
#include "settings.hpp"
#include <rd/core/input/menu_reset.h>
#include <algorithm>
#include <rd/core/context.hpp>

namespace rd {
namespace {
using namespace menu_data;
// Menu_InitConfiguration uses this order for the 25 saved page selections.
constexpr i32 pages[] = {23, 22, 20, 18, 17, 16, 15, 19, 14, 10, 11, 12, 13,
                         7,  8,  9,  21, 3,  4,  5,  6,  24, 0,  1,  2};
} // namespace

MenuState::MenuState() {
    selections[11] = 1;
    SettingsImage image{};
    rd_menu_defaults(image.data());
    rd_record_defaults(image.data() + 0x1bf);
    read_defaults(image);
    save_preview();
}

void MenuState::read_defaults(const SettingsImage& image) {
    formats::load_btz_settings(image, settings_);
    for (auto s : settings)
        values[s.page][s.item] = s.field ? s.field(settings_) : i32(settings_.language_id);
}

bool MenuState::load_settings(std::span<const u8> bytes) {
    MenuState next;
    auto& loaded = next.settings_;
    SettingsImage image;
    if (bytes.size() != image.size()) return false;
    std::ranges::copy(bytes, image.begin());
    rd_menu_load_fields(image.data());
    if (!formats::load_btz_settings(image, loaded) || loaded.format_version != formats::kBtzFormatVersion)
        return false;
    next.difficulty_limit_ = static_cast<i32>(loaded.menu_setting_player_count);
    if (next.difficulty_limit_ < 0 || next.difficulty_limit_ > 4 || loaded.screen_size < 0 ||
        loaded.screen_size > 3)
        return false;
    for (std::size_t i = 0; i < std::size(pages); ++i) {
        auto page = pages[i];
        auto selected = loaded.menu_setting_choice[i];
        if (selected < 0 || selected >= counts[page]) return false;
        next.selections[page] = selected;
    }
    if (next.selections[15] >= next.course_count()) next.selections[15] = 0;
    next.selections[23] = 0;
    for (auto s : settings) {
        auto value = s.field ? s.field(loaded) : static_cast<i32>(loaded.language_id);
        // The four-flag selector omits German and French. Saved profiles
        // can still reference all six localized resources.
        if (s.page == 24) s.maximum = 5;
        if (s.page == 9 && s.item == 0) s.maximum = next.difficulty_limit_;
        if (value < s.minimum || value > s.maximum) return false;
        next.values[s.page][s.item] = value;
    }
    *this = next;
    return true;
}

formats::BtzSettings MenuState::snapshot() const {
    auto snapshot = settings_;
    for (auto s : settings) {
        if (s.field)
            s.field(snapshot) = values[s.page][s.item];
        else
            snapshot.language_id = static_cast<u32>(values[s.page][s.item]);
    }
    snapshot.screen_size = 3 - snapshot.menu_lap_count;
    // Startup resets the live main cursor only. Keep its saved slot until entering the page.
    for (std::size_t i = depth == 0 ? 1 : 0; i < std::size(pages); ++i)
        snapshot.menu_setting_choice[i] = selections[pages[i]];
    return snapshot;
}

MenuState::SettingsImage MenuState::export_settings() const {
    const auto bytes = formats::save_btz_settings(snapshot());
    SettingsImage image{};
    std::copy(bytes.begin(), bytes.end(), image.begin());
    return image;
}
void MenuState::sync_unlocks(const formats::BtzSettings& source) {
    settings_.menu_setting_player_count = source.menu_setting_player_count;
    settings_.menu_setting_player_mode = source.menu_setting_player_mode;
    difficulty_limit_ = int(source.menu_setting_player_count);
    if (selections[15] >= course_count()) selections[15] = 0;
    settings_.difficulty_tier = values[9][0] = source.difficulty_tier;
    configure_cars();
}

i32 MenuState::course_count() const {
    return rd_menu_courses(difficulty_limit_);
}

void MenuState::configure_cars() {
    i32 selected[] = {std::max(0, values[17][0]), std::max(0, values[16][0])};
    available_cars = rd_menu_cars(settings_.menu_setting_player_count, settings_.menu_setting_player_mode,
                                  car_map.data(), selected);
    values[17][0] = selected[0];
    values[16][0] = selected[1];
}

void MenuState::prepare_names() {
    rd_menu_prepare_names(settings_.player1_custom_name.data(), settings_.driver_names[0].data());
}

formats::BtzSettings MenuState::apply_settings() {
    if (!available_cars) configure_cars();
    auto image = export_settings();
    std::array<i32, std::size(pages)> choices;
    for (std::size_t i = 0; i < choices.size(); ++i)
        choices[i] = selections[pages[i]];
    // The local game enters Menu_ApplySettings in offline lobby state 2.
    rd_menu_apply(image.data(), choices.data(), car_map.data(), 2);
    formats::load_btz_settings(image, settings_);
    return settings_;
}
} // namespace rd
