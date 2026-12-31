#include <rd/mod_tools/spline_editor_ui.hpp>

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace rd::mod_tools {
namespace {

constexpr f64 kWorldOffset = 25600.0;

constexpr const char* kThemeNames[7] = {
    "0: CANADA", "1: USA", "2: CARIB", "3: BRAZIL", "4: AUSTRIA", "5: ICELAND", "6: JAPAN",
};

} // namespace

void SplineEditorUi::draw_overlays(EditorOverlayRenderer& overlays,
                                   const SplineTrackProject& proj) const {
    if (!show_handles || proj.mainline.empty()) return;
    const std::size_t n = proj.mainline.size();
    for (std::size_t i = 0; i < n; ++i) {
        const auto& a = proj.mainline[i].pos;
        const auto& b = proj.mainline[(i + 1) % n].pos;
        const std::array<f64, 3> wa{a[0] + kWorldOffset, a[1] + 55.0, a[2] + kWorldOffset};
        const std::array<f64, 3> wb{b[0] + kWorldOffset, b[1] + 55.0, b[2] + kWorldOffset};
        overlays.add_line(wa, wb, {0.20f, 1.00f, 0.72f, 0.95f});
        const bool is_sel = (static_cast<i32>(i) == selected_node);
        overlays.add_cross(wa, is_sel ? 95.0 : 52.0,
                           is_sel ? std::array<f32, 4>{1.0f, 0.92f, 0.15f, 1.0f}
                                  : std::array<f32, 4>{0.20f, 0.95f, 1.0f, 0.95f});
    }
    for (const auto& fk : proj.forks) {
        if (fk.start_node >= n || fk.end_node >= n) continue;
        std::array<f64, 3> prev = {
            proj.mainline[fk.start_node].pos[0] + kWorldOffset,
            proj.mainline[fk.start_node].pos[1] + 65.0,
            proj.mainline[fk.start_node].pos[2] + kWorldOffset,
        };
        for (const auto& cp : fk.control_points) {
            const std::array<f64, 3> cur{cp.pos[0] + kWorldOffset, cp.pos[1] + 65.0,
                                         cp.pos[2] + kWorldOffset};
            overlays.add_line(prev, cur, {1.0f, 0.35f, 0.92f, 0.95f});
            overlays.add_cross(cur, 45.0, {1.0f, 0.35f, 0.92f, 0.95f});
            prev = cur;
        }
        const std::array<f64, 3> end{
            proj.mainline[fk.end_node].pos[0] + kWorldOffset,
            proj.mainline[fk.end_node].pos[1] + 65.0,
            proj.mainline[fk.end_node].pos[2] + kWorldOffset,
        };
        overlays.add_line(prev, end, {1.0f, 0.35f, 0.92f, 0.95f});
    }
}

SplineEditorActions SplineEditorUi::draw_panel(SplineTrackProject& proj,
                                               const std::string& last_status,
                                               const std::array<f64, 3>* cursor_unshifted,
                                               EditorHelpState* help) {
    SplineEditorActions act{};
    auto tip = [&](const char* title, const char* desc, const char* sc = nullptr,
                   HelpTopic topic = HelpTopic::spline_creator) {
        if (help) attach_item_help(*help, title, desc, sc, topic);
    };
    ImGui::SeparatorText("Spline Track Creator");

    if (ImGui::Button("Oval Template")) act.request_template = 0;
    tip("Oval Template", "Start a new smooth oval circuit using the selected retail theme.");
    ImGui::SameLine();
    if (ImGui::Button("Figure-8")) act.request_template = 1;
    tip("Figure-8 Template", "Start a new figure-8 circuit with an elevated overpass.");
    ImGui::SameLine();
    if (ImGui::Button("Forked")) act.request_template = 2;
    tip("Forked Circuit Template", "Start a new circuit with a split shortcut branch.");

    char id_buf[96]{};
    char name_buf[96]{};
    std::snprintf(id_buf, sizeof(id_buf), "%s", proj.id.c_str());
    std::snprintf(name_buf, sizeof(name_buf), "%s", proj.display_name.c_str());
    if (ImGui::InputText("Track ID", id_buf, sizeof(id_buf))) proj.id = id_buf;
    if (ImGui::InputText("Display Name", name_buf, sizeof(name_buf))) proj.display_name = name_buf;

    i32 theme = std::clamp(proj.base_track, 0, 6);
    if (ImGui::Combo("Retail Theme", &theme, kThemeNames, 7)) {
        proj.base_track = theme;
        act.request_recompile = true;
    }

    float chunk_len = static_cast<float>(proj.target_chunk_length);
    if (ImGui::SliderFloat("Chunk Length", &chunk_len, 160.0f, 700.0f)) {
        proj.target_chunk_length = chunk_len;
        act.request_recompile = true;
    }
    tip("Target Chunk Length", "Length of each generated road segment. Increase on large loops to stay <= 440 chunks.");
    float wall_h = static_cast<float>(proj.wall_height);
    if (ImGui::SliderFloat("Wall Height", &wall_h, 30.0f, 220.0f)) {
        proj.wall_height = wall_h;
        act.request_recompile = true;
    }
    tip("Wall Height", "Height of the generated roadside barriers along the spline.");
    ImGui::Checkbox("Show Spline Handles", &show_handles);

    ImGui::SeparatorText("Mainline Control Points");
    if (proj.mainline.empty()) return act;
    selected_node = std::clamp(selected_node, 0, static_cast<i32>(proj.mainline.size()) - 1);

    if (ImGui::Button("Insert After")) {
        const std::size_t idx = static_cast<std::size_t>(selected_node);
        const std::size_t nxt = (idx + 1) % proj.mainline.size();
        SplineControlPoint mid = proj.mainline[idx];
        for (int a = 0; a < 3; ++a) {
            mid.pos[a] = 0.5 * (proj.mainline[idx].pos[a] + proj.mainline[nxt].pos[a]);
        }
        proj.mainline.insert(proj.mainline.begin() + static_cast<std::ptrdiff_t>(idx + 1), mid);
        for (auto& fk : proj.forks) {
            if (fk.start_node > idx) ++fk.start_node;
            if (fk.end_node > idx) ++fk.end_node;
        }
        selected_node = static_cast<i32>(idx + 1);
        act.request_recompile = true;
    }
    tip("Insert Node After", "Insert a new spline control point halfway between the selected node and the next node.");
    ImGui::SameLine();
    if (ImGui::Button("Delete Node") && proj.mainline.size() > 4) {
        const std::size_t del = static_cast<std::size_t>(selected_node);
        proj.mainline.erase(proj.mainline.begin() + selected_node);
        const std::size_t new_n = proj.mainline.size();
        std::erase_if(proj.forks, [&](SplineFork& fk) {
            if (fk.start_node > del) --fk.start_node;
            else if (fk.start_node >= new_n) fk.start_node = new_n - 1;
            if (fk.end_node > del) --fk.end_node;
            else if (fk.end_node >= new_n) fk.end_node = new_n - 1;
            return fk.start_node == fk.end_node;
        });
        selected_node = std::clamp(selected_node, 0, static_cast<i32>(new_n) - 1);
        act.request_recompile = true;
    }
    tip("Delete Node", "Remove the selected spline control point (minimum 4 nodes required).");
    ImGui::BeginDisabled(!cursor_unshifted);
    if (ImGui::Button("Insert at 3D Cursor") && cursor_unshifted) {
        const std::size_t idx = static_cast<std::size_t>(selected_node);
        SplineControlPoint inserted = proj.mainline[idx];
        inserted.pos = *cursor_unshifted;
        proj.mainline.insert(proj.mainline.begin() + static_cast<std::ptrdiff_t>(idx + 1),
                             inserted);
        for (auto& fk : proj.forks) {
            if (fk.start_node > idx) ++fk.start_node;
            if (fk.end_node > idx) ++fk.end_node;
        }
        selected_node = static_cast<i32>(idx + 1);
        act.request_recompile = true;
    }
    tip("Insert Node at 3D Cursor", "Insert a new mainline spline node at the MMB 3D Crosshair position.", nullptr, HelpTopic::cursor_3d);
    ImGui::SameLine();
    if (ImGui::Button("Move Node to 3D Cursor") && cursor_unshifted) {
        proj.mainline[static_cast<std::size_t>(selected_node)].pos = *cursor_unshifted;
        act.request_recompile = true;
    }
    tip("Move Node to 3D Cursor", "Move the selected spline control point to the MMB 3D Crosshair position.", nullptr, HelpTopic::cursor_3d);
    ImGui::EndDisabled();

    ImGui::SliderInt("Node Index", &selected_node, 0,
                     static_cast<int>(proj.mainline.size()) - 1);
    auto& cp = proj.mainline[static_cast<std::size_t>(selected_node)];
    float pos[3] = {static_cast<float>(cp.pos[0]), static_cast<float>(cp.pos[1]),
                    static_cast<float>(cp.pos[2])};
    if (ImGui::DragFloat3("Position (X,Y,Z)", pos, 16.0f)) {
        cp.pos = {pos[0], pos[1], pos[2]};
        act.request_recompile = true;
    }
    float hw = static_cast<float>(cp.half_width);
    if (ImGui::SliderFloat("Half Width", &hw, 110.0f, 520.0f)) {
        cp.half_width = hw;
        act.request_recompile = true;
    }
    float bank = static_cast<float>(cp.banking_deg);
    if (ImGui::SliderFloat("Banking (deg)", &bank, -25.0f, 25.0f)) {
        cp.banking_deg = bank;
        act.request_recompile = true;
    }
    int mat = static_cast<int>(cp.surface_material);
    if (ImGui::InputInt("Surface Mat", &mat)) {
        cp.surface_material = static_cast<u32>(std::clamp(mat, 0, 120));
        act.request_recompile = true;
    }
    int tex = static_cast<int>(cp.texture_page);
    if (ImGui::SliderInt("Texture Page", &tex, 0, 7)) {
        cp.texture_page = static_cast<u32>(tex);
        act.request_recompile = true;
    }
    if (ImGui::SliderInt("Cam Height", &cp.cam_height, 0, 20)) act.request_recompile = true;
    if (ImGui::SliderInt("HUD Sign", &cp.hud_sign, 0, 32)) act.request_recompile = true;

    ImGui::SeparatorText("Shortcuts / Forks");
    if (ImGui::Button("Add Shortcut")) {
        SplineFork fk{};
        fk.start_node = static_cast<std::size_t>(selected_node);
        fk.end_node = (fk.start_node + proj.mainline.size() / 2) % proj.mainline.size();
        const auto& a = proj.mainline[fk.start_node].pos;
        const auto& b = proj.mainline[fk.end_node].pos;
        SplineControlPoint mid{};
        mid.pos = {(a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5, (a[2] + b[2]) * 0.5};
        mid.half_width = 180.0;
        mid.surface_material = 1;
        fk.control_points.push_back(mid);
        proj.forks.push_back(std::move(fk));
        act.request_recompile = true;
    }
    tip("Add Shortcut", "Create an alternate shortcut branch from the selected node across the loop.");
    ImGui::SameLine();
    ImGui::BeginDisabled(!cursor_unshifted);
    if (ImGui::Button("Add Shortcut via 3D Cursor") && cursor_unshifted) {
        SplineFork fk{};
        fk.start_node = static_cast<std::size_t>(selected_node);
        fk.end_node = (fk.start_node + proj.mainline.size() / 2) % proj.mainline.size();
        SplineControlPoint mid{};
        mid.pos = *cursor_unshifted;
        mid.half_width = 180.0;
        mid.surface_material = 1;
        fk.control_points.push_back(mid);
        proj.forks.push_back(std::move(fk));
        act.request_recompile = true;
    }
    tip("Add Shortcut via 3D Cursor", "Create a shortcut branch whose midpoint passes through the MMB 3D Crosshair.", nullptr, HelpTopic::cursor_3d);
    ImGui::EndDisabled();
    for (std::size_t fi = 0; fi < proj.forks.size(); ++fi) {
        ImGui::PushID(static_cast<int>(fi));
        auto& fk = proj.forks[fi];
        ImGui::Text("%s (%zu -> %zu)", fk.name.c_str(), fk.start_node, fk.end_node);
        ImGui::SameLine();
        if (ImGui::SmallButton("Remove")) {
            proj.forks.erase(proj.forks.begin() + static_cast<std::ptrdiff_t>(fi));
            act.request_recompile = true;
            ImGui::PopID();
            break;
        }
        ImGui::PopID();
    }

    ImGui::SeparatorText("Spline Props");
    ImGui::TextDisabled("Click any prop in Prop Palette to place at 3D Cursor.");
    for (std::size_t pi = 0; pi < proj.props.size(); ++pi) {
        ImGui::PushID(static_cast<int>(10000 + pi));
        const auto& sp = proj.props[pi];
        ImGui::Text("#%zu tag=%d (%.0f, %.0f, %.0f)", pi, sp.archetype_id, sp.pos[0], sp.pos[1],
                    sp.pos[2]);
        ImGui::SameLine();
        if (ImGui::SmallButton("Remove")) {
            proj.props.erase(proj.props.begin() + static_cast<std::ptrdiff_t>(pi));
            act.request_recompile = true;
            ImGui::PopID();
            break;
        }
        ImGui::PopID();
    }

    ImGui::Separator();
    if (ImGui::Button("Recompile")) act.request_recompile = true;
    tip("Recompile Spline", "Rebuild .PLC/.MSH/.SRF/.TRI/.POS from the current spline control points.");
    ImGui::SameLine();
    if (ImGui::Button("Save Overlay")) act.request_save = true;
    tip("Save Overlay", "Save spline.json and compiled track files to <profile>/tracks/<id>/.", "Ctrl+S", HelpTopic::save_export);
    ImGui::SameLine();
    if (ImGui::Button("Playtest (F5)")) act.request_playtest = true;
    tip("Playtest Spline", "Drive this spline track immediately inside the viewport.", "F5", HelpTopic::playtest);
    if (ImGui::Button("Bake to Retail-Style Editable Track")) act.request_bake_editable = true;
    tip("Bake to Editable Track", "Convert this parametric spline into a regular editable track so you can paint triangles and sculpt individual vertices.");

    if (!last_status.empty()) {
        ImGui::TextWrapped("%s", last_status.c_str());
    }
    return act;
}

} // namespace rd::mod_tools
