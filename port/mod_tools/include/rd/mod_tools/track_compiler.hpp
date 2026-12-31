#ifndef RD_MOD_TOOLS_TRACK_COMPILER_HPP
#define RD_MOD_TOOLS_TRACK_COMPILER_HPP

#include <rd/core/types.hpp>
#include <rd/mod_tools/editable_track.hpp>
#include <rd/mod_tools/track_diagnostics.hpp>

#include <string>
#include <vector>

namespace rd::mod_tools {

struct CompiledTrackBundle {
    i32 base_track = 0;
    std::string base_name;
    std::vector<u8> plc_bytes;
    std::vector<u8> msh_bytes;
    std::vector<u8> srf_bytes;
    std::vector<u8> tri_bytes;
    std::vector<u8> pos_bytes;
    double srf_build_ms = 0.0;
};

bool compile_editable_track(const EditableTrackDocument& doc, CompiledTrackBundle& out_bundle,
                            TrackStats& out_stats, std::string* error = nullptr);

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_TRACK_COMPILER_HPP
