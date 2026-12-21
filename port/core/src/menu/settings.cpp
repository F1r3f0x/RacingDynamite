#include "settings.hpp"
#include <algorithm>
#include <rd/core/context.hpp>

namespace rd {
namespace {
using namespace menu_data;
// Menu_InitConfiguration uses this order for the 25 saved page selections.
constexpr i32 pages[] = {23, 22, 20, 18, 17, 16, 15, 19, 14, 10, 11, 12, 13,
                         7,  8,  9,  21, 3,  4,  5,  6,  24, 0,  1,  2};
void default_records(formats::BtzSettings& settings) {
    // Each track has race and lap records, with the same five names for both.
    constexpr const char* names[] = {"OSKTOMUDSEMPD S", "PEZCYPNEKPQLOSK", "JIGMRKNEKSHRUDS",
                                     "EMPD SCYPKOTPMK", "PQLK LJIGOSKMRK", "SHRPMKPQLPEZTOM",
                                     "KOTTOREMPJIGK L"};
    constexpr i32 best[] = {145, 48, 118, 39, 175, 58, 203, 67, 203, 67, 175, 58, 233, 77};
    constexpr i32 gaps[][5] = {{0, 15, 20, 25, 30}, {0, 4, 5, 6, 7}};
    for (std::size_t i = 0; i < 14; ++i) {
        auto& record = settings.track_records[i / 2][i % 2];
        for (std::size_t j = 0; j < 5; ++j) {
            std::copy_n(names[i / 2] + 3 * j, 3, record.names[j].begin());
            record.times[j] = best[i] + gaps[i % 2][j];
        }
    }
}
} // namespace

MenuState::MenuState() {
    selections[11] = 1;
    for (auto s : settings)
        values[s.page][s.item] = s.initial;
    settings_.player_car_ids = {0, 2, 3, 4, 5, 7, 8, 8};
    settings_.driver_order = {0, 1, 2, 3, 4, 5, 6, 7};
    settings_.player_active.fill(1);
    settings_.driver_types = {0, 1, 1, 1, 1, 1, 1, 1};
    std::copy_n("PL1", 3, settings_.player1_custom_name.begin());
    std::copy_n("PL2", 3, settings_.player2_custom_name.begin());
    std::copy_n("G1", 2, settings_.unknown_4bf71b_72a[0].begin());
    std::copy_n("12", 2, settings_.unknown_4bf71b_72a[1].begin());
    settings_.num_racers = 1;
    settings_.menu_setting_player_count = 0;
    settings_.key_bindings[0] = {203, 205, 200, 208, 53, 52, 54, 40};
    settings_.key_bindings[1] = {46, 48, 33, 47, 43, 42, 44, 31};
    default_records(settings_);
}

bool MenuState::load_settings(std::span<const u8> bytes) {
    MenuState next;
    auto& loaded = next.settings_;
    if (!formats::load_btz_settings(bytes, loaded) || loaded.format_version != formats::kBtzFormatVersion)
        return false;
    next.difficulty_limit_ = static_cast<i32>(loaded.menu_setting_player_count);
    if (next.difficulty_limit_ < 0 || next.difficulty_limit_ > 4 || loaded.screen_size < 0 ||
        loaded.screen_size > 3)
        return false;
    loaded.menu_lap_count = 3 - loaded.screen_size;
    loaded.difficulty_tier = std::min(loaded.difficulty_tier, next.difficulty_limit_);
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

// Menu_ProcessPageKey builds the unlocked car list when leaving the language page.
void MenuState::configure_cars() {
    constexpr i32 excluded[] = {10, 9, 6, 1};
    i32 locked = 4 - std::min(int(settings_.menu_setting_player_count), 4) - (settings_.menu_setting_player_mode != 0);
    available_cars = 0;
    for (i32 car = 0; car < 11; ++car) {
        bool skip = false;
        for (i32 i = 0; i < locked; ++i)
            if (car == excluded[i]) skip = true;
        if (!skip) car_map[available_cars++] = car;
    }
    for (auto page : {16, 17})
        values[page][0] = std::clamp(values[page][0], 0, available_cars - 1);
}

// Menu_ApplySettings. Only the offline lobby state (2) is supported.
formats::BtzSettings MenuState::apply_settings() {
    if (!available_cars) configure_cars();
    auto s = snapshot();
    const auto& choices = s.menu_setting_choice;
    const bool split = choices[0] == 1 && choices[2] == 0;
    s.game_splitscreen = split;
    s.game_mode = choices[3];
    s.player_car_ids[0] = car_map[s.player_selected_car[0]];
    s.player_car_ids[1] = split ? car_map[s.player_selected_car[1]] : 1;
    constexpr const char* tags[] = {"COO", "BAN", "VAC", "ENF", "RED", "BUS",
                                    "MON", "BUG", "SMO", "VEG", "IGN"};
    for (i32 i = 1; i < 8; ++i) {
        if (i >= 2) s.player_car_ids[i] = i;
        std::copy_n(tags[s.player_car_ids[i]], 4, s.driver_names[i - 1].begin());
        s.player_active[i] = 1;
        s.driver_types[i] = 1;
    }
    if (split) {
        const auto& name = s.player2_custom_name;
        auto n = std::find(name.begin(), name.end(), '\0') - name.begin();
        std::copy_n(name.begin(), std::min<std::size_t>(n + 1, name.size()), s.driver_names[0].begin());
        s.player_active[1] = s.player2_option;
        s.driver_types[1] = 0;
    }
    s.driver_types[0] = 0;
    s.track_index = s.game_mode == 0 ? 0 : choices[6];
    s.num_racers = s.game_mode == 2 ? (split ? 2 : 1) : 6;
    s.driver_order = {0, 1, 2, 3, 4, 5, 6, 7};
    s.multiplayer_mode = 2;
    s.unknown_4bfb0f = 0;
    settings_ = s;
    return s;
}
} // namespace rd
