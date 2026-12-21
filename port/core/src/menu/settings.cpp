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
    if (next.difficulty_limit_ < 0 || loaded.screen_size < 0 || loaded.screen_size > 3) return false;
    loaded.menu_lap_count = 3 - loaded.screen_size;
    loaded.difficulty_tier = std::min(loaded.difficulty_tier, next.difficulty_limit_);
    for (std::size_t i = 0; i < std::size(pages); ++i) {
        auto page = pages[i];
        auto selected = loaded.menu_setting_choice[i];
        if (selected < 0 || selected >= counts[page]) return false;
        next.selections[page] = selected;
    }
    next.selections[23] = 0;
    for (auto s : settings) {
        auto value = s.field ? s.field(loaded) : static_cast<i32>(loaded.language_id);
        if (s.page == 9 && s.item == 0) s.maximum = next.difficulty_limit_;
        if (value < s.minimum || value > s.maximum) return false;
        next.values[s.page][s.item] = value;
    }
    *this = next;
    return true;
}

MenuState::SettingsImage MenuState::export_settings() const {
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
    const auto bytes = formats::save_btz_settings(snapshot);
    SettingsImage image{};
    std::copy(bytes.begin(), bytes.end(), image.begin());
    return image;
}
} // namespace rd
