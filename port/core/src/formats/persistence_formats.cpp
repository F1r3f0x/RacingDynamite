#include <rd/core/formats/persistence_formats.hpp>

#include <cstring>
#include <sstream>

namespace rd::formats {

namespace {

template <std::size_t N>
void read_chars(BinaryReader& br, std::array<char, N>& dst) {
    std::array<u8, N> tmp{};
    br.read_bytes(tmp);
    std::memcpy(dst.data(), tmp.data(), N);
}

template <std::size_t N>
void write_chars(BinaryWriter& bw, const std::array<char, N>& src) {
    for (std::size_t i = 0; i < N; ++i) {
        bw.write_u8(static_cast<u8>(src[i]));
    }
}

} // namespace

bool load_btz_settings(std::span<const u8> data, BtzSettings& out) {
    if (data.size() != kBtzFileSize) return false;
    BinaryReader br(data);
    out = BtzSettings{};
    br.read_i32_le(out.format_version);
    br.read_i32_le(out.game_splitscreen);
    br.read_i32_le(out.game_mode);
    br.read_i32_le(out.difficulty_tier);
    br.read_i32_le(out.ghost_car_enabled);
    br.read_i32_le(out.obstacles_enabled);
    br.read_i32_le(out.unknown_4bf598);
    for (auto& v : out.player_car_ids) br.read_i32_le(v);
    br.read_i32_le(out.unknown_4bf5bc);
    for (auto& v : out.player_selected_car) br.read_i32_le(v);
    for (auto& v : out.player_active) br.read_i32_le(v);
    br.read_i32_le(out.player2_option);
    read_chars(br, out.player1_custom_name);
    for (auto& n : out.driver_names) read_chars(br, n);
    read_chars(br, out.player2_custom_name);
    br.read_i32_le(out.track_index);
    br.read_i32_le(out.cd_track_mode);
    br.read_i32_le(out.cd_music_enabled);
    br.read_i32_le(out.sfx_volume);
    br.read_i32_le(out.menu_lap_count);
    br.read_i32_le(out.screen_size);
    br.read_i32_le(out.resolution_mode);
    br.read_i32_le(out.perspective_detail);
    br.read_i32_le(out.skid_marks_enabled);
    br.read_i32_le(out.tire_smoke_enabled);
    for (auto& v : out.unknown_4bf69b_69f) br.read_i32_le(v);
    for (auto& v : out.player_control_device) br.read_i32_le(v);
    for (auto& v : out.player_auto_accelerate) br.read_i32_le(v);
    for (auto& v : out.driver_order) br.read_i32_le(v);
    br.read_i32_le(out.num_racers);
    br.read_i32_le(out.unknown_4bf6d7);
    br.read_i32_le(out.mipmapping_enabled);
    for (auto& v : out.driver_types) br.read_i32_le(v);
    for (auto& row : out.key_bindings) br.read_bytes(row);
    for (auto& v : out.unknown_4bf70f_713) br.read_i32_le(v);
    br.read_i32_le(out.multiplayer_mode);
    for (auto& n : out.unknown_4bf71b_72a) read_chars(br, n);
    br.read_bytes(out.unclassified_1b9);
    // Offset 0x1BF: 7 tracks x 2 tables x 60 bytes (odd-aligned double times[5] read safely via memcpy).
    for (auto& trk : out.track_records) {
        for (auto& tbl : trk) {
            for (auto& nm : tbl.names) read_chars(br, nm);
            for (auto& t : tbl.times) br.read_f64_le(t);
        }
    }
    for (auto& v : out.menu_setting_choice) br.read_i32_le(v);
    br.read_bytes(out.unclassified_56b);
    br.read_i32_le(out.best_times_track);
    br.read_i32_le(out.best_times_mode);
    br.read_u32_le(out.menu_setting_player_count);
    br.read_u32_le(out.menu_setting_player_mode);
    br.read_i32_le(out.unknown_4bfb0f);
    br.read_u32_le(out.language_id);
    return br.tell() == kBtzFileSize;
}

std::vector<u8> save_btz_settings(const BtzSettings& s) {
    std::vector<u8> out(kBtzFileSize, 0);
    BinaryWriter bw(out);
    bw.write_i32_le(s.format_version);
    bw.write_i32_le(s.game_splitscreen);
    bw.write_i32_le(s.game_mode);
    bw.write_i32_le(s.difficulty_tier);
    bw.write_i32_le(s.ghost_car_enabled);
    bw.write_i32_le(s.obstacles_enabled);
    bw.write_i32_le(s.unknown_4bf598);
    for (auto v : s.player_car_ids) bw.write_i32_le(v);
    bw.write_i32_le(s.unknown_4bf5bc);
    for (auto v : s.player_selected_car) bw.write_i32_le(v);
    for (auto v : s.player_active) bw.write_i32_le(v);
    bw.write_i32_le(s.player2_option);
    write_chars(bw, s.player1_custom_name);
    for (const auto& n : s.driver_names) write_chars(bw, n);
    write_chars(bw, s.player2_custom_name);
    bw.write_i32_le(s.track_index);
    bw.write_i32_le(s.cd_track_mode);
    bw.write_i32_le(s.cd_music_enabled);
    bw.write_i32_le(s.sfx_volume);
    bw.write_i32_le(s.menu_lap_count);
    bw.write_i32_le(s.screen_size);
    bw.write_i32_le(s.resolution_mode);
    bw.write_i32_le(s.perspective_detail);
    bw.write_i32_le(s.skid_marks_enabled);
    bw.write_i32_le(s.tire_smoke_enabled);
    for (auto v : s.unknown_4bf69b_69f) bw.write_i32_le(v);
    for (auto v : s.player_control_device) bw.write_i32_le(v);
    for (auto v : s.player_auto_accelerate) bw.write_i32_le(v);
    for (auto v : s.driver_order) bw.write_i32_le(v);
    bw.write_i32_le(s.num_racers);
    bw.write_i32_le(s.unknown_4bf6d7);
    bw.write_i32_le(s.mipmapping_enabled);
    for (auto v : s.driver_types) bw.write_i32_le(v);
    for (const auto& row : s.key_bindings) {
        for (u8 b : row) bw.write_u8(b);
    }
    for (auto v : s.unknown_4bf70f_713) bw.write_i32_le(v);
    bw.write_i32_le(s.multiplayer_mode);
    for (const auto& n : s.unknown_4bf71b_72a) write_chars(bw, n);
    for (u8 b : s.unclassified_1b9) bw.write_u8(b);
    for (const auto& trk : s.track_records) {
        for (const auto& tbl : trk) {
            for (const auto& nm : tbl.names) write_chars(bw, nm);
            for (f64 t : tbl.times) bw.write_f64_le(t);
        }
    }
    for (auto v : s.menu_setting_choice) bw.write_i32_le(v);
    for (u8 b : s.unclassified_56b) bw.write_u8(b);
    bw.write_i32_le(s.best_times_track);
    bw.write_i32_le(s.best_times_mode);
    bw.write_u32_le(s.menu_setting_player_count);
    bw.write_u32_le(s.menu_setting_player_mode);
    bw.write_i32_le(s.unknown_4bfb0f);
    bw.write_u32_le(s.language_id);
    return out;
}

bool load_gst_ghost(std::span<const u8> data, GstGhost& out) {
    if (data.size() != kGstFileSize) return false;
    BinaryReader br(data);
    out = GstGhost{};
    br.read_i16_le(out.car);
    br.read_i16_le(out.track);
    br.read_i16_le(out.centiseconds);
    read_chars(br, out.name);
    out.records.resize(kGstRecordCount);
    for (auto& r : out.records) {
        br.read_i16_le(r.x);
        br.read_i16_le(r.y);
        br.read_i16_le(r.z);
        br.read_i16_le(r.pitch);
        br.read_i16_le(r.heading);
        br.read_i16_le(r.roll);
        br.read_i16_le(r.progress);
    }
    br.read_u16_le(out.unused_tail);
    return br.tell() == kGstFileSize;
}

std::vector<u8> save_gst_ghost(const GstGhost& ghost) {
    std::vector<u8> out(kGstFileSize, 0);
    BinaryWriter bw(out);
    bw.write_i16_le(ghost.car);
    bw.write_i16_le(ghost.track);
    bw.write_i16_le(ghost.centiseconds);
    write_chars(bw, ghost.name);
    for (std::size_t i = 0; i < kGstRecordCount; ++i) {
        const GstCaptureRecord r = (i < ghost.records.size()) ? ghost.records[i] : GstCaptureRecord{};
        bw.write_i16_le(r.x);
        bw.write_i16_le(r.y);
        bw.write_i16_le(r.z);
        bw.write_i16_le(r.pitch);
        bw.write_i16_le(r.heading);
        bw.write_i16_le(r.roll);
        bw.write_i16_le(r.progress);
    }
    bw.write_u16_le(ghost.unused_tail);
    return out;
}

bool parse_ais_text(std::string_view text, std::vector<AisCarTuning>& out) {
    out.clear();
    std::istringstream iss{std::string(text)};
    std::string tok;
    AisCarTuning* cur = nullptr;
    while (iss >> tok) {
        if (tok == "car") {
            i32 num = 0;
            if (!(iss >> num)) return false;
            out.push_back(AisCarTuning{});
            cur = &out.back();
            cur->car_number = num;
        } else if (cur != nullptr) {
            if (tok == "acc") iss >> cur->acc;
            else if (tok == "carebed") iss >> cur->carebed;
            else if (tok == "caresight") iss >> cur->caresight;
            else if (tok == "careother") iss >> cur->careother;
            else if (tok == "maintain") iss >> cur->maintain;
            else if (tok == "aggr") iss >> cur->aggr;
            else if (tok == "sight") iss >> cur->sight;
            else if (tok == "curveinflu") iss >> cur->curveinflu;
            else if (tok == "slopeinflu") iss >> cur->slopeinflu;
        }
    }
    return !out.empty();
}

} // namespace rd::formats
