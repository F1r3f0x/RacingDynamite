#include <rd/mod_tools/spline_track_model.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>

namespace rd::mod_tools {
namespace {

constexpr f64 kPi = 3.14159265358979323846;

} // namespace

SplineTrackProject make_oval_template(i32 base_track) {
    SplineTrackProject p{};
    p.id = "oval_template";
    p.display_name = "Speedway Oval";
    p.base_track = std::clamp(base_track, 0, 6);
    p.target_chunk_length = 340.0;
    p.wall_height = 85.0;

    // 16-point rounded rectangle oval, centered at (0, 0, 0)
    constexpr int N = 16;
    constexpr f64 rx = 2600.0;
    constexpr f64 rz = 1600.0;
    for (int i = 0; i < N; ++i) {
        const f64 t = (2.0 * kPi * i) / N;
        SplineControlPoint cp{};
        cp.pos = {std::cos(t) * rx, 0.0, std::sin(t) * rz};
        cp.half_width = 240.0;
        cp.banking_deg = (std::abs(std::cos(t)) > 0.65) ? 6.0 : 0.0;
        cp.surface_material = 0;
        p.mainline.push_back(cp);
    }
    return p;
}

SplineTrackProject make_figure8_overpass_template(i32 base_track) {
    SplineTrackProject p{};
    p.id = "figure8_overpass";
    p.display_name = "Figure-8 Overpass";
    p.base_track = std::clamp(base_track, 0, 6);
    p.target_chunk_length = 340.0;
    p.wall_height = 80.0;

    // Lissajous figure-8 with clear 420-unit overpass separation so 2x Y weight
    // prevents greedy road-sequence cross-linking.
    constexpr int N = 24;
    for (int i = 0; i < N; ++i) {
        const f64 t = (2.0 * kPi * i) / N;
        const f64 x = std::sin(t) * 3200.0;
        const f64 z = std::sin(2.0 * t) * 1900.0;
        const f64 y = (std::cos(t) * 0.5 + 0.5) * 420.0;
        SplineControlPoint cp{};
        cp.pos = {x, y, z};
        cp.half_width = 230.0;
        cp.surface_material = (y > 260.0) ? 10u : 0u; // raised bridge surface at crossing
        p.mainline.push_back(cp);
    }
    return p;
}

SplineTrackProject make_forked_circuit_template(i32 base_track) {
    SplineTrackProject p = make_oval_template(base_track);
    p.id = "forked_circuit";
    p.display_name = "Circuit with Shortcut";

    // Add a clean inner shortcut across the middle of the oval.
    SplineFork fork{};
    fork.name = "Inner Shortcut";
    fork.start_node = 3;
    fork.end_node = 11;
    fork.is_jump = false;
    const auto& a = p.mainline[fork.start_node].pos;
    const auto& b = p.mainline[fork.end_node].pos;
    for (int k = 1; k <= 3; ++k) {
        const f64 f = static_cast<f64>(k) / 4.0;
        SplineControlPoint cp{};
        cp.pos = {a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f,
                  a[2] + (b[2] - a[2]) * f - 250.0 * std::sin(f * kPi)};
        cp.half_width = 180.0;
        cp.surface_material = 1;
        fork.control_points.push_back(cp);
    }
    p.forks.push_back(std::move(fork));
    return p;
}

std::string serialize_spline_project_json(const SplineTrackProject& proj) {
    auto pt_to_json = [](const SplineControlPoint& cp) {
        return nlohmann::ordered_json{
            {"pos", {cp.pos[0], cp.pos[1], cp.pos[2]}},
            {"half_width", cp.half_width},
            {"banking_deg", cp.banking_deg},
            {"surface_material", cp.surface_material},
            {"texture_page", cp.texture_page},
            {"uv_v_scale", cp.uv_v_scale},
            {"cam_height", cp.cam_height},
            {"hud_sign", cp.hud_sign},
            {"left_skirt", cp.left_skirt},
            {"right_skirt", cp.right_skirt},
        };
    };

    nlohmann::ordered_json doc;
    doc["schema_version"] = proj.schema_version;
    doc["id"] = proj.id;
    doc["display_name"] = proj.display_name;
    doc["base_track"] = proj.base_track;
    doc["target_chunk_length"] = proj.target_chunk_length;
    doc["wall_height"] = proj.wall_height;
    auto& ml = doc["mainline"] = nlohmann::ordered_json::array();
    for (const auto& cp : proj.mainline) ml.push_back(pt_to_json(cp));
    auto& forks = doc["forks"] = nlohmann::ordered_json::array();
    for (const auto& fk : proj.forks) {
        auto cps = nlohmann::ordered_json::array();
        for (const auto& cp : fk.control_points) cps.push_back(pt_to_json(cp));
        forks.push_back({
            {"name", fk.name},
            {"start_node", fk.start_node},
            {"end_node", fk.end_node},
            {"is_jump", fk.is_jump},
            {"control_points", std::move(cps)},
        });
    }
    auto& props = doc["props"] = nlohmann::ordered_json::array();
    for (const auto& pr : proj.props) {
        auto kfs = nlohmann::ordered_json::array();
        for (const auto& kf : pr.keyframes) {
            kfs.push_back({kf.pos_x, kf.pos_y, kf.pos_z, kf.rot_x, kf.rot_y, kf.rot_z});
        }
        props.push_back({
            {"source_submesh_index", pr.source_submesh_index},
            {"archetype_id", pr.archetype_id},
            {"pos", {pr.pos[0], pr.pos[1], pr.pos[2]}},
            {"keyframes", std::move(kfs)},
        });
    }
    return doc.dump(2) + "\n";
}

bool deserialize_spline_project_json(const std::string& json_text, SplineTrackProject& out,
                                     std::string* error) {
    try {
        const auto doc = nlohmann::json::parse(json_text);
        if (!doc.is_object()) {
            if (error) *error = "spline.json must be an object";
            return false;
        }
        auto parse_pt = [](const nlohmann::json& j) {
            SplineControlPoint cp{};
            if (j.contains("pos") && j["pos"].is_array() && j["pos"].size() == 3) {
                cp.pos = {j["pos"][0].get<f64>(), j["pos"][1].get<f64>(), j["pos"][2].get<f64>()};
            }
            cp.half_width = j.value("half_width", 220.0);
            cp.banking_deg = j.value("banking_deg", 0.0);
            cp.surface_material = j.value("surface_material", 0u);
            cp.texture_page = j.value("texture_page", 0u);
            cp.uv_v_scale = j.value("uv_v_scale", 1.0f);
            cp.cam_height = j.value("cam_height", 0);
            cp.hud_sign = j.value("hud_sign", 0);
            cp.left_skirt = j.value("left_skirt", 140.0);
            cp.right_skirt = j.value("right_skirt", 140.0);
            return cp;
        };

        SplineTrackProject p{};
        p.schema_version = doc.value("schema_version", 1);
        p.id = doc.value("id", "custom_spline");
        p.display_name = doc.value("display_name", p.id);
        p.base_track = std::clamp(doc.value("base_track", 0), 0, 6);
        p.target_chunk_length = std::clamp(doc.value("target_chunk_length", 320.0), 120.0, 900.0);
        p.wall_height = std::clamp(doc.value("wall_height", 90.0), 20.0, 300.0);
        if (doc.contains("mainline") && doc["mainline"].is_array()) {
            for (const auto& j : doc["mainline"]) p.mainline.push_back(parse_pt(j));
        }
        if (doc.contains("forks") && doc["forks"].is_array()) {
            for (const auto& j : doc["forks"]) {
                SplineFork fk{};
                fk.name = j.value("name", "Shortcut");
                fk.start_node = j.value("start_node", std::size_t(0));
                fk.end_node = j.value("end_node", std::size_t(0));
                fk.is_jump = j.value("is_jump", false);
                if (j.contains("control_points") && j["control_points"].is_array()) {
                    for (const auto& cj : j["control_points"]) {
                        fk.control_points.push_back(parse_pt(cj));
                    }
                }
                p.forks.push_back(std::move(fk));
            }
        }
        if (doc.contains("props") && doc["props"].is_array()) {
            for (const auto& j : doc["props"]) {
                SplinePropPlacement pr{};
                pr.source_submesh_index = j.value("source_submesh_index", 0);
                pr.archetype_id = j.value("archetype_id", 200);
                if (j.contains("pos") && j["pos"].is_array() && j["pos"].size() == 3) {
                    pr.pos = {j["pos"][0].get<f64>(), j["pos"][1].get<f64>(),
                              j["pos"][2].get<f64>()};
                }
                if (j.contains("keyframes") && j["keyframes"].is_array()) {
                    for (const auto& kj : j["keyframes"]) {
                        if (kj.is_array() && kj.size() == 6) {
                            pr.keyframes.push_back({kj[0].get<i32>(), kj[1].get<i32>(),
                                                    kj[2].get<i32>(), kj[3].get<i32>(),
                                                    kj[4].get<i32>(), kj[5].get<i32>()});
                        }
                    }
                }
                p.props.push_back(std::move(pr));
            }
        }
        out = std::move(p);
        return true;
    } catch (const nlohmann::json::exception& e) {
        if (error) *error = std::string("Invalid spline.json: ") + e.what();
        return false;
    }
}

} // namespace rd::mod_tools
