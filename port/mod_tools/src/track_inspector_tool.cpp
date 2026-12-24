#include <rd/mod_tools/track_inspector_tool.hpp>

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <string>

namespace rd::mod_tools {
namespace {

constexpr const char* kTrackNames[7] = {
    "0: CANADA (Moose Jaw Falls)",
    "1: USA (Redneck Raceway)",
    "2: CARIB (Cape Disaster)",
    "3: BRAZIL (Lost Ruins)",
    "4: AUSTRIA (Yodel Peaks)",
    "5: ICELAND (Snake Island)",
    "6: JAPAN (Tokyo Bullet)",
};

bool icontains(std::string_view hay, std::string_view needle) {
    if (needle.empty()) return true;
    if (needle.size() > hay.size()) return false;
    for (std::size_t i = 0; i + needle.size() <= hay.size(); ++i) {
        bool ok = true;
        for (std::size_t j = 0; j < needle.size(); ++j) {
            if (std::tolower(static_cast<unsigned char>(hay[i + j])) !=
                std::tolower(static_cast<unsigned char>(needle[j]))) {
                ok = false;
                break;
            }
        }
        if (ok) return true;
    }
    return false;
}

} // namespace

void TrackSceneInspectorTool::on_track_loaded(const EngineContext& ctx, const TrackStats& stats) {
    (void)ctx;
    (void)stats;
    filter_dirty_ = true;
}

void TrackSceneInspectorTool::rebuild_plc_filter(const EngineContext& ctx) {
    filtered_indices_.clear();
    const auto& objs = ctx.world.track.placements.objects;
    const auto& attrs = ctx.world.track.attributes;
    const std::string_view q(filter_buf_.data());
    filtered_indices_.reserve(objs.size());
    char buf[96];
    for (std::size_t i = 0; i < objs.size(); ++i) {
        if (q.empty()) {
            filtered_indices_.push_back(static_cast<i32>(i));
            continue;
        }
        const i32 arch = (i < attrs.size()) ? attrs[i].archetype_id : -1;
        std::snprintf(buf, sizeof(buf), "%zu type=%d arch=%d off=%d", i, objs[i].model_type, arch,
                      objs[i].submesh_offset);
        if (icontains(buf, q)) {
            filtered_indices_.push_back(static_cast<i32>(i));
        }
    }
    filter_dirty_ = false;
}

void TrackSceneInspectorTool::draw_viewport_window(ModToolContext& ctx) {
    ImGui::Begin("Scene Viewport");

    if (ctx.requested_track && ctx.engine_ctx) {
        i32 cur = std::clamp<i32>(ctx.engine_ctx->world.track.index, 0, 6);
        ImGui::SetNextItemWidth(230.0f);
        if (ImGui::Combo("##track", &cur, kTrackNames, 7)) {
            *ctx.requested_track = cur;
        }
        ImGui::SameLine();
    }
    if (ctx.classic_preview) {
        ImGui::Checkbox("Original 320x200 (F1)", ctx.classic_preview);
        ImGui::SameLine();
    }
    if (ctx.show_hud) {
        ImGui::Checkbox("HUD", ctx.show_hud);
        ImGui::SameLine();
    }
    if (ctx.config) {
        bool hor_plus = (ctx.config->aspect_mode == enhanced::AspectMode::hor_plus);
        if (ImGui::Checkbox("Hor+", &hor_plus)) {
            ctx.config->aspect_mode =
                hor_plus ? enhanced::AspectMode::hor_plus : enhanced::AspectMode::aspect_4_3;
        }
        ImGui::SameLine();
    }
    if (ctx.camera) {
        ImGui::Checkbox("Free-Fly", &ctx.camera->enabled);
        ImGui::SameLine();
        if (ImGui::Button("Sync Cam") && ctx.engine_ctx && !ctx.engine_ctx->world.cameras.empty()) {
            gfx::LisaCamera race_cam = ctx.engine_ctx->lisa.camera;
            ctx.engine_ctx->world.set_race_view(race_cam, 0);
            ctx.camera->sync_from_camera(race_cam);
        }
        ImGui::SameLine();
    }
    if (ctx.sim_paused) {
        if (ImGui::Button(*ctx.sim_paused ? "Resume" : "Pause")) {
            *ctx.sim_paused = !*ctx.sim_paused;
        }
        ImGui::SameLine();
        if (ctx.step_one_tick && ImGui::Button("Step")) {
            *ctx.sim_paused = true;
            *ctx.step_one_tick = true;
        }
    }

    ImGui::Separator();

    const ImVec2 avail = ImGui::GetContentRegionAvail();
    if (ctx.desired_vp_w && ctx.desired_vp_h && avail.x >= 64.0f && avail.y >= 64.0f) {
        *ctx.desired_vp_w = static_cast<i32>(avail.x);
        *ctx.desired_vp_h = static_cast<i32>(avail.y);
    }

    if (ctx.viewport && ctx.viewport->valid() && avail.x > 1.0f && avail.y > 1.0f) {
        const ImTextureID tid = static_cast<ImTextureID>(
            static_cast<std::uintptr_t>(ctx.viewport->color_texture()));
        ImGui::Image(tid, avail, ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
    } else {
        ImGui::TextDisabled("Viewport initializing...");
    }

    const bool hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
    const bool focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows);
    if (ctx.viewport_hovered) *ctx.viewport_hovered = hovered;
    if (ctx.viewport_focused) *ctx.viewport_focused = focused;

    // Free-fly camera input when viewport is hovered/focused and not typing text
    if (ctx.camera && ctx.camera->enabled && (hovered || focused) && !ImGui::GetIO().WantTextInput) {
        f32 fwd = 0.0f, right = 0.0f, up = 0.0f;
        if (ImGui::IsKeyDown(ImGuiKey_W)) fwd += 1.0f;
        if (ImGui::IsKeyDown(ImGuiKey_S)) fwd -= 1.0f;
        if (ImGui::IsKeyDown(ImGuiKey_D)) right += 1.0f;
        if (ImGui::IsKeyDown(ImGuiKey_A)) right -= 1.0f;
        if (ImGui::IsKeyDown(ImGuiKey_E) || ImGui::IsKeyDown(ImGuiKey_Space)) up += 1.0f;
        if (ImGui::IsKeyDown(ImGuiKey_Q) || ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) up -= 1.0f;
        const bool boost = ImGui::IsKeyDown(ImGuiKey_LeftShift) || ImGui::IsKeyDown(ImGuiKey_RightShift);

        f32 yaw_delta = 0.0f, pitch_delta = 0.0f;
        if (hovered && ImGui::IsMouseDragging(ImGuiMouseButton_Right, 0.0f)) {
            const ImVec2 delta = ImGui::GetIO().MouseDelta;
            yaw_delta = delta.x * 0.25f;
            pitch_delta = -delta.y * 0.25f;
        }
        if (fwd != 0.0f || right != 0.0f || up != 0.0f || yaw_delta != 0.0f || pitch_delta != 0.0f) {
            ctx.camera->apply_input(fwd, right, up, yaw_delta, pitch_delta, ctx.dt_seconds, boost);
        }
    }

    ImGui::End();
}

void TrackSceneInspectorTool::draw_inspector_window(ModToolContext& ctx) {
    ImGui::Begin("Track & Scene Inspector");

    if (!ctx.engine_ctx || !ctx.stats) {
        ImGui::TextDisabled("No track loaded.");
        ImGui::End();
        return;
    }

    const auto& st = *ctx.stats;
    ImGui::Text("Track %d: %s", st.track_index, st.name.c_str());
    const std::size_t errs = st.error_count();
    const std::size_t warns = st.warning_count();
    if (errs == 0 && warns == 0) {
        ImGui::TextColored(ImVec4(0.35f, 0.90f, 0.45f, 1.0f),
                           "0 warnings — road sequence & surface grid valid");
    } else {
        ImGui::TextColored(ImVec4(1.00f, 0.72f, 0.24f, 1.0f),
                           "%zu error(s), %zu warning(s)", errs, warns);
    }

    if (ctx.camera && ImGui::CollapsingHeader("Free-Fly Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
        float pos[3] = {static_cast<float>(ctx.camera->position[0]),
                        static_cast<float>(ctx.camera->position[1]),
                        static_cast<float>(ctx.camera->position[2])};
        if (ImGui::DragFloat3("Position", pos, 10.0f)) {
            ctx.camera->position = {pos[0], pos[1], pos[2]};
        }
        float yaw = static_cast<float>(ctx.camera->yaw_deg);
        float pitch = static_cast<float>(ctx.camera->pitch_deg);
        float speed = static_cast<float>(ctx.camera->move_speed);
        if (ImGui::SliderFloat("Yaw (deg)", &yaw, 0.0f, 360.0f)) ctx.camera->yaw_deg = yaw;
        if (ImGui::SliderFloat("Pitch (deg)", &pitch, -85.0f, 85.0f)) ctx.camera->pitch_deg = pitch;
        if (ImGui::SliderFloat("Speed", &speed, 200.0f, 8000.0f)) ctx.camera->move_speed = speed;
        ImGui::TextDisabled("Viewport hovered: WASD+Q/E move, Shift boost, RMB drag look");
    }

    if (ImGui::BeginTabBar("InspectorTabs")) {
        if (ImGui::BeginTabItem(".PLC Placements")) {
            if (ImGui::InputText("Filter", filter_buf_.data(), filter_buf_.size())) {
                filter_dirty_ = true;
            }
            if (filter_dirty_) rebuild_plc_filter(*ctx.engine_ctx);

            const auto& objs = ctx.engine_ctx->world.track.placements.objects;
            const auto& attrs = ctx.engine_ctx->world.track.attributes;
            ImGui::Text("Showing %zu / %zu placements", filtered_indices_.size(), objs.size());

            if (ctx.selected_placement && *ctx.selected_placement >= 0 &&
                static_cast<std::size_t>(*ctx.selected_placement) < objs.size()) {
                const auto& sel = objs[static_cast<std::size_t>(*ctx.selected_placement)];
                if (ImGui::Button("Focus Camera on Selected") && ctx.camera) {
                    ctx.camera->focus_on(sel.pos_x, sel.pos_y, sel.pos_z);
                }
            }

            if (ImGui::BeginTable("PlcTable", 5,
                                  ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                                      ImGuiTableFlags_ScrollY,
                                  ImVec2(0.0f, 0.0f))) {
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed, 48.0f);
                ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 56.0f);
                ImGui::TableSetupColumn("Arch", ImGuiTableColumnFlags_WidthFixed, 48.0f);
                ImGui::TableSetupColumn("Submesh", ImGuiTableColumnFlags_WidthFixed, 72.0f);
                ImGui::TableSetupColumn("Position (X, Y, Z)", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableHeadersRow();

                ImGuiListClipper clipper;
                clipper.Begin(static_cast<int>(filtered_indices_.size()));
                while (clipper.Step()) {
                    for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                        const i32 idx = filtered_indices_[static_cast<std::size_t>(row)];
                        const auto& po = objs[static_cast<std::size_t>(idx)];
                        const i32 arch =
                            (static_cast<std::size_t>(idx) < attrs.size()) ? attrs[idx].archetype_id : -1;
                        const bool is_sel = ctx.selected_placement && (*ctx.selected_placement == idx);

                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);
                        char lbl[24];
                        std::snprintf(lbl, sizeof(lbl), "%d", idx);
                        if (ImGui::Selectable(lbl, is_sel,
                                              ImGuiSelectableFlags_SpanAllColumns |
                                                  ImGuiSelectableFlags_AllowDoubleClick)) {
                            if (ctx.selected_placement) *ctx.selected_placement = idx;
                            if (ImGui::IsMouseDoubleClicked(0) && ctx.camera) {
                                ctx.camera->focus_on(po.pos_x, po.pos_y, po.pos_z);
                            }
                        }
                        ImGui::TableSetColumnIndex(1);
                        ImGui::Text("%d", po.model_type);
                        ImGui::TableSetColumnIndex(2);
                        ImGui::Text("%d", arch);
                        ImGui::TableSetColumnIndex(3);
                        ImGui::Text("%d", po.submesh_offset);
                        ImGui::TableSetColumnIndex(4);
                        ImGui::Text("%d, %d, %d", po.pos_x, po.pos_y, po.pos_z);
                    }
                }
                ImGui::EndTable();
            }
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Stats & Geometry")) {
            ImGui::SeparatorText("Track Assets (.PLC / .MSH / .SRF / .TRI / .POS)");
            ImGui::BulletText(".PLC Objects: %zu", st.plc_objects);
            ImGui::BulletText(".MSH Size: %zu bytes (%zu unique submeshes)", st.msh_bytes,
                              st.unique_submeshes);
            ImGui::BulletText(".MSH Geometry: %zu vertices, %zu polygons", st.total_vertices,
                              st.total_polygons);
            ImGui::BulletText(".SRF Grid: %zu cells, %zu triangles (T1=%zu, T2=%zu)", st.srf_cells,
                              st.srf_triangles, st.srf_table1_entries, st.srf_table2_entries);
            ImGui::BulletText(".TRI Road Chunks: %zu", st.tri_chunks);
            ImGui::BulletText("Road Sequence: %zu steps (%d candidates), %zu spline nodes",
                              st.road_steps, st.road_candidates, st.spline_nodes);
            ImGui::BulletText(".POS Animated Tracks: %zu", st.pos_tracks);
            ImGui::BulletText("Linked LISA Spatial Objects: %zu", st.spatial_objects_linked);

            if (ctx.render_stats) {
                ImGui::SeparatorText("Live GPU Renderer Stats");
                const auto& rs = *ctx.render_stats;
                ImGui::BulletText("Render Target: %dx%d", rs.render_w, rs.render_h);
                ImGui::BulletText("Triangles: %u opaque + %u blended", rs.opaque_tris, rs.blend_tris);
                ImGui::BulletText("Draw Calls: %u | Barriers: %u | Blits: %u (%.1f MP)",
                                  rs.draw_calls, rs.texture_barriers, rs.snapshot_blits,
                                  rs.snapshot_mpix);
                ImGui::BulletText("Timings: %.2f ms total (Syn %.2f / Cul %.2f / Drw %.2f / Res %.2f)",
                                  rs.total_ms, rs.sync_ms, rs.cull_xform_ms, rs.scene_draw_ms,
                                  rs.resolve_ms);
            }
            ImGui::EndTabItem();
        }

