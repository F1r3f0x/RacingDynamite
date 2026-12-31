#ifndef RD_MOD_TOOLS_SPLINE_TRACK_COMPILER_HPP
#define RD_MOD_TOOLS_SPLINE_TRACK_COMPILER_HPP

#include <rd/mod_tools/editable_track.hpp>
#include <rd/mod_tools/spline_track_model.hpp>
#include <rd/mod_tools/track_compiler.hpp>
#include <rd/mod_tools/track_diagnostics.hpp>

#include <string>

namespace rd::mod_tools {

// Converts a parametric SplineTrackProject into an EditableTrackDocument with
// bit-identical shared seam vertices between adjacent chunks (gap = 0 < 16 u).
bool build_document_from_spline(const SplineTrackProject& project,
                                EditableTrackDocument& out_doc,
                                const EditableTrackDocument* theme_props_source = nullptr,
                                std::string* error = nullptr);

bool compile_spline_project(const SplineTrackProject& project,
                            EditableTrackDocument& out_doc,
                            CompiledTrackBundle& out_bundle,
                            TrackStats& out_stats,
                            const EditableTrackDocument* theme_props_source = nullptr,
                            std::string* error = nullptr);

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_SPLINE_TRACK_COMPILER_HPP
