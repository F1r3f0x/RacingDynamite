#ifndef RD_MOD_TOOLS_SRF_BUILDER_HPP
#define RD_MOD_TOOLS_SRF_BUILDER_HPP

#include <rd/core/formats/track_formats.hpp>
#include <rd/core/types.hpp>

#include <span>

namespace rd::mod_tools {

// Fast O(triangles) .SRF builder matching Menu_BuildSpatialGrid / Menu_PopulateSpatialGridCell
// semantics. Input MUST be the recentered .PLC and .MSH produced by TrackData::build_road_sequence().
bool build_srf_grid(const formats::PlcFile& recentered_plc, std::span<const u8> recentered_msh,
                    formats::SrfFile& out);

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_SRF_BUILDER_HPP
