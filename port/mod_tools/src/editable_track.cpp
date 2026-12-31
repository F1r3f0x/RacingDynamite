#include <rd/mod_tools/editable_track.hpp>

#include <algorithm>
#include <unordered_map>

namespace rd::mod_tools {

void EditableTrackDocument::clear() {
    manifest = TrackOverlayManifest{};
    placements.clear();
    submeshes.clear();
    tri_chunks.clear();
    pos_tracks.clear();
}

bool EditableTrackDocument::load_from_vfs(const hal::IFileSystem& fs, i32 base_track,
                                          std::string* error) {
    if (base_track < 0 || base_track >= 7) {
        if (error) *error = "Invalid base track index";
        return false;
    }
    const std::string name(kRetailTrackBaseNames[static_cast<std::size_t>(base_track)]);
    const std::string base = "LEVELS/" + name + "/" + name;
    std::vector<u8> plc, msh, tri, pos;
    if (!fs.read_file(base + ".PLC", plc)) {
        if (error) *error = "Cannot read " + base + ".PLC";
        return false;
    }
    if (!fs.read_file(base + ".MSH", msh)) {
        if (error) *error = "Cannot read " + base + ".MSH";
        return false;
    }
    if (!fs.read_file(base + ".TRI", tri)) {
        if (error) *error = "Cannot read " + base + ".TRI";
        return false;
    }
    if (!fs.read_file(base + ".POS", pos)) {
        if (error) *error = "Cannot read " + base + ".POS";
        return false;
    }
    if (!load_from_raw_bytes(base_track, plc, msh, tri, pos, error)) {
        return false;
    }
    manifest.id = name + "_custom";
    manifest.display_name = name + " (Custom)";
    manifest.base_track = base_track;
    manifest.source = "retail_override";
    return true;
}

bool EditableTrackDocument::load_from_raw_bytes(i32 base_track, std::span<const u8> plc_bytes,
                                                std::span<const u8> msh_bytes,
                                                std::span<const u8> tri_bytes,
                                                std::span<const u8> pos_bytes,
                                                std::string* error) {
    clear();
    if (base_track < 0 || base_track >= 7) {
        if (error) *error = "Invalid base track index";
        return false;
    }
    formats::PlcFile plc{};
    if (!formats::load_plc_file(plc_bytes, plc) || plc.objects.empty()) {
        if (error) *error = "Invalid .PLC data";
        return false;
    }
    // Preserve raw bitfields before unpacking
    placements.reserve(plc.objects.size());
    std::unordered_map<i32, i32> offset_to_submesh;
    for (const auto& obj : plc.objects) {
        if (obj.submesh_offset < 0) {
            if (error) *error = "Negative .MSH submesh_offset in .PLC";
            return false;
        }
        i32 sm_idx = -1;
        auto it = offset_to_submesh.find(obj.submesh_offset);
        if (it != offset_to_submesh.end()) {
            sm_idx = it->second;
        } else {
            formats::MshSubmesh sub{};
            if (!formats::parse_msh_submesh(msh_bytes, static_cast<u32>(obj.submesh_offset), sub)) {
                if (error) *error = "Failed parsing .MSH submesh offset " + std::to_string(obj.submesh_offset);
                return false;
            }
            sm_idx = static_cast<i32>(submeshes.size());
            submeshes.push_back(std::move(sub));
            offset_to_submesh.emplace(obj.submesh_offset, sm_idx);
        }

        const u32 raw = static_cast<u32>(obj.model_type);
        EditablePlacement ep{};
        ep.submesh_index = sm_idx;
        ep.archetype_id = static_cast<i32>(raw & 0x0FFFu);
        ep.vis_region = static_cast<i32>((raw >> 12) & 0x0Fu);
        ep.cam_height = static_cast<i32>((raw >> 16) & 0xFFu);
        ep.hud_sign = static_cast<i32>((raw >> 24) & 0xFFu);
        ep.pos_x = obj.pos_x;
        ep.pos_y = obj.pos_y;
        ep.pos_z = obj.pos_z;
        placements.push_back(ep);
    }

    formats::TriFile tri{};
    if (!formats::load_tri_file(tri_bytes, tri)) {
        if (error) *error = "Invalid .TRI data";
        return false;
    }
    tri_chunks = std::move(tri.chunks);
    tri_chunks.resize(placements.size());

    formats::PosFile pos{};
    if (!formats::load_pos_file(pos_bytes, plc.object_count, pos)) {
        if (error) *error = "Invalid .POS data";
        return false;
    }
    pos_tracks = std::move(pos.tracks);
    manifest.base_track = base_track;
    return true;
}

bool EditableTrackDocument::is_submesh_shared(i32 submesh_index) const noexcept {
    int uses = 0;
    for (const auto& p : placements) {
        if (p.submesh_index == submesh_index) {
            if (++uses > 1) return true;
        }
    }
    return false;
}

i32 EditableTrackDocument::ensure_unique_submesh(i32 placement_index) {
    if (placement_index < 0 || static_cast<std::size_t>(placement_index) >= placements.size()) {
        return -1;
    }
    auto& p = placements[static_cast<std::size_t>(placement_index)];
    if (p.submesh_index < 0 || static_cast<std::size_t>(p.submesh_index) >= submeshes.size()) {
        return -1;
    }
    if (!is_submesh_shared(p.submesh_index)) return p.submesh_index;
    const i32 new_idx = static_cast<i32>(submeshes.size());
    submeshes.push_back(submeshes[static_cast<std::size_t>(p.submesh_index)]);
    p.submesh_index = new_idx;
    return new_idx;
}

formats::PosTrack* EditableTrackDocument::find_pos_track(i32 placement_index) noexcept {
    for (auto& tr : pos_tracks) {
        if (static_cast<i32>(tr.object_index) == placement_index) return &tr;
    }
    return nullptr;
}

const formats::PosTrack* EditableTrackDocument::find_pos_track(i32 placement_index) const noexcept {
    for (const auto& tr : pos_tracks) {
        if (static_cast<i32>(tr.object_index) == placement_index) return &tr;
    }
    return nullptr;
}

} // namespace rd::mod_tools
