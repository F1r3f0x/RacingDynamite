#pragma once
#include <rd/core/formats/persistence_formats.hpp>
namespace rd::menu_data {
// MenuResourceItem numeric ranges and their corresponding save fields.
constexpr i32 counts[] = {2, 2, 2, 1, 1, 1, 1, 8, 8, 3, 6, 3, 7, 7, 1, 7, 1, 1, 4, 2, 2, 2, 7, 5, 1};
struct Setting {
    i32 page, item, minimum, maximum, initial;
    i32& (*field)(formats::BtzSettings&);
};
constexpr Setting settings[] = {
    {9, 0, 0, 0, 0, [](formats::BtzSettings& s) -> i32& { return s.difficulty_tier; }},
    {9, 1, 0, 1, 1, [](formats::BtzSettings& s) -> i32& { return s.ghost_car_enabled; }},
    {9, 2, 0, 1, 1, [](formats::BtzSettings& s) -> i32& { return s.obstacles_enabled; }},
    {10, 0, 0, 2, 0, [](formats::BtzSettings& s) -> i32& { return s.resolution_mode; }},
    {10, 1, 0, 3, 3, [](formats::BtzSettings& s) -> i32& { return s.menu_lap_count; }},
    {10, 2, 0, 1, 0, [](formats::BtzSettings& s) -> i32& { return s.mipmapping_enabled; }},
    {10, 3, 0, 1, 0, [](formats::BtzSettings& s) -> i32& { return s.perspective_detail; }},
    {10, 4, 0, 1, 1, [](formats::BtzSettings& s) -> i32& { return s.skid_marks_enabled; }},
    {10, 5, 0, 1, 1, [](formats::BtzSettings& s) -> i32& { return s.tire_smoke_enabled; }},
    {11, 0, 0, 1, 1, [](formats::BtzSettings& s) -> i32& { return s.cd_music_enabled; }},
    {11, 1, 0, 10, 10, [](formats::BtzSettings& s) -> i32& { return s.sfx_volume; }},
    {11, 2, -1, 25, 0, [](formats::BtzSettings& s) -> i32& { return s.cd_track_mode; }},
    {12, 1, 0, 1, 1, [](formats::BtzSettings& s) -> i32& { return s.player_active[0]; }},
    {12, 2, 0, 3, 0, [](formats::BtzSettings& s) -> i32& { return s.player_control_device[0]; }},
    {12, 3, 0, 1, 0, [](formats::BtzSettings& s) -> i32& { return s.player_auto_accelerate[0]; }},
    {13, 1, 0, 1, 1, [](formats::BtzSettings& s) -> i32& { return s.player2_option; }},
    {13, 2, 0, 3, 0, [](formats::BtzSettings& s) -> i32& { return s.player_control_device[1]; }},
    {13, 3, 0, 1, 0, [](formats::BtzSettings& s) -> i32& { return s.player_auto_accelerate[1]; }},
    {16, 0, 0, 10, 0, [](formats::BtzSettings& s) -> i32& { return s.player_selected_car[1]; }},
    {17, 0, 0, 10, 0, [](formats::BtzSettings& s) -> i32& { return s.player_selected_car[0]; }},
    {21, 0, 0, 6, 0, [](formats::BtzSettings& s) -> i32& { return s.best_times_track; }},
    {21, 1, 0, 1, 0, [](formats::BtzSettings& s) -> i32& { return s.best_times_mode; }},
    {24, 0, 0, 4, 0, nullptr} // language_id is unsigned
};
} // namespace rd::menu_data