        char warn_tab[48];
        std::snprintf(warn_tab, sizeof(warn_tab), "Validation (%zu)###Validation",
                      st.warnings.size());
        if (ImGui::BeginTabItem(warn_tab)) {
            if (st.warnings.empty()) {
                ImGui::TextColored(ImVec4(0.35f, 0.90f, 0.45f, 1.0f),
                                   "No validation issues detected.");
            } else {
                const auto& objs = ctx.engine_ctx->world.track.placements.objects;
                for (std::size_t i = 0; i < st.warnings.size(); ++i) {
                    const auto& w = st.warnings[i];
                    ImVec4 col(0.55f, 0.80f, 1.00f, 1.0f);
                    const char* tag = "[INFO]";
                    if (w.severity == WarningSeverity::error) {
                        col = ImVec4(1.00f, 0.35f, 0.35f, 1.0f);
                        tag = "[ERR]";
                    } else if (w.severity == WarningSeverity::warning) {
                        col = ImVec4(1.00f, 0.76f, 0.28f, 1.0f);
                        tag = "[WARN]";
                    }
                    ImGui::PushID(static_cast<int>(i));
                    ImGui::TextColored(col, "%s", tag);
                    ImGui::SameLine();
                    ImGui::TextWrapped("%s", w.message.c_str());
                    if (w.placement_index >= 0 &&
                        static_cast<std::size_t>(w.placement_index) < objs.size() && ctx.camera) {
                        ImGui::SameLine();
                        if (ImGui::SmallButton("Focus")) {
                            if (ctx.selected_placement) *ctx.selected_placement = w.placement_index;
                            const auto& po = objs[static_cast<std::size_t>(w.placement_index)];
                            ctx.camera->focus_on(po.pos_x, po.pos_y, po.pos_z);
                        }
                    }
                    ImGui::PopID();
                }
            }
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::End();
}

void TrackSceneInspectorTool::draw_ui(ModToolContext& ctx) {
    draw_viewport_window(ctx);
    draw_inspector_window(ctx);
}

} // namespace rd::mod_tools
