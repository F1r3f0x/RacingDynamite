#ifndef RD_MOD_TOOLS_EDITABLE_TRACK_HPP
#define RD_MOD_TOOLS_EDITABLE_TRACK_HPP

#include <rd/core/formats/track_formats.hpp>
#include <rd/core/hal/vfs.hpp>
#include <rd/core/types.hpp>

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace rd::mod_tools {

constexpr std::array<std::string_view, 7> kRetailTrackBaseNames = {
    "CANADA", "USA", "CARIB", "BRAZIL", "AUSTRIA", "ICELAND", "JAPAN",
};

struct TrackOverlayManifest {
    int schema_version = 1;
    std::string id;
    std::string display_name;
    i32 base_track = 0; // 0..6
    std::string source = "retail_override"; // "retail_override" or "spline_project"
};

struct EditablePlacement {
    i32 submesh_index = -1;
    i32 archetype_id = 200; // bits 0..11
    i32 vis_region = 0;     // bits 12..15
    i32 cam_height = 0;     // bits 16..23
    i32 hud_sign = 0;       // bits 24..31
    i32 pos_x = 0;
    i32 pos_y = 0;
    i32 pos_z = 0;

    i32 pack_model_type() const noexcept {
        const u32 raw = (static_cast<u32>(archetype_id) & 0x0FFFu) |
                        ((static_cast<u32>(vis_region) & 0x0Fu) << 12) |
                        ((static_cast<u32>(cam_height) & 0xFFu) << 16) |
                        ((static_cast<u32>(hud_sign) & 0xFFu) << 24);
        return static_cast<i32>(raw);
    }
};

struct EditableTrackDocument {
    TrackOverlayManifest manifest;
    std::vector<EditablePlacement> placements;
    std::vector<formats::MshSubmesh> submeshes;
    std::vector<formats::TriChunk> tri_chunks;
    std::vector<formats::PosTrack> pos_tracks;

    void clear();
    // Always load RAW un-recentered bytes from VFS before build_road_sequence() runs!
    bool load_from_vfs(const hal::IFileSystem& fs, i32 base_track, std::string* error = nullptr);
    bool load_from_raw_bytes(i32 base_track, std::span<const u8> plc_bytes,
                             std::span<const u8> msh_bytes, std::span<const u8> tri_bytes,
                             std::span<const u8> pos_bytes, std::string* error = nullptr);

    // Ensure placement owns a unique submesh before modifying its vertices/polygons.
    i32 ensure_unique_submesh(i32 placement_index);
    bool is_submesh_shared(i32 submesh_index) const noexcept;

    formats::PosTrack* find_pos_track(i32 placement_index) noexcept;
    const formats::PosTrack* find_pos_track(i32 placement_index) const noexcept;
};

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_EDITABLE_TRACK_HPP
