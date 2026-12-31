#ifndef RD_MOD_TOOLS_SPLINE_EDITOR_UI_HPP
#define RD_MOD_TOOLS_SPLINE_EDITOR_UI_HPP

#include <rd/mod_tools/editor_help.hpp>
#include <rd/mod_tools/editor_overlay_renderer.hpp>
#include <rd/mod_tools/spline_track_model.hpp>

#include <array>
#include <string>

namespace rd::mod_tools {

struct SplineEditorActions {
    bool request_recompile = false;
    bool request_bake_editable = false;
    bool request_save = false;
    bool request_playtest = false;
    i32 request_template = -1; // 0 oval, 1 figure8, 2 forked
};

class SplineEditorUi {
  public:
    i32 selected_node = 0;
    bool show_handles = true;

    void draw_overlays(EditorOverlayRenderer& overlays, const SplineTrackProject& proj) const;
    SplineEditorActions draw_panel(SplineTrackProject& proj, const std::string& last_status,
                                   const std::array<f64, 3>* cursor_unshifted = nullptr,
                                   EditorHelpState* help = nullptr);
};

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_SPLINE_EDITOR_UI_HPP
