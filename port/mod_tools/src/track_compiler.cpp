#include <rd/mod_tools/track_compiler.hpp>

#include <rd/core/context.hpp>
#include <rd/core/formats/track_formats.hpp>
#include <rd/mod_tools/srf_builder.hpp>
#include <rd/mod_tools/track_serializers.hpp>

#include <chrono>

namespace rd::mod_tools {

bool compile_editable_track(const EditableTrackDocument& doc, CompiledTrackBundle& out_bundle,
                            TrackStats& out_stats, std::string* error) {
    out_bundle = CompiledTrackBundle{};
    out_stats = TrackStats{};

    if (doc.manifest.base_track < 0 || doc.manifest.base_track >= 7) {
        if (error) *error = "Invalid base track index";
        return false;
    }
    if (doc.placements.empty()) {
        if (error) *error = "Track has no .PLC placements";
        return false;
    }

    out_bundle.base_track = doc.manifest.base_track;
    out_bundle.base_name =
        std::string(kRetailTrackBaseNames[static_cast<std::size_t>(doc.manifest.base_track)]);

    // 1. Serialize canonical un-recentered .MSH, .PLC, .TRI, .POS
    // Compact unreferenced submeshes without mutating doc so undo/redo indices stay intact.
    std::vector<formats::MshSubmesh> used_submeshes;
    used_submeshes.reserve(doc.submeshes.size());
    std::vector<i32> sm_remap(doc.submeshes.size(), -1);
    EditableTrackDocument compact_doc = doc;
    for (auto& p : compact_doc.placements) {
        if (p.submesh_index >= 0 &&
            static_cast<std::size_t>(p.submesh_index) < doc.submeshes.size()) {
            i32& mapped = sm_remap[static_cast<std::size_t>(p.submesh_index)];
            if (mapped < 0) {
                mapped = static_cast<i32>(used_submeshes.size());
                used_submeshes.push_back(doc.submeshes[static_cast<std::size_t>(p.submesh_index)]);
            }
            p.submesh_index = mapped;
        }
    }
    std::vector<i32> offsets;
    out_bundle.msh_bytes = save_msh_file(used_submeshes, offsets);
    out_bundle.plc_bytes = save_plc_file(compact_doc, offsets);
    auto tri_chunks = doc.tri_chunks;
    tri_chunks.resize(doc.placements.size());
    out_bundle.tri_bytes = save_tri_file(tri_chunks);
    out_bundle.pos_bytes =
        save_pos_file(static_cast<u32>(doc.placements.size()), doc.pos_tracks);

    // 2. Build scratch TrackData and run exact core recentering + road sequencing + splines
    EngineContext scratch{};
    auto& trk = scratch.world.track;
    trk.index = doc.manifest.base_track;
    trk.name = kRetailTrackBaseNames[static_cast<std::size_t>(doc.manifest.base_track)];
    if (!formats::load_plc_file(out_bundle.plc_bytes, trk.placements)) {
        if (error) *error = "Compiled .PLC failed reload";
        return false;
    }
    trk.attributes = formats::unpack_plc_segments(trk.placements);
    trk.meshes = out_bundle.msh_bytes;
    if (!formats::load_tri_file(out_bundle.tri_bytes, trk.road)) {
        if (error) *error = "Compiled .TRI failed reload";
        return false;
    }
    if (!formats::load_pos_file(out_bundle.pos_bytes, trk.placements.object_count,
                                trk.animations)) {
        if (error) *error = "Compiled .POS failed reload";
        return false;
    }

    if (!trk.build_road_sequence()) {
        if (error) *error = "TrackData::build_road_sequence() failed (check tag 0/1/road chaining)";
        out_stats = analyze_track(scratch);
        return false;
    }
    if (!trk.build_splines()) {
        // Non-fatal for saving, but record warning via diagnostics
        out_stats = analyze_track(scratch);
        out_stats.warnings.push_back(
            {WarningSeverity::warning, -1, "TrackData::build_splines() failed for current .TRI data"});
    }

    // 3. Build fast O(triangles) .SRF from the RECENTERED geometry
    const auto t0 = std::chrono::steady_clock::now();
    if (!build_srf_grid(trk.placements, trk.meshes, trk.surface)) {
        if (error) *error = "build_srf_grid() failed";
        return false;
    }
    const auto t1 = std::chrono::steady_clock::now();
    out_bundle.srf_build_ms =
        std::chrono::duration<double, std::milli>(t1 - t0).count();

    out_bundle.srf_bytes = formats::save_srf_file(trk.surface);
    if (out_bundle.srf_bytes.empty()) {
        if (error) *error = "save_srf_file() failed";
        return false;
    }

    out_stats = analyze_track(scratch);
    return true;
}

} // namespace rd::mod_tools
