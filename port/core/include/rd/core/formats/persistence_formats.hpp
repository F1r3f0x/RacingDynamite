#ifndef RD_CORE_FORMATS_PERSISTENCE_FORMATS_HPP
#define RD_CORE_FORMATS_PERSISTENCE_FORMATS_HPP

#include <array>
#include <rd/core/types.hpp>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rd::formats {

inline constexpr std::size_t kBtzFileSize = 1431; // 0x597
inline constexpr i32 kBtzFormatVersion = 30;      // 0x1E
inline constexpr std::size_t kGstFileSize = 0x49D4Cu; // 302,412
inline constexpr std::size_t kGstRecordCount = 21600;

struct TrackRecordEntry {
    std::array<std::array<char, 4>, 5> names{};
    std::array<f64, 5> times{};
};

// Naturally aligned representation of ign_win.btz preserving all 9 write-only default slots.
struct BtzSettings {
    i32 format_version = kBtzFormatVersion;
    i32 game_splitscreen = 0;
    i32 game_mode = 0;
    i32 difficulty_tier = 0;
    i32 ghost_car_enabled = 0;
    i32 obstacles_enabled = 1;
    i32 unknown_4bf598 = 1; // slot 05 (write-only)
    std::array<i32, 8> player_car_ids{};
    i32 unknown_4bf5bc = 0; // write-only
    std::array<i32, 2> player_selected_car{};
    std::array<i32, 8> player_active{};
    i32 player2_option = 0;
    std::array<char, 15> player1_custom_name{};
    std::array<std::array<char, 15>, 7> driver_names{};
    std::array<char, 15> player2_custom_name{};
    i32 track_index = 0;
    i32 cd_track_mode = 0;
    i32 cd_music_enabled = 10;
    i32 sfx_volume = 10;
    i32 menu_lap_count = 3;
    i32 screen_size = 0;
    i32 resolution_mode = 0;
    i32 perspective_detail = 1;
    i32 skid_marks_enabled = 1;
    i32 tire_smoke_enabled = 1;
    std::array<i32, 2> unknown_4bf69b_69f = {2, 2}; // slots 15, 16 (write-only)
    std::array<i32, 2> player_control_device{};
    std::array<i32, 2> player_auto_accelerate{};
    std::array<i32, 8> driver_order{};
    i32 num_racers = 8;
    i32 unknown_4bf6d7 = 0; // slot 22 (write-only)
    i32 mipmapping_enabled = 1;
    std::array<i32, 8> driver_types{};
    std::array<std::array<u8, 8>, 2> key_bindings{};
    std::array<i32, 2> unknown_4bf70f_713{}; // slots 27, 28 (write-only)
    i32 multiplayer_mode = 0;
    std::array<std::array<char, 15>, 2> unknown_4bf71b_72a{}; // slots 30, 31 (write-only)
    std::array<u8, 6> unclassified_1b9{};
    std::array<std::array<TrackRecordEntry, 2>, 7> track_records{};
    std::array<i32, 25> menu_setting_choice{};
    std::array<u8, 20> unclassified_56b{};
    i32 best_times_track = 0;
    i32 best_times_mode = 0;
    u32 menu_setting_player_count = 1;
    u32 menu_setting_player_mode = 0;
    i32 unknown_4bfb0f = 0; // slot 34 (write-only)
    u32 language_id = 0;
};

bool load_btz_settings(std::span<const u8> data, BtzSettings& out);
std::vector<u8> save_btz_settings(const BtzSettings& settings);

struct GstCaptureRecord {
    i16 x = 0, y = 0, z = 0;
    i16 pitch = 0, heading = 0, roll = 0;
    i16 progress = 0;
};

struct GstGhost {
    i16 car = 0;
    i16 track = 0;
    i16 centiseconds = 0;
    std::array<char, 4> name{};
    std::vector<GstCaptureRecord> records;
    u16 unused_tail = 0;
};

bool load_gst_ghost(std::span<const u8> data, GstGhost& out);
std::vector<u8> save_gst_ghost(const GstGhost& ghost);

struct AisCarTuning {
    i32 car_number = 0;
    f64 acc = 0.0;
    f64 carebed = 0.0;
    f64 caresight = 0.0;
    f64 careother = 0.0;
    f64 maintain = 0.0;
    f64 aggr = 0.0;
    i32 sight = 0;
    f64 curveinflu = 0.0;
    f64 slopeinflu = 0.0;
};

bool parse_ais_text(std::string_view text, std::vector<AisCarTuning>& out);

// DirectPlay wire packet sizes (docs/formats/misc_formats.md).
inline constexpr std::size_t packet_wire_size(u32 type) noexcept {
    switch (type) {
    case 1: return 8;
    case 3: case 4: case 8: case 9: case 10: return 4;
    case 5: return 198;
    case 6: return 244;
    case 7: return 27;
    default: return 0;
    }
}

} // namespace rd::formats

#endif // RD_CORE_FORMATS_PERSISTENCE_FORMATS_HPP
