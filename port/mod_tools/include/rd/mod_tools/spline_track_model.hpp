#ifndef RD_MOD_TOOLS_SPLINE_TRACK_MODEL_HPP
#define RD_MOD_TOOLS_SPLINE_TRACK_MODEL_HPP

#include <rd/core/formats/track_formats.hpp>
#include <rd/core/types.hpp>

#include <array>
#include <string>
#include <vector>

namespace rd::mod_tools {

struct SplineControlPoint {
    std::array<f64, 3> pos{0.0, 0.0, 0.0}; // unshifted world coordinates (x, y_up, z)
    f64 half_width = 220.0;
    f64 banking_deg = 0.0;
    u32 surface_material = 0; // 0 = asphalt
    u32 texture_page = 0;
    f32 uv_v_scale = 1.0f;
    i32 cam_height = 0;
    i32 hud_sign = 0;
    f64 left_skirt = 140.0;
    f64 right_skirt = 140.0;
};

struct SplineFork {
    std::string name = "Shortcut";
    std::size_t start_node = 0;
    std::size_t end_node = 2;
    bool is_jump = false;
    std::vector<SplineControlPoint> control_points;
};

struct SplinePropPlacement {
    i32 source_submesh_index = 0; // index into base retail track submeshes
    i32 archetype_id = 200;
    std::array<f64, 3> pos{0.0, 0.0, 0.0};
    std::vector<formats::PosKeyframe> keyframes;
};

struct SplineTrackProject {
    int schema_version = 1;
    std::string id = "custom_spline";
    std::string display_name = "Custom Spline Track";
    i32 base_track = 0; // 0..6 retail theme
    f64 target_chunk_length = 320.0;
    f64 wall_height = 90.0;
    std::vector<SplineControlPoint> mainline;
    std::vector<SplineFork> forks;
    std::vector<SplinePropPlacement> props;
};

SplineTrackProject make_oval_template(i32 base_track = 0);
SplineTrackProject make_figure8_overpass_template(i32 base_track = 0);
SplineTrackProject make_forked_circuit_template(i32 base_track = 0);

std::string serialize_spline_project_json(const SplineTrackProject& proj);
bool deserialize_spline_project_json(const std::string& json_text, SplineTrackProject& out,
                                     std::string* error = nullptr);

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_SPLINE_TRACK_MODEL_HPP
