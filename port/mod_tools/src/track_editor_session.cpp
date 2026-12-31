#include <rd/mod_tools/track_editor_session.hpp>

#include "headless_backend.hpp"

#include <rd/core/engine.hpp>
#include <rd/enhanced/enhanced_clock.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/gl_race_renderer.hpp>
#include <rd/enhanced/interpolation.hpp>
#include <rd/enhanced/track_overlay_vfs.hpp>
#include <rd/mod_tools/editable_track.hpp>
#include <rd/mod_tools/editor_camera.hpp>
#include <rd/mod_tools/editor_commands.hpp>
#include <rd/mod_tools/editor_help.hpp>
#include <rd/mod_tools/editor_overlay_renderer.hpp>
#include <rd/mod_tools/geometry_builder.hpp>
#include <rd/mod_tools/imgui_host.hpp>
#include <rd/mod_tools/offscreen_viewport.hpp>
#include <rd/mod_tools/prop_preview_cache.hpp>
#include <rd/mod_tools/spline_editor_ui.hpp>
#include <rd/mod_tools/spline_track_compiler.hpp>
#include <rd/mod_tools/spline_track_model.hpp>
#include <rd/mod_tools/texture_palette_cache.hpp>
#include <rd/mod_tools/track_compiler.hpp>
#include <rd/mod_tools/track_diagnostics.hpp>
#include <rd/mod_tools/track_overlay_store.hpp>
#include <rd/mod_tools/viewport_picking.hpp>
#include <rd/ui/gl_frame_blitter.hpp>

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace rd::mod_tools {
namespace {

constexpr f64 kWorldOffset = 25600.0;

constexpr const char* kTrackNames[7] = {
    "0: CANADA (Moose Jaw Falls)",
    "1: USA (Redneck Raceway)",
    "2: CARIB (Cape Disaster)",
    "3: BRAZIL (Lost Ruins)",
    "4: AUSTRIA (Yodel Peaks)",
    "5: ICELAND (Snake Island)",
    "6: JAPAN (Tokyo Bullet)",
};

constexpr const char* kMaterialNames[] = {
    "0: Asphalt",       "1: Asphalt Alt",   "2: Dirt",         "3: Mud",
    "4: Grass/Rough",   "5: Snow",          "6: Ice",          "7: Water",
    "10: Bridge Deck",  "11: Raised Road",  "40: Off-Road",    "50: Deep Off-Road",
    "80: Solid Wall",
};
constexpr u32 kMaterialIds[] = {0, 1, 2, 3, 4, 5, 6, 7, 10, 11, 40, 50, 80};

constexpr const char* kOpcodeNames[] = {
    "0x11: Opaque Textured",
    "0x12: Cutout (Alpha Key 0)",
    "0x13: Translucent (.SHD Blend)",
    "0x15: Opaque Priority (Decal)",
    "0x16: Cutout Priority (Decal)",
    "0x17: Translucent Priority (Decal)",
};
constexpr u8 kOpcodeIds[] = {0x11, 0x12, 0x13, 0x15, 0x16, 0x17};

const char* opcode_short_label(u8 op) noexcept {
    switch (op) {
    case 0x11: return "Opaque";
    case 0x12: return "Cutout";
    case 0x13: return "Translucent";
    case 0x15: return "Opaque Prio";
    case 0x16: return "Cutout Prio";
    case 0x17: return "Translucent Prio";
    default: return "Other";
    }
}

const char* material_short_label(u32 mat) noexcept {
    switch (mat) {
    case 0: return "Asphalt";
    case 1: return "Asphalt Alt";
    case 2: return "Dirt";
    case 3: return "Mud";
    case 4: return "Grass/Rough";
    case 5: return "Snow";
    case 6: return "Ice";
    case 7: return "Water";
    case 10: return "Bridge Deck";
    case 11: return "Raised Road";
    case 40: return "Off-Road";
    case 50: return "Deep Off-Road";
    case 80: return "Solid Wall";
    default:
        if (mat >= 80) return "Wall/Barrier";
        if (mat >= 40) return "Off-Road";
        return "Drivable";
    }
}

enum class EditTool : int {
    select_move = 0,
    material_paint = 1,
    vertex_sculpt = 2,
    geometry = 3,
    tri_spline = 4,
    pos_anim = 5,
    spline_creator = 6,
};

enum class GeoSubMode : int {
    select_faces = 0,
    grab_verts = 1,
    plot_points = 2,
};

u8 sdl_scancode_to_pc(SDL_Scancode key) noexcept {
    static constexpr u8 codes[] = {
        0,   0,   0,   0,   30,  48,  46,  32,  18,  33,  34,  35,  23,  36,  37,  38,  50,
        49,  24,  25,  16,  19,  31,  20,  22,  47,  17,  45,  21,  44,  2,   3,   4,   5,
        6,   7,   8,   9,   10,  11,  28,  1,   14,  15,  57,  12,  13,  26,  27,  43,  43,
        39,  40,  41,  51,  52,  53,  58,  59,  60,  61,  62,  63,  64,  65,  66,  67,  68,
        87,  88,  183, 70,  197, 210, 199, 201, 211, 207, 209, 205, 203, 208, 200, 69,  181,
        55,  74,  78,  156, 79,  80,  81,  75,  76,  77,  71,  72,  73,  82,  83,  86,  221};
    static constexpr u8 mods[] = {29, 42, 56, 219, 157, 54, 184, 220};
    if (key >= SDL_SCANCODE_LCTRL && key <= SDL_SCANCODE_RGUI) {
        return mods[key - SDL_SCANCODE_LCTRL];
    }
    return static_cast<unsigned>(key) < std::size(codes) ? codes[key] : 0;
}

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

struct EditorTrackSession {
    enhanced::EnhancedClock clock;
    enhanced::EnhancedVideoProxy video;
    headless::HeadlessInputSource raw_input;
    enhanced::EnhancedInputProxy input{raw_input};
    headless::PosixCaseInsensitiveVfs base_vfs;
    enhanced::TrackOverlayVfs overlay_vfs{base_vfs};
    EngineContext ctx;
    Engine engine;
    u64 surface_gen = 1;

    explicit EditorTrackSession(const std::filesystem::path& data_dir)
        : base_vfs(data_dir), engine(ctx) {
        video.set_suppress_race_present(false);
        ctx.services.clock = &clock;
        ctx.services.video = &video;
        ctx.services.input = &input;
        ctx.services.vfs = &overlay_vfs;
    }

    ~EditorTrackSession() { engine.shutdown(); }

    void apply_bundle(const CompiledTrackBundle& bundle) {
        overlay_vfs.clear_memory_overrides();
        const std::string base = "LEVELS/" + bundle.base_name + "/" + bundle.base_name;
        overlay_vfs.set_memory_override(base + ".PLC", bundle.plc_bytes);
        overlay_vfs.set_memory_override(base + ".MSH", bundle.msh_bytes);
        overlay_vfs.set_memory_override(base + ".SRF", bundle.srf_bytes);
        overlay_vfs.set_memory_override(base + ".TRI", bundle.tri_bytes);
        overlay_vfs.set_memory_override(base + ".POS", bundle.pos_bytes);
        overlay_vfs.set_enabled(true);
    }

    bool load_track(i32 track_index, bool with_ai, bool skip_countdown, std::string* error) {
        if (!engine.init()) {
            if (error) *error = "Engine::init failed";
            return false;
        }
        ctx.intro.requested = false;
        for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
            clock.advance_realtime_ns(16'000'000ull);
            if (!engine.tick()) {
                if (error) *error = "Menu init tick failed: " + ctx.world.load_error;
                return false;
            }
        }
        if (ctx.game.menu_state != 1) {
            if (error) *error = "Failed to enter menu state";
            return false;
        }
        ctx.menu.selections[23] = 0; // single player
        ctx.menu.selections[18] = with_ai ? 1 : 2; // single race or time trial solo
        ctx.menu.selections[15] = std::clamp<i32>(track_index, 0, 6);
        ctx.menu.values[10][0] = 0; // 320x200 classic buffer
        ctx.menu.values[10][1] = 3; // full viewport
        ctx.menu.pending_callback = 2;
        ctx.menu.transition_timers[1] = 28.8;
        for (int i = 0; i < 30 && !ctx.game.in_race; ++i) {
            clock.advance_realtime_ns(16'000'000ull);
            if (!engine.tick()) {
                if (error) *error = "Track load tick failed: " + ctx.world.load_error;
                return false;
            }
        }
        if (!ctx.game.in_race) {
            if (error) *error = "Did not enter race for track " + std::to_string(track_index);
            return false;
        }
        clock.enter_race_mode();
        const int warmup = skip_countdown ? 200 : 8;
        for (int i = 0; i < warmup && (i < 6 || (skip_countdown &&
                                                  ctx.world.timing.countdown >= 0.0 &&
                                                  ctx.world.timing.countdown < 100.0));
             ++i) {
            clock.advance_one_race_step();
            if (!engine.tick()) {
                if (error) *error = "Warmup tick failed: " + ctx.world.load_error;
                return false;
            }
            ++surface_gen;
        }
        return true;
    }

    bool step_race_tick() {
        clock.advance_one_race_step();
        if (!engine.tick()) return false;
        if (++surface_gen == 0) surface_gen = 1;
        return true;
    }
};

std::string outliner_tag_label(i32 tag) {
    switch (tag) {
    case 0: return "Start";
    case 1: return "Dir";
    case 2: return "Road";
    case 3: return "ForkIn";
    case 4: return "ForkAlt";
    case 5: return "ForkJoin";
    case 6: return "ForkEnd";
    case 7: return "Jump";
    case 8: return "AuxRd";
    case 50: return "World";
    case 150:
    case 154: return "Obst";
    case 152: return "HeavyOb";
    case 153: return "MedObst";
    case 200: return "Scenery";
    case 250: return "AnimUV";
    case 300: return "Hazard";
    case 302: return "Tornado";
    case 303: return "Boulder";
    case 304: return "SkiLift";
    case 305: return "Geyser";
    case 354: return "Flare";
    case 499: return "Silent";
    default: break;
    }
    if (tag >= 150 && tag < 200) return "Obst";
    if (tag >= 300 && tag < 350) return "Hazard";
    if (tag >= 350 && tag < 360) return "Emitter";
    if (tag >= 400 && tag < 499) return "Snd#" + std::to_string(tag - 400);
    return std::to_string(tag);
}

std::array<i32, 6> remap_poly_uvs_to_rect(const formats::MshPolygon& poly,
                                          const f32 rect[4]) noexcept {
    const bool sub_u = (rect[2] - rect[0]) < 255.0f;
    const bool sub_v = (rect[3] - rect[1]) < 255.0f;
    const f64 pad_u = sub_u ? 1.0 : 0.5;
    const f64 pad_v = sub_v ? 1.0 : 0.5;
    const f64 u0 = std::clamp(static_cast<f64>(rect[0]) + pad_u, 0.5, 254.0);
    const f64 v0 = std::clamp(static_cast<f64>(rect[1]) + pad_v, 0.5, 254.0);
    const f64 u1 = std::clamp(static_cast<f64>(rect[2]) - pad_u, u0 + 1.0, 255.0);
    const f64 v1 = std::clamp(static_cast<f64>(rect[3]) - pad_v, v0 + 1.0, 255.0);
    const f64 ou[3] = {
        static_cast<f64>(poly.tu0) / 256.0,
        static_cast<f64>(poly.tu1) / 256.0,
        static_cast<f64>(poly.tu2) / 256.0,
    };
    const f64 ov[3] = {
        static_cast<f64>(poly.tv0) / 256.0,
        static_cast<f64>(poly.tv1) / 256.0,
        static_cast<f64>(poly.tv2) / 256.0,
    };
    const f64 ou_min = std::min({ou[0], ou[1], ou[2]});
    const f64 ou_max = std::max({ou[0], ou[1], ou[2]});
    const f64 ov_min = std::min({ov[0], ov[1], ov[2]});
    const f64 ov_max = std::max({ov[0], ov[1], ov[2]});
    if (ou_max - ou_min >= 4.0 && ov_max - ov_min >= 4.0) {
        std::array<i32, 6> res{};
        for (int k = 0; k < 3; ++k) {
            const f64 nu = std::clamp((ou[k] - ou_min) / (ou_max - ou_min), 0.0, 1.0);
            const f64 nv = std::clamp((ov[k] - ov_min) / (ov_max - ov_min), 0.0, 1.0);
            res[static_cast<std::size_t>(k * 2 + 0)] =
                static_cast<i32>(std::llround((u0 + nu * (u1 - u0)) * 256.0));
            res[static_cast<std::size_t>(k * 2 + 1)] =
                static_cast<i32>(std::llround((v0 + nv * (v1 - v0)) * 256.0));
        }
        return res;
    }
    return {
        static_cast<i32>(std::llround(u0 * 256.0)),
        static_cast<i32>(std::llround(v0 * 256.0)),
        static_cast<i32>(std::llround(u1 * 256.0)),
        static_cast<i32>(std::llround(v0 * 256.0)),
        static_cast<i32>(std::llround(u1 * 256.0)),
        static_cast<i32>(std::llround(v1 * 256.0)),
    };
}

std::string fixed_standard_track_id(i32 base_track) {
    const i32 idx = std::clamp(base_track, 0, 6);
    return sanitize_track_id(std::string(kRetailTrackBaseNames[static_cast<std::size_t>(idx)]) +
                             "_fixed");
}

i32 snap_val(i32 v, i32 step) noexcept {
    if (step <= 1) return v;
    return static_cast<i32>(std::llround(static_cast<double>(v) / step)) * step;
}

void build_default_dock_layout(ImGuiID dock_id) {
    if (dock_id == 0) return;
    ImGuiViewport* main_vp = ImGui::GetMainViewport();
    ImGui::DockBuilderRemoveNode(dock_id);
    ImGui::DockBuilderAddNode(dock_id, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dock_id, main_vp ? main_vp->WorkSize : ImVec2(1440.0f, 900.0f));

    ImGuiID dock_main = dock_id;
    ImGuiID dock_left = 0;
    ImGuiID dock_right = 0;
    ImGuiID dock_bottom = 0;
    ImGuiID dock_left_bottom = 0;
    ImGuiID dock_right_bottom = 0;
    ImGuiID dock_bottom_right = 0;

    ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Left, 0.20f, &dock_left, &dock_main);
    ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Right, 0.27f, &dock_right, &dock_main);
    ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Down, 0.25f, &dock_bottom, &dock_main);
    ImGui::DockBuilderSplitNode(dock_left, ImGuiDir_Down, 0.62f, &dock_left_bottom, &dock_left);
    ImGui::DockBuilderSplitNode(dock_right, ImGuiDir_Down, 0.36f, &dock_right_bottom, &dock_right);
    ImGui::DockBuilderSplitNode(dock_bottom, ImGuiDir_Right, 0.48f, &dock_bottom_right, &dock_bottom);

    ImGui::DockBuilderDockWindow("Scene Viewport", dock_main);
    ImGui::DockBuilderDockWindow("Track Browser", dock_left);
    ImGui::DockBuilderDockWindow("Outliner (.PLC)", dock_left_bottom);
    ImGui::DockBuilderDockWindow("Inspector", dock_right);
    ImGui::DockBuilderDockWindow("Textures & Props", dock_right_bottom);
    ImGui::DockBuilderDockWindow("Validation & Diagnostics", dock_bottom);
    ImGui::DockBuilderDockWindow("Tool Guide", dock_bottom_right);
    ImGui::DockBuilderFinish(dock_id);
}

} // namespace

EditorExitAction run_track_editor_session(const TrackEditorSessionOptions& opts) {
    const std::filesystem::path data_dir = opts.assets_dir / "data";
    std::error_code ec;
    if (!std::filesystem::is_directory(data_dir, ec)) {
        std::cerr << "Track Editor: assets data directory not found: " << data_dir << '\n';
        return opts.allow_return_to_menu ? EditorExitAction::return_to_main_menu
                                         : EditorExitAction::quit_app;
    }

    ImGuiHost host;
    const std::filesystem::path ini_path =
        opts.profile_dir.empty() ? std::filesystem::path{}
                                 : (opts.profile_dir / "track_editor_imgui.ini");
    std::string host_err;
    if (opts.existing_window && opts.existing_gl_ctx && opts.existing_gl_api) {
        SDL_SetWindowTitle(opts.existing_window, "Racing Dynamite - Track Editor (WIP)");
        if (!host.attach(opts.existing_window, opts.existing_gl_ctx, *opts.existing_gl_api,
                         ini_path, &host_err)) {
            std::cerr << "Track Editor ImGui attach failed: " << host_err << '\n';
            return opts.allow_return_to_menu ? EditorExitAction::return_to_main_menu
                                             : EditorExitAction::quit_app;
        }
    } else {
        ImGuiHostConfig hcfg{};
        hcfg.title = "Racing Dynamite - Track Editor (WIP)";
        hcfg.width = 1440;
        hcfg.height = 900;
        hcfg.hidden = (opts.tick_limit > 0);
        hcfg.vsync = opts.vsync;
        hcfg.ini_path = ini_path;
        if (!host.open(hcfg, &host_err)) {
            std::cerr << "Track Editor window open failed: " << host_err << '\n';
            return EditorExitAction::quit_app;
        }
    }

    enhanced::GlRaceRenderer race_renderer;
    ui::GlFrameBlitter frame_blitter;
    OffscreenViewport viewport;
    EditorOverlayRenderer overlays;
    TexturePaletteCache tex_cache;
    PropPreviewCache prop_previews;

    std::string gl_err;
    if (!race_renderer.init(host.gl(), &gl_err) || !frame_blitter.init(host.gl(), &gl_err) ||
        !viewport.init(host.gl()) || !overlays.init(host.gl(), &gl_err)) {
        std::cerr << "Track Editor GL init failed: " << gl_err << '\n';
        prop_previews.shutdown();
        tex_cache.shutdown();
        overlays.shutdown();
        viewport.shutdown();
        frame_blitter.shutdown();
        race_renderer.shutdown();
        if (host.owns_window()) host.close();
        else host.detach();
        return opts.allow_return_to_menu ? EditorExitAction::return_to_main_menu
                                         : EditorExitAction::quit_app;
    }
    tex_cache.init(host.gl());
    prop_previews.init(host.gl());

    // Core editor state
    headless::PosixCaseInsensitiveVfs retail_vfs(data_dir);
    EditableTrackDocument doc;
    EditableTrackDocument theme_props_doc;
    EditorCommandStack commands;
    CompiledTrackBundle last_bundle;
    bool has_compiled_bundle = false;
    TrackStats stats{};
    std::vector<EdgeSegment3D> open_walls;
    EditorCamera camera{};
    OverlaySettings overlay_opts{};
    SplineTrackProject spline_proj = make_oval_template(std::clamp(opts.initial_track, 0, 6));
    SplineEditorUi spline_ui;
    bool spline_mode_active = false;
    std::vector<TrackOverlayEntry> saved_overlays;

    std::unique_ptr<EditorTrackSession> session;
    enhanced::InterpolationState interp;
    u64 last_ns = SDL_GetTicksNS();
    i32 active_track = std::clamp(opts.initial_track, 0, 6);
    i32 selected_placement = -1;
    i32 hovered_placement = -1;
    i32 selected_poly = -1;
    i32 selected_vertex = -1;
    EditTool active_tool = EditTool::select_move;
    PickFilter pick_filter = PickFilter::all;
    bool classic_preview = false;
    bool show_hud = false;
    bool show_overlays = true;
    bool playtest_mode = false;
    bool playtest_ai = true;
    bool sim_paused = true;
    bool step_one_tick = false;
    bool seam_lock = true;
    i32 snap_step = 0; // 0 = off, 16, 64, 128, 256
    int angle_snap_deg = 0; // 0 = off, 5, 15, 45, 90
    GizmoMode gizmo_mode = GizmoMode::translate;
    u32 paint_mat = 0;
    u8 paint_opcode = 0x11;
    i32 paint_tex_page = 0;
    int paint_uv_mode = 3; // 0=Keep UV, 1=Full 1x1, 2=2x2 Tiles, 3=4x4 Tiles, 4=Sampled Rect
    f32 paint_uv_rect[4] = {0.0f, 0.0f, 64.0f, 64.0f}; // u0, v0, u1, v1 in [0..256]
    bool outliner_show_labels = true;
    i32 sculpt_delta_y = 32;
    i32 pos_frame_cursor = 0;

    // Geometry Tool (Auto-Bridge, Primitives, Click-to-Plot, Mesh Edits)
    int geo_target_mode = 0; // 0 = New Drivable (tag=50), 1 = New Scenery (tag=200), 2 = Append to Selected
    i32 geo_bridge_a = -1;
    i32 geo_bridge_b = -1;
    bool geo_bridge_side_walls = false;
    f32 geo_bridge_wall_height = 128.0f;
    int geo_prim_kind = 0; // 0 = Road Quad, 1 = Ramp, 2 = Box / Wall
    f32 geo_prim_width = 384.0f;
    f32 geo_prim_length = 512.0f;
    f32 geo_prim_height = 160.0f;
    f32 geo_prim_yaw = 0.0f;
    bool geo_prim_side_walls = false;
    int geo_plot_mode = 1; // 0 = Triangles, 1 = Quads, 2 = Quad Strip
    GeoSubMode geo_submode = GeoSubMode::select_faces;
    bool geo_plot_snap_verts = true;
    std::vector<std::array<i32, 3>> geo_plot_points;
    bool geo_hover_valid = false;
    bool geo_hover_snapped = false;
    std::array<i32, 3> geo_hover_pt{};
    std::vector<SelectedFace> geo_selected_faces;
    std::vector<WorldTriangle> geo_face_clipboard;
    std::array<i32, 3> geo_clipboard_center{};
    bool geo_auto_grab_after_drop = true;
    bool geo_grab_snap_verts = true;
    f32 geo_grab_snap_px = 26.0f;
    bool geo_grab_seam_lock = false;
    i32 geo_hover_vert = -1;
    bool geo_vert_dragging = false;
    i32 geo_drag_placement = -1;
    i32 geo_drag_vert = -1;
    std::array<i32, 3> geo_drag_start_world{};
    std::array<i32, 3> geo_drag_preview_world{};
    VertexSnapHit geo_drag_snap_hit{};
    int geo_drag_axis = -1; // -1 = center-handle drag, 0..2 = X/Y/Z axis, 3..5 = XY/XZ/YZ plane
    std::array<f64, 3> geo_drag_gizmo_origin{};
    std::array<f64, 3> geo_drag_gizmo_start_hit{};
    bool geo_face_dragging = false;
    GizmoMode geo_face_drag_mode = GizmoMode::translate;
    int geo_face_drag_axis = -1;
    std::array<i32, 3> geo_face_drag_start_center{};
    std::array<i32, 3> geo_face_drag_delta{0, 0, 0};
    std::array<f64, 3> geo_face_drag_gizmo_origin{};
    std::array<f64, 3> geo_face_drag_gizmo_start_hit{};
    f64 geo_face_drag_rot_accum = 0.0;
    f64 geo_face_drag_rot_prev_angle = 0.0;
    f64 geo_face_drag_rot_applied = 0.0;
    f32 geo_face_drag_start_mouse_x = 0.0f;
    std::array<f64, 3> geo_face_drag_scale{1.0, 1.0, 1.0};
    std::vector<SelectedVertexRef> geo_face_drag_verts;
    bool request_drop_rect_face = false;
    std::array<char, 96> filter_buf{};
    std::array<char, 64> prop_filter_buf{};
    int prop_cat_filter = 0; // 0=All, 1=Obstacles, 2=Scenery, 3=Hazards, 4=Emitters/Audio
    std::array<char, 256> export_dir_buf{};
    std::string status_msg = "Ready";

    // 3D Cursor (placed on MMB click in viewport; props spawn here)
    std::array<f64, 3> cursor_3d{kWorldOffset, 0.0, kWorldOffset};
    bool cursor_3d_valid = false;
    ImVec2 mmb_down_pos{0.0f, 0.0f};
    bool mmb_was_dragging = false;
    bool show_browser = true;
    bool show_outliner = true;
    bool show_inspector = true;
    bool show_palette = true;
    bool show_diagnostics = true;
    bool open_remove_custom_modal = false;
    bool open_save_as_modal = false;
    std::array<char, 64> save_as_id_buf{};
    std::array<char, 96> save_as_name_buf{};
    bool save_as_activate = true;
    std::array<std::string, 7> active_enhanced_overrides{};
    EditorHelpState help_state{};
    bool layout_checked = false;
    bool reset_layout_requested = false;

    // Gizmo dragging state
    GizmoState gizmo{};
    bool gizmo_dragging = false;
    GizmoMode gizmo_drag_mode = GizmoMode::translate;
    i32 gizmo_drag_placement = -1;
    std::array<f64, 3> gizmo_drag_origin{};
    std::array<f64, 3> gizmo_drag_live_offset{};
    std::array<f64, 3> gizmo_drag_start_hit{};
    std::array<f64, 3> gizmo_drag_pivot_unshifted{};
    f64 gizmo_drag_rot_accum = 0.0;
    f64 gizmo_drag_rot_prev_angle = 0.0;
    f64 gizmo_drag_rot_applied = 0.0;
    f32 gizmo_drag_start_mouse_x = 0.0f;
    std::array<f64, 3> gizmo_drag_scale{1.0, 1.0, 1.0};
    i32 gizmo_start_px = 0, gizmo_start_py = 0, gizmo_start_pz = 0;
    i32 cached_asset_track = -1;
    bool insp_meta_editing = false;
    i32 insp_edit_plc = -1;
    EditablePlacement insp_meta_start{};
    bool insp_tri_editing = false;
    formats::TriChunk insp_tri_start{};
    bool insp_pos_editing = false;
    formats::PosTrack insp_pos_start{};
    std::array<bool, 256> playtest_keys_down{};
    EditorCamera saved_edit_camera{};
    bool saved_edit_overlays_dirty = false;

    auto release_all_playtest_keys = [&]() {
        if (session) {
            for (std::size_t pc = 0; pc < playtest_keys_down.size(); ++pc) {
                if (playtest_keys_down[pc]) {
                    session->raw_input.push_key({static_cast<u8>(pc), false});
                    playtest_keys_down[pc] = false;
                }
            }
        } else {
            playtest_keys_down.fill(false);
        }
    };

    auto placement_world_origin = [&](i32 plc_idx) -> std::array<f64, 3> {
        if (plc_idx < 0 || static_cast<std::size_t>(plc_idx) >= doc.placements.size()) {
            return {kWorldOffset, 0.0, kWorldOffset};
        }
        const auto& p = doc.placements[static_cast<std::size_t>(plc_idx)];
        if (session &&
            static_cast<std::size_t>(plc_idx) < session->ctx.world.scene.placements.size() &&
            session->ctx.world.scene.placements[static_cast<std::size_t>(plc_idx)].object.valid()) {
            const auto& lp =
                session->ctx.world.scene.placements[static_cast<std::size_t>(plc_idx)].position;
            return {static_cast<f64>(lp[0]), static_cast<f64>(lp[1]), static_cast<f64>(lp[2])};
        }
        if (p.archetype_id <= 50 && p.submesh_index >= 0 &&
            static_cast<std::size_t>(p.submesh_index) < doc.submeshes.size()) {
            const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
            if (!sm.vertices.empty()) {
                f64 sx = 0.0, sy = 0.0, sz = 0.0;
                for (const auto& v : sm.vertices) {
                    sx += static_cast<f64>(v.x);
                    sy -= static_cast<f64>(v.y);
                    sz += static_cast<f64>(v.z);
                }
                const f64 inv = 1.0 / static_cast<f64>(sm.vertices.size());
                return {static_cast<f64>(p.pos_x) + kWorldOffset + sx * inv,
                        static_cast<f64>(p.pos_y) + sy * inv,
                        static_cast<f64>(p.pos_z) + kWorldOffset + sz * inv};
            }
        }
        return {static_cast<f64>(p.pos_x) + kWorldOffset, static_cast<f64>(p.pos_y),
                static_cast<f64>(p.pos_z) + kWorldOffset};
    };

    auto clamp_selection = [&]() {
        if (selected_placement >= static_cast<i32>(doc.placements.size())) {
            selected_placement = -1;
            selected_poly = -1;
            selected_vertex = -1;
            pos_frame_cursor = 0;
        } else if (selected_placement >= 0) {
            const auto& p = doc.placements[static_cast<std::size_t>(selected_placement)];
            if (p.submesh_index < 0 ||
                static_cast<std::size_t>(p.submesh_index) >= doc.submeshes.size()) {
                selected_poly = -1;
                selected_vertex = -1;
            } else {
                const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
                if (selected_poly >= static_cast<i32>(sm.polygons.size())) selected_poly = -1;
                if (selected_vertex >= static_cast<i32>(sm.vertices.size())) selected_vertex = -1;
            }
            if (const auto* tr = doc.find_pos_track(selected_placement);
                tr && !tr->frames.empty()) {
                pos_frame_cursor =
                    std::clamp(pos_frame_cursor, 0, static_cast<i32>(tr->frames.size()) - 1);
            } else {
                pos_frame_cursor = 0;
            }
        } else {
            selected_poly = -1;
            selected_vertex = -1;
            pos_frame_cursor = 0;
        }
        insp_meta_editing = false;
        insp_tri_editing = false;
        insp_pos_editing = false;
        if (geo_bridge_a >= static_cast<i32>(doc.placements.size())) geo_bridge_a = -1;
        if (geo_bridge_b >= static_cast<i32>(doc.placements.size())) geo_bridge_b = -1;
        std::erase_if(geo_selected_faces, [&](const SelectedFace& sf) {
            if (sf.placement_index < 0 ||
                static_cast<std::size_t>(sf.placement_index) >= doc.placements.size()) {
                return true;
            }
            const auto& p = doc.placements[static_cast<std::size_t>(sf.placement_index)];
            if (p.submesh_index < 0 ||
                static_cast<std::size_t>(p.submesh_index) >= doc.submeshes.size()) {
                return true;
            }
            const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
            return sf.poly_index < 0 ||
                   static_cast<std::size_t>(sf.poly_index) >= sm.polygons.size();
        });
        if (geo_vert_dragging) {
            bool valid_drag = (geo_drag_placement >= 0 &&
                               static_cast<std::size_t>(geo_drag_placement) < doc.placements.size());
            if (valid_drag) {
                const auto& p = doc.placements[static_cast<std::size_t>(geo_drag_placement)];
                valid_drag =
                    (p.submesh_index >= 0 &&
                     static_cast<std::size_t>(p.submesh_index) < doc.submeshes.size() &&
                     geo_drag_vert >= 0 &&
                     static_cast<std::size_t>(geo_drag_vert) <
                         doc.submeshes[static_cast<std::size_t>(p.submesh_index)].vertices.size());
            }
            if (!valid_drag) {
                geo_vert_dragging = false;
                geo_drag_axis = -1;
                gizmo.active_axis = -1;
                geo_drag_placement = -1;
                geo_drag_vert = -1;
            }
        }
        if (geo_face_dragging && geo_selected_faces.empty()) {
            geo_face_dragging = false;
            geo_face_drag_axis = -1;
            gizmo.active_axis = -1;
            geo_face_drag_verts.clear();
        }
    };

    enhanced::EnhancedConfig enh_cfg{};
    enh_cfg.resolution_mode = enhanced::ResolutionMode::match_window;
    enh_cfg.aspect_mode = enhanced::AspectMode::hor_plus;
    enh_cfg.hud_scale = enhanced::HudScale::auto_scale;

    auto refresh_saved_overlays = [&]() {
        saved_overlays = list_track_overlays(opts.profile_dir);
    };

    auto refresh_active_enhanced_overrides = [&]() {
        active_enhanced_overrides.fill({});
        if (opts.profile_dir.empty()) return;
        const auto cfg_path = opts.profile_dir / "enhanced.json";
        std::error_code cfg_ec;
        if (!std::filesystem::exists(cfg_path, cfg_ec)) return;
        enhanced::EnhancedConfig ecfg{};
        if (enhanced::load_enhanced_config(cfg_path, ecfg)) {
            active_enhanced_overrides = ecfg.track_overrides;
        }
    };

    auto set_enhanced_track_override = [&](i32 slot, const std::string& id) {
        if (opts.profile_dir.empty() || slot < 0 || slot >= 7) return;
        const auto cfg_path = opts.profile_dir / "enhanced.json";
        enhanced::EnhancedConfig ecfg{};
        std::error_code cfg_ec;
        if (std::filesystem::exists(cfg_path, cfg_ec)) {
            (void)enhanced::load_enhanced_config(cfg_path, ecfg);
        }
        ecfg.track_overrides[static_cast<std::size_t>(slot)] = id;
        if (enhanced::save_enhanced_config(cfg_path, ecfg)) {
            active_enhanced_overrides = ecfg.track_overrides;
        }
    };

    auto apply_all_fixed_standard_overrides = [&]() {
        if (opts.profile_dir.empty()) {
            status_msg = "No profile dir configured";
            return;
        }
        refresh_saved_overlays();
        const auto cfg_path = opts.profile_dir / "enhanced.json";
        enhanced::EnhancedConfig ecfg{};
        std::error_code cfg_ec;
        if (std::filesystem::exists(cfg_path, cfg_ec)) {
            (void)enhanced::load_enhanced_config(cfg_path, ecfg);
        }
        int applied = 0;
        for (const auto& entry : saved_overlays) {
            if (entry.manifest.source == "standard_fixed" && entry.manifest.base_track >= 0 &&
                entry.manifest.base_track < 7) {
                ecfg.track_overrides[static_cast<std::size_t>(entry.manifest.base_track)] =
                    entry.manifest.id;
                ++applied;
            }
        }
        if (applied > 0) {
            (void)enhanced::save_enhanced_config(cfg_path, ecfg);
            active_enhanced_overrides = ecfg.track_overrides;
            status_msg = "Activated " + std::to_string(applied) +
                         "/7 Fixed Standard Track(s) in Enhanced";
        } else {
            status_msg = "No Fixed Standard Tracks saved yet (use Save Fixed first)";
        }
    };

    auto clear_enhanced_track_overrides = [&](bool all_slots,
                                              const std::vector<std::string>& removed_ids) {
        if (opts.profile_dir.empty()) return;
        const auto cfg_path = opts.profile_dir / "enhanced.json";
        std::error_code cfg_ec;
        if (!std::filesystem::exists(cfg_path, cfg_ec)) return;
        enhanced::EnhancedConfig ecfg{};
        if (!enhanced::load_enhanced_config(cfg_path, ecfg)) return;
        bool changed = false;
        for (auto& ov : ecfg.track_overrides) {
            if (ov.empty()) continue;
            const bool match = all_slots ||
                               std::find(removed_ids.begin(), removed_ids.end(), ov) !=
                                   removed_ids.end();
            if (match) {
                ov.clear();
                changed = true;
            }
        }
        if (changed) {
            (void)enhanced::save_enhanced_config(cfg_path, ecfg);
        }
        refresh_active_enhanced_overrides();
    };

    auto rebuild_session_from_bundle = [&](const CompiledTrackBundle* bundle, i32 track_idx,
                                           bool for_playtest, bool keep_cam) -> bool {
        auto next = std::make_unique<EditorTrackSession>(data_dir);
        if (bundle) next->apply_bundle(*bundle);
        std::string err;
        if (!next->load_track(track_idx, for_playtest ? playtest_ai : false, true, &err)) {
            status_msg = "Load failed: " + err;
            return false;
        }
        session = std::move(next);
        session->clock.reset_accumulator();
        interp.reset();
        last_ns = SDL_GetTicksNS();
        active_track = track_idx;
        stats = analyze_track(session->ctx);
        open_walls = compute_open_wall_edges(session->ctx, false);
        if (cached_asset_track != track_idx) {
            tex_cache.rebuild_from_context(session->ctx);
            prop_previews.rebuild(theme_props_doc, session->ctx);
            cached_asset_track = track_idx;
        }
        if (!keep_cam && !session->ctx.world.cameras.empty()) {
            gfx::LisaCamera cam = session->ctx.lisa.camera;
            session->ctx.world.set_race_view(cam, 0);
            camera.sync_from_camera(cam);
            // Initialize 3D cursor at the start/finish chunk (tag == 0)
            for (const auto& po : session->ctx.world.track.placements.objects) {
                if (po.model_type == 0) {
                    cursor_3d = {po.pos_x + kWorldOffset, static_cast<f64>(po.pos_y),
                                 po.pos_z + kWorldOffset};
                    cursor_3d_valid = true;
                    break;
                }
            }
        }
        return true;
    };

    auto recompile_and_preview = [&](bool keep_cam) -> bool {
        std::string err;
        CompiledTrackBundle bundle;
        TrackStats cstats;
        if (!compile_editable_track(doc, bundle, cstats, &err)) {
            status_msg = "Compile error: " + err;
            return false;
        }
        last_bundle = std::move(bundle);
        has_compiled_bundle = true;
        const bool ok = rebuild_session_from_bundle(&last_bundle, doc.manifest.base_track,
                                                    playtest_mode, keep_cam);
        if (ok) {
            char buf[128];
            std::snprintf(buf, sizeof(buf), "Compiled OK (.SRF %.2f ms, %zu warnings)",
                          last_bundle.srf_build_ms, stats.warning_count());
            status_msg = buf;
        }
        return ok;
    };

    auto load_retail_track = [&](i32 trk) -> bool {
        playtest_mode = false;
        spline_mode_active = false;
        sim_paused = true;
        selected_placement = -1;
        hovered_placement = -1;
        selected_poly = -1;
        selected_vertex = -1;
        geo_bridge_a = -1;
        geo_bridge_b = -1;
        geo_plot_points.clear();
        geo_selected_faces.clear();
        geo_vert_dragging = false;
        geo_drag_axis = -1;
        geo_face_dragging = false;
        geo_face_drag_axis = -1;
        geo_face_drag_verts.clear();
        gizmo.active_axis = -1;
        geo_hover_vert = -1;
        if (geo_submode == GeoSubMode::plot_points) geo_submode = GeoSubMode::select_faces;
        std::string err;
        if (!doc.load_from_vfs(retail_vfs, trk, &err)) {
            status_msg = "Failed loading retail track: " + err;
            return false;
        }
        theme_props_doc = doc;
        cached_asset_track = -1;
        commands.clear();
        has_compiled_bundle = false;
        const bool ok = rebuild_session_from_bundle(nullptr, trk, false, false);
        if (ok) status_msg = "Loaded retail " + doc.manifest.display_name;
        return ok;
    };

    auto load_overlay_entry = [&](const TrackOverlayEntry& entry) -> bool {
        playtest_mode = false;
        sim_paused = true;
        selected_placement = -1;
        hovered_placement = -1;
        selected_poly = -1;
        selected_vertex = -1;
        geo_bridge_a = -1;
        geo_bridge_b = -1;
        geo_plot_points.clear();
        geo_selected_faces.clear();
        geo_vert_dragging = false;
        geo_drag_axis = -1;
        geo_face_dragging = false;
        geo_face_drag_axis = -1;
        geo_face_drag_verts.clear();
        gizmo.active_axis = -1;
        geo_hover_vert = -1;
        if (geo_submode == GeoSubMode::plot_points) geo_submode = GeoSubMode::select_faces;
        std::string spline_json, err;
        if (!load_track_overlay_document(entry.directory, doc, &spline_json, &err)) {
            status_msg = "Overlay load failed: " + err;
            return false;
        }
        (void)theme_props_doc.load_from_vfs(retail_vfs, doc.manifest.base_track, nullptr);
        cached_asset_track = -1;
        if (!spline_json.empty()) {
            SplineTrackProject sp;
            if (deserialize_spline_project_json(spline_json, sp, nullptr)) {
                spline_proj = std::move(sp);
                spline_mode_active = true;
            } else {
                spline_mode_active = false;
            }
        } else {
            spline_mode_active = false;
        }
        commands.clear();
        return recompile_and_preview(false);
    };

    auto start_or_stop_playtest = [&]() {
        if (!playtest_mode) {
            saved_edit_camera = camera;
            playtest_mode = true;
            sim_paused = false;
            if (recompile_and_preview(true)) {
                ImGui::GetIO().ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;
                ImGui::ClearActiveID();
                ImGui::SetWindowFocus("Scene Viewport");
                if (session) session->clock.reset_accumulator();
                interp.reset();
                last_ns = SDL_GetTicksNS();
                status_msg = "Playtest ON — arrows/WASD drive, F5 stop";
            } else {
                playtest_mode = false;
                sim_paused = true;
            }
        } else {
            release_all_playtest_keys();
            playtest_mode = false;
            sim_paused = true;
            ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
            if (has_compiled_bundle) {
                rebuild_session_from_bundle(&last_bundle, doc.manifest.base_track, false, true);
            } else {
                rebuild_session_from_bundle(nullptr, doc.manifest.base_track, false, true);
            }
            if (session) session->clock.reset_accumulator();
            interp.reset();
            last_ns = SDL_GetTicksNS();
            camera = saved_edit_camera;
            status_msg = "Returned to Edit Mode";
        }
    };

    auto save_current_overlay = [&]() {
        if (opts.profile_dir.empty()) {
            status_msg = "No profile dir configured for saving";
            return;
        }
        std::string err;
        if (!has_compiled_bundle || commands.dirty() || spline_mode_active) {
            CompiledTrackBundle bundle;
            TrackStats cstats;
            if (spline_mode_active) {
                if (!compile_spline_project(spline_proj, doc, bundle, cstats, &theme_props_doc,
                                            &err)) {
                    status_msg = "Spline compile failed: " + err;
                    return;
                }
            } else {
                if (!compile_editable_track(doc, bundle, cstats, &err)) {
                    status_msg = "Compile failed: " + err;
                    return;
                }
            }
            last_bundle = std::move(bundle);
            has_compiled_bundle = true;
        }
        std::string spline_json;
        const std::string* spline_ptr = nullptr;
        if (spline_mode_active) {
            spline_json = serialize_spline_project_json(spline_proj);
            spline_ptr = &spline_json;
        }
        std::filesystem::path saved_dir;
        if (save_track_overlay(opts.profile_dir, doc.manifest, last_bundle, spline_ptr, &saved_dir,
                               &err)) {
            doc.manifest.id = sanitize_track_id(
                doc.manifest.id.empty() ? doc.manifest.display_name : doc.manifest.id);
            commands.mark_saved();
            refresh_saved_overlays();
            status_msg = "Saved overlay [" + doc.manifest.id + "] to " + saved_dir.string();
        } else {
            status_msg = "Save failed: " + err;
        }
    };

    auto begin_save_as = [&]() {
        const std::string cur_id = sanitize_track_id(
            doc.manifest.id.empty() ? doc.manifest.display_name : doc.manifest.id);
        std::snprintf(save_as_id_buf.data(), save_as_id_buf.size(), "%s", cur_id.c_str());
        std::snprintf(save_as_name_buf.data(), save_as_name_buf.size(), "%s",
                      doc.manifest.display_name.c_str());
        open_save_as_modal = true;
    };

    auto save_as_fixed_standard = [&]() {
        if (spline_mode_active || opts.profile_dir.empty()) return;
        const i32 base = std::clamp(doc.manifest.base_track, 0, 6);
        const std::string bname(kRetailTrackBaseNames[static_cast<std::size_t>(base)]);
        doc.manifest.id = fixed_standard_track_id(base);
        doc.manifest.display_name = bname + " (Fixed)";
        doc.manifest.source = "standard_fixed";
        save_current_overlay();
        set_enhanced_track_override(base, doc.manifest.id);
    };

    auto load_spline_template = [&](i32 which) {
        if (which == 0) spline_proj = make_oval_template(doc.manifest.base_track);
        else if (which == 1) spline_proj = make_figure8_overpass_template(doc.manifest.base_track);
        else spline_proj = make_forked_circuit_template(doc.manifest.base_track);
        spline_mode_active = true;
        active_tool = EditTool::spline_creator;
        std::string err;
        CompiledTrackBundle bundle;
        TrackStats cstats;
        if (compile_spline_project(spline_proj, doc, bundle, cstats, &theme_props_doc, &err)) {
            last_bundle = std::move(bundle);
            has_compiled_bundle = true;
            rebuild_session_from_bundle(&last_bundle, doc.manifest.base_track, false, false);
            camera.focus_on(kWorldOffset, 0.0, kWorldOffset, 4200.0);
            status_msg = "Loaded template: " + spline_proj.display_name;
        } else {
            status_msg = "Template compile failed: " + err;
        }
    };

    auto placement_pos_for_cursor = [&](const EditablePlacement& p,
                                        const formats::MshSubmesh* sm) -> std::array<i32, 3> {
        const i32 px = snap_val(static_cast<i32>(std::llround(cursor_3d[0] - kWorldOffset)),
                                snap_step);
        const i32 pz = snap_val(static_cast<i32>(std::llround(cursor_3d[2] - kWorldOffset)),
                                snap_step);
        i32 py = snap_val(static_cast<i32>(std::llround(cursor_3d[1])), snap_step);
        if (p.archetype_id >= 150 && sm && !sm->vertices.empty()) {
            i32 max_local_y = sm->vertices[0].y;
            for (const auto& v : sm->vertices) {
                if (v.y > max_local_y) max_local_y = v.y;
            }
            py = static_cast<i32>(std::llround(cursor_3d[1])) + max_local_y;
        }
        return {px, py, pz};
    };

    auto duplicate_selected_placement = [&](bool force_cursor) {
        if (selected_placement < 0 ||
            static_cast<std::size_t>(selected_placement) >= doc.placements.size()) {
            return;
        }
        auto dup = doc.placements[static_cast<std::size_t>(selected_placement)];
        const formats::MshSubmesh* sm =
            (dup.submesh_index >= 0 &&
             static_cast<std::size_t>(dup.submesh_index) < doc.submeshes.size())
                ? &doc.submeshes[static_cast<std::size_t>(dup.submesh_index)]
                : nullptr;
        if (sm && (dup.archetype_id <= 50 || doc.is_submesh_shared(dup.submesh_index))) {
            const i32 cloned_sm = static_cast<i32>(doc.submeshes.size());
            doc.submeshes.push_back(*sm);
            dup.submesh_index = cloned_sm;
            sm = &doc.submeshes[static_cast<std::size_t>(cloned_sm)];
        }
        bool placed_at_cursor = false;
        const auto origin = placement_world_origin(selected_placement);
        if (cursor_3d_valid) {
            const auto target = placement_pos_for_cursor(dup, sm);
            const f64 dist = std::sqrt(std::pow(cursor_3d[0] - origin[0], 2) +
                                       std::pow(cursor_3d[1] - origin[1], 2) +
                                       std::pow(cursor_3d[2] - origin[2], 2));
            if (force_cursor || dist >= 32.0) {
                if (dup.archetype_id <= 50) {
                    dup.pos_x += snap_val(
                        static_cast<i32>(std::llround(cursor_3d[0] - origin[0])), snap_step);
                    dup.pos_y += snap_val(
                        static_cast<i32>(std::llround(cursor_3d[1] - origin[1])), snap_step);
                    dup.pos_z += snap_val(
                        static_cast<i32>(std::llround(cursor_3d[2] - origin[2])), snap_step);
                } else {
                    dup.pos_x = target[0];
                    dup.pos_y = target[1];
                    dup.pos_z = target[2];
                }
                placed_at_cursor = true;
            }
        }
        if (!placed_at_cursor) {
            dup.pos_x += 128;
            dup.pos_z += 128;
        }
        auto cmd = std::make_unique<AddPlacementCmd>(dup);
        auto* raw = cmd.get();
        commands.execute(std::move(cmd), doc);
        selected_placement = raw->inserted_index();
        recompile_and_preview(true);
    };

    auto make_geo_brush = [&]() -> GeometryBrush {
        GeometryBrush b{};
        b.material = paint_mat;
        b.opcode = paint_opcode;
        b.tex_page = static_cast<u32>(std::max(0, paint_tex_page));
        if (paint_uv_mode == 0) {
            b.uv_rect = {0.0f, 0.0f, 256.0f, 256.0f};
        } else {
            b.uv_rect = {paint_uv_rect[0], paint_uv_rect[1], paint_uv_rect[2], paint_uv_rect[3]};
        }
        return b;
    };

    auto make_wall_brush = [&]() -> GeometryBrush {
        GeometryBrush b = make_geo_brush();
        b.material = 80u;
        b.opcode = 0x11u;
        return b;
    };

    auto commit_world_triangles = [&](std::span<const WorldTriangle> tris,
                                      const char* cmd_label) -> bool {
        if (tris.empty()) return false;
        if (geo_target_mode == 2 && selected_placement >= 0 &&
            static_cast<std::size_t>(selected_placement) < doc.placements.size()) {
            const auto& p = doc.placements[static_cast<std::size_t>(selected_placement)];
            if (p.submesh_index >= 0 &&
                static_cast<std::size_t>(p.submesh_index) < doc.submeshes.size()) {
                const auto before = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
                auto after = append_world_triangles_to_submesh(p, before, tris);
                commands.execute(std::make_unique<EditSubmeshCmd>(
                                     selected_placement, before, std::move(after), cmd_label),
                                 doc);
                recompile_and_preview(true);
                return true;
            }
        }
        formats::MshSubmesh new_sub;
        std::array<i32, 3> origin{};
        create_standalone_submesh_from_world_triangles(tris, new_sub, origin);
        EditablePlacement p{};
        p.archetype_id = (geo_target_mode == 1) ? 200 : 50;
        p.pos_x = origin[0];
        p.pos_y = origin[1];
        p.pos_z = origin[2];
        if (selected_placement >= 0 &&
            static_cast<std::size_t>(selected_placement) < doc.placements.size()) {
            p.vis_region = doc.placements[static_cast<std::size_t>(selected_placement)].vis_region;
        } else {
            p.vis_region = find_nearest_road_vis_region(
                doc, {static_cast<f64>(origin[0]), static_cast<f64>(origin[1]),
                      static_cast<f64>(origin[2])});
        }
        auto cmd = std::make_unique<AddGeometryPlacementCmd>(
            p, std::move(new_sub), formats::TriChunk{}, cmd_label);
        auto* raw = cmd.get();
        commands.execute(std::move(cmd), doc);
        selected_placement = raw->inserted_index();
        selected_poly = -1;
        selected_vertex = -1;
        recompile_and_preview(true);
        return true;
    };

    auto commit_plotted_geometry = [&](const std::array<f64, 3>& cam_fwd) -> bool {
        std::vector<WorldTriangle> tris;
        std::string err;
        if (!build_plotted_triangles(geo_plot_points, static_cast<PlotMode>(geo_plot_mode),
                                     make_geo_brush(), cam_fwd, tris, &err)) {
            status_msg = "Plot error: " + err;
            return false;
        }
        if (commit_world_triangles(tris, "Plot Geometry")) {
            char msg[96];
            std::snprintf(msg, sizeof(msg), "Committed %zu plotted triangles", tris.size());
            status_msg = msg;
            geo_plot_points.clear();
            return true;
        }
        return false;
    };

    auto copy_selected_faces = [&]() -> bool {
        std::vector<SelectedFace> src = geo_selected_faces;
        if (src.empty() && selected_placement >= 0 && selected_poly >= 0) {
            src.push_back({selected_placement, selected_poly});
        }
        if (!extract_world_triangles_from_faces(doc, src, geo_face_clipboard,
                                                geo_clipboard_center)) {
            status_msg = "Select one or more faces first to copy";
            return false;
        }
        char msg[96];
        std::snprintf(msg, sizeof(msg), "Copied %zu face(s) to clipboard",
                      geo_face_clipboard.size());
        status_msg = msg;
        return true;
    };

    auto paste_face_clipboard = [&](bool force_offset_if_close) -> bool {
        if (geo_face_clipboard.empty()) {
            status_msg = "Face clipboard is empty (select faces and press Ctrl+C)";
            return false;
        }
        std::array<i32, 3> target_center{
            geo_clipboard_center[0] + 64,
            geo_clipboard_center[1],
            geo_clipboard_center[2] + 64,
        };
        if (cursor_3d_valid) {
            const std::array<i32, 3> cur_pt{
                snap_val(static_cast<i32>(std::llround(cursor_3d[0] - kWorldOffset)), snap_step),
                snap_val(static_cast<i32>(std::llround(cursor_3d[1])), snap_step),
                snap_val(static_cast<i32>(std::llround(cursor_3d[2] - kWorldOffset)), snap_step),
            };
            const f64 dist = std::sqrt(
                std::pow(static_cast<f64>(cur_pt[0] - geo_clipboard_center[0]), 2) +
                std::pow(static_cast<f64>(cur_pt[1] - geo_clipboard_center[1]), 2) +
                std::pow(static_cast<f64>(cur_pt[2] - geo_clipboard_center[2]), 2));
            if (!force_offset_if_close || dist >= 24.0) {
                target_center = cur_pt;
            }
        }
        const std::array<i32, 3> delta{
            target_center[0] - geo_clipboard_center[0],
            target_center[1] - geo_clipboard_center[1],
            target_center[2] - geo_clipboard_center[2],
        };
        const auto shifted = translate_world_triangles(geo_face_clipboard, delta);
        if (commit_world_triangles(shifted, "Paste Faces")) {
            char msg[96];
            std::snprintf(msg, sizeof(msg), "Pasted %zu face(s)", shifted.size());
            status_msg = msg;
            return true;
        }
        return false;
    };

    auto drop_quick_rect_face = [&](const enhanced::CameraBasis& basis) {
        std::array<i32, 3> org{};
        if (cursor_3d_valid) {
            org = {
                snap_val(static_cast<i32>(std::llround(cursor_3d[0] - kWorldOffset)), snap_step),
                snap_val(static_cast<i32>(std::llround(cursor_3d[1])), snap_step),
                snap_val(static_cast<i32>(std::llround(cursor_3d[2] - kWorldOffset)), snap_step),
            };
        } else {
            std::array<f64, 3> drop_shifted{
                basis.cam_pos[0] + basis.view_mat[6] * 900.0,
                basis.cam_pos[1] + basis.view_mat[7] * 900.0,
                basis.cam_pos[2] + basis.view_mat[8] * 900.0,
            };
            if (session) {
                const WorldRay center_ray = screen_to_world_ray(
                    basis, static_cast<f32>(basis.vp_w * 0.5), static_cast<f32>(basis.vp_h * 0.5));
                const auto pick = pick_track_geometry(
                    session->ctx.world.track, center_ray, true, &overlay_opts.group_visible,
                    PickFilter::all, &session->ctx.world.scene.placements, false);
                if (pick.hit) {
                    drop_shifted = pick.world_pos;
                }
            }
            cursor_3d = drop_shifted;
            cursor_3d_valid = true;
            org = {
                snap_val(static_cast<i32>(std::llround(drop_shifted[0] - kWorldOffset)), snap_step),
                snap_val(static_cast<i32>(std::llround(drop_shifted[1])), snap_step),
                snap_val(static_cast<i32>(std::llround(drop_shifted[2] - kWorldOffset)), snap_step),
            };
        }
        geo_prim_yaw = static_cast<f32>(
            std::atan2(basis.view_mat[6], basis.view_mat[8]) * (180.0 / 3.14159265358979323846));
        PrimitiveParams pp{};
        pp.width = geo_prim_width;
        pp.length = geo_prim_length;
        pp.height = geo_prim_height;
        pp.yaw_deg = geo_prim_yaw;
        pp.side_walls = false;
        std::vector<WorldTriangle> rtris;
        build_primitive_triangles(PrimitiveKind::road_quad, org, pp, make_geo_brush(),
                                  make_wall_brush(), rtris);
        if (commit_world_triangles(rtris, "Drop Rectangular Face")) {
            geo_selected_faces.clear();
            if (geo_auto_grab_after_drop) {
                geo_submode = GeoSubMode::grab_verts;
                if (selected_placement >= 0 &&
                    static_cast<std::size_t>(selected_placement) < doc.placements.size()) {
                    const i32 sm_idx =
                        doc.placements[static_cast<std::size_t>(selected_placement)].submesh_index;
                    if (sm_idx >= 0 && static_cast<std::size_t>(sm_idx) < doc.submeshes.size() &&
                        !doc.submeshes[static_cast<std::size_t>(sm_idx)].vertices.empty()) {
                        selected_vertex = 0;
                    }
                }
                status_msg = "Dropped rect face — use 3D Vertex Gizmo or drag cyan handles to snap";
            } else {
                status_msg = "Dropped rectangular face";
            }
        }
    };

    auto move_selected_to_cursor = [&]() {
        if (!cursor_3d_valid || selected_placement < 0 ||
            static_cast<std::size_t>(selected_placement) >= doc.placements.size()) {
            return;
        }
        const auto& p = doc.placements[static_cast<std::size_t>(selected_placement)];
        const formats::MshSubmesh* sm =
            (p.submesh_index >= 0 &&
             static_cast<std::size_t>(p.submesh_index) < doc.submeshes.size())
                ? &doc.submeshes[static_cast<std::size_t>(p.submesh_index)]
                : nullptr;
        std::array<i32, 3> target{};
        if (p.archetype_id <= 50) {
            const auto origin = placement_world_origin(selected_placement);
            target = {
                p.pos_x + snap_val(static_cast<i32>(std::llround(cursor_3d[0] - origin[0])),
                                   snap_step),
                p.pos_y + snap_val(static_cast<i32>(std::llround(cursor_3d[1] - origin[1])),
                                   snap_step),
                p.pos_z + snap_val(static_cast<i32>(std::llround(cursor_3d[2] - origin[2])),
                                   snap_step),
            };
        } else {
            target = placement_pos_for_cursor(p, sm);
        }
        commands.execute(std::make_unique<MovePlacementCmd>(
                             selected_placement, p.pos_x, p.pos_y, p.pos_z, target[0], target[1],
                             target[2]),
                         doc);
        recompile_and_preview(true);
    };

    auto drop_player_car_at = [&](const std::array<f64, 3>& world_pos) {
        if (!session || session->ctx.world.racers.empty() || session->ctx.world.physics.empty()) {
            return;
        }
        auto& w = session->ctx.world;
        auto& r = w.racers[0];
        auto& ph = w.physics[0];
        r.pos_x = world_pos[0];
        r.pos_y = world_pos[1] + 25.0;
        r.pos_z = world_pos[2];
        r.ground_y = world_pos[1];
        r.airborne = 1;
        r.vel_x = r.vel_y = r.vel_z = r.previous_dx = r.previous_dz = 0.0;
        r.pitch = r.roll = r.body_pitch = r.body_roll = 0.0;
        r.longitudinal_lean = r.lateral_lean = 0.0;
        r.speed_metric = r.motion_heading = r.rear_slip_angle = r.rpm = 0.0;
        r.wrecked = r.rolling = r.submerged = r.reset_to_road = false;
        r.offroad_ticks = 0;

        i32 best_step = -1;
        f64 best_dist2 = 1e30;
        const auto& seq = w.track.sequence;
        const auto& objs = w.track.placements.objects;
        for (std::size_t si = 0; si < seq.size(); ++si) {
            const i32 plc = seq[si].forward.placement;
            if (plc < 0 || static_cast<std::size_t>(plc) >= objs.size()) continue;
            const auto& po = objs[static_cast<std::size_t>(plc)];
            const f64 dx = (static_cast<f64>(po.pos_x) + kWorldOffset) - world_pos[0];
            const f64 dz = (static_cast<f64>(po.pos_z) + kWorldOffset) - world_pos[2];
            const f64 d2 = dx * dx + dz * dz;
            if (d2 < best_dist2) {
                best_dist2 = d2;
                best_step = static_cast<i32>(si);
            }
        }
        if (best_step >= 0) {
            r.road_section_index = r.previous_section = best_step;
            f64 yaw = seq[static_cast<std::size_t>(best_step)].forward.angle - 1.5707963267949;
            if (yaw < 0.0) yaw += 6.2831853071796;
            r.yaw = yaw;
        }

        ph.pos_x = r.pos_x * 0.04596;
        ph.pos_z = r.pos_z * 0.04596;
        ph.angle = r.yaw;
        ph.speed = ph.velocity_x = ph.velocity_z = ph.yaw_rate = ph.smoothed_steering = 0.0;
        ph.rear_delta = ph.front_delta = {};
        ph.drift_mode = false;
        for (auto& t : ph.trails) t.active = false;
        if (!w.players.empty()) {
            const auto model_id = w.players[0].car_model_id;
            if (model_id >= 0 && static_cast<std::size_t>(model_id) < w.models.size()) {
                const auto& wheels = w.models[static_cast<std::size_t>(model_id)].wheels;
                const f64 front = std::abs(static_cast<f64>(wheels[0].offset_x));
                const f64 rear = std::abs(static_cast<f64>(wheels[2].offset_x));
                ph.front_point = {r.pos_x + front * std::cos(r.yaw),
                                  r.pos_z + front * std::sin(r.yaw)};
                ph.rear_point = {r.pos_x - rear * std::cos(r.yaw),
                                 r.pos_z - rear * std::sin(r.yaw)};
            }
        }
        (void)w.move_vehicle(session->ctx.lisa, 0);
        interp.reset();
        session->clock.reset_accumulator();
    };

    refresh_saved_overlays();
    refresh_active_enhanced_overrides();
    load_retail_track(active_track);

    EditorExitAction exit_action = opts.allow_return_to_menu ? EditorExitAction::return_to_main_menu
                                                             : EditorExitAction::quit_app;
    bool running = true;
    i32 desired_vp_w = 960;
    i32 desired_vp_h = 540;
    bool vp_hovered = false;
    bool vp_focused = false;
    ImVec2 vp_img_min{0, 0};
    ImVec2 vp_img_size{960, 540};
    unsigned frames = 0;
    last_ns = SDL_GetTicksNS();
    (void)saved_edit_overlays_dirty;

    while (running && (opts.tick_limit == 0 || frames < opts.tick_limit)) {
        const u64 now_ns = SDL_GetTicksNS();
        const u64 dt_ns = (now_ns >= last_ns) ? (now_ns - last_ns) : 0ull;
        const float dt_s = std::clamp(static_cast<float>(dt_ns) * 1e-9f, 0.001f, 0.1f);
        last_ns = now_ns;

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            const bool is_key_or_text =
                (e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_KEY_UP ||
                 e.type == SDL_EVENT_TEXT_INPUT);
            const bool isolate_playtest_key =
                playtest_mode && is_key_or_text && !ImGui::GetIO().WantTextInput;
            if (!isolate_playtest_key) {
                host.process_event(e);
            }
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                exit_action = EditorExitAction::quit_app;
                running = false;
            } else if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
                release_all_playtest_keys();
            } else if (playtest_mode && session &&
                       (e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_KEY_UP)) {
                auto map_playtest_pc = [](SDL_Scancode sc) noexcept -> u8 {
                    switch (sc) {
                    case SDL_SCANCODE_W: return sdl_scancode_to_pc(SDL_SCANCODE_UP);
                    case SDL_SCANCODE_S: return sdl_scancode_to_pc(SDL_SCANCODE_DOWN);
                    case SDL_SCANCODE_A: return sdl_scancode_to_pc(SDL_SCANCODE_LEFT);
                    case SDL_SCANCODE_D: return sdl_scancode_to_pc(SDL_SCANCODE_RIGHT);
                    default: return sdl_scancode_to_pc(sc);
                    }
                };
                const auto sc_pt = e.key.scancode;
                const bool is_editor_hotkey =
                    (sc_pt == SDL_SCANCODE_F5 || sc_pt == SDL_SCANCODE_F1 ||
                     sc_pt == SDL_SCANCODE_F2 ||
                     (sc_pt == SDL_SCANCODE_F4 && (e.key.mod & SDL_KMOD_ALT)));
                const u8 pc = is_editor_hotkey ? 0 : map_playtest_pc(sc_pt);
                if (pc) {
                    if (e.type == SDL_EVENT_KEY_UP) {
                        if (playtest_keys_down[pc]) {
                            session->raw_input.push_key({pc, false});
                            playtest_keys_down[pc] = false;
                        }
                    } else if (!ImGui::GetIO().WantTextInput) {
                        if (!playtest_keys_down[pc]) {
                            session->raw_input.push_key({pc, true});
                            playtest_keys_down[pc] = true;
                        }
                    }
                }
            }
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                const bool ctrl = (e.key.mod & SDL_KMOD_CTRL) != 0;
                const auto sc = e.key.scancode;
                if (sc == SDL_SCANCODE_F4 && (e.key.mod & SDL_KMOD_ALT)) {
                    exit_action = EditorExitAction::quit_app;
                    running = false;
                } else if (sc == SDL_SCANCODE_F5) {
                    start_or_stop_playtest();
                } else if (!ImGui::GetIO().WantTextInput) {
                    if (sc == SDL_SCANCODE_F1) {
                        classic_preview = !classic_preview;
                    } else if (sc == SDL_SCANCODE_F2) {
                        help_state.show_manual = !help_state.show_manual;
                    } else if (!ctrl && sc == SDL_SCANCODE_O && !playtest_mode) {
                        show_overlays = !show_overlays;
                        if (!show_overlays) {
                            gizmo_dragging = false;
                            gizmo.active_axis = -1;
                            gizmo.hovered_axis = -1;
                        }
                    } else if (ctrl && sc == SDL_SCANCODE_Z && !playtest_mode && !spline_mode_active) {
                        if (commands.undo(doc)) {
                            clamp_selection();
                            recompile_and_preview(true);
                        }
                    } else if (ctrl && sc == SDL_SCANCODE_Y && !playtest_mode && !spline_mode_active) {
                        if (commands.redo(doc)) {
                            clamp_selection();
                            recompile_and_preview(true);
                        }
                    } else if (ctrl && sc == SDL_SCANCODE_S) {
                        if ((e.key.mod & SDL_KMOD_SHIFT) != 0) {
                            begin_save_as();
                        } else {
                            save_current_overlay();
                        }
                    } else if (ctrl && sc == SDL_SCANCODE_C && !playtest_mode &&
                               !spline_mode_active && active_tool == EditTool::geometry) {
                        copy_selected_faces();
                    } else if (ctrl && sc == SDL_SCANCODE_V && !playtest_mode &&
                               !spline_mode_active && active_tool == EditTool::geometry) {
                        paste_face_clipboard(false);
                    } else if (!ctrl && sc == SDL_SCANCODE_R && !playtest_mode &&
                               !spline_mode_active && active_tool == EditTool::geometry) {
                        request_drop_rect_face = true;
                    } else if (sc == SDL_SCANCODE_ESCAPE && !playtest_mode &&
                               !spline_mode_active) {
                        if (gizmo_dragging) {
                            if (gizmo_drag_mode == GizmoMode::translate &&
                                gizmo_drag_placement >= 0 &&
                                static_cast<std::size_t>(gizmo_drag_placement) <
                                    doc.placements.size()) {
                                auto& sp = doc.placements[static_cast<std::size_t>(
                                    gizmo_drag_placement)];
                                sp.pos_x = gizmo_start_px;
                                sp.pos_y = gizmo_start_py;
                                sp.pos_z = gizmo_start_pz;
                            }
                            gizmo_dragging = false;
                            gizmo_drag_placement = -1;
                            gizmo.active_axis = -1;
                            gizmo.active_angle_rad = 0.0;
                            gizmo.active_scale = {1.0, 1.0, 1.0};
                            status_msg = "Cancelled gizmo transform";
                        } else if (geo_vert_dragging) {
                            geo_vert_dragging = false;
                            geo_drag_axis = -1;
                            gizmo.active_axis = -1;
                            geo_drag_snap_hit = {};
                            status_msg = "Cancelled vertex drag";
                        } else if (geo_face_dragging) {
                            geo_face_dragging = false;
                            geo_face_drag_axis = -1;
                            gizmo.active_axis = -1;
                            gizmo.active_angle_rad = 0.0;
                            gizmo.active_scale = {1.0, 1.0, 1.0};
                            geo_face_drag_verts.clear();
                            status_msg = "Cancelled face group transform";
                        } else if (active_tool == EditTool::geometry &&
                                   !geo_selected_faces.empty()) {
                            geo_selected_faces.clear();
                            status_msg = "Cleared face selection";
                        }
                    } else if (ctrl && sc == SDL_SCANCODE_D && !playtest_mode && !spline_mode_active) {
                        if (active_tool == EditTool::geometry &&
                            (!geo_selected_faces.empty() || selected_poly >= 0)) {
                            if (copy_selected_faces()) {
                                paste_face_clipboard(true);
                            }
                        } else if (selected_placement >= 0 &&
                                   static_cast<std::size_t>(selected_placement) <
                                       doc.placements.size()) {
                            duplicate_selected_placement(false);
                        }
                    } else if (sc == SDL_SCANCODE_DELETE && !playtest_mode && !spline_mode_active &&
                               selected_placement >= 0 &&
                               static_cast<std::size_t>(selected_placement) < doc.placements.size()) {
                        commands.execute(std::make_unique<DeletePlacementCmd>(selected_placement),
                                         doc);
                        selected_placement = -1;
                        selected_poly = -1;
                        selected_vertex = -1;
                        pos_frame_cursor = 0;
                        recompile_and_preview(true);
                    } else if (sc == SDL_SCANCODE_1 && !playtest_mode) {
                        camera.set_mode(EditorCameraMode::free_fly);
                    } else if (sc == SDL_SCANCODE_2 && !playtest_mode) {
                        camera.set_mode(EditorCameraMode::orbit);
                    } else if (sc == SDL_SCANCODE_3 && !playtest_mode) {
                        camera.set_mode(EditorCameraMode::top_down);
                    } else if (!ctrl && sc == SDL_SCANCODE_4 && !playtest_mode) {
                        gizmo_mode = GizmoMode::translate;
                        status_msg = "Gizmo: Translate (Pos)";
                    } else if (!ctrl && sc == SDL_SCANCODE_5 && !playtest_mode) {
                        gizmo_mode = GizmoMode::rotate;
                        status_msg = "Gizmo: Rotate";
                    } else if (!ctrl && sc == SDL_SCANCODE_6 && !playtest_mode) {
                        gizmo_mode = GizmoMode::scale;
                        status_msg = "Gizmo: Scale";
                    } else if (sc == SDL_SCANCODE_BACKSPACE && !playtest_mode &&
                               !spline_mode_active && active_tool == EditTool::geometry &&
                               !geo_plot_points.empty()) {
                        geo_plot_points.pop_back();
                        status_msg = "Removed last plotted point";
                    } else if ((sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER) &&
                               !playtest_mode && !spline_mode_active &&
                               active_tool == EditTool::geometry && !geo_plot_points.empty()) {
                        const f64 yrad = camera.yaw_deg * (3.14159265358979323846 / 180.0);
                        commit_plotted_geometry({std::sin(yrad), 0.0, std::cos(yrad)});
                    } else if (sc == SDL_SCANCODE_F && !playtest_mode && selected_placement >= 0 &&
                               static_cast<std::size_t>(selected_placement) < doc.placements.size()) {
                        const auto orig = placement_world_origin(selected_placement);
                        camera.focus_on(orig[0], orig[1], orig[2], 900.0);
                    }
                }
            }
        }
        if (!running) break;

        if (playtest_mode && session && session->ctx.game.in_race == 0) {
            start_or_stop_playtest();
        }
        if (session && step_one_tick) {
            step_one_tick = false;
            interp.capture_before_tick(session->ctx);
            session->step_race_tick();
            interp.capture_after_tick(session->ctx);
            session->clock.reset_accumulator();
        } else if (session && !sim_paused) {
            const int steps = (opts.tick_limit > 0) ? 1 : session->clock.accumulate_race_ns(dt_ns);
            for (int s = 0; s < steps; ++s) {
                interp.capture_before_tick(session->ctx);
                if (!session->step_race_tick()) break;
                interp.capture_after_tick(session->ctx);
            }
        }

        // Render 3D scene + overlays into OffscreenViewport
        gfx::LisaCamera active_cam = camera.to_lisa_camera();
        const enhanced::EnhancedViewportLayout vp_layout =
            enhanced::compute_viewport_layout(viewport.width(), viewport.height(), enh_cfg, false);
        const enhanced::CameraBasis cam_basis = enhanced::build_camera_basis(
            active_cam, vp_layout.views[0].w, vp_layout.views[0].h, vp_layout.scale_x,
            vp_layout.scale_y, vp_layout.depth_bias);
        if (request_drop_rect_face) {
            request_drop_rect_face = false;
            if (!playtest_mode && !spline_mode_active && active_tool == EditTool::geometry) {
                drop_quick_rect_face(cam_basis);
            }
        }

        // Update gizmo origin from selected placement (Move) or selected vertex (Grab Verts / Sculpt)
        auto selected_vertex_valid = [&]() -> bool {
            if (selected_placement < 0 ||
                static_cast<std::size_t>(selected_placement) >= doc.placements.size() ||
                selected_vertex < 0) {
                return false;
            }
            const i32 sm_idx =
                doc.placements[static_cast<std::size_t>(selected_placement)].submesh_index;
            return sm_idx >= 0 && static_cast<std::size_t>(sm_idx) < doc.submeshes.size() &&
                   static_cast<std::size_t>(selected_vertex) <
                       doc.submeshes[static_cast<std::size_t>(sm_idx)].vertices.size();
        };
        const bool vertex_gizmo_mode =
            !playtest_mode && !spline_mode_active &&
            (active_tool == EditTool::vertex_sculpt ||
             (active_tool == EditTool::geometry && geo_submode == GeoSubMode::grab_verts));
        const bool placement_gizmo_mode =
            !playtest_mode && !spline_mode_active && active_tool == EditTool::select_move &&
            selected_placement >= 0 &&
            static_cast<std::size_t>(selected_placement) < doc.placements.size();
        std::vector<SelectedVertexRef> face_group_verts;
        std::array<i32, 3> face_group_center{};
        const bool face_group_gizmo_mode =
            !playtest_mode && !spline_mode_active && active_tool == EditTool::geometry &&
            geo_submode == GeoSubMode::select_faces && !geo_selected_faces.empty() &&
            collect_unique_vertices_from_faces(doc, geo_selected_faces, face_group_verts,
                                               face_group_center);

        gizmo.visible = show_overlays && overlay_opts.show_gizmo &&
                        (placement_gizmo_mode || (vertex_gizmo_mode && selected_vertex_valid()) ||
                         face_group_gizmo_mode);
        if (gizmo.visible && placement_gizmo_mode) {
            gizmo.mode = gizmo_mode;
            const auto& sp = doc.placements[static_cast<std::size_t>(selected_placement)];
            if (gizmo_dragging) {
                if (gizmo_drag_mode == GizmoMode::translate) {
                    gizmo.origin = {
                        static_cast<f64>(sp.pos_x) + kWorldOffset + gizmo_drag_live_offset[0],
                        static_cast<f64>(sp.pos_y) + gizmo_drag_live_offset[1],
                        static_cast<f64>(sp.pos_z) + kWorldOffset + gizmo_drag_live_offset[2],
                    };
                } else {
                    gizmo.origin = gizmo_drag_origin;
                }
            } else if (session &&
                       static_cast<std::size_t>(selected_placement) <
                           session->ctx.world.scene.placements.size() &&
                       session->ctx.world.scene
                           .placements[static_cast<std::size_t>(selected_placement)]
                           .object.valid()) {
                const auto& lp =
                    session->ctx.world.scene.placements[static_cast<std::size_t>(selected_placement)]
                        .position;
                gizmo.origin = {static_cast<f64>(lp[0]), static_cast<f64>(lp[1]),
                                static_cast<f64>(lp[2])};
            } else {
                gizmo.origin = {sp.pos_x + kWorldOffset, static_cast<f64>(sp.pos_y),
                                sp.pos_z + kWorldOffset};
            }
            const f64 d = std::sqrt(
                std::pow(cam_basis.cam_pos[0] - gizmo.origin[0], 2) +
                std::pow(cam_basis.cam_pos[1] - gizmo.origin[1], 2) +
                std::pow(cam_basis.cam_pos[2] - gizmo.origin[2], 2));
            gizmo.axis_length = std::clamp(d * 0.16, 120.0, 900.0);
        } else if (gizmo.visible && vertex_gizmo_mode) {
            gizmo.mode = GizmoMode::translate;
            if (geo_vert_dragging && geo_drag_placement == selected_placement &&
                geo_drag_vert == selected_vertex) {
                gizmo.origin = {
                    static_cast<f64>(geo_drag_preview_world[0]) + kWorldOffset,
                    static_cast<f64>(geo_drag_preview_world[1]),
                    static_cast<f64>(geo_drag_preview_world[2]) + kWorldOffset,
                };
            } else {
                const auto& sp = doc.placements[static_cast<std::size_t>(selected_placement)];
                const auto& v = doc.submeshes[static_cast<std::size_t>(sp.submesh_index)]
                                    .vertices[static_cast<std::size_t>(selected_vertex)];
                gizmo.origin = {
                    static_cast<f64>(sp.pos_x + v.x) + kWorldOffset,
                    static_cast<f64>(sp.pos_y - v.y),
                    static_cast<f64>(sp.pos_z + v.z) + kWorldOffset,
                };
            }
            const f64 d = std::sqrt(
                std::pow(cam_basis.cam_pos[0] - gizmo.origin[0], 2) +
                std::pow(cam_basis.cam_pos[1] - gizmo.origin[1], 2) +
                std::pow(cam_basis.cam_pos[2] - gizmo.origin[2], 2));
            gizmo.axis_length = std::clamp(d * 0.13, 75.0, 460.0);
        } else if (gizmo.visible && face_group_gizmo_mode) {
            gizmo.mode = gizmo_mode;
            if (geo_face_dragging && geo_face_drag_mode == GizmoMode::translate) {
                gizmo.origin = {
                    static_cast<f64>(geo_face_drag_start_center[0] + geo_face_drag_delta[0]) +
                        kWorldOffset,
                    static_cast<f64>(geo_face_drag_start_center[1] + geo_face_drag_delta[1]),
                    static_cast<f64>(geo_face_drag_start_center[2] + geo_face_drag_delta[2]) +
                        kWorldOffset,
                };
            } else if (geo_face_dragging) {
                gizmo.origin = geo_face_drag_gizmo_origin;
            } else {
                gizmo.origin = {
                    static_cast<f64>(face_group_center[0]) + kWorldOffset,
                    static_cast<f64>(face_group_center[1]),
                    static_cast<f64>(face_group_center[2]) + kWorldOffset,
                };
            }
            const f64 d = std::sqrt(
                std::pow(cam_basis.cam_pos[0] - gizmo.origin[0], 2) +
                std::pow(cam_basis.cam_pos[1] - gizmo.origin[1], 2) +
                std::pow(cam_basis.cam_pos[2] - gizmo.origin[2], 2));
            gizmo.axis_length = std::clamp(d * 0.14, 85.0, 560.0);
        } else {
            gizmo.hovered_axis = -1;
        }

        if (session && viewport.ensure_size(desired_vp_w, desired_vp_h)) {
            if (classic_preview) {
                const u32 sw = session->ctx.primary_surface.width > 0
                                   ? static_cast<u32>(session->ctx.primary_surface.width)
                                   : 0u;
                const u32 sh = session->ctx.primary_surface.height > 0
                                   ? static_cast<u32>(session->ctx.primary_surface.height)
                                   : 0u;
                const u64 key = (1ull << 62) | (session->surface_gen & ((1ull << 62) - 1ull));
                frame_blitter.draw_indexed_4_3(viewport.width(), viewport.height(), sw, sh,
                                               session->ctx.primary_surface.pixels,
                                               session->ctx.primary_surface.palette, key,
                                               ui::BlitFilter::nearest, viewport.fbo());
            } else {
                enhanced::RaceRenderTarget target{};
                target.target_fbo = viewport.fbo();
                target.draw_hud = show_hud || playtest_mode;
                if (!playtest_mode) target.camera_override = &active_cam;
                const bool use_interp = (!sim_paused && opts.tick_limit == 0 && interp.ready());
                const f64 alpha = use_interp ? session->clock.interpolation_alpha(true) : 1.0;
                race_renderer.render_race(session->ctx, viewport.width(), viewport.height(),
                                          enh_cfg, use_interp ? &interp : nullptr, alpha, target);
                if (!playtest_mode && show_overlays) {
                    const auto cur_layout = enhanced::compute_viewport_layout(
                        viewport.width(), viewport.height(), enh_cfg, false);
                    const auto cur_basis = enhanced::build_camera_basis(
                        active_cam, cur_layout.views[0].w, cur_layout.views[0].h,
                        cur_layout.scale_x, cur_layout.scale_y, cur_layout.depth_bias);
                    overlays.begin(cur_basis);
                    std::array<f64, 3> sel_override{};
                    const std::array<f64, 3>* sel_override_ptr = nullptr;
                    if (gizmo_dragging && selected_placement >= 0 &&
                        static_cast<std::size_t>(selected_placement) < doc.placements.size()) {
                        sel_override = gizmo.origin;
                        sel_override_ptr = &sel_override;
                    }
                    overlays.draw_track_overlays(session->ctx, overlay_opts, open_walls,
                                                 selected_placement, selected_poly, selected_vertex,
                                                 gizmo, hovered_placement, pick_filter,
                                                 sel_override_ptr);
                    if (overlay_opts.show_cursor_3d && cursor_3d_valid) {
                        const f64 cdist = std::sqrt(
                            std::pow(cur_basis.cam_pos[0] - cursor_3d[0], 2) +
                            std::pow(cur_basis.cam_pos[1] - cursor_3d[1], 2) +
                            std::pow(cur_basis.cam_pos[2] - cursor_3d[2], 2));
                        overlays.draw_cursor_3d(cursor_3d, std::clamp(cdist * 0.055, 45.0, 260.0));
                    }
                    if (spline_mode_active) {
                        spline_ui.draw_overlays(overlays, spline_proj);
                    }
                    if (!spline_mode_active && active_tool == EditTool::geometry) {
                        auto to_shifted = [](const std::array<i32, 3>& pt) -> std::array<f64, 3> {
                            return {static_cast<f64>(pt[0]) + kWorldOffset,
                                    static_cast<f64>(pt[1]),
                                    static_cast<f64>(pt[2]) + kWorldOffset};
                        };
                        // Multi-selected faces highlight (magenta-orange fill + crisp outline)
                        for (const auto& sf : geo_selected_faces) {
                            if (sf.placement_index < 0 ||
                                static_cast<std::size_t>(sf.placement_index) >=
                                    doc.placements.size()) {
                                continue;
                            }
                            const auto& sp =
                                doc.placements[static_cast<std::size_t>(sf.placement_index)];
                            if (sp.submesh_index < 0 ||
                                static_cast<std::size_t>(sp.submesh_index) >= doc.submeshes.size()) {
                                continue;
                            }
                            const auto& sm = doc.submeshes[static_cast<std::size_t>(sp.submesh_index)];
                            if (sf.poly_index < 0 ||
                                static_cast<std::size_t>(sf.poly_index) >= sm.polygons.size()) {
                                continue;
                            }
                            const auto& poly = sm.polygons[static_cast<std::size_t>(sf.poly_index)];
                            if (poly.vi0 >= sm.vertices.size() || poly.vi1 >= sm.vertices.size() ||
                                poly.vi2 >= sm.vertices.size()) {
                                continue;
                            }
                            auto v_shifted = [&](u32 vi) -> std::array<f64, 3> {
                                const auto& v = sm.vertices[vi];
                                return {static_cast<f64>(sp.pos_x + v.x) + kWorldOffset,
                                        static_cast<f64>(sp.pos_y - v.y),
                                        static_cast<f64>(sp.pos_z + v.z) + kWorldOffset};
                            };
                            const auto a = v_shifted(poly.vi0);
                            const auto b = v_shifted(poly.vi1);
                            const auto c = v_shifted(poly.vi2);
                            overlays.add_triangle(a, b, c, {1.0f, 0.35f, 0.78f, 0.34f});
                            overlays.add_line(a, b, {1.0f, 0.55f, 0.90f, 1.0f});
                            overlays.add_line(b, c, {1.0f, 0.55f, 0.90f, 1.0f});
                            overlays.add_line(c, a, {1.0f, 0.55f, 0.90f, 1.0f});
                        }
                        // Interactive Vertex Grab handles & live drag preview
                        if (geo_submode == GeoSubMode::grab_verts && selected_placement >= 0 &&
                            static_cast<std::size_t>(selected_placement) < doc.placements.size()) {
                            const auto& sp =
                                doc.placements[static_cast<std::size_t>(selected_placement)];
                            if (sp.submesh_index >= 0 &&
                                static_cast<std::size_t>(sp.submesh_index) < doc.submeshes.size()) {
                                const auto& sm =
                                    doc.submeshes[static_cast<std::size_t>(sp.submesh_index)];
                                for (std::size_t vi = 0; vi < sm.vertices.size(); ++vi) {
                                    const auto& v = sm.vertices[vi];
                                    const std::array<f64, 3> ws{
                                        static_cast<f64>(sp.pos_x + v.x) + kWorldOffset,
                                        static_cast<f64>(sp.pos_y - v.y),
                                        static_cast<f64>(sp.pos_z + v.z) + kWorldOffset,
                                    };
                                    const f64 dist = std::sqrt(
                                        std::pow(cur_basis.cam_pos[0] - ws[0], 2) +
                                        std::pow(cur_basis.cam_pos[1] - ws[1], 2) +
                                        std::pow(cur_basis.cam_pos[2] - ws[2], 2));
                                    const f64 hsize = std::clamp(dist * 0.022, 14.0, 70.0);
                                    const bool is_sel = (static_cast<i32>(vi) == selected_vertex);
                                    const bool is_hov =
                                        (static_cast<i32>(vi) == geo_hover_vert) ||
                                        (geo_vert_dragging &&
                                         geo_drag_placement == selected_placement &&
                                         static_cast<i32>(vi) == geo_drag_vert);
                                    const std::array<f32, 4> hcol =
                                        is_hov ? std::array<f32, 4>{1.0f, 0.98f, 0.35f, 1.0f}
                                               : is_sel ? std::array<f32, 4>{1.0f, 0.78f, 0.15f, 1.0f}
                                                        : std::array<f32, 4>{0.15f, 0.95f, 1.0f, 1.0f};
                                    overlays.add_cross(
                                        ws, (is_hov || is_sel) ? hsize * 1.4 : hsize, hcol);
                                }
                            }
                        }
                        if (geo_bridge_a >= 0 &&
                            static_cast<std::size_t>(geo_bridge_a) < doc.placements.size()) {
                            overlays.add_cross(placement_world_origin(geo_bridge_a), 95.0,
                                               {1.0f, 0.72f, 0.15f, 1.0f});
                        }
                        if (geo_bridge_b >= 0 &&
                            static_cast<std::size_t>(geo_bridge_b) < doc.placements.size()) {
                            overlays.add_cross(placement_world_origin(geo_bridge_b), 95.0,
                                               {0.20f, 0.90f, 1.0f, 1.0f});
                        }
                        if (!geo_plot_points.empty()) {
                            for (std::size_t pi = 0; pi < geo_plot_points.size(); ++pi) {
                                const auto sp = to_shifted(geo_plot_points[pi]);
                                overlays.add_cross(sp, 36.0, {1.0f, 0.92f, 0.20f, 1.0f});
                                if (pi > 0) {
                                    overlays.add_line(to_shifted(geo_plot_points[pi - 1]), sp,
                                                      {0.25f, 0.95f, 1.0f, 0.95f});
                                }
                            }
                            std::vector<WorldTriangle> preview_tris;
                            const std::array<f64, 3> cur_fwd{
                                cur_basis.view_mat[6], cur_basis.view_mat[7],
                                cur_basis.view_mat[8]};
                            if (build_plotted_triangles(
                                    geo_plot_points, static_cast<PlotMode>(geo_plot_mode),
                                    make_geo_brush(), cur_fwd, preview_tris, nullptr)) {
                                for (const auto& t : preview_tris) {
                                    const auto a = to_shifted(t.v[0]);
                                    const auto b = to_shifted(t.v[1]);
                                    const auto c = to_shifted(t.v[2]);
                                    overlays.add_triangle(a, b, c, {0.20f, 0.95f, 0.45f, 0.32f});
                                    overlays.add_line(a, b, {0.35f, 1.0f, 0.55f, 0.95f});
                                    overlays.add_line(b, c, {0.35f, 1.0f, 0.55f, 0.95f});
                                    overlays.add_line(c, a, {0.35f, 1.0f, 0.55f, 0.95f});
                                }
                            }
                        }
                        if (geo_submode == GeoSubMode::plot_points && geo_hover_valid) {
                            const auto hp = to_shifted(geo_hover_pt);
                            const std::array<f32, 4> col =
                                geo_hover_snapped ? std::array<f32, 4>{0.20f, 1.0f, 0.35f, 1.0f}
                                                  : std::array<f32, 4>{0.95f, 0.95f, 0.95f, 0.95f};
                            overlays.add_cross(hp, geo_hover_snapped ? 48.0 : 32.0, col);
                            if (!geo_plot_points.empty()) {
                                overlays.add_line(to_shifted(geo_plot_points.back()), hp,
                                                  {1.0f, 0.92f, 0.25f, 0.85f});
                            }
                        }
                    }
                    if (!spline_mode_active && geo_vert_dragging && geo_drag_placement >= 0 &&
                        static_cast<std::size_t>(geo_drag_placement) < doc.placements.size() &&
                        geo_drag_vert >= 0) {
                        const auto& sp =
                            doc.placements[static_cast<std::size_t>(geo_drag_placement)];
                        if (sp.submesh_index >= 0 &&
                            static_cast<std::size_t>(sp.submesh_index) < doc.submeshes.size()) {
                            const auto& sm =
                                doc.submeshes[static_cast<std::size_t>(sp.submesh_index)];
                            const std::array<f64, 3> preview_s{
                                static_cast<f64>(geo_drag_preview_world[0]) + kWorldOffset,
                                static_cast<f64>(geo_drag_preview_world[1]),
                                static_cast<f64>(geo_drag_preview_world[2]) + kWorldOffset,
                            };
                            const std::array<f64, 3> start_s{
                                static_cast<f64>(geo_drag_start_world[0]) + kWorldOffset,
                                static_cast<f64>(geo_drag_start_world[1]),
                                static_cast<f64>(geo_drag_start_world[2]) + kWorldOffset,
                            };
                            for (const auto& poly : sm.polygons) {
                                if (poly.vi0 >= sm.vertices.size() ||
                                    poly.vi1 >= sm.vertices.size() ||
                                    poly.vi2 >= sm.vertices.size()) {
                                    continue;
                                }
                                if (static_cast<i32>(poly.vi0) != geo_drag_vert &&
                                    static_cast<i32>(poly.vi1) != geo_drag_vert &&
                                    static_cast<i32>(poly.vi2) != geo_drag_vert) {
                                    continue;
                                }
                                auto dv = [&](u32 vi) -> std::array<f64, 3> {
                                    if (static_cast<i32>(vi) == geo_drag_vert) return preview_s;
                                    const auto& v = sm.vertices[vi];
                                    return {static_cast<f64>(sp.pos_x + v.x) + kWorldOffset,
                                            static_cast<f64>(sp.pos_y - v.y),
                                            static_cast<f64>(sp.pos_z + v.z) + kWorldOffset};
                                };
                                const auto a = dv(poly.vi0);
                                const auto b = dv(poly.vi1);
                                const auto c = dv(poly.vi2);
                                overlays.add_triangle(a, b, c, {0.25f, 1.0f, 0.45f, 0.35f});
                                overlays.add_line(a, b, {0.40f, 1.0f, 0.55f, 1.0f});
                                overlays.add_line(b, c, {0.40f, 1.0f, 0.55f, 1.0f});
                                overlays.add_line(c, a, {0.40f, 1.0f, 0.55f, 1.0f});
                            }
                            overlays.add_line(start_s, preview_s, {1.0f, 0.90f, 0.25f, 0.90f});
                            const f64 pdist = std::sqrt(
                                std::pow(cur_basis.cam_pos[0] - preview_s[0], 2) +
                                std::pow(cur_basis.cam_pos[1] - preview_s[1], 2) +
                                std::pow(cur_basis.cam_pos[2] - preview_s[2], 2));
                            const f64 psize = std::clamp(pdist * 0.032, 22.0, 96.0);
                            if (geo_drag_snap_hit.hit) {
                                overlays.add_cross(preview_s, psize, {0.15f, 1.0f, 0.30f, 1.0f});
                                const f64 b = psize * 0.55;
                                overlays.add_box(
                                    {preview_s[0] - b, preview_s[1] - b, preview_s[2] - b},
                                    {preview_s[0] + b, preview_s[1] + b, preview_s[2] + b},
                                    {0.15f, 1.0f, 0.30f, 1.0f});
                            } else {
                                overlays.add_cross(preview_s, psize * 0.75,
                                                   {1.0f, 0.95f, 0.25f, 1.0f});
                            }
                        }
                    }
                    // Live 3D preview when rotating or scaling a placement
                    if (!spline_mode_active && gizmo_dragging &&
                        gizmo_drag_mode != GizmoMode::translate && gizmo_drag_placement >= 0 &&
                        static_cast<std::size_t>(gizmo_drag_placement) < doc.placements.size()) {
                        const auto& sp =
                            doc.placements[static_cast<std::size_t>(gizmo_drag_placement)];
                        if (sp.submesh_index >= 0 &&
                            static_cast<std::size_t>(sp.submesh_index) < doc.submeshes.size()) {
                            const auto& sm =
                                doc.submeshes[static_cast<std::size_t>(sp.submesh_index)];
                            const int rot_ax = (gizmo_drag_mode == GizmoMode::rotate)
                                                   ? gizmo.active_axis
                                                   : -1;
                            const f64 rot_ang = (gizmo_drag_mode == GizmoMode::rotate)
                                                    ? gizmo_drag_rot_applied
                                                    : 0.0;
                            const std::array<f64, 3> scl =
                                (gizmo_drag_mode == GizmoMode::scale)
                                    ? gizmo_drag_scale
                                    : std::array<f64, 3>{1.0, 1.0, 1.0};
                            const auto preview_sm = transform_submesh_around_pivot(
                                sp, sm, gizmo_drag_pivot_unshifted, rot_ax, rot_ang, scl);
                            const std::array<f64, 3> off{
                                static_cast<f64>(sp.pos_x) + kWorldOffset +
                                    gizmo_drag_live_offset[0],
                                static_cast<f64>(sp.pos_y) + gizmo_drag_live_offset[1],
                                static_cast<f64>(sp.pos_z) + kWorldOffset +
                                    gizmo_drag_live_offset[2],
                            };
                            for (const auto& poly : preview_sm.polygons) {
                                if (poly.vi0 >= preview_sm.vertices.size() ||
                                    poly.vi1 >= preview_sm.vertices.size() ||
                                    poly.vi2 >= preview_sm.vertices.size()) {
                                    continue;
                                }
                                auto pv = [&](u32 vi) -> std::array<f64, 3> {
                                    const auto& v = preview_sm.vertices[vi];
                                    return {off[0] + v.x, off[1] - v.y, off[2] + v.z};
                                };
                                const auto a = pv(poly.vi0);
                                const auto b = pv(poly.vi1);
                                const auto c = pv(poly.vi2);
                                overlays.add_triangle(a, b, c, {0.25f, 1.0f, 0.45f, 0.34f});
                                overlays.add_line(a, b, {0.40f, 1.0f, 0.55f, 1.0f});
                                overlays.add_line(b, c, {0.40f, 1.0f, 0.55f, 1.0f});
                                overlays.add_line(c, a, {0.40f, 1.0f, 0.55f, 1.0f});
                            }
                        }
                    }
                    if (!spline_mode_active && geo_face_dragging && !geo_face_drag_verts.empty()) {
                        auto is_moving_vert = [&](i32 plc_idx, u32 vi) -> bool {
                            const SelectedVertexRef key{plc_idx, static_cast<i32>(vi)};
                            return std::find(geo_face_drag_verts.begin(), geo_face_drag_verts.end(),
                                             key) != geo_face_drag_verts.end();
                        };
                        std::vector<i32> touched_plcs;
                        for (const auto& r : geo_face_drag_verts) {
                            if (std::find(touched_plcs.begin(), touched_plcs.end(),
                                          r.placement_index) == touched_plcs.end()) {
                                touched_plcs.push_back(r.placement_index);
                            }
                        }
                        const std::array<f64, 3> fpivot{
                            static_cast<f64>(geo_face_drag_start_center[0]),
                            static_cast<f64>(geo_face_drag_start_center[1]),
                            static_cast<f64>(geo_face_drag_start_center[2]),
                        };
                        for (i32 pi : touched_plcs) {
                            if (pi < 0 || static_cast<std::size_t>(pi) >= doc.placements.size()) {
                                continue;
                            }
                            const auto& sp = doc.placements[static_cast<std::size_t>(pi)];
                            if (sp.submesh_index < 0 ||
                                static_cast<std::size_t>(sp.submesh_index) >= doc.submeshes.size()) {
                                continue;
                            }
                            const auto& sm = doc.submeshes[static_cast<std::size_t>(sp.submesh_index)];
                            for (const auto& poly : sm.polygons) {
                                if (poly.vi0 >= sm.vertices.size() ||
                                    poly.vi1 >= sm.vertices.size() ||
                                    poly.vi2 >= sm.vertices.size()) {
                                    continue;
                                }
                                const bool m0 = is_moving_vert(pi, poly.vi0);
                                const bool m1 = is_moving_vert(pi, poly.vi1);
                                const bool m2 = is_moving_vert(pi, poly.vi2);
                                if (!m0 && !m1 && !m2) continue;
                                auto fv = [&](u32 vi, bool moving) -> std::array<f64, 3> {
                                    const auto& v = sm.vertices[vi];
                                    std::array<i32, 3> wp{sp.pos_x + v.x, sp.pos_y - v.y,
                                                          sp.pos_z + v.z};
                                    if (moving) {
                                        if (geo_face_drag_mode == GizmoMode::translate) {
                                            wp[0] += geo_face_drag_delta[0];
                                            wp[1] += geo_face_drag_delta[1];
                                            wp[2] += geo_face_drag_delta[2];
                                        } else if (geo_face_drag_mode == GizmoMode::rotate) {
                                            wp = rotate_point_around_axis(
                                                wp, fpivot, geo_face_drag_axis,
                                                geo_face_drag_rot_applied);
                                        } else {
                                            wp = scale_point_around_pivot(wp, fpivot,
                                                                          geo_face_drag_scale);
                                        }
                                    }
                                    return {
                                        static_cast<f64>(wp[0]) + kWorldOffset,
                                        static_cast<f64>(wp[1]),
                                        static_cast<f64>(wp[2]) + kWorldOffset,
                                    };
                                };
                                const auto a = fv(poly.vi0, m0);
                                const auto b = fv(poly.vi1, m1);
                                const auto c = fv(poly.vi2, m2);
                                overlays.add_triangle(a, b, c, {0.25f, 1.0f, 0.45f, 0.35f});
                                overlays.add_line(a, b, {0.40f, 1.0f, 0.55f, 1.0f});
                                overlays.add_line(b, c, {0.40f, 1.0f, 0.55f, 1.0f});
                                overlays.add_line(c, a, {0.40f, 1.0f, 0.55f, 1.0f});
                            }
                        }
                        if (geo_face_drag_mode == GizmoMode::translate) {
                            const std::array<f64, 3> s0{
                                static_cast<f64>(geo_face_drag_start_center[0]) + kWorldOffset,
                                static_cast<f64>(geo_face_drag_start_center[1]),
                                static_cast<f64>(geo_face_drag_start_center[2]) + kWorldOffset,
                            };
                            const std::array<f64, 3> s1{
                                s0[0] + static_cast<f64>(geo_face_drag_delta[0]),
                                s0[1] + static_cast<f64>(geo_face_drag_delta[1]),
                                s0[2] + static_cast<f64>(geo_face_drag_delta[2]),
                            };
                            overlays.add_line(s0, s1, {1.0f, 0.90f, 0.25f, 0.90f});
                        }
                    }
                    overlays.flush(viewport.fbo(), viewport.width(), viewport.height());
                }
            }
        }

        // ImGui UI frame
        host.begin_frame();
        if (!layout_checked || reset_layout_requested) {
            const ImGuiID dock_id = host.dockspace_id();
            ImGuiDockNode* node = dock_id ? ImGui::DockBuilderGetNode(dock_id) : nullptr;
            const bool missing_guide =
                (ImGui::FindWindowSettingsByID(ImHashStr("Tool Guide")) == nullptr);
            if (reset_layout_requested || !node || !node->IsSplitNode() || missing_guide) {
                build_default_dock_layout(dock_id);
            }
            layout_checked = true;
            reset_layout_requested = false;
        }
        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::BeginMenu("Open Retail Track")) {
                    for (int t = 0; t < 7; ++t) {
                        if (ImGui::MenuItem(kTrackNames[t], nullptr,
                                            !spline_mode_active && doc.manifest.base_track == t)) {
                            load_retail_track(t);
                        }
                    }
                    ImGui::EndMenu();
                }
                ImGui::Separator();
                if (ImGui::MenuItem("New Spline Track (Oval)")) load_spline_template(0);
                if (ImGui::MenuItem("New Spline Track (Figure-8)")) load_spline_template(1);
                if (ImGui::MenuItem("New Spline Track (Forked)")) load_spline_template(2);
                ImGui::Separator();
                if (ImGui::MenuItem("Save Overlay", "Ctrl+S")) save_current_overlay();
                if (ImGui::MenuItem("Save Overlay As...", "Ctrl+Shift+S", false,
                                    !opts.profile_dir.empty())) {
                    begin_save_as();
                }
                if (ImGui::MenuItem("Save as Fixed Standard Track", nullptr, false,
                                    !spline_mode_active && !opts.profile_dir.empty())) {
                    save_as_fixed_standard();
                }
                if (ImGui::MenuItem("Use All Fixed Standard Tracks", nullptr, false,
                                    !opts.profile_dir.empty())) {
                    apply_all_fixed_standard_overrides();
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Reload Track")) recompile_and_preview(true);
                if (ImGui::MenuItem("Revert Current Track to Retail")) {
                    load_retail_track(active_track);
                }
                if (ImGui::MenuItem("Remove All Standard Track Customizations...", nullptr, false,
                                    !opts.profile_dir.empty())) {
                    open_remove_custom_modal = true;
                }
                ImGui::Separator();
                if (opts.allow_return_to_menu && ImGui::MenuItem("Return to Main Menu")) {
                    exit_action = EditorExitAction::return_to_main_menu;
                    running = false;
                }
                if (ImGui::MenuItem("Exit App", "Alt+F4")) {
                    exit_action = EditorExitAction::quit_app;
                    running = false;
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Edit")) {
                const bool can_edit = !spline_mode_active && !playtest_mode;
                if (ImGui::MenuItem("Undo", "Ctrl+Z", false, can_edit && commands.can_undo())) {
                    if (commands.undo(doc)) {
                        clamp_selection();
                        recompile_and_preview(true);
                    }
                }
                if (ImGui::MenuItem("Redo", "Ctrl+Y", false, can_edit && commands.can_redo())) {
                    if (commands.redo(doc)) {
                        clamp_selection();
                        recompile_and_preview(true);
                    }
                }
                ImGui::Separator();
                const bool has_sel =
                    can_edit && selected_placement >= 0 &&
                    static_cast<std::size_t>(selected_placement) < doc.placements.size();
                if (ImGui::MenuItem("Duplicate Selected", "Ctrl+D", false, has_sel)) {
                    duplicate_selected_placement(false);
                }
                if (ImGui::MenuItem("Duplicate at 3D Cursor", nullptr, false,
                                    has_sel && cursor_3d_valid)) {
                    duplicate_selected_placement(true);
                }
                if (ImGui::MenuItem("Move Selected to 3D Cursor", nullptr, false,
                                    has_sel && cursor_3d_valid)) {
                    move_selected_to_cursor();
                }
                if (ImGui::MenuItem("Delete Selected", "Del", false, has_sel)) {
                    commands.execute(std::make_unique<DeletePlacementCmd>(selected_placement), doc);
                    selected_placement = -1;
                    selected_poly = -1;
                    selected_vertex = -1;
                    pos_frame_cursor = 0;
                    recompile_and_preview(true);
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("View")) {
                if (ImGui::MenuItem("Show Track Overlays", "O", &show_overlays) && !show_overlays) {
                    gizmo_dragging = false;
                    gizmo.active_axis = -1;
                    gizmo.hovered_axis = -1;
                }
                ImGui::Separator();
                ImGui::MenuItem("Road Sequence Graph", nullptr, &overlay_opts.show_road_sequence);
                ImGui::MenuItem("AI .TRI Spline Rails", nullptr, &overlay_opts.show_ai_splines);
                ImGui::MenuItem("Auto-Derived Wall Edges", nullptr, &overlay_opts.show_open_walls);
                ImGui::MenuItem(".SRF Grid (512u)", nullptr, &overlay_opts.show_srf_grid);
                ImGui::MenuItem("Surface Material Tint", nullptr, &overlay_opts.show_srf_materials);
                ImGui::MenuItem(".PLC Markers", nullptr, &overlay_opts.show_plc_markers);
                ImGui::MenuItem(".POS Animation Paths", nullptr, &overlay_opts.show_pos_paths);
                ImGui::MenuItem("Highlight Selectable Geometry", nullptr,
                                &overlay_opts.show_selectable_highlight);
                ImGui::MenuItem("3D Translate Gizmo", nullptr, &overlay_opts.show_gizmo);
                ImGui::MenuItem("3D Cursor (MMB Click)", nullptr, &overlay_opts.show_cursor_3d);
                ImGui::Separator();
                if (ImGui::MenuItem("Camera: Free-Fly", "1",
                                    camera.mode == EditorCameraMode::free_fly)) {
                    camera.set_mode(EditorCameraMode::free_fly);
                }
                if (ImGui::MenuItem("Camera: Orbit", "2",
                                    camera.mode == EditorCameraMode::orbit)) {
                    camera.set_mode(EditorCameraMode::orbit);
                }
                if (ImGui::MenuItem("Camera: Top-Down", "3",
                                    camera.mode == EditorCameraMode::top_down)) {
                    camera.set_mode(EditorCameraMode::top_down);
                }
                ImGui::Separator();
                ImGui::MenuItem("Original 320x200 Preview", "F1", &classic_preview);
                ImGui::MenuItem("Show HUD", nullptr, &show_hud);
                ImGui::Separator();
                if (ImGui::MenuItem("Reset Workspace Layout")) {
                    reset_layout_requested = true;
                    show_browser = true;
                    show_outliner = true;
                    show_inspector = true;
                    show_palette = true;
                    show_diagnostics = true;
                    help_state.show_tool_guide = true;
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Playtest")) {
                if (ImGui::MenuItem(playtest_mode ? "Stop Playtest" : "Start Playtest", "F5")) {
                    start_or_stop_playtest();
                }
                ImGui::MenuItem("AI Opponents", nullptr, &playtest_ai);
                if (ImGui::MenuItem("Drop Car at 3D Cursor", nullptr, false,
                                    playtest_mode && session && cursor_3d_valid &&
                                        !session->ctx.world.racers.empty())) {
                    drop_player_car_at(cursor_3d);
                }
                if (ImGui::MenuItem("Drop Car at Camera", nullptr, false,
                                    playtest_mode && session && !session->ctx.world.racers.empty())) {
                    drop_player_car_at(camera.position);
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Tools")) {
                ImGui::MenuItem("Track Browser", nullptr, &show_browser);
                ImGui::MenuItem("Outliner", nullptr, &show_outliner);
                ImGui::MenuItem("Inspector", nullptr, &show_inspector);
                ImGui::MenuItem("Textures & Props", nullptr, &show_palette);
                ImGui::MenuItem("Validation / Diagnostics", nullptr, &show_diagnostics);
                ImGui::MenuItem("Tool Guide", nullptr, &help_state.show_tool_guide);
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Help")) {
                ImGui::MenuItem("Editor Manual", "F2", &help_state.show_manual);
                ImGui::MenuItem("Tool Guide Panel", nullptr, &help_state.show_tool_guide);
                if (ImGui::MenuItem("Shortcuts & Controls")) {
                    help_state.open_manual_chapter(10);
                }
                ImGui::Separator();
                if (ImGui::BeginMenu("Inspect Topic in Tool Guide")) {
                    for (int ti = 0; ti < static_cast<int>(HelpTopic::count); ++ti) {
                        const auto topic = static_cast<HelpTopic>(ti);
                        if (ImGui::MenuItem(help_topic_name(topic))) {
                            help_state.inspect(topic);
                        }
                    }
                    ImGui::EndMenu();
                }
                ImGui::EndMenu();
            }
            ImGui::SameLine(std::max(360.0f, ImGui::GetWindowWidth() - 445.0f));
            if (ImGui::SmallButton("? Manual")) {
                help_state.show_manual = !help_state.show_manual;
            }
            attach_item_help(help_state, "Track Editor Manual",
                             "Open the full searchable in-app manual with controls, archetype tags, materials, and limits.",
                             "F2");
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.30f, 1.0f), "[WIP]");
            attach_item_help(help_state, "Work in Progress (WIP)",
                             "The Track Editor is under active development. Edits save as non-destructive overlays under <profile>/tracks/ and never modify retail data.",
                             nullptr);
            ImGui::SameLine();
            ImGui::TextColored(playtest_mode ? ImVec4(0.35f, 1.0f, 0.45f, 1.0f)
                                             : ImVec4(0.85f, 0.85f, 0.90f, 1.0f),
                               "%s%s", playtest_mode ? "[PLAYTEST] " : "",
                               commands.dirty() ? "* Unsaved" : "Clean");
            ImGui::EndMainMenuBar();
        }

        // Scene Viewport Window
        ImGui::SetNextWindowSize(ImVec2(960.0f, 600.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Scene Viewport");
        {
            i32 cur_track = std::clamp<i32>(active_track, 0, 6);
            ImGui::SetNextItemWidth(210.0f);
            if (ImGui::Combo("##vp_track", &cur_track, kTrackNames, 7)) {
                load_retail_track(cur_track);
            }
            attach_item_help(help_state, "Active Retail Track",
                             "Switch the loaded retail base track (read-only). Saved overlays live in Track Browser.",
                             nullptr, HelpTopic::save_export);
            ImGui::SameLine();
            const char* tool_labels[] = {"Move", "Paint", "Sculpt", "Geo", ".TRI", ".POS", "Spline"};
            const char* tool_tips[] = {
                "Select placements and drag them with the 3D translate gizmo (arrows + 2-axis squares).",
                "Left-click triangles to paint surface material, opcode, and texture page.",
                "Select mesh vertices and move them with the 3D Vertex Gizmo, Raise/Lower, or Move to 3D Cursor.",
                "Auto-Bridge gaps between road chunks, spawn primitives at 3D Cursor, plot arbitrary geometry, or edit mesh polygons.",
                "Inspect and edit per-chunk .TRI AI racing spline gates and rail vertices.",
                "Inspect and edit cyclic 36 Hz .POS animation keyframe paths.",
                "Create or edit a parametric closed 3D spline ribbon track.",
            };
            for (int t = 0; t < 7; ++t) {
                if (t > 0) ImGui::SameLine();
                const bool disabled_in_spline =
                    spline_mode_active && (static_cast<EditTool>(t) != EditTool::spline_creator);
                const bool active = (static_cast<int>(active_tool) == t);
                ImGui::BeginDisabled(disabled_in_spline);
                if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.80f, 0.30f, 0.16f, 1.0f));
                if (ImGui::SmallButton(tool_labels[t])) {
                    active_tool = static_cast<EditTool>(t);
                    if (active_tool == EditTool::spline_creator) spline_mode_active = true;
                    if (active_tool != EditTool::geometry && active_tool != EditTool::vertex_sculpt) {
                        geo_vert_dragging = false;
                        geo_drag_axis = -1;
                        geo_face_dragging = false;
                        geo_face_drag_axis = -1;
                        geo_face_drag_verts.clear();
                        gizmo.active_axis = -1;
                        geo_hover_vert = -1;
                    }
                }
                if (active) ImGui::PopStyleColor();
                ImGui::EndDisabled();
                attach_item_help(help_state, help_topic_name(active_tool_to_help_topic(t)),
                                 tool_tips[t], nullptr, active_tool_to_help_topic(t));
            }
            ImGui::SameLine();
            ImGui::TextDisabled("| Pick:");
            const char* pick_labels[] = {"All", "Props", "Road"};
            const char* pick_tips[] = {
                "Pick both road chunks and standalone props. Props show subtle full-geometry highlights.",
                "Pick ONLY standalone props (tag >= 150) with padded hit boxes; ignores road chunks.",
                "Pick ONLY road and static world geometry (tag < 150); ignores props.",
            };
            for (int pf = 0; pf < 3; ++pf) {
                ImGui::SameLine();
                const bool active = (static_cast<int>(pick_filter) == pf);
                if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.55f, 0.78f, 1.0f));
                if (ImGui::SmallButton(pick_labels[pf])) {
                    pick_filter = static_cast<PickFilter>(pf);
                    hovered_placement = -1;
                }
                if (active) ImGui::PopStyleColor();
                attach_item_help(help_state, pick_labels[pf], pick_tips[pf], nullptr,
                                 HelpTopic::pick_filter);
            }
            ImGui::SameLine();
            ImGui::TextDisabled("| Gz:");
            const char* gz_labels[] = {"Pos", "Rot", "Scl"};
            const char* gz_tips[] = {
                "Translate Gizmo (4): move placements, face groups, or vertices along X/Y/Z arrows or XY/XZ/YZ planes.",
                "Rotate Gizmo (5): rotate placements or selected face groups around X/Y/Z rings (hold Shift for 15 deg snap).",
                "Scale Gizmo (6): scale placements or selected face groups along X/Y/Z, XY/XZ/YZ, or uniform center cube (Shift for 0.1x snap).",
            };
            const char* gz_keys[] = {"4", "5", "6"};
            for (int gm = 0; gm < 3; ++gm) {
                ImGui::SameLine();
                const bool active = (static_cast<int>(gizmo_mode) == gm);
                if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.75f, 0.50f, 0.14f, 1.0f));
                if (ImGui::SmallButton(gz_labels[gm])) {
                    gizmo_mode = static_cast<GizmoMode>(gm);
                }
                if (active) ImGui::PopStyleColor();
                attach_item_help(help_state, gz_labels[gm], gz_tips[gm], gz_keys[gm],
                                 HelpTopic::move_tool);
            }
            ImGui::SameLine();
            ImGui::TextDisabled("|");
            ImGui::SameLine();
            if (ImGui::SmallButton(playtest_mode ? "Stop (F5)" : "Play (F5)")) {
                start_or_stop_playtest();
            }
            attach_item_help(help_state, "Instant Playtest",
                             "Compile track and drive inside the viewport at locked 36 Hz physics + smooth interpolation.",
                             "F5", HelpTopic::playtest);
            if (playtest_mode && cursor_3d_valid) {
                ImGui::SameLine();
                if (ImGui::SmallButton("Drop @ Cursor")) {
                    drop_player_car_at(cursor_3d);
                }
                attach_item_help(help_state, "Drop Car at 3D Cursor",
                                 "Teleport your car to the MMB 3D Crosshair aligned to the nearest road heading.",
                                 nullptr, HelpTopic::playtest);
            }
            ImGui::SameLine();
            if (ImGui::SmallButton(sim_paused ? "Resume" : "Pause")) {
                sim_paused = !sim_paused;
                if (session) session->clock.reset_accumulator();
                interp.reset();
                last_ns = SDL_GetTicksNS();
            }
            attach_item_help(help_state, "Pause / Resume Simulation",
                             "Run or freeze the live 36 Hz race simulation and .POS animations in Edit Mode.",
                             nullptr, HelpTopic::playtest);
            ImGui::SameLine();
            if (ImGui::SmallButton("Step")) {
                sim_paused = true;
                step_one_tick = true;
            }
            attach_item_help(help_state, "Step One Tick",
                             "Advance the simulation by exactly one 28 ms (~36 Hz) tick.",
                             nullptr, HelpTopic::playtest);
            ImGui::SameLine();
            ImGui::Checkbox("SeamLock", &seam_lock);
            attach_item_help(help_state, "Seam-Lock",
                             "Move adjacent road chunk boundary vertices within 16u together so sculpting never creates invisible walls.",
                             nullptr, HelpTopic::seam_lock);
            ImGui::SameLine();
            if (show_overlays) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.55f, 0.78f, 1.0f));
            }
            if (ImGui::SmallButton("Overlays")) {
                show_overlays = !show_overlays;
                if (!show_overlays) {
                    gizmo_dragging = false;
                    gizmo.active_axis = -1;
                    gizmo.hovered_axis = -1;
                    geo_vert_dragging = false;
                    geo_drag_axis = -1;
                    geo_face_dragging = false;
                    geo_face_drag_axis = -1;
                    geo_face_drag_verts.clear();
                    geo_hover_vert = -1;
                }
            }
            if (show_overlays) ImGui::PopStyleColor();
            attach_item_help(help_state, "Toggle Track Overlays",
                             "Show or hide all 3D track overlays (road sequence graph, highlights, markers, gizmo, 3D cursor) to preview the clean track.",
                             "O", HelpTopic::pick_filter);
            ImGui::SameLine();
            ImGui::TextDisabled("| %s", status_msg.c_str());
            ImGui::Separator();

            const ImVec2 avail = ImGui::GetContentRegionAvail();
            const ImVec2 draw_sz(std::max(avail.x, 320.0f), std::max(avail.y, 240.0f));
            if (avail.x >= 64.0f && avail.y >= 64.0f) {
                desired_vp_w = static_cast<i32>(avail.x);
                desired_vp_h = static_cast<i32>(avail.y);
            }
            vp_img_min = ImGui::GetCursorScreenPos();
            vp_img_size = draw_sz;
            if (viewport.valid()) {
                const ImTextureID tid = static_cast<ImTextureID>(
                    static_cast<std::uintptr_t>(viewport.color_texture()));
                ImGui::Image(tid, draw_sz, ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
            } else {
                ImGui::TextDisabled("Viewport initializing...");
            }
            vp_hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
            vp_focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows);

            // Continue or commit an active placement gizmo drag (Translate / Rotate / Scale).
            if (!playtest_mode && gizmo_dragging) {
                static constexpr std::array<std::array<f64, 3>, 3> kAxes = {
                    std::array<f64, 3>{1.0, 0.0, 0.0},
                    std::array<f64, 3>{0.0, 1.0, 0.0},
                    std::array<f64, 3>{0.0, 0.0, 1.0},
                };
                static constexpr std::array<std::array<f64, 3>, 3> kPlaneNormals = {
                    std::array<f64, 3>{0.0, 0.0, 1.0}, // 3 = XY
                    std::array<f64, 3>{0.0, 1.0, 0.0}, // 4 = XZ
                    std::array<f64, 3>{1.0, 0.0, 0.0}, // 5 = YZ
                };
                static constexpr std::array<std::array<f64, 3>, 3> kRingU = {
                    std::array<f64, 3>{0.0, 1.0, 0.0},
                    std::array<f64, 3>{0.0, 0.0, 1.0},
                    std::array<f64, 3>{1.0, 0.0, 0.0},
                };
                static constexpr std::array<std::array<f64, 3>, 3> kRingV = {
                    std::array<f64, 3>{0.0, 0.0, 1.0},
                    std::array<f64, 3>{1.0, 0.0, 0.0},
                    std::array<f64, 3>{0.0, 1.0, 0.0},
                };
                const ImGuiIO& io = ImGui::GetIO();
                const float mx = io.MousePos.x - vp_img_min.x;
                const float my = io.MousePos.y - vp_img_min.y;
                const float sx =
                    vp_img_size.x > 1.0f ? (static_cast<float>(viewport.width()) / vp_img_size.x) : 1.0f;
                const float sy =
                    vp_img_size.y > 1.0f ? (static_cast<float>(viewport.height()) / vp_img_size.y) : 1.0f;
                const WorldRay ray = screen_to_world_ray(cam_basis, mx * sx, my * sy);
                const bool shift_snap =
                    ImGui::IsKeyDown(ImGuiKey_LeftShift) || ImGui::IsKeyDown(ImGuiKey_RightShift);
                if (ImGui::IsMouseDown(ImGuiMouseButton_Left) &&
                    gizmo_drag_placement >= 0 &&
                    static_cast<std::size_t>(gizmo_drag_placement) < doc.placements.size()) {
                    auto& sp = doc.placements[static_cast<std::size_t>(gizmo_drag_placement)];
                    if (gizmo_drag_mode == GizmoMode::translate) {
                        if (gizmo.active_axis >= 0 && gizmo.active_axis < 3) {
                            f64 t = 0.0;
                            if (closest_axis_param(ray, gizmo_drag_origin, kAxes[gizmo.active_axis],
                                                   t)) {
                                const i32 delta =
                                    static_cast<i32>(std::llround(t - gizmo_drag_start_hit[0]));
                                if (gizmo.active_axis == 0) {
                                    sp.pos_x = delta != 0 ? snap_val(gizmo_start_px + delta, snap_step)
                                                          : gizmo_start_px;
                                } else if (gizmo.active_axis == 1) {
                                    sp.pos_y = delta != 0 ? snap_val(gizmo_start_py + delta, snap_step)
                                                          : gizmo_start_py;
                                } else if (gizmo.active_axis == 2) {
                                    sp.pos_z = delta != 0 ? snap_val(gizmo_start_pz + delta, snap_step)
                                                          : gizmo_start_pz;
                                }
                            }
                        } else if (gizmo.active_axis >= 3 && gizmo.active_axis <= 5) {
                            std::array<f64, 3> hit{};
                            if (intersect_ray_plane(ray, gizmo_drag_origin,
                                                    kPlaneNormals[gizmo.active_axis - 3], hit)) {
                                const i32 dx =
                                    static_cast<i32>(std::llround(hit[0] - gizmo_drag_start_hit[0]));
                                const i32 dy =
                                    static_cast<i32>(std::llround(hit[1] - gizmo_drag_start_hit[1]));
                                const i32 dz =
                                    static_cast<i32>(std::llround(hit[2] - gizmo_drag_start_hit[2]));
                                if (gizmo.active_axis == 3) { // XY
                                    sp.pos_x = dx != 0 ? snap_val(gizmo_start_px + dx, snap_step)
                                                       : gizmo_start_px;
                                    sp.pos_y = dy != 0 ? snap_val(gizmo_start_py + dy, snap_step)
                                                       : gizmo_start_py;
                                } else if (gizmo.active_axis == 4) { // XZ
                                    sp.pos_x = dx != 0 ? snap_val(gizmo_start_px + dx, snap_step)
                                                       : gizmo_start_px;
                                    sp.pos_z = dz != 0 ? snap_val(gizmo_start_pz + dz, snap_step)
                                                       : gizmo_start_pz;
                                } else if (gizmo.active_axis == 5) { // YZ
                                    sp.pos_y = dy != 0 ? snap_val(gizmo_start_py + dy, snap_step)
                                                       : gizmo_start_py;
                                    sp.pos_z = dz != 0 ? snap_val(gizmo_start_pz + dz, snap_step)
                                                       : gizmo_start_pz;
                                }
                            }
                        }
                    } else if (gizmo_drag_mode == GizmoMode::rotate && gizmo.active_axis >= 0 &&
                               gizmo.active_axis <= 2) {
                        constexpr f64 kPi = 3.14159265358979323846;
                        const int ax = gizmo.active_axis;
                        const f64 ndot = std::abs(ray.dir[0] * kAxes[ax][0] +
                                                  ray.dir[1] * kAxes[ax][1] +
                                                  ray.dir[2] * kAxes[ax][2]);
                        std::array<f64, 3> hit{};
                        if (ndot >= 0.08 &&
                            intersect_ray_plane(ray, gizmo_drag_origin, kAxes[ax], hit)) {
                            const f64 hx = hit[0] - gizmo_drag_origin[0];
                            const f64 hy = hit[1] - gizmo_drag_origin[1];
                            const f64 hz = hit[2] - gizmo_drag_origin[2];
                            const f64 cu = hx * kRingU[ax][0] + hy * kRingU[ax][1] + hz * kRingU[ax][2];
                            const f64 cv = hx * kRingV[ax][0] + hy * kRingV[ax][1] + hz * kRingV[ax][2];
                            if (std::hypot(cu, cv) > 1e-3) {
                                const f64 cur_ang = std::atan2(cv, cu);
                                f64 da = cur_ang - gizmo_drag_rot_prev_angle;
                                while (da > kPi) da -= 2.0 * kPi;
                                while (da < -kPi) da += 2.0 * kPi;
                                gizmo_drag_rot_accum += da;
                                gizmo_drag_rot_prev_angle = cur_ang;
                            }
                        } else {
                            gizmo_drag_rot_accum =
                                static_cast<f64>(io.MousePos.x - gizmo_drag_start_mouse_x) * 0.012;
                        }
                        const f64 snap_deg = shift_snap ? 15.0 : static_cast<f64>(angle_snap_deg);
                        f64 applied = gizmo_drag_rot_accum;
                        if (snap_deg > 0.0) {
                            const f64 step_rad = snap_deg * (kPi / 180.0);
                            applied = std::round(applied / step_rad) * step_rad;
                        }
                        gizmo_drag_rot_applied = applied;
                        gizmo.active_angle_rad = applied;
                        char rbuf[64];
                        const char ax_ch[3] = {'X', 'Y', 'Z'};
                        std::snprintf(rbuf, sizeof(rbuf), "Rotate %c: %.1f deg", ax_ch[ax],
                                      applied * (180.0 / kPi));
                        status_msg = rbuf;
                    } else if (gizmo_drag_mode == GizmoMode::scale) {
                        auto snap_scl = [&](f64 v) {
                            f64 c = std::clamp(v, 0.05, 20.0);
                            if (shift_snap) c = std::max(0.1, std::round(c * 10.0) * 0.1);
                            return c;
                        };
                        gizmo_drag_scale = {1.0, 1.0, 1.0};
                        if (gizmo.active_axis >= 0 && gizmo.active_axis < 3) {
                            f64 t = 0.0;
                            if (closest_axis_param(ray, gizmo_drag_origin, kAxes[gizmo.active_axis],
                                                   t)) {
                                const f64 s = 1.0 + (t - gizmo_drag_start_hit[0]) /
                                                        std::max(gizmo.axis_length, 40.0);
                                gizmo_drag_scale[gizmo.active_axis] = snap_scl(s);
                            }
                        } else if (gizmo.active_axis >= 3 && gizmo.active_axis <= 5) {
                            std::array<f64, 3> hit{};
                            if (intersect_ray_plane(ray, gizmo_drag_origin,
                                                    kPlaneNormals[gizmo.active_axis - 3], hit)) {
                                const f64 s0x = gizmo_drag_start_hit[0] - gizmo_drag_origin[0];
                                const f64 s0y = gizmo_drag_start_hit[1] - gizmo_drag_origin[1];
                                const f64 s0z = gizmo_drag_start_hit[2] - gizmo_drag_origin[2];
                                const f64 cx = hit[0] - gizmo_drag_origin[0];
                                const f64 cy = hit[1] - gizmo_drag_origin[1];
                                const f64 cz = hit[2] - gizmo_drag_origin[2];
                                const f64 r0 =
                                    std::max(std::sqrt(s0x * s0x + s0y * s0y + s0z * s0z),
                                             gizmo.axis_length * 0.25);
                                const f64 proj = (cx * s0x + cy * s0y + cz * s0z) / r0;
                                const f64 s = snap_scl(proj / r0);
                                if (gizmo.active_axis == 3) {
                                    gizmo_drag_scale[0] = s;
                                    gizmo_drag_scale[1] = s;
                                } else if (gizmo.active_axis == 4) {
                                    gizmo_drag_scale[0] = s;
                                    gizmo_drag_scale[2] = s;
                                } else {
                                    gizmo_drag_scale[1] = s;
                                    gizmo_drag_scale[2] = s;
                                }
                            }
                        } else if (gizmo.active_axis == 6) {
                            const f64 s = snap_scl(
                                1.0 + static_cast<f64>(io.MousePos.x - gizmo_drag_start_mouse_x) /
                                          160.0);
                            gizmo_drag_scale = {s, s, s};
                        }
                        gizmo.active_scale = gizmo_drag_scale;
                        char sbuf[80];
                        std::snprintf(sbuf, sizeof(sbuf), "Scale: %.2fx %.2fx %.2fx",
                                      gizmo_drag_scale[0], gizmo_drag_scale[1],
                                      gizmo_drag_scale[2]);
                        status_msg = sbuf;
                    }
                } else {
                    gizmo_dragging = false;
                    if (gizmo_drag_placement >= 0 &&
                        static_cast<std::size_t>(gizmo_drag_placement) < doc.placements.size()) {
                        auto& sp = doc.placements[static_cast<std::size_t>(gizmo_drag_placement)];
                        if (gizmo_drag_mode == GizmoMode::translate) {
                            const i32 nx = sp.pos_x, ny = sp.pos_y, nz = sp.pos_z;
                            sp.pos_x = gizmo_start_px;
                            sp.pos_y = gizmo_start_py;
                            sp.pos_z = gizmo_start_pz;
                            if (nx != gizmo_start_px || ny != gizmo_start_py ||
                                nz != gizmo_start_pz) {
                                commands.execute(std::make_unique<MovePlacementCmd>(
                                                     gizmo_drag_placement, gizmo_start_px,
                                                     gizmo_start_py, gizmo_start_pz, nx, ny, nz),
                                                 doc);
                                recompile_and_preview(true);
                            }
                        } else if (sp.submesh_index >= 0 &&
                                   static_cast<std::size_t>(sp.submesh_index) <
                                       doc.submeshes.size()) {
                            const bool do_rot = (gizmo_drag_mode == GizmoMode::rotate &&
                                                 std::abs(gizmo_drag_rot_applied) > 1e-4);
                            const bool do_scl = (gizmo_drag_mode == GizmoMode::scale &&
                                                 (std::abs(gizmo_drag_scale[0] - 1.0) > 1e-4 ||
                                                  std::abs(gizmo_drag_scale[1] - 1.0) > 1e-4 ||
                                                  std::abs(gizmo_drag_scale[2] - 1.0) > 1e-4));
                            if (do_rot || do_scl) {
                                const auto before =
                                    doc.submeshes[static_cast<std::size_t>(sp.submesh_index)];
                                auto after = transform_submesh_around_pivot(
                                    sp, before, gizmo_drag_pivot_unshifted,
                                    do_rot ? gizmo.active_axis : -1,
                                    do_rot ? gizmo_drag_rot_applied : 0.0,
                                    do_scl ? gizmo_drag_scale : std::array<f64, 3>{1.0, 1.0, 1.0});
                                commands.execute(
                                    std::make_unique<EditSubmeshCmd>(
                                        gizmo_drag_placement, before, std::move(after),
                                        do_rot ? "Rotate Placement" : "Scale Placement"),
                                    doc);
                                recompile_and_preview(true);
                            }
                        }
                    }
                    gizmo_drag_placement = -1;
                    gizmo.active_axis = -1;
                    gizmo.active_angle_rad = 0.0;
                    gizmo.active_scale = {1.0, 1.0, 1.0};
                    gizmo_drag_rot_applied = 0.0;
                    gizmo_drag_scale = {1.0, 1.0, 1.0};
                }
            }

            // Continue or commit an active vertex drag (3D Gizmo axis/plane OR center-handle drag).
            if (!playtest_mode && geo_vert_dragging) {
                static constexpr std::array<std::array<f64, 3>, 3> kVertAxes = {
                    std::array<f64, 3>{1.0, 0.0, 0.0},
                    std::array<f64, 3>{0.0, 1.0, 0.0},
                    std::array<f64, 3>{0.0, 0.0, 1.0},
                };
                static constexpr std::array<std::array<f64, 3>, 3> kVertPlaneNormals = {
                    std::array<f64, 3>{0.0, 0.0, 1.0}, // 3 = XY
                    std::array<f64, 3>{0.0, 1.0, 0.0}, // 4 = XZ
                    std::array<f64, 3>{1.0, 0.0, 0.0}, // 5 = YZ
                };
                const ImGuiIO& io = ImGui::GetIO();
                const float mx = io.MousePos.x - vp_img_min.x;
                const float my = io.MousePos.y - vp_img_min.y;
                const float sx =
                    vp_img_size.x > 1.0f ? (static_cast<float>(viewport.width()) / vp_img_size.x) : 1.0f;
                const float sy =
                    vp_img_size.y > 1.0f ? (static_cast<float>(viewport.height()) / vp_img_size.y) : 1.0f;
                const float vx = mx * sx;
                const float vy = my * sy;
                const WorldRay ray = screen_to_world_ray(cam_basis, vx, vy);
                if (ImGui::IsMouseDown(ImGuiMouseButton_Left) &&
                    geo_drag_placement >= 0 &&
                    static_cast<std::size_t>(geo_drag_placement) < doc.placements.size()) {
                    geo_drag_snap_hit = {};
                    if (geo_drag_axis >= 0 && geo_drag_axis < 3) {
                        // Single-axis 3D Vertex Gizmo drag (free space, no unwanted auto-snap)
                        f64 t = 0.0;
                        if (closest_axis_param(ray, geo_drag_gizmo_origin,
                                               kVertAxes[geo_drag_axis], t)) {
                            const i32 delta = static_cast<i32>(std::clamp(
                                std::llround(t - geo_drag_gizmo_start_hit[0]), -8192ll, 8192ll));
                            geo_drag_preview_world = geo_drag_start_world;
                            geo_drag_preview_world[geo_drag_axis] =
                                delta != 0 ? snap_val(geo_drag_start_world[geo_drag_axis] + delta,
                                                      snap_step)
                                           : geo_drag_start_world[geo_drag_axis];
                        }
                    } else if (geo_drag_axis >= 3 && geo_drag_axis <= 5) {
                        // 2-axis planar 3D Vertex Gizmo drag (free space, no unwanted auto-snap)
                        std::array<f64, 3> hit{};
                        if (intersect_ray_plane(ray, geo_drag_gizmo_origin,
                                                kVertPlaneNormals[geo_drag_axis - 3], hit)) {
                            const i32 dx = static_cast<i32>(std::clamp(
                                std::llround(hit[0] - geo_drag_gizmo_start_hit[0]), -8192ll,
                                8192ll));
                            const i32 dy = static_cast<i32>(std::clamp(
                                std::llround(hit[1] - geo_drag_gizmo_start_hit[1]), -8192ll,
                                8192ll));
                            const i32 dz = static_cast<i32>(std::clamp(
                                std::llround(hit[2] - geo_drag_gizmo_start_hit[2]), -8192ll,
                                8192ll));
                            geo_drag_preview_world = geo_drag_start_world;
                            if (geo_drag_axis == 3) { // XY
                                geo_drag_preview_world[0] =
                                    dx != 0 ? snap_val(geo_drag_start_world[0] + dx, snap_step)
                                            : geo_drag_start_world[0];
                                geo_drag_preview_world[1] =
                                    dy != 0 ? snap_val(geo_drag_start_world[1] + dy, snap_step)
                                            : geo_drag_start_world[1];
                            } else if (geo_drag_axis == 4) { // XZ
                                geo_drag_preview_world[0] =
                                    dx != 0 ? snap_val(geo_drag_start_world[0] + dx, snap_step)
                                            : geo_drag_start_world[0];
                                geo_drag_preview_world[2] =
                                    dz != 0 ? snap_val(geo_drag_start_world[2] + dz, snap_step)
                                            : geo_drag_start_world[2];
                            } else { // YZ
                                geo_drag_preview_world[1] =
                                    dy != 0 ? snap_val(geo_drag_start_world[1] + dy, snap_step)
                                            : geo_drag_start_world[1];
                                geo_drag_preview_world[2] =
                                    dz != 0 ? snap_val(geo_drag_start_world[2] + dz, snap_step)
                                            : geo_drag_start_world[2];
                            }
                        }
                    } else {
                        // Direct vertex center-handle drag (optional magnetic snap)
                        const bool shift_vertical =
                            ImGui::IsKeyDown(ImGuiKey_LeftShift) ||
                            ImGui::IsKeyDown(ImGuiKey_RightShift);
                        if (geo_grab_snap_verts && !shift_vertical) {
                            geo_drag_snap_hit = snap_screen_to_mesh_vertex(
                                cam_basis, vx, vy, doc, geo_drag_placement,
                                static_cast<f64>(geo_grab_snap_px), pick_filter);
                        }
                        if (geo_drag_snap_hit.hit) {
                            geo_drag_preview_world = geo_drag_snap_hit.world_unshifted;
                            char sbuf[128];
                            std::snprintf(sbuf, sizeof(sbuf), "Snap -> #%d:v%d (%d, %d, %d)",
                                          geo_drag_snap_hit.placement_index,
                                          geo_drag_snap_hit.vertex_index,
                                          geo_drag_preview_world[0], geo_drag_preview_world[1],
                                          geo_drag_preview_world[2]);
                            status_msg = sbuf;
                        } else if (shift_vertical) {
                            const std::array<f64, 3> axis_org{
                                static_cast<f64>(geo_drag_preview_world[0]) + kWorldOffset,
                                static_cast<f64>(geo_drag_start_world[1]),
                                static_cast<f64>(geo_drag_preview_world[2]) + kWorldOffset,
                            };
                            f64 t = 0.0;
                            if (closest_axis_param(ray, axis_org, {0.0, 1.0, 0.0}, t)) {
                                const f64 clamped_t = std::clamp(t, -4096.0, 4096.0);
                                geo_drag_preview_world[1] = snap_val(
                                    static_cast<i32>(std::llround(
                                        static_cast<f64>(geo_drag_start_world[1]) + clamped_t)),
                                    snap_step);
                            }
                        } else {
                            std::array<f64, 3> hit{};
                            if (intersect_ray_plane_y(
                                    ray, static_cast<f64>(geo_drag_start_world[1]), hit)) {
                                const f64 dx = std::clamp(
                                    (hit[0] - kWorldOffset) -
                                        static_cast<f64>(geo_drag_start_world[0]),
                                    -8192.0, 8192.0);
                                const f64 dz = std::clamp(
                                    (hit[2] - kWorldOffset) -
                                        static_cast<f64>(geo_drag_start_world[2]),
                                    -8192.0, 8192.0);
                                geo_drag_preview_world = {
                                    snap_val(static_cast<i32>(std::llround(
                                                 static_cast<f64>(geo_drag_start_world[0]) + dx)),
                                             snap_step),
                                    geo_drag_start_world[1],
                                    snap_val(static_cast<i32>(std::llround(
                                                 static_cast<f64>(geo_drag_start_world[2]) + dz)),
                                             snap_step),
                                };
                            }
                        }
                    }
                } else {
                    const i32 dx = geo_drag_preview_world[0] - geo_drag_start_world[0];
                    const i32 dy = geo_drag_preview_world[1] - geo_drag_start_world[1];
                    const i32 dz = geo_drag_preview_world[2] - geo_drag_start_world[2];
                    if (dx != 0 || dy != 0 || dz != 0) {
                        const bool use_seam_lock =
                            (active_tool == EditTool::vertex_sculpt) ? seam_lock
                                                                     : geo_grab_seam_lock;
                        auto edits = build_seam_locked_vertex_edits(
                            doc, geo_drag_placement, geo_drag_vert, dx, -dy, dz, use_seam_lock);
                        if (!edits.empty()) {
                            commands.execute(std::make_unique<MoveVerticesCmd>(std::move(edits)),
                                             doc);
                            recompile_and_preview(true);
                            char cbuf[128];
                            if (geo_drag_snap_hit.hit) {
                                std::snprintf(cbuf, sizeof(cbuf),
                                              "Snapped #%d:v%d -> #%d:v%d (0u seam)",
                                              geo_drag_placement, geo_drag_vert,
                                              geo_drag_snap_hit.placement_index,
                                              geo_drag_snap_hit.vertex_index);
                            } else {
                                std::snprintf(cbuf, sizeof(cbuf),
                                              "Moved #%d:v%d to (%d, %d, %d)",
                                              geo_drag_placement, geo_drag_vert,
                                              geo_drag_preview_world[0], geo_drag_preview_world[1],
                                              geo_drag_preview_world[2]);
                            }
                            status_msg = cbuf;
                        }
                    }
                    geo_vert_dragging = false;
                    geo_drag_axis = -1;
                    gizmo.active_axis = -1;
                    geo_drag_snap_hit = {};
                }
            }

            // Continue or commit an active face-group 3D gizmo drag (Translate / Rotate / Scale).
            if (!playtest_mode && geo_face_dragging) {
                static constexpr std::array<std::array<f64, 3>, 3> kFaceAxes = {
                    std::array<f64, 3>{1.0, 0.0, 0.0},
                    std::array<f64, 3>{0.0, 1.0, 0.0},
                    std::array<f64, 3>{0.0, 0.0, 1.0},
                };
                static constexpr std::array<std::array<f64, 3>, 3> kFacePlaneNormals = {
                    std::array<f64, 3>{0.0, 0.0, 1.0}, // 3 = XY
                    std::array<f64, 3>{0.0, 1.0, 0.0}, // 4 = XZ
                    std::array<f64, 3>{1.0, 0.0, 0.0}, // 5 = YZ
                };
                static constexpr std::array<std::array<f64, 3>, 3> kFaceRingU = {
                    std::array<f64, 3>{0.0, 1.0, 0.0},
                    std::array<f64, 3>{0.0, 0.0, 1.0},
                    std::array<f64, 3>{1.0, 0.0, 0.0},
                };
                static constexpr std::array<std::array<f64, 3>, 3> kFaceRingV = {
                    std::array<f64, 3>{0.0, 0.0, 1.0},
                    std::array<f64, 3>{1.0, 0.0, 0.0},
                    std::array<f64, 3>{0.0, 1.0, 0.0},
                };
                const ImGuiIO& io = ImGui::GetIO();
                const float mx = io.MousePos.x - vp_img_min.x;
                const float my = io.MousePos.y - vp_img_min.y;
                const float sx =
                    vp_img_size.x > 1.0f ? (static_cast<float>(viewport.width()) / vp_img_size.x) : 1.0f;
                const float sy =
                    vp_img_size.y > 1.0f ? (static_cast<float>(viewport.height()) / vp_img_size.y) : 1.0f;
                const WorldRay ray = screen_to_world_ray(cam_basis, mx * sx, my * sy);
                const bool shift_snap =
                    ImGui::IsKeyDown(ImGuiKey_LeftShift) || ImGui::IsKeyDown(ImGuiKey_RightShift);
                if (ImGui::IsMouseDown(ImGuiMouseButton_Left) && !geo_selected_faces.empty()) {
                    if (geo_face_drag_mode == GizmoMode::translate) {
                        if (geo_face_drag_axis >= 0 && geo_face_drag_axis < 3) {
                            f64 t = 0.0;
                            if (closest_axis_param(ray, geo_face_drag_gizmo_origin,
                                                   kFaceAxes[geo_face_drag_axis], t)) {
                                const i32 delta = static_cast<i32>(std::clamp(
                                    std::llround(t - geo_face_drag_gizmo_start_hit[0]), -8192ll,
                                    8192ll));
                                geo_face_drag_delta = {0, 0, 0};
                                geo_face_drag_delta[geo_face_drag_axis] =
                                    delta != 0 ? snap_val(delta, snap_step) : 0;
                            }
                        } else if (geo_face_drag_axis >= 3 && geo_face_drag_axis <= 5) {
                            std::array<f64, 3> hit{};
                            if (intersect_ray_plane(ray, geo_face_drag_gizmo_origin,
                                                    kFacePlaneNormals[geo_face_drag_axis - 3],
                                                    hit)) {
                                const i32 dx = static_cast<i32>(std::clamp(
                                    std::llround(hit[0] - geo_face_drag_gizmo_start_hit[0]),
                                    -8192ll, 8192ll));
                                const i32 dy = static_cast<i32>(std::clamp(
                                    std::llround(hit[1] - geo_face_drag_gizmo_start_hit[1]),
                                    -8192ll, 8192ll));
                                const i32 dz = static_cast<i32>(std::clamp(
                                    std::llround(hit[2] - geo_face_drag_gizmo_start_hit[2]),
                                    -8192ll, 8192ll));
                                geo_face_drag_delta = {0, 0, 0};
                                if (geo_face_drag_axis == 3) { // XY
                                    geo_face_drag_delta[0] = dx != 0 ? snap_val(dx, snap_step) : 0;
                                    geo_face_drag_delta[1] = dy != 0 ? snap_val(dy, snap_step) : 0;
                                } else if (geo_face_drag_axis == 4) { // XZ
                                    geo_face_drag_delta[0] = dx != 0 ? snap_val(dx, snap_step) : 0;
                                    geo_face_drag_delta[2] = dz != 0 ? snap_val(dz, snap_step) : 0;
                                } else { // YZ
                                    geo_face_drag_delta[1] = dy != 0 ? snap_val(dy, snap_step) : 0;
                                    geo_face_drag_delta[2] = dz != 0 ? snap_val(dz, snap_step) : 0;
                                }
                            }
                        }
                    } else if (geo_face_drag_mode == GizmoMode::rotate &&
                               geo_face_drag_axis >= 0 && geo_face_drag_axis <= 2) {
                        constexpr f64 kPi = 3.14159265358979323846;
                        const int ax = geo_face_drag_axis;
                        const f64 ndot = std::abs(ray.dir[0] * kFaceAxes[ax][0] +
                                                  ray.dir[1] * kFaceAxes[ax][1] +
                                                  ray.dir[2] * kFaceAxes[ax][2]);
                        std::array<f64, 3> hit{};
                        if (ndot >= 0.08 &&
                            intersect_ray_plane(ray, geo_face_drag_gizmo_origin, kFaceAxes[ax],
                                                hit)) {
                            const f64 hx = hit[0] - geo_face_drag_gizmo_origin[0];
                            const f64 hy = hit[1] - geo_face_drag_gizmo_origin[1];
                            const f64 hz = hit[2] - geo_face_drag_gizmo_origin[2];
                            const f64 cu = hx * kFaceRingU[ax][0] + hy * kFaceRingU[ax][1] +
                                           hz * kFaceRingU[ax][2];
                            const f64 cv = hx * kFaceRingV[ax][0] + hy * kFaceRingV[ax][1] +
                                           hz * kFaceRingV[ax][2];
                            if (std::hypot(cu, cv) > 1e-3) {
                                const f64 cur_ang = std::atan2(cv, cu);
                                f64 da = cur_ang - geo_face_drag_rot_prev_angle;
                                while (da > kPi) da -= 2.0 * kPi;
                                while (da < -kPi) da += 2.0 * kPi;
                                geo_face_drag_rot_accum += da;
                                geo_face_drag_rot_prev_angle = cur_ang;
                            }
                        } else {
                            geo_face_drag_rot_accum =
                                static_cast<f64>(io.MousePos.x - geo_face_drag_start_mouse_x) *
                                0.012;
                        }
                        const f64 snap_deg = shift_snap ? 15.0 : static_cast<f64>(angle_snap_deg);
                        f64 applied = geo_face_drag_rot_accum;
                        if (snap_deg > 0.0) {
                            const f64 step_rad = snap_deg * (kPi / 180.0);
                            applied = std::round(applied / step_rad) * step_rad;
                        }
                        geo_face_drag_rot_applied = applied;
                        gizmo.active_angle_rad = applied;
                        char rbuf[64];
                        const char ax_ch[3] = {'X', 'Y', 'Z'};
                        std::snprintf(rbuf, sizeof(rbuf), "Rotate Faces %c: %.1f deg", ax_ch[ax],
                                      applied * (180.0 / kPi));
                        status_msg = rbuf;
                    } else if (geo_face_drag_mode == GizmoMode::scale) {
                        auto snap_scl = [&](f64 v) {
                            f64 c = std::clamp(v, 0.05, 20.0);
                            if (shift_snap) c = std::max(0.1, std::round(c * 10.0) * 0.1);
                            return c;
                        };
                        geo_face_drag_scale = {1.0, 1.0, 1.0};
                        if (geo_face_drag_axis >= 0 && geo_face_drag_axis < 3) {
                            f64 t = 0.0;
                            if (closest_axis_param(ray, geo_face_drag_gizmo_origin,
                                                   kFaceAxes[geo_face_drag_axis], t)) {
                                const f64 s = 1.0 + (t - geo_face_drag_gizmo_start_hit[0]) /
                                                        std::max(gizmo.axis_length, 40.0);
                                geo_face_drag_scale[geo_face_drag_axis] = snap_scl(s);
                            }
                        } else if (geo_face_drag_axis >= 3 && geo_face_drag_axis <= 5) {
                            std::array<f64, 3> hit{};
                            if (intersect_ray_plane(ray, geo_face_drag_gizmo_origin,
                                                    kFacePlaneNormals[geo_face_drag_axis - 3],
                                                    hit)) {
                                const f64 s0x =
                                    geo_face_drag_gizmo_start_hit[0] - geo_face_drag_gizmo_origin[0];
                                const f64 s0y =
                                    geo_face_drag_gizmo_start_hit[1] - geo_face_drag_gizmo_origin[1];
                                const f64 s0z =
                                    geo_face_drag_gizmo_start_hit[2] - geo_face_drag_gizmo_origin[2];
                                const f64 cx = hit[0] - geo_face_drag_gizmo_origin[0];
                                const f64 cy = hit[1] - geo_face_drag_gizmo_origin[1];
                                const f64 cz = hit[2] - geo_face_drag_gizmo_origin[2];
                                const f64 r0 =
                                    std::max(std::sqrt(s0x * s0x + s0y * s0y + s0z * s0z),
                                             gizmo.axis_length * 0.25);
                                const f64 proj = (cx * s0x + cy * s0y + cz * s0z) / r0;
                                const f64 s = snap_scl(proj / r0);
                                if (geo_face_drag_axis == 3) {
                                    geo_face_drag_scale[0] = s;
                                    geo_face_drag_scale[1] = s;
                                } else if (geo_face_drag_axis == 4) {
                                    geo_face_drag_scale[0] = s;
                                    geo_face_drag_scale[2] = s;
                                } else {
                                    geo_face_drag_scale[1] = s;
                                    geo_face_drag_scale[2] = s;
                                }
                            }
                        } else if (geo_face_drag_axis == 6) {
                            const f64 s = snap_scl(
                                1.0 +
                                static_cast<f64>(io.MousePos.x - geo_face_drag_start_mouse_x) /
                                    160.0);
                            geo_face_drag_scale = {s, s, s};
                        }
                        gizmo.active_scale = geo_face_drag_scale;
                        char sbuf[80];
                        std::snprintf(sbuf, sizeof(sbuf), "Scale Faces: %.2fx %.2fx %.2fx",
                                      geo_face_drag_scale[0], geo_face_drag_scale[1],
                                      geo_face_drag_scale[2]);
                        status_msg = sbuf;
                    }
                } else {
                    if (geo_face_drag_mode == GizmoMode::translate) {
                        if (geo_face_drag_delta[0] != 0 || geo_face_drag_delta[1] != 0 ||
                            geo_face_drag_delta[2] != 0) {
                            auto edits = build_face_group_vertex_edits(
                                doc, geo_selected_faces, geo_face_drag_delta[0],
                                geo_face_drag_delta[1], geo_face_drag_delta[2], geo_grab_seam_lock);
                            if (!edits.empty()) {
                                commands.execute(std::make_unique<MoveVerticesCmd>(std::move(edits)),
                                                 doc);
                                recompile_and_preview(true);
                                char fbuf[128];
                                std::snprintf(fbuf, sizeof(fbuf),
                                              "Moved %zu face(s) by (%d, %d, %d)",
                                              geo_selected_faces.size(), geo_face_drag_delta[0],
                                              geo_face_drag_delta[1], geo_face_drag_delta[2]);
                                status_msg = fbuf;
                            }
                        }
                    } else {
                        const bool do_rot = (geo_face_drag_mode == GizmoMode::rotate &&
                                             std::abs(geo_face_drag_rot_applied) > 1e-4);
                        const bool do_scl =
                            (geo_face_drag_mode == GizmoMode::scale &&
                             (std::abs(geo_face_drag_scale[0] - 1.0) > 1e-4 ||
                              std::abs(geo_face_drag_scale[1] - 1.0) > 1e-4 ||
                              std::abs(geo_face_drag_scale[2] - 1.0) > 1e-4));
                        if (do_rot || do_scl) {
                            const std::array<f64, 3> fpivot{
                                static_cast<f64>(geo_face_drag_start_center[0]),
                                static_cast<f64>(geo_face_drag_start_center[1]),
                                static_cast<f64>(geo_face_drag_start_center[2]),
                            };
                            auto edits = build_face_group_transform_edits(
                                doc, geo_selected_faces, fpivot,
                                do_rot ? geo_face_drag_axis : -1,
                                do_rot ? geo_face_drag_rot_applied : 0.0,
                                do_scl ? geo_face_drag_scale : std::array<f64, 3>{1.0, 1.0, 1.0},
                                geo_grab_seam_lock);
                            if (!edits.empty()) {
                                commands.execute(std::make_unique<MoveVerticesCmd>(std::move(edits)),
                                                 doc);
                                recompile_and_preview(true);
                                char fbuf[96];
                                std::snprintf(fbuf, sizeof(fbuf), "%s %zu face(s)",
                                              do_rot ? "Rotated" : "Scaled",
                                              geo_selected_faces.size());
                                status_msg = fbuf;
                            }
                        }
                    }
                    geo_face_dragging = false;
                    geo_face_drag_axis = -1;
                    gizmo.active_axis = -1;
                    gizmo.active_angle_rad = 0.0;
                    gizmo.active_scale = {1.0, 1.0, 1.0};
                    geo_face_drag_verts.clear();
                    geo_face_drag_delta = {0, 0, 0};
                    geo_face_drag_rot_applied = 0.0;
                    geo_face_drag_scale = {1.0, 1.0, 1.0};
                }
            }

            // Viewport interaction: Camera, 3D Gizmo, Picking, Material Paint
            hovered_placement = -1;
            if (!playtest_mode && (vp_hovered || vp_focused) && !ImGui::GetIO().WantTextInput) {
                const ImGuiIO& io = ImGui::GetIO();
                const float mx = io.MousePos.x - vp_img_min.x;
                const float my = io.MousePos.y - vp_img_min.y;
                const bool in_img = mx >= 0.0f && my >= 0.0f && mx < vp_img_size.x &&
                                    my < vp_img_size.y;
                const float sx =
                    vp_img_size.x > 1.0f ? (static_cast<float>(viewport.width()) / vp_img_size.x) : 1.0f;
                const float sy =
                    vp_img_size.y > 1.0f ? (static_cast<float>(viewport.height()) / vp_img_size.y) : 1.0f;
                const WorldRay ray = screen_to_world_ray(cam_basis, mx * sx, my * sy);

                // Wheel zoom / speed
                if (vp_hovered && std::abs(io.MouseWheel) > 0.001f) {
                    camera.apply_zoom(io.MouseWheel);
                }
                // Middle mouse: click (<5px) places 3D cursor; drag (>=5px) pans camera
                if (vp_hovered && in_img && ImGui::IsMouseClicked(ImGuiMouseButton_Middle)) {
                    mmb_down_pos = io.MousePos;
                    mmb_was_dragging = false;
                }
                if (vp_hovered && ImGui::IsMouseDown(ImGuiMouseButton_Middle)) {
                    const float mdx = io.MousePos.x - mmb_down_pos.x;
                    const float mdy = io.MousePos.y - mmb_down_pos.y;
                    if (std::hypot(mdx, mdy) >= 5.0f) {
                        mmb_was_dragging = true;
                        camera.apply_pan(io.MouseDelta.x, io.MouseDelta.y);
                    }
                }
                if (vp_hovered && in_img && ImGui::IsMouseReleased(ImGuiMouseButton_Middle) &&
                    !mmb_was_dragging && session) {
                    const auto pick = pick_track_geometry(
                        session->ctx.world.track, ray, true, &overlay_opts.group_visible,
                        PickFilter::all, &session->ctx.world.scene.placements, false);
                    if (pick.hit) {
                        cursor_3d = pick.world_pos;
                        cursor_3d_valid = true;
                    } else {
                        std::array<f64, 3> plane_hit{};
                        if (intersect_ray_plane_y(ray, cursor_3d[1], plane_hit)) {
                            cursor_3d = plane_hit;
                            cursor_3d_valid = true;
                        }
                    }
                    if (cursor_3d_valid) {
                        char cbuf[96];
                        std::snprintf(cbuf, sizeof(cbuf), "3D Cursor: (%d, %d, %d)",
                                      static_cast<i32>(std::llround(cursor_3d[0] - kWorldOffset)),
                                      static_cast<i32>(std::llround(cursor_3d[1])),
                                      static_cast<i32>(std::llround(cursor_3d[2] - kWorldOffset)));
                        status_msg = cbuf;
                    }
                }
                if (vp_hovered && ImGui::IsKeyDown(ImGuiKey_LeftAlt) &&
                    ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0.0f)) {
                    camera.apply_orbit_drag(io.MouseDelta.x, io.MouseDelta.y);
                } else if (vp_hovered && ImGui::IsMouseDragging(ImGuiMouseButton_Right, 0.0f)) {
                    camera.apply_free_fly(0, 0, 0, io.MouseDelta.x, io.MouseDelta.y, dt_s, false,
                                          false);
                }

                // Clicking inside the 3D viewport image focuses it and clears stray toolbar focus
                if (vp_hovered && in_img &&
                    (ImGui::IsMouseClicked(ImGuiMouseButton_Left) ||
                     ImGui::IsMouseClicked(ImGuiMouseButton_Right) ||
                     ImGui::IsMouseClicked(ImGuiMouseButton_Middle))) {
                    ImGui::SetWindowFocus("Scene Viewport");
                }

                // WASD / Q / E movement (isolated from Ctrl+C/S/D/Z/Y shortcuts unless RMB free-fly)
                const bool ctrl_held = io.KeyCtrl || io.KeySuper;
                const bool rmb_held = ImGui::IsMouseDown(ImGuiMouseButton_Right);
                if (!ctrl_held || rmb_held) {
                    f64 fwd = 0, rgt = 0, up = 0;
                    if (ImGui::IsKeyDown(ImGuiKey_W)) fwd += 1.0;
                    if (ImGui::IsKeyDown(ImGuiKey_S)) fwd -= 1.0;
                    if (ImGui::IsKeyDown(ImGuiKey_D)) rgt += 1.0;
                    if (ImGui::IsKeyDown(ImGuiKey_A)) rgt -= 1.0;
                    if (ImGui::IsKeyDown(ImGuiKey_E) || ImGui::IsKeyDown(ImGuiKey_Space)) up += 1.0;
                    if (ImGui::IsKeyDown(ImGuiKey_Q) || ImGui::IsKeyDown(ImGuiKey_C)) up -= 1.0;
                    const bool boost = ImGui::IsKeyDown(ImGuiKey_LeftShift);
                    const bool slow = rmb_held && ImGui::IsKeyDown(ImGuiKey_LeftCtrl);
                    if (fwd != 0 || rgt != 0 || up != 0) {
                        camera.apply_free_fly(fwd, rgt, up, 0, 0, dt_s, boost, slow);
                    }
                }

                // Gizmo hover & drag (Translate / Rotate / Scale)
                if (gizmo.visible && in_img && !ImGui::IsKeyDown(ImGuiKey_LeftAlt)) {
                    static constexpr std::array<std::array<f64, 3>, 3> kAxes = {
                        std::array<f64, 3>{1.0, 0.0, 0.0},
                        std::array<f64, 3>{0.0, 1.0, 0.0},
                        std::array<f64, 3>{0.0, 0.0, 1.0},
                    };
                    static constexpr std::array<std::array<f64, 3>, 3> kPlaneNormals = {
                        std::array<f64, 3>{0.0, 0.0, 1.0}, // 3 = XY
                        std::array<f64, 3>{0.0, 1.0, 0.0}, // 4 = XZ
                        std::array<f64, 3>{1.0, 0.0, 0.0}, // 5 = YZ
                    };
                    static constexpr std::array<std::array<f64, 3>, 3> kRingU = {
                        std::array<f64, 3>{0.0, 1.0, 0.0},
                        std::array<f64, 3>{0.0, 0.0, 1.0},
                        std::array<f64, 3>{1.0, 0.0, 0.0},
                    };
                    static constexpr std::array<std::array<f64, 3>, 3> kRingV = {
                        std::array<f64, 3>{0.0, 0.0, 1.0},
                        std::array<f64, 3>{1.0, 0.0, 0.0},
                        std::array<f64, 3>{0.0, 1.0, 0.0},
                    };
                    auto init_rot_ring = [&](int ax, const std::array<f64, 3>& org,
                                             f64& out_prev_ang) {
                        std::array<f64, 3> ref = kRingU[ax];
                        out_prev_ang = 0.0;
                        std::array<f64, 3> hit{};
                        if (intersect_ray_plane(ray, org, kAxes[ax], hit)) {
                            const f64 hx = hit[0] - org[0];
                            const f64 hy = hit[1] - org[1];
                            const f64 hz = hit[2] - org[2];
                            const f64 len = std::sqrt(hx * hx + hy * hy + hz * hz);
                            if (len > 1e-3) {
                                ref = {hx / len, hy / len, hz / len};
                                const f64 cu =
                                    ref[0] * kRingU[ax][0] + ref[1] * kRingU[ax][1] +
                                    ref[2] * kRingU[ax][2];
                                const f64 cv =
                                    ref[0] * kRingV[ax][0] + ref[1] * kRingV[ax][1] +
                                    ref[2] * kRingV[ax][2];
                                out_prev_ang = std::atan2(cv, cu);
                            }
                        }
                        gizmo.active_ref_dir = ref;
                        gizmo.active_angle_rad = 0.0;
                    };
                    if (!gizmo_dragging && !geo_vert_dragging && !geo_face_dragging) {
                        if (gizmo.mode == GizmoMode::rotate) {
                            gizmo.hovered_axis =
                                pick_rotate_gizmo(ray, gizmo.origin, gizmo.axis_length);
                        } else if (gizmo.mode == GizmoMode::scale) {
                            gizmo.hovered_axis =
                                pick_scale_gizmo(ray, gizmo.origin, gizmo.axis_length);
                        } else {
                            gizmo.hovered_axis =
                                pick_translate_gizmo(ray, gizmo.origin, gizmo.axis_length);
                        }
                        if (gizmo.hovered_axis >= 0 && !spline_mode_active &&
                            ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                            if (face_group_gizmo_mode) {
                                geo_face_dragging = true;
                                geo_face_drag_mode = gizmo.mode;
                                geo_face_drag_axis = gizmo.hovered_axis;
                                gizmo.active_axis = gizmo.hovered_axis;
                                geo_face_drag_start_center = face_group_center;
                                geo_face_drag_delta = {0, 0, 0};
                                geo_face_drag_verts = face_group_verts;
                                geo_face_drag_gizmo_origin = gizmo.origin;
                                geo_face_drag_start_mouse_x = io.MousePos.x;
                                geo_face_drag_rot_accum = 0.0;
                                geo_face_drag_rot_applied = 0.0;
                                geo_face_drag_scale = {1.0, 1.0, 1.0};
                                gizmo.active_scale = {1.0, 1.0, 1.0};
                                if (geo_face_drag_mode == GizmoMode::rotate &&
                                    geo_face_drag_axis >= 0 && geo_face_drag_axis <= 2) {
                                    init_rot_ring(geo_face_drag_axis, geo_face_drag_gizmo_origin,
                                                  geo_face_drag_rot_prev_angle);
                                } else if (geo_face_drag_axis >= 0 && geo_face_drag_axis < 3) {
                                    f64 t = 0.0;
                                    closest_axis_param(ray, geo_face_drag_gizmo_origin,
                                                       kAxes[geo_face_drag_axis], t);
                                    geo_face_drag_gizmo_start_hit = {t, 0.0, 0.0};
                                } else if (geo_face_drag_axis >= 3 && geo_face_drag_axis <= 5) {
                                    intersect_ray_plane(ray, geo_face_drag_gizmo_origin,
                                                        kPlaneNormals[geo_face_drag_axis - 3],
                                                        geo_face_drag_gizmo_start_hit);
                                }
                            } else if (vertex_gizmo_mode && selected_vertex_valid()) {
                                const auto& sp =
                                    doc.placements[static_cast<std::size_t>(selected_placement)];
                                const auto& v =
                                    doc.submeshes[static_cast<std::size_t>(sp.submesh_index)]
                                        .vertices[static_cast<std::size_t>(selected_vertex)];
                                geo_vert_dragging = true;
                                geo_drag_axis = gizmo.hovered_axis;
                                gizmo.active_axis = gizmo.hovered_axis;
                                geo_drag_placement = selected_placement;
                                geo_drag_vert = selected_vertex;
                                geo_drag_start_world = {sp.pos_x + v.x, sp.pos_y - v.y,
                                                        sp.pos_z + v.z};
                                geo_drag_preview_world = geo_drag_start_world;
                                geo_drag_gizmo_origin = gizmo.origin;
                                geo_drag_snap_hit = {};
                                if (geo_drag_axis < 3) {
                                    f64 t = 0.0;
                                    closest_axis_param(ray, geo_drag_gizmo_origin,
                                                       kAxes[geo_drag_axis], t);
                                    geo_drag_gizmo_start_hit = {t, 0.0, 0.0};
                                } else {
                                    intersect_ray_plane(ray, geo_drag_gizmo_origin,
                                                        kPlaneNormals[geo_drag_axis - 3],
                                                        geo_drag_gizmo_start_hit);
                                }
                            } else if (placement_gizmo_mode) {
                                gizmo_dragging = true;
                                gizmo_drag_mode = gizmo.mode;
                                gizmo_drag_placement = selected_placement;
                                gizmo.active_axis = gizmo.hovered_axis;
                                gizmo_drag_origin = gizmo.origin;
                                gizmo_drag_start_mouse_x = io.MousePos.x;
                                gizmo_drag_rot_accum = 0.0;
                                gizmo_drag_rot_applied = 0.0;
                                gizmo_drag_scale = {1.0, 1.0, 1.0};
                                gizmo.active_scale = {1.0, 1.0, 1.0};
                                const auto& sp =
                                    doc.placements[static_cast<std::size_t>(selected_placement)];
                                gizmo_start_px = sp.pos_x;
                                gizmo_start_py = sp.pos_y;
                                gizmo_start_pz = sp.pos_z;
                                if (sp.archetype_id <= 50) {
                                    gizmo_drag_pivot_unshifted = {
                                        gizmo.origin[0] - kWorldOffset,
                                        gizmo.origin[1],
                                        gizmo.origin[2] - kWorldOffset,
                                    };
                                    gizmo_drag_live_offset = {0.0, 0.0, 0.0};
                                } else {
                                    gizmo_drag_pivot_unshifted = {
                                        static_cast<f64>(sp.pos_x),
                                        static_cast<f64>(sp.pos_y),
                                        static_cast<f64>(sp.pos_z),
                                    };
                                    gizmo_drag_live_offset = {
                                        gizmo.origin[0] -
                                            (static_cast<f64>(sp.pos_x) + kWorldOffset),
                                        gizmo.origin[1] - static_cast<f64>(sp.pos_y),
                                        gizmo.origin[2] -
                                            (static_cast<f64>(sp.pos_z) + kWorldOffset),
                                    };
                                }
                                if (gizmo_drag_mode == GizmoMode::translate) {
                                    gizmo_drag_live_offset = {
                                        gizmo.origin[0] -
                                            (static_cast<f64>(sp.pos_x) + kWorldOffset),
                                        gizmo.origin[1] - static_cast<f64>(sp.pos_y),
                                        gizmo.origin[2] -
                                            (static_cast<f64>(sp.pos_z) + kWorldOffset),
                                    };
                                }
                                if (gizmo_drag_mode == GizmoMode::rotate &&
                                    gizmo.active_axis >= 0 && gizmo.active_axis <= 2) {
                                    init_rot_ring(gizmo.active_axis, gizmo_drag_origin,
                                                  gizmo_drag_rot_prev_angle);
                                } else if (gizmo.active_axis >= 0 && gizmo.active_axis < 3) {
                                    f64 t = 0.0;
                                    closest_axis_param(ray, gizmo_drag_origin,
                                                       kAxes[gizmo.active_axis], t);
                                    gizmo_drag_start_hit = {t, 0.0, 0.0};
                                } else if (gizmo.active_axis >= 3 && gizmo.active_axis <= 5) {
                                    intersect_ray_plane(ray, gizmo_drag_origin,
                                                        kPlaneNormals[gizmo.active_axis - 3],
                                                        gizmo_drag_start_hit);
                                }
                            }
                        }
                    }
                }

                // Viewport hover highlight & left-click picking (respects Pick Filter)
                geo_hover_valid = false;
                geo_hover_snapped = false;
                geo_hover_vert = -1;
                if (!gizmo_dragging && !geo_vert_dragging && !geo_face_dragging &&
                    gizmo.hovered_axis < 0 && vp_hovered && in_img && session &&
                    !ImGui::IsKeyDown(ImGuiKey_LeftAlt)) {
                    if (!spline_mode_active && active_tool == EditTool::geometry &&
                        geo_submode == GeoSubMode::grab_verts) {
                        if (selected_placement >= 0 &&
                            static_cast<std::size_t>(selected_placement) < doc.placements.size()) {
                            geo_hover_vert = pick_submesh_vertex_handle(
                                cam_basis, mx * sx, my * sy, doc, selected_placement, 18.0);
                        }
                        if (geo_hover_vert >= 0 && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                            const auto& sp =
                                doc.placements[static_cast<std::size_t>(selected_placement)];
                            const auto& sm =
                                doc.submeshes[static_cast<std::size_t>(sp.submesh_index)];
                            const auto& v = sm.vertices[static_cast<std::size_t>(geo_hover_vert)];
                            geo_vert_dragging = true;
                            geo_drag_axis = -1;
                            geo_drag_placement = selected_placement;
                            geo_drag_vert = geo_hover_vert;
                            selected_vertex = geo_hover_vert;
                            geo_drag_start_world = {sp.pos_x + v.x, sp.pos_y - v.y, sp.pos_z + v.z};
                            geo_drag_preview_world = geo_drag_start_world;
                            geo_drag_snap_hit = {};
                        } else if (geo_hover_vert < 0) {
                            const bool prop_fallback =
                                (pick_filter == PickFilter::props_only) ||
                                overlay_opts.show_plc_markers;
                            const auto pick = pick_track_geometry(
                                session->ctx.world.track, ray, true, &overlay_opts.group_visible,
                                pick_filter, &session->ctx.world.scene.placements, prop_fallback);
                            if (pick.hit) hovered_placement = pick.placement_index;
                            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && pick.hit) {
                                selected_placement = pick.placement_index;
                                selected_poly = pick.poly_index;
                                selected_vertex = pick.vertex_index;
                            }
                        }
                    } else if (!spline_mode_active && active_tool == EditTool::geometry &&
                               geo_submode == GeoSubMode::plot_points) {
                        VertexSnapHit snap{};
                        if (geo_plot_snap_verts) {
                            snap = snap_screen_to_mesh_vertex(
                                cam_basis, mx * sx, my * sy, doc, -1,
                                static_cast<f64>(geo_grab_snap_px), PickFilter::all);
                        }
                        if (snap.hit) {
                            geo_hover_pt = snap.world_unshifted;
                            geo_hover_snapped = true;
                            geo_hover_valid = true;
                        } else {
                            const auto pick = pick_track_geometry(
                                session->ctx.world.track, ray, true, &overlay_opts.group_visible,
                                PickFilter::all, &session->ctx.world.scene.placements, false);
                            std::array<f64, 3> world_hit{};
                            bool has_hit = false;
                            if (pick.hit) {
                                world_hit = pick.world_pos;
                                has_hit = true;
                            } else {
                                const f64 plane_y = cursor_3d_valid ? cursor_3d[1] : 0.0;
                                if (intersect_ray_plane_y(ray, plane_y, world_hit)) {
                                    has_hit = true;
                                }
                            }
                            if (has_hit) {
                                const std::array<f64, 3> unshifted{
                                    world_hit[0] - kWorldOffset, world_hit[1],
                                    world_hit[2] - kWorldOffset};
                                std::array<i32, 3> snapped{};
                                if (geo_plot_snap_verts &&
                                    find_nearest_mesh_vertex(doc, unshifted, 48.0, -1, snapped)) {
                                    geo_hover_pt = snapped;
                                    geo_hover_snapped = true;
                                } else {
                                    geo_hover_pt = {
                                        snap_val(static_cast<i32>(std::llround(unshifted[0])),
                                                 snap_step),
                                        snap_val(static_cast<i32>(std::llround(unshifted[1])),
                                                 snap_step),
                                        snap_val(static_cast<i32>(std::llround(unshifted[2])),
                                                 snap_step),
                                    };
                                    geo_hover_snapped = false;
                                }
                                geo_hover_valid = true;
                            }
                        }
                        if (geo_hover_valid && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                            geo_plot_points.push_back(geo_hover_pt);
                            cursor_3d = {static_cast<f64>(geo_hover_pt[0]) + kWorldOffset,
                                         static_cast<f64>(geo_hover_pt[1]),
                                         static_cast<f64>(geo_hover_pt[2]) + kWorldOffset};
                            cursor_3d_valid = true;
                            char pbuf[96];
                            std::snprintf(pbuf, sizeof(pbuf), "Plotted pt #%zu (%d, %d, %d)%s",
                                          geo_plot_points.size(), geo_hover_pt[0], geo_hover_pt[1],
                                          geo_hover_pt[2], geo_hover_snapped ? " [SNAP]" : "");
                            status_msg = pbuf;
                        }
                    } else {
                        const bool prop_fallback =
                            (pick_filter == PickFilter::props_only) || overlay_opts.show_plc_markers;
                        const auto pick = pick_track_geometry(
                            session->ctx.world.track, ray, true, &overlay_opts.group_visible,
                            pick_filter, &session->ctx.world.scene.placements, prop_fallback);
                        if (pick.hit) {
                            hovered_placement = pick.placement_index;
                        }
                        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && pick.hit) {
                            selected_placement = pick.placement_index;
                            selected_poly = pick.poly_index;
                            selected_vertex = pick.vertex_index;
                            if (!spline_mode_active && active_tool == EditTool::geometry &&
                                pick.poly_index >= 0) {
                                const SelectedFace sf{pick.placement_index, pick.poly_index};
                                const bool shift = ImGui::IsKeyDown(ImGuiKey_LeftShift) ||
                                                   ImGui::IsKeyDown(ImGuiKey_RightShift);
                                if (shift) {
                                    const auto it = std::find(geo_selected_faces.begin(),
                                                              geo_selected_faces.end(), sf);
                                    if (it != geo_selected_faces.end()) {
                                        geo_selected_faces.erase(it);
                                    } else {
                                        geo_selected_faces.push_back(sf);
                                    }
                                } else {
                                    geo_selected_faces = {sf};
                                }
                            } else if (!spline_mode_active &&
                                       active_tool == EditTool::material_paint &&
                                       selected_poly >= 0 &&
                                       static_cast<std::size_t>(selected_placement) <
                                           doc.placements.size()) {
                                const auto& p =
                                    doc.placements[static_cast<std::size_t>(selected_placement)];
                                const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
                                if (static_cast<std::size_t>(selected_poly) < sm.polygons.size()) {
                                    const auto& poly = sm.polygons[static_cast<std::size_t>(selected_poly)];
                                    const u32 new_hdr = (paint_mat << 16) | paint_opcode;
                                    const u32 new_off = static_cast<u32>(paint_tex_page) * 65536u;
                                    PolygonEdit pe{selected_placement, selected_poly, poly.header,
                                                   new_hdr, poly.page_offset, new_off};
                                    if (paint_uv_mode != 0) {
                                        pe.edit_uvs = true;
                                        pe.old_uvs = {poly.tu0, poly.tv0, poly.tu1,
                                                      poly.tv1, poly.tu2, poly.tv2};
                                        pe.new_uvs = remap_poly_uvs_to_rect(poly, paint_uv_rect);
                                    }
                                    commands.execute(
                                        std::make_unique<PaintPolygonsCmd>(std::vector<PolygonEdit>{pe}),
                                        doc);
                                    recompile_and_preview(true);
                                }
                            }
                        }
                    }
                }
            }
        }
        ImGui::End();

        // Track Browser Window
        if (show_browser) {
            ImGui::Begin("Track Browser", &show_browser);
            ImGui::SeparatorText("Retail Tracks (Read-Only Base)");
            for (int t = 0; t < 7; ++t) {
                const bool sel = (!spline_mode_active && doc.manifest.base_track == t &&
                                  doc.manifest.source == "retail_override");
                if (ImGui::Selectable(kTrackNames[t], sel)) load_retail_track(t);
            }
            ImGui::SeparatorText("Saved Profile Overlays");
            const char* cur_kind = (doc.manifest.source == "standard_fixed")
                                       ? "FIXED"
                                   : (doc.manifest.source == "spline_project") ? "SPLINE"
                                                                               : "CUSTOM";
            ImGui::TextDisabled("Active: %s [%s]", doc.manifest.id.c_str(), cur_kind);
            ImGui::BeginDisabled(opts.profile_dir.empty());
            if (ImGui::SmallButton("Save As...")) begin_save_as();
            attach_item_help(help_state, "Save Overlay As...",
                             "Save a new named customization version for this track so you can keep multiple saves.",
                             "Ctrl+Shift+S", HelpTopic::save_export);
            ImGui::SameLine();
            ImGui::BeginDisabled(spline_mode_active);
            if (ImGui::SmallButton("Save Fixed")) save_as_fixed_standard();
            attach_item_help(help_state, "Save as Fixed Standard Track",
                             "Save this track as the single canonical Fixed version (<track>_fixed) and activate it in Enhanced.",
                             nullptr, HelpTopic::save_export);
            ImGui::EndDisabled();
            ImGui::EndDisabled();

            if (ImGui::SmallButton("Refresh")) {
                refresh_saved_overlays();
                refresh_active_enhanced_overrides();
            }
            attach_item_help(help_state, "Refresh Overlays",
                             "Rescan <profile>/tracks/ for saved track overlays.",
                             nullptr, HelpTopic::save_export);
            ImGui::SameLine();
            ImGui::BeginDisabled(opts.profile_dir.empty());
            if (ImGui::SmallButton("Use Fixed")) apply_all_fixed_standard_overrides();
            attach_item_help(help_state, "Use All Fixed Standard Tracks",
                             "Activate every saved Fixed Standard Track version (<track>_fixed) across Enhanced slots 0..6.",
                             nullptr, HelpTopic::save_export);
            ImGui::SameLine();
            if (ImGui::SmallButton("Clear Std")) {
                open_remove_custom_modal = true;
            }
            attach_item_help(help_state, "Remove Standard Track Customizations",
                             "Remove saved standard track customizations (protects Fixed versions unless you choose incl. Fixed).",
                             nullptr, HelpTopic::save_export);
            ImGui::EndDisabled();
            if (saved_overlays.empty()) {
                ImGui::TextDisabled("No saved overlays in <profile>/tracks/");
            } else {
                std::string delete_single_id;
                for (std::size_t oi = 0; oi < saved_overlays.size(); ++oi) {
                    const auto& entry = saved_overlays[oi];
                    ImGui::PushID(static_cast<int>(oi));
                    const char* badge = (entry.manifest.source == "standard_fixed")
                                            ? "[FIX] "
                                        : (entry.manifest.source == "spline_project") ? "[SPL] "
                                                                                      : "[CUS] ";
                    const std::string lbl = std::string(badge) + entry.manifest.display_name +
                                            " [" + entry.manifest.id + "]###ov_" +
                                            entry.manifest.id;
                    const float btn_w = 56.0f;
                    const float sel_w =
                        std::max(60.0f, ImGui::GetContentRegionAvail().x - btn_w - 8.0f);
                    if (ImGui::Selectable(lbl.c_str(), doc.manifest.id == entry.manifest.id, 0,
                                          ImVec2(sel_w, 0.0f))) {
                        load_overlay_entry(entry);
                    }
                    const bool is_active_ov =
                        entry.manifest.base_track >= 0 && entry.manifest.base_track < 7 &&
                        active_enhanced_overrides[static_cast<std::size_t>(
                            entry.manifest.base_track)] == entry.manifest.id;
                    ImGui::SameLine();
                    if (is_active_ov) {
                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.62f, 0.30f, 1.0f));
                    }
                    if (ImGui::SmallButton("Use")) {
                        set_enhanced_track_override(entry.manifest.base_track,
                                                    is_active_ov ? std::string{} : entry.manifest.id);
                        status_msg = is_active_ov
                                         ? ("Reset slot to Retail")
                                         : ("Activated [" + entry.manifest.id + "] in Enhanced");
                    }
                    if (is_active_ov) ImGui::PopStyleColor();
                    attach_item_help(help_state, "Toggle Active in Enhanced",
                                     "Activate this save for its base track in Enhanced Edition (click again to revert slot to Retail).",
                                     nullptr, HelpTopic::save_export);
                    ImGui::SameLine();
                    if (ImGui::SmallButton("X")) {
                        delete_single_id = entry.manifest.id;
                    }
                    attach_item_help(help_state, "Delete Saved Overlay",
                                     "Delete this saved overlay from <profile>/tracks/ and clear any Enhanced override referencing it.",
                                     nullptr, HelpTopic::save_export);
                    ImGui::PopID();
                }
                if (!delete_single_id.empty()) {
                    std::string derr;
                    if (delete_track_overlay(opts.profile_dir, delete_single_id, &derr)) {
                        clear_enhanced_track_overrides(false, {delete_single_id});
                        const bool was_open = (doc.manifest.id == delete_single_id);
                        refresh_saved_overlays();
                        if (was_open) load_retail_track(active_track);
                        status_msg = "Deleted overlay: " + delete_single_id;
                    } else {
                        status_msg = "Delete failed: " + derr;
                    }
                }
            }
            ImGui::SeparatorText("Export Native Track");
            ImGui::InputText("Export Dir", export_dir_buf.data(), export_dir_buf.size());
            if (ImGui::Button("Export .PLC/.MSH/.SRF/.TRI/.POS")) {
                std::string err;
                if (!has_compiled_bundle || commands.dirty() || spline_mode_active) {
                    CompiledTrackBundle b;
                    TrackStats cs;
                    const bool ok = spline_mode_active
                                        ? compile_spline_project(spline_proj, doc, b, cs,
                                                                 &theme_props_doc, &err)
                                        : compile_editable_track(doc, b, cs, &err);
                    if (ok) {
                        last_bundle = std::move(b);
                        has_compiled_bundle = true;
                    } else {
                        has_compiled_bundle = false;
                    }
                }
                if (has_compiled_bundle) {
                    if (export_native_track(export_dir_buf.data(), data_dir, last_bundle, &err)) {
                        status_msg = "Exported native files successfully";
                    } else {
                        status_msg = "Export failed: " + err;
                    }
                } else {
                    status_msg = "Compile failed: " + err;
                }
            }
            attach_item_help(help_state, "Export Native Track",
                             "Write standalone .PLC/.MSH/.SRF/.TRI/.POS files to a folder outside retail data.",
                             nullptr, HelpTopic::save_export);
            ImGui::End();
        }

        // Outliner Window
        if (show_outliner) {
            ImGui::Begin("Outliner (.PLC)", &show_outliner);
            ImGui::SetNextItemWidth(-74.0f);
            ImGui::InputTextWithHint("##outliner_filter", "Filter...", filter_buf.data(),
                                     filter_buf.size());
            attach_item_help(help_state, "Outliner Filter",
                             "Filter placements by index, tag number (e.g. '200'), label (e.g. 'scenery', 'hazard'), or vis region. Double-click any row to fly there.",
                             nullptr, HelpTopic::pick_filter);
            ImGui::SameLine();
            if (ImGui::SmallButton(outliner_show_labels ? "Labels" : "NumTag")) {
                outliner_show_labels = !outliner_show_labels;
            }
            attach_item_help(help_state, "Toggle Tag Labels / Numbers",
                             "Switch the Outliner tag column between human-readable archetype labels and raw numeric tags.",
                             nullptr, HelpTopic::pick_filter);
            const std::string_view q(filter_buf.data());
            if (ImGui::BeginTable("OutlinerTbl", 4,
                                  ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                                      ImGuiTableFlags_ScrollY)) {
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed, 38.0f);
                ImGui::TableSetupColumn(outliner_show_labels ? "Type" : "Tag",
                                        ImGuiTableColumnFlags_WidthFixed,
                                        outliner_show_labels ? 64.0f : 42.0f);
                ImGui::TableSetupColumn("Vis", ImGuiTableColumnFlags_WidthFixed, 30.0f);
                ImGui::TableSetupColumn("Position", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableHeadersRow();
                for (std::size_t i = 0; i < doc.placements.size(); ++i) {
                    const auto& p = doc.placements[i];
                    const std::string tag_lbl = outliner_tag_label(p.archetype_id);
                    char line[128];
                    std::snprintf(line, sizeof(line), "%zu tag=%d %s vis=%d", i, p.archetype_id,
                                  tag_lbl.c_str(), p.vis_region);
                    if (!icontains(line, q)) continue;
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    char lbl[24];
                    std::snprintf(lbl, sizeof(lbl), "%zu", i);
                    const bool is_sel = (static_cast<i32>(i) == selected_placement);
                    if (ImGui::Selectable(lbl, is_sel,
                                          ImGuiSelectableFlags_SpanAllColumns |
                                              ImGuiSelectableFlags_AllowDoubleClick)) {
                        selected_placement = static_cast<i32>(i);
                        selected_poly = -1;
                        selected_vertex = -1;
                        if (ImGui::IsMouseDoubleClicked(0)) {
                            const auto orig = placement_world_origin(static_cast<i32>(i));
                            camera.focus_on(orig[0], orig[1], orig[2], 900.0);
                        }
                    }
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
                        ImGui::SetTooltip("#%zu | Tag %d (%s) | Vis %d\nPos: (%d, %d, %d)\nDouble-click to focus camera",
                                          i, p.archetype_id, tag_lbl.c_str(), p.vis_region,
                                          p.pos_x, p.pos_y, p.pos_z);
                    }
                    ImGui::TableSetColumnIndex(1);
                    if (outliner_show_labels) {
                        ImGui::TextUnformatted(tag_lbl.c_str());
                    } else {
                        ImGui::Text("%d", p.archetype_id);
                    }
                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%d", p.vis_region);
                    ImGui::TableSetColumnIndex(3);
                    ImGui::Text("%d, %d, %d", p.pos_x, p.pos_y, p.pos_z);
                }
                ImGui::EndTable();
            }
            ImGui::End();
        }

        // Inspector Window
        if (show_inspector) {
            ImGui::Begin("Inspector", &show_inspector);
            if (active_tool == EditTool::spline_creator || spline_mode_active) {
                const std::array<f64, 3> cursor_unshifted{
                    cursor_3d[0] - kWorldOffset, cursor_3d[1], cursor_3d[2] - kWorldOffset};
                const auto sact = spline_ui.draw_panel(
                    spline_proj, status_msg, cursor_3d_valid ? &cursor_unshifted : nullptr,
                    &help_state);
                if (sact.request_template >= 0) load_spline_template(sact.request_template);
                if (sact.request_recompile) {
                    if (spline_proj.base_track != theme_props_doc.manifest.base_track) {
                        (void)theme_props_doc.load_from_vfs(retail_vfs, spline_proj.base_track,
                                                            nullptr);
                        cached_asset_track = -1;
                    }
                    std::string err;
                    CompiledTrackBundle b;
                    TrackStats cs;
                    if (compile_spline_project(spline_proj, doc, b, cs, &theme_props_doc, &err)) {
                        last_bundle = std::move(b);
                        has_compiled_bundle = true;
                        rebuild_session_from_bundle(&last_bundle, doc.manifest.base_track, false,
                                                    true);
                    } else {
                        status_msg = "Spline error: " + err;
                    }
                }
                if (sact.request_bake_editable) {
                    spline_mode_active = false;
                    doc.manifest.source = "retail_override";
                    active_tool = EditTool::select_move;
                    commands.clear();
                    status_msg = "Baked spline project to editable track";
                }
                if (sact.request_save) save_current_overlay();
                if (sact.request_playtest) start_or_stop_playtest();
            } else {
                if (active_tool == EditTool::geometry) {
                    ImGui::SeparatorText("Geometry Tool");
                    const char* sub_labels[] = {"Select Faces", "Grab Verts", "Plot Points"};
                    const char* sub_tips[] = {
                        "Left-click faces to select; Shift+LMB to multi-select faces for Copy/Paste/Duplicate.",
                        "Drag cyan vertex handles on the selected placement in 3D to snap them onto existing geometry.",
                        "Left-click in the viewport to plot arbitrary triangles, quads, or quad strips with vertex snapping.",
                    };
                    for (int smi = 0; smi < 3; ++smi) {
                        if (smi > 0) ImGui::SameLine();
                        const bool act = (static_cast<int>(geo_submode) == smi);
                        if (act) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.80f, 0.30f, 0.16f, 1.0f));
                        if (ImGui::SmallButton(sub_labels[smi])) {
                            geo_submode = static_cast<GeoSubMode>(smi);
                            geo_vert_dragging = false;
                            geo_drag_axis = -1;
                            geo_face_dragging = false;
                            geo_face_drag_axis = -1;
                            geo_face_drag_verts.clear();
                            gizmo.active_axis = -1;
                            if (geo_submode == GeoSubMode::grab_verts && selected_placement >= 0 &&
                                static_cast<std::size_t>(selected_placement) <
                                    doc.placements.size() &&
                                selected_vertex < 0) {
                                const i32 sm_idx =
                                    doc.placements[static_cast<std::size_t>(selected_placement)]
                                        .submesh_index;
                                if (sm_idx >= 0 &&
                                    static_cast<std::size_t>(sm_idx) < doc.submeshes.size() &&
                                    !doc.submeshes[static_cast<std::size_t>(sm_idx)]
                                         .vertices.empty()) {
                                    selected_vertex = 0;
                                }
                            }
                        }
                        if (act) ImGui::PopStyleColor();
                        attach_item_help(help_state, sub_labels[smi], sub_tips[smi], nullptr,
                                         HelpTopic::geometry_tool);
                    }
                    if (ImGui::Button("Drop Rect Face (R)")) {
                        drop_quick_rect_face(cam_basis);
                    }
                    attach_item_help(help_state, "Quick Drop Rectangular Face",
                                     "Drop a 4-vertex rectangular quad at the 3D Crosshair (or view center), aligned to camera yaw, ready to drag its corners onto existing vertices.",
                                     "R", HelpTopic::geometry_tool);
                    ImGui::SameLine();
                    ImGui::Checkbox("Auto-Grab", &geo_auto_grab_after_drop);
                    attach_item_help(help_state, "Auto-Grab After Drop",
                                     "Automatically switch to Grab Verts mode after dropping a rectangular face so you can immediately drag its corners to snap.",
                                     nullptr, HelpTopic::geometry_tool);

                    const char* target_modes[] = {
                        "New Drivable (tag=50)",
                        "New Scenery (tag=200)",
                        "Append to Selected",
                    };
                    ImGui::Combo("Target", &geo_target_mode, target_modes, 3);
                    attach_item_help(help_state, "Geometry Storage Target",
                                     "New Drivable (tag=50) creates a standalone drivable placement that cancels <16u seam walls without breaking road chaining. New Scenery (tag=200) is visual-only. Append adds directly into the selected placement's .MSH.",
                                     nullptr, HelpTopic::geometry_tool);

                    // Active brush summary
                    const GLuint gbtid = tex_cache.texture_for_page(
                        static_cast<u32>(std::max(0, paint_tex_page)));
                    if (gbtid) {
                        const f32 bu0 = (paint_uv_mode == 0 ? 0.0f : paint_uv_rect[0]) / 256.0f;
                        const f32 bv0 = (paint_uv_mode == 0 ? 0.0f : paint_uv_rect[1]) / 256.0f;
                        const f32 bu1 = (paint_uv_mode == 0 ? 256.0f : paint_uv_rect[2]) / 256.0f;
                        const f32 bv1 = (paint_uv_mode == 0 ? 256.0f : paint_uv_rect[3]) / 256.0f;
                        ImGui::Image(static_cast<ImTextureID>(static_cast<std::uintptr_t>(gbtid)),
                                     ImVec2(32.0f, 32.0f), ImVec2(bu0, bv0), ImVec2(bu1, bv1));
                        ImGui::SameLine();
                    }
                    ImGui::BeginGroup();
                    ImGui::Text("Brush: %s | %s", material_short_label(paint_mat),
                                opcode_short_label(paint_opcode));
                    ImGui::TextDisabled("Mat=%u Op=0x%02X Page=%d", paint_mat,
                                        static_cast<unsigned>(paint_opcode), paint_tex_page);
                    ImGui::EndGroup();

                    const bool has_valid_sel =
                        (selected_placement >= 0 &&
                         static_cast<std::size_t>(selected_placement) < doc.placements.size());

                    // Face Selection & Copy
                    ImGui::SeparatorText("Face Selection & Copy");
                    const std::size_t eff_face_count =
                        !geo_selected_faces.empty()
                            ? geo_selected_faces.size()
                            : ((has_valid_sel && selected_poly >= 0) ? 1u : 0u);
                    ImGui::TextDisabled("Selected: %zu face(s) | Clipboard: %zu tri(s)",
                                        eff_face_count, geo_face_clipboard.size());
                    ImGui::BeginDisabled(eff_face_count == 0);
                    if (ImGui::SmallButton("Copy (Ctrl+C)")) copy_selected_faces();
                    ImGui::EndDisabled();
                    attach_item_help(help_state, "Copy Selected Faces",
                                     "Copy selected triangle face(s) with exact UVs, material, opcode, and texture page to the face clipboard.",
                                     "Ctrl+C", HelpTopic::geometry_tool);
                    ImGui::SameLine();
                    ImGui::BeginDisabled(geo_face_clipboard.empty());
                    if (ImGui::SmallButton("Paste @ Cursor")) paste_face_clipboard(false);
                    ImGui::EndDisabled();
                    attach_item_help(help_state, "Paste Faces at 3D Cursor",
                                     "Paste copied faces centered at the MMB 3D Crosshair (or offset if cursor is not set).",
                                     "Ctrl+V", HelpTopic::geometry_tool);
                    ImGui::SameLine();
                    ImGui::BeginDisabled(eff_face_count == 0);
                    if (ImGui::SmallButton("Duplicate")) {
                        if (copy_selected_faces()) paste_face_clipboard(true);
                    }
                    ImGui::EndDisabled();
                    attach_item_help(help_state, "Duplicate Selected Faces",
                                     "Copy and immediately paste selected faces at the 3D Crosshair (or +64 offset).",
                                     "Ctrl+D", HelpTopic::geometry_tool);

                    ImGui::BeginDisabled(!has_valid_sel);
                    if (ImGui::SmallButton("Select All (Chunk)")) {
                        const auto& sp =
                            doc.placements[static_cast<std::size_t>(selected_placement)];
                        if (sp.submesh_index >= 0 &&
                            static_cast<std::size_t>(sp.submesh_index) < doc.submeshes.size()) {
                            const auto& sm =
                                doc.submeshes[static_cast<std::size_t>(sp.submesh_index)];
                            geo_selected_faces.clear();
                            geo_selected_faces.reserve(sm.polygons.size());
                            for (std::size_t pi = 0; pi < sm.polygons.size(); ++pi) {
                                geo_selected_faces.push_back(
                                    {selected_placement, static_cast<i32>(pi)});
                            }
                        }
                    }
                    ImGui::EndDisabled();
                    ImGui::SameLine();
                    ImGui::BeginDisabled(geo_selected_faces.empty());
                    if (ImGui::SmallButton("Clear Sel")) geo_selected_faces.clear();
                    ImGui::EndDisabled();
                    ImGui::BeginDisabled(geo_selected_faces.empty() || !cursor_3d_valid);
                    if (ImGui::SmallButton("Move Faces -> 3D Cursor")) {
                        std::vector<SelectedVertexRef> mv_verts;
                        std::array<i32, 3> mv_center{};
                        if (collect_unique_vertices_from_faces(doc, geo_selected_faces, mv_verts,
                                                               mv_center)) {
                            const i32 tx = snap_val(
                                static_cast<i32>(std::llround(cursor_3d[0] - kWorldOffset)),
                                snap_step);
                            const i32 ty = snap_val(
                                static_cast<i32>(std::llround(cursor_3d[1])), snap_step);
                            const i32 tz = snap_val(
                                static_cast<i32>(std::llround(cursor_3d[2] - kWorldOffset)),
                                snap_step);
                            const i32 dx = tx - mv_center[0];
                            const i32 dy = ty - mv_center[1];
                            const i32 dz = tz - mv_center[2];
                            if (dx != 0 || dy != 0 || dz != 0) {
                                auto edits = build_face_group_vertex_edits(
                                    doc, geo_selected_faces, dx, dy, dz, geo_grab_seam_lock);
                                if (!edits.empty()) {
                                    commands.execute(
                                        std::make_unique<MoveVerticesCmd>(std::move(edits)), doc);
                                    recompile_and_preview(true);
                                    char mmsg[96];
                                    std::snprintf(mmsg, sizeof(mmsg),
                                                  "Moved %zu face(s) to 3D Cursor",
                                                  geo_selected_faces.size());
                                    status_msg = mmsg;
                                }
                            }
                        }
                    }
                    ImGui::EndDisabled();
                    attach_item_help(help_state, "Move Selected Faces to 3D Cursor",
                                     "Translate the entire selected face group so its center moves to the MMB 3D Crosshair.",
                                     nullptr, HelpTopic::geometry_tool);
                    ImGui::SameLine();
                    ImGui::Checkbox("Seam-Lock##face_move_sl", &geo_grab_seam_lock);
                    attach_item_help(help_state, "Seam-Lock on Face/Vertex Move",
                                     "When enabled, moving faces or vertices also pulls co-located neighbor road vertices within 16u.",
                                     nullptr, HelpTopic::geometry_tool);
                    ImGui::TextDisabled("LMB: pick | Shift+LMB: multi-select | Gizmo: move group");

                    // Vertex Grab & Snap settings
                    if (geo_submode == GeoSubMode::grab_verts) {
                        ImGui::SeparatorText("Grab Verts & 3D Gizmo");
                        ImGui::Checkbox("Center-Drag Auto-Snap to Verts", &geo_grab_snap_verts);
                        attach_item_help(help_state, "Center-Drag Auto-Snap to Verts",
                                         "When dragging a vertex's cyan center cross, magnetically snap to existing vertices. Dragging the 3D Gizmo arrows or plane squares ALWAYS moves freely along axes/planes without snapping.",
                                         nullptr, HelpTopic::geometry_tool);
                        if (geo_grab_snap_verts) {
                            ImGui::SliderFloat("Snap Radius (px)", &geo_grab_snap_px, 12.0f, 48.0f,
                                               "%.0f px");
                        }
                        ImGui::Checkbox("Seam-Lock on Drag", &geo_grab_seam_lock);
                        attach_item_help(help_state, "Seam-Lock on Drag",
                                         "Off by default so dragging a new quad's corner never pulls neighboring retail chunks. Turn on to move co-located vertices together.",
                                         nullptr, HelpTopic::geometry_tool);
                        ImGui::TextDisabled("Gizmo arrows/squares: free 3D move | Center cross: snap");
                    }

                    // 1. Auto-Bridge Gap
                    ImGui::SeparatorText("Auto-Bridge Gap");
                    ImGui::Text("A: %s",
                                geo_bridge_a >= 0 ? ("#" + std::to_string(geo_bridge_a)).c_str()
                                                  : "None");
                    ImGui::SameLine();
                    ImGui::BeginDisabled(!has_valid_sel);
                    if (ImGui::SmallButton("Set A")) geo_bridge_a = selected_placement;
                    ImGui::EndDisabled();
                    attach_item_help(help_state, "Set Bridge Chunk A",
                                     "Assign the currently selected road chunk as side A of the gap to bridge.",
                                     nullptr, HelpTopic::geometry_tool);
                    ImGui::SameLine();
                    ImGui::Text("| B: %s",
                                geo_bridge_b >= 0 ? ("#" + std::to_string(geo_bridge_b)).c_str()
                                                  : "None");
                    ImGui::SameLine();
                    ImGui::BeginDisabled(!has_valid_sel);
                    if (ImGui::SmallButton("Set B")) geo_bridge_b = selected_placement;
                    ImGui::EndDisabled();
                    attach_item_help(help_state, "Set Bridge Chunk B",
                                     "Assign the currently selected road chunk as side B of the gap to bridge.",
                                     nullptr, HelpTopic::geometry_tool);
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Swap")) std::swap(geo_bridge_a, geo_bridge_b);
                    ImGui::Checkbox("Side Walls (Mat 80)##bridge_walls", &geo_bridge_side_walls);
                    if (geo_bridge_side_walls) {
                        ImGui::SetNextItemWidth(100.0f);
                        ImGui::DragFloat("Wall Height##bridge_wh", &geo_bridge_wall_height, 4.0f,
                                         16.0f, 512.0f, "%.0f");
                    }
                    const bool can_bridge =
                        (geo_bridge_a >= 0 && geo_bridge_b >= 0 && geo_bridge_a != geo_bridge_b &&
                         static_cast<std::size_t>(geo_bridge_a) < doc.placements.size() &&
                         static_cast<std::size_t>(geo_bridge_b) < doc.placements.size());
                    ImGui::BeginDisabled(!can_bridge);
                    if (ImGui::Button("Auto-Bridge Gap (A -> B)")) {
                        std::vector<WorldTriangle> btris;
                        std::string berr;
                        if (build_auto_bridge_between_chunks(
                                doc, geo_bridge_a, geo_bridge_b, make_geo_brush(), make_wall_brush(),
                                geo_bridge_side_walls, geo_bridge_wall_height, btris, &berr)) {
                            if (commit_world_triangles(btris, "Auto-Bridge Gap")) {
                                char bmsg[128];
                                std::snprintf(bmsg, sizeof(bmsg),
                                              "Bridged #%d -> #%d (%zu tris, %zu seam gaps)",
                                              geo_bridge_a, geo_bridge_b, btris.size(),
                                              stats.seam_gap_count);
                                status_msg = bmsg;
                            }
                        } else {
                            status_msg = "Auto-Bridge failed: " + berr;
                        }
                    }
                    ImGui::EndDisabled();
                    attach_item_help(help_state, "Auto-Bridge Gap (A -> B)",
                                     "Automatically stitch the facing open drivable edges of Chunk A and Chunk B with exact shared integer vertices (0u seam gap).",
                                     nullptr, HelpTopic::geometry_tool);

                    // 2. Spawn Primitive at 3D Cursor
                    ImGui::SeparatorText("Spawn Primitive at 3D Cursor");
                    const char* prim_names[] = {"Road Quad", "Ramp", "Box / Wall"};
                    ImGui::Combo("Primitive", &geo_prim_kind, prim_names, 3);
                    ImGui::DragFloat("Width##gpw", &geo_prim_width, 8.0f, 32.0f, 4096.0f, "%.0f");
                    ImGui::DragFloat("Length##gpl", &geo_prim_length, 8.0f, 32.0f, 4096.0f, "%.0f");
                    if (geo_prim_kind != 0) {
                        ImGui::DragFloat("Height##gph", &geo_prim_height, 4.0f, 16.0f, 1024.0f,
                                         "%.0f");
                    }
                    ImGui::SetNextItemWidth(110.0f);
                    ImGui::DragFloat("Yaw (deg)##gpy", &geo_prim_yaw, 1.0f, -180.0f, 180.0f, "%.1f");
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Use Cam Yaw")) {
                        geo_prim_yaw = static_cast<f32>(
                            std::atan2(cam_basis.view_mat[6], cam_basis.view_mat[8]) *
                            (180.0 / 3.14159265358979323846));
                    }
                    attach_item_help(help_state, "Use Camera Yaw",
                                     "Align the primitive's forward direction to your current viewport camera heading.",
                                     nullptr, HelpTopic::geometry_tool);
                    if (geo_prim_kind != 2) {
                        ImGui::Checkbox("Side Walls##prim_walls", &geo_prim_side_walls);
                    }
                    ImGui::BeginDisabled(!cursor_3d_valid);
                    if (ImGui::Button("Spawn at 3D Cursor")) {
                        const std::array<i32, 3> org{
                            snap_val(static_cast<i32>(std::llround(cursor_3d[0] - kWorldOffset)),
                                     snap_step),
                            snap_val(static_cast<i32>(std::llround(cursor_3d[1])), snap_step),
                            snap_val(static_cast<i32>(std::llround(cursor_3d[2] - kWorldOffset)),
                                     snap_step),
                        };
                        PrimitiveParams pp{};
                        pp.width = geo_prim_width;
                        pp.length = geo_prim_length;
                        pp.height = geo_prim_height;
                        pp.yaw_deg = geo_prim_yaw;
                        pp.side_walls = geo_prim_side_walls;
                        pp.wall_height = geo_bridge_wall_height;
                        std::vector<WorldTriangle> ptris;
                        build_primitive_triangles(static_cast<PrimitiveKind>(geo_prim_kind), org, pp,
                                                  make_geo_brush(), make_wall_brush(), ptris);
                        if (commit_world_triangles(ptris, "Spawn Primitive")) {
                            char pmsg[96];
                            std::snprintf(pmsg, sizeof(pmsg), "Spawned %s (%zu tris)",
                                          prim_names[geo_prim_kind], ptris.size());
                            status_msg = pmsg;
                        }
                    }
                    ImGui::EndDisabled();
                    attach_item_help(help_state, "Spawn Primitive at 3D Cursor",
                                     "Create a Road Quad, Ramp, or Box/Wall centered at the MMB 3D Crosshair using the active Material Painter brush.",
                                     nullptr, HelpTopic::geometry_tool);

                    // 3. Click-to-Plot Arbitrary Geometry
                    ImGui::SeparatorText("Plot Arbitrary Geometry");
                    const char* plot_names[] = {"Triangles (3)", "Quads (4)", "Quad Strip (2+2n)"};
                    ImGui::Combo("Mode##geo_plot_mode", &geo_plot_mode, plot_names, 3);
                    bool plot_active = (geo_submode == GeoSubMode::plot_points);
                    if (ImGui::Checkbox("Plot Mode (LMB adds point)", &plot_active)) {
                        geo_submode =
                            plot_active ? GeoSubMode::plot_points : GeoSubMode::select_faces;
                        geo_vert_dragging = false;
                    }
                    attach_item_help(help_state, "Click-to-Plot Mode",
                                     "When enabled, left-clicking in the viewport appends vertices to the live preview instead of changing selection.",
                                     nullptr, HelpTopic::geometry_tool);
                    ImGui::Checkbox("Snap to Verts (48u)", &geo_plot_snap_verts);
                    attach_item_help(help_state, "Vertex Snapping (48u)",
                                     "Snap plotted vertices to existing mesh vertices within 48 units (bright green cross) for airtight seams.",
                                     nullptr, HelpTopic::geometry_tool);
                    ImGui::BeginDisabled(!cursor_3d_valid);
                    if (ImGui::SmallButton("Add @ 3D Cursor")) {
                        const std::array<f64, 3> unshifted{
                            cursor_3d[0] - kWorldOffset, cursor_3d[1], cursor_3d[2] - kWorldOffset};
                        std::array<i32, 3> pt{};
                        if (!(geo_plot_snap_verts &&
                              find_nearest_mesh_vertex(doc, unshifted, 48.0, -1, pt))) {
                            pt = {
                                snap_val(static_cast<i32>(std::llround(unshifted[0])), snap_step),
                                snap_val(static_cast<i32>(std::llround(unshifted[1])), snap_step),
                                snap_val(static_cast<i32>(std::llround(unshifted[2])), snap_step),
                            };
                        }
                        geo_plot_points.push_back(pt);
                    }
                    ImGui::EndDisabled();
                    ImGui::SameLine();
                    ImGui::BeginDisabled(geo_plot_points.empty());
                    if (ImGui::SmallButton("Undo Pt")) geo_plot_points.pop_back();
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Clear")) geo_plot_points.clear();
                    ImGui::EndDisabled();
                    const std::size_t min_pts = (geo_plot_mode == 0) ? 3u : 4u;
                    char commit_lbl[48];
                    std::snprintf(commit_lbl, sizeof(commit_lbl), "Commit (%zu pts)",
                                  geo_plot_points.size());
                    ImGui::BeginDisabled(geo_plot_points.size() < min_pts);
                    if (ImGui::Button(commit_lbl)) {
                        commit_plotted_geometry({cam_basis.view_mat[6], cam_basis.view_mat[7],
                                                 cam_basis.view_mat[8]});
                    }
                    ImGui::EndDisabled();
                    attach_item_help(help_state, "Commit Plotted Geometry",
                                     "Convert the plotted points into triangles using the active Material Painter brush (also bound to Enter).",
                                     "Enter", HelpTopic::geometry_tool);

                    // 4. Edit Selected Mesh
                    ImGui::SeparatorText("Edit Selected Mesh");
                    const bool has_valid_poly =
                        has_valid_sel && selected_poly >= 0 &&
                        doc.placements[static_cast<std::size_t>(selected_placement)].submesh_index >=
                            0 &&
                        static_cast<std::size_t>(
                            doc.placements[static_cast<std::size_t>(selected_placement)]
                                .submesh_index) < doc.submeshes.size() &&
                        static_cast<std::size_t>(selected_poly) <
                            doc.submeshes[static_cast<std::size_t>(
                                              doc.placements[static_cast<std::size_t>(
                                                                 selected_placement)]
                                                  .submesh_index)]
                                .polygons.size();
                    const bool has_valid_vert =
                        has_valid_sel && selected_vertex >= 0 &&
                        doc.placements[static_cast<std::size_t>(selected_placement)].submesh_index >=
                            0 &&
                        static_cast<std::size_t>(
                            doc.placements[static_cast<std::size_t>(selected_placement)]
                                .submesh_index) < doc.submeshes.size() &&
                        static_cast<std::size_t>(selected_vertex) <
                            doc.submeshes[static_cast<std::size_t>(
                                              doc.placements[static_cast<std::size_t>(
                                                                 selected_placement)]
                                                  .submesh_index)]
                                .vertices.size();
                    // Collect selected polygons belonging to selected_placement (supports multi-select).
                    std::vector<i32> sel_polys_on_plc;
                    if (has_valid_sel) {
                        for (const auto& sf : geo_selected_faces) {
                            if (sf.placement_index == selected_placement && sf.poly_index >= 0) {
                                sel_polys_on_plc.push_back(sf.poly_index);
                            }
                        }
                        if (sel_polys_on_plc.empty() && has_valid_poly) {
                            sel_polys_on_plc.push_back(selected_poly);
                        }
                    }
                    ImGui::BeginDisabled(sel_polys_on_plc.empty());
                    if (ImGui::SmallButton("Flip Winding")) {
                        const auto& sp = doc.placements[static_cast<std::size_t>(selected_placement)];
                        const auto& before = doc.submeshes[static_cast<std::size_t>(sp.submesh_index)];
                        formats::MshSubmesh after;
                        if (flip_polygons_winding(before, sel_polys_on_plc, after)) {
                            commands.execute(std::make_unique<EditSubmeshCmd>(
                                                 selected_placement, before, std::move(after),
                                                 "Flip Polygon Winding"),
                                             doc);
                            recompile_and_preview(true);
                            char fmsg[64];
                            std::snprintf(fmsg, sizeof(fmsg), "Flipped %zu polygon(s)",
                                          sel_polys_on_plc.size());
                            status_msg = fmsg;
                        }
                    }
                    ImGui::EndDisabled();
                    ImGui::SameLine();
                    ImGui::BeginDisabled(!has_valid_poly);
                    if (ImGui::SmallButton("Subdivide (1->4)")) {
                        const auto& sp = doc.placements[static_cast<std::size_t>(selected_placement)];
                        const auto& before = doc.submeshes[static_cast<std::size_t>(sp.submesh_index)];
                        formats::MshSubmesh after;
                        if (subdivide_polygon(before, selected_poly, after)) {
                            commands.execute(std::make_unique<EditSubmeshCmd>(
                                                 selected_placement, before, std::move(after),
                                                 "Subdivide Polygon"),
                                             doc);
                            recompile_and_preview(true);
                            status_msg = "Subdivided polygon into 4 triangles";
                        }
                    }
                    ImGui::EndDisabled();
                    ImGui::BeginDisabled(sel_polys_on_plc.empty());
                    if (ImGui::SmallButton("Delete Polygon")) {
                        const auto& sp = doc.placements[static_cast<std::size_t>(selected_placement)];
                        const auto& before = doc.submeshes[static_cast<std::size_t>(sp.submesh_index)];
                        formats::MshSubmesh after;
                        if (!delete_polygons_from_submesh(before, sel_polys_on_plc, after)) {
                            status_msg = "No valid polygons selected to delete";
                        } else if (sp.archetype_id <= 50 && after.polygons.empty()) {
                            status_msg =
                                "Cannot delete all polygons on drivable chunk (tag <= 50); delete placement instead";
                        } else {
                            commands.execute(std::make_unique<EditSubmeshCmd>(
                                                 selected_placement, before, std::move(after),
                                                 "Delete Polygon(s)"),
                                             doc);
                            selected_poly = -1;
                            selected_vertex = -1;
                            geo_selected_faces.clear();
                            recompile_and_preview(true);
                            char dmsg[64];
                            std::snprintf(dmsg, sizeof(dmsg), "Deleted %zu polygon(s)",
                                          sel_polys_on_plc.size());
                            status_msg = dmsg;
                        }
                    }
                    ImGui::EndDisabled();
                    ImGui::SameLine();
                    ImGui::BeginDisabled(!has_valid_vert);
                    if (ImGui::SmallButton("Weld Vertex (64u)")) {
                        const auto& sp = doc.placements[static_cast<std::size_t>(selected_placement)];
                        const auto& sm = doc.submeshes[static_cast<std::size_t>(sp.submesh_index)];
                        const auto& v = sm.vertices[static_cast<std::size_t>(selected_vertex)];
                        const std::array<f64, 3> cur_w{
                            static_cast<f64>(sp.pos_x + v.x),
                            static_cast<f64>(sp.pos_y - v.y),
                            static_cast<f64>(sp.pos_z + v.z),
                        };
                        std::array<i32, 3> target_w{};
                        if (find_nearest_mesh_vertex(doc, cur_w, 64.0, selected_placement,
                                                     target_w)) {
                            const formats::MshVertex new_v{
                                target_w[0] - sp.pos_x,
                                sp.pos_y - target_w[1],
                                target_w[2] - sp.pos_z,
                            };
                            std::vector<VertexEdit> edits{
                                {selected_placement, selected_vertex, v, new_v}};
                            commands.execute(std::make_unique<MoveVerticesCmd>(std::move(edits)),
                                             doc);
                            recompile_and_preview(true);
                            status_msg = "Welded vertex to nearest neighbor";
                        } else {
                            status_msg = "No neighbor vertex found within 64 units";
                        }
                    }
                    ImGui::EndDisabled();
                    attach_item_help(help_state, "Edit Selected Mesh",
                                     "Flip Winding reverses a triangle's normal. Subdivide splits 1 triangle into 4. Delete Polygon removes the selected face. Weld Vertex snaps the selected vertex to the nearest neighbor within 64u.",
                                     nullptr, HelpTopic::geometry_tool);
                }
                if (selected_placement >= 0 &&
                    static_cast<std::size_t>(selected_placement) < doc.placements.size()) {
                const auto& p = doc.placements[static_cast<std::size_t>(selected_placement)];
                ImGui::SeparatorText("Placement");
                ImGui::Text("Index: %d | Submesh: %d", selected_placement, p.submesh_index);
                ImGui::BeginDisabled(!cursor_3d_valid);
                if (ImGui::Button("Move to 3D Cursor")) {
                    move_selected_to_cursor();
                }
                attach_item_help(help_state, "Move to 3D Cursor",
                                 "Move the selected placement (and any .POS animation track) to the MMB 3D Crosshair with base-snapping for props.",
                                 nullptr, HelpTopic::cursor_3d);
                ImGui::EndDisabled();
                ImGui::SameLine();
                if (ImGui::Button("Snap Cursor Here")) {
                    cursor_3d = placement_world_origin(selected_placement);
                    cursor_3d_valid = true;
                }
                attach_item_help(help_state, "Snap Cursor Here",
                                 "Move the 3D Crosshair to the selected placement's origin.",
                                 nullptr, HelpTopic::cursor_3d);
                auto& mut_p = doc.placements[static_cast<std::size_t>(selected_placement)];
                int pos[3] = {mut_p.pos_x, mut_p.pos_y, mut_p.pos_z};
                bool any_meta_active = false;
                bool any_meta_deactivated = false;
                auto track_meta = [&](bool edited) {
                    if (ImGui::IsItemActivated()) {
                        insp_meta_editing = true;
                        insp_edit_plc = selected_placement;
                        insp_meta_start = mut_p;
                    }
                    if (ImGui::IsItemActive()) any_meta_active = true;
                    if (ImGui::IsItemDeactivatedAfterEdit()) any_meta_deactivated = true;
                    return edited;
                };
                if (track_meta(ImGui::DragInt3("Pos (X,Y,Z)", pos, 4.0f))) {
                    mut_p.pos_x = snap_val(pos[0], snap_step);
                    mut_p.pos_y = snap_val(pos[1], snap_step);
                    mut_p.pos_z = snap_val(pos[2], snap_step);
                }
                if (track_meta(ImGui::InputInt("Archetype Tag", &mut_p.archetype_id))) {
                    mut_p.archetype_id = std::clamp(mut_p.archetype_id, 0, 4095);
                }
                (void)track_meta(ImGui::SliderInt("Vis Region", &mut_p.vis_region, 0, 15));
                (void)track_meta(ImGui::SliderInt("Cam Height", &mut_p.cam_height, 0, 20));
                (void)track_meta(ImGui::SliderInt("HUD Sign", &mut_p.hud_sign, 0, 255));
                if (any_meta_deactivated && insp_meta_editing && insp_edit_plc == selected_placement) {
                    const EditablePlacement after = mut_p;
                    mut_p = insp_meta_start;
                    const bool pos_only =
                        (after.archetype_id == insp_meta_start.archetype_id &&
                         after.vis_region == insp_meta_start.vis_region &&
                         after.cam_height == insp_meta_start.cam_height &&
                         after.hud_sign == insp_meta_start.hud_sign);
                    if (pos_only && (after.pos_x != insp_meta_start.pos_x ||
                                     after.pos_y != insp_meta_start.pos_y ||
                                     after.pos_z != insp_meta_start.pos_z)) {
                        commands.execute(std::make_unique<MovePlacementCmd>(
                                             selected_placement, insp_meta_start.pos_x,
                                             insp_meta_start.pos_y, insp_meta_start.pos_z,
                                             after.pos_x, after.pos_y, after.pos_z),
                                         doc);
                        recompile_and_preview(true);
                    } else if (after.pos_x != insp_meta_start.pos_x ||
                               after.pos_y != insp_meta_start.pos_y ||
                               after.pos_z != insp_meta_start.pos_z ||
                               after.archetype_id != insp_meta_start.archetype_id ||
                               after.vis_region != insp_meta_start.vis_region ||
                               after.cam_height != insp_meta_start.cam_height ||
                               after.hud_sign != insp_meta_start.hud_sign) {
                        commands.execute(std::make_unique<SetPlacementMetaCmd>(
                                             selected_placement, insp_meta_start, after),
                                         doc);
                        recompile_and_preview(true);
                    }
                    insp_meta_editing = false;
                } else if (!any_meta_active && insp_meta_editing &&
                           insp_edit_plc == selected_placement) {
                    insp_meta_editing = false;
                }
                const char* snap_names[] = {"Off", "16", "64", "128", "256"};
                int snap_idx = snap_step == 16 ? 1 : snap_step == 64 ? 2 : snap_step == 128 ? 3 : snap_step == 256 ? 4 : 0;
                if (ImGui::Combo("Grid Snap", &snap_idx, snap_names, 5)) {
                    constexpr int vals[] = {0, 16, 64, 128, 256};
                    snap_step = vals[snap_idx];
                }
                attach_item_help(help_state, "Grid Snap",
                                 "Snap Move gizmo drags and 3D Cursor placements to multiples of this unit step.",
                                 nullptr, HelpTopic::move_tool);
                const char* ang_names[] = {"Off", "5 deg", "15 deg", "45 deg", "90 deg"};
                int ang_idx = angle_snap_deg == 5 ? 1 : angle_snap_deg == 15 ? 2 : angle_snap_deg == 45 ? 3 : angle_snap_deg == 90 ? 4 : 0;
                if (ImGui::Combo("Angle Snap", &ang_idx, ang_names, 5)) {
                    constexpr int avals[] = {0, 5, 15, 45, 90};
                    angle_snap_deg = avals[ang_idx];
                }
                attach_item_help(help_state, "Angle Snap",
                                 "Snap Rotate gizmo drags to multiples of this angle (holding Shift always snaps to 15 deg).",
                                 nullptr, HelpTopic::move_tool);

                // Selected Polygon / Material Painter
                auto sample_brush_from_polygon = [&](const formats::MshPolygon& poly) {
                    paint_mat = poly.header >> 16;
                    paint_opcode = poly.opcode();
                    paint_tex_page = static_cast<i32>(poly.page_offset / 65536u);
                    const f32 su0 = std::clamp(
                        std::min({poly.tu0, poly.tu1, poly.tu2}) / 256.0f, 0.0f, 255.0f);
                    const f32 sv0 = std::clamp(
                        std::min({poly.tv0, poly.tv1, poly.tv2}) / 256.0f, 0.0f, 255.0f);
                    const f32 su1 = std::clamp(
                        std::max({poly.tu0, poly.tu1, poly.tu2}) / 256.0f, su0 + 4.0f, 256.0f);
                    const f32 sv1 = std::clamp(
                        std::max({poly.tv0, poly.tv1, poly.tv2}) / 256.0f, sv0 + 4.0f, 256.0f);
                    paint_uv_rect[0] = su0;
                    paint_uv_rect[1] = sv0;
                    paint_uv_rect[2] = su1;
                    paint_uv_rect[3] = sv1;
                    paint_uv_mode = 4;
                };

                if (selected_poly >= 0 && p.submesh_index >= 0 &&
                    static_cast<std::size_t>(p.submesh_index) < doc.submeshes.size()) {
                    const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
                    if (static_cast<std::size_t>(selected_poly) < sm.polygons.size()) {
                        const auto& poly = sm.polygons[static_cast<std::size_t>(selected_poly)];
                        ImGui::SeparatorText("Selected Polygon");
                        const u32 ppage = poly.page_offset / 65536u;
                        const GLuint ptid = tex_cache.texture_for_page(ppage);
                        if (ptid) {
                            const f32 pu0 = std::clamp(
                                std::min({poly.tu0, poly.tu1, poly.tu2}) / 256.0f, 0.0f, 255.0f);
                            const f32 pv0 = std::clamp(
                                std::min({poly.tv0, poly.tv1, poly.tv2}) / 256.0f, 0.0f, 255.0f);
                            const f32 pu1 = std::clamp(
                                std::max({poly.tu0, poly.tu1, poly.tu2}) / 256.0f, pu0 + 4.0f,
                                256.0f);
                            const f32 pv1 = std::clamp(
                                std::max({poly.tv0, poly.tv1, poly.tv2}) / 256.0f, pv0 + 4.0f,
                                256.0f);
                            ImGui::Image(static_cast<ImTextureID>(static_cast<std::uintptr_t>(ptid)),
                                         ImVec2(48.0f, 48.0f),
                                         ImVec2(pu0 / 256.0f, pv0 / 256.0f),
                                         ImVec2(pu1 / 256.0f, pv1 / 256.0f));
                            ImGui::SameLine();
                        }
                        ImGui::BeginGroup();
                        const u32 pmat = poly.header >> 16;
                        const u8 pop = poly.opcode();
                        ImGui::Text("Poly #%d | Mat %u (%s)", selected_poly, pmat,
                                    material_short_label(pmat));
                        ImGui::Text("Op 0x%02X (%s) | Page %u", pop, opcode_short_label(pop),
                                    ppage);
                        if (ImGui::SmallButton("Pick Brush from Poly")) {
                            sample_brush_from_polygon(poly);
                        }
                        attach_item_help(help_state, "Sample Brush from Polygon",
                                         "Copy this polygon's Material, Opcode, Texture Page, and exact UV sub-texture into the Material Painter.",
                                         nullptr, HelpTopic::material_paint);
                        ImGui::EndGroup();
                    }
                }
                ImGui::SeparatorText("Material Painter");
                int mat_sel = 0;
                for (int mi = 0; mi < static_cast<int>(std::size(kMaterialIds)); ++mi) {
                    if (kMaterialIds[mi] == paint_mat) mat_sel = mi;
                }
                if (ImGui::Combo("Material", &mat_sel, kMaterialNames,
                                 static_cast<int>(std::size(kMaterialNames)))) {
                    paint_mat = kMaterialIds[mat_sel];
                }
                attach_item_help(help_state, "Surface Material",
                                 "Physics grip class painted onto clicked triangles (0..29 drivable, 40+ off-road, 80 solid wall).",
                                 nullptr, HelpTopic::material_paint);
                int op_sel = 0;
                for (int oi = 0; oi < static_cast<int>(std::size(kOpcodeIds)); ++oi) {
                    if (kOpcodeIds[oi] == paint_opcode) op_sel = oi;
                }
                if (ImGui::Combo("Opcode", &op_sel, kOpcodeNames,
                                 static_cast<int>(std::size(kOpcodeNames)))) {
                    paint_opcode = kOpcodeIds[op_sel];
                }
                attach_item_help(help_state, "Polygon Render Opcode",
                                 "How the renderer draws this triangle: Opaque (0x11), Cutout alpha-key 0 (0x12), Translucent .SHD blend (0x13), or Priority Decal variants (0x15/0x16/0x17) drawn on top of roads.",
                                 nullptr, HelpTopic::material_paint);
                ImGui::SliderInt("Tex Page", &paint_tex_page, 0,
                                 std::max(0, static_cast<int>(tex_cache.page_count()) - 1));
                const char* grid_btns[] = {"Keep", "1x1", "2x2", "4x4"};
                ImGui::TextDisabled("Grid:");
                for (int gm = 0; gm < 4; ++gm) {
                    ImGui::SameLine();
                    const bool active = (paint_uv_mode == gm);
                    if (active) {
                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.55f, 0.78f, 1.0f));
                    }
                    if (ImGui::SmallButton(grid_btns[gm])) {
                        paint_uv_mode = gm;
                        if (gm == 1) {
                            paint_uv_rect[0] = 0.0f;
                            paint_uv_rect[1] = 0.0f;
                            paint_uv_rect[2] = 256.0f;
                            paint_uv_rect[3] = 256.0f;
                        } else if (gm == 2) {
                            const f32 cx = std::floor(paint_uv_rect[0] / 128.0f) * 128.0f;
                            const f32 cy = std::floor(paint_uv_rect[1] / 128.0f) * 128.0f;
                            paint_uv_rect[0] = std::clamp(cx, 0.0f, 128.0f);
                            paint_uv_rect[1] = std::clamp(cy, 0.0f, 128.0f);
                            paint_uv_rect[2] = paint_uv_rect[0] + 128.0f;
                            paint_uv_rect[3] = paint_uv_rect[1] + 128.0f;
                        } else if (gm == 3) {
                            const f32 cx = std::floor(paint_uv_rect[0] / 64.0f) * 64.0f;
                            const f32 cy = std::floor(paint_uv_rect[1] / 64.0f) * 64.0f;
                            paint_uv_rect[0] = std::clamp(cx, 0.0f, 192.0f);
                            paint_uv_rect[1] = std::clamp(cy, 0.0f, 192.0f);
                            paint_uv_rect[2] = paint_uv_rect[0] + 64.0f;
                            paint_uv_rect[3] = paint_uv_rect[1] + 64.0f;
                        }
                    }
                    if (active) ImGui::PopStyleColor();
                    attach_item_help(help_state, "Sub-Texture Tile Grid",
                                     "Keep: preserve triangle UVs. 1x1: full page. 2x2: 128x128 tiles. 4x4: 64x64 retail atlas tiles.",
                                     nullptr, HelpTopic::material_paint);
                }
                if (paint_uv_mode == 4) {
                    ImGui::SameLine();
                    ImGui::TextColored(ImVec4(0.45f, 0.92f, 1.0f, 1.0f), "[Sampled]");
                }

                const GLuint paint_tid = tex_cache.texture_for_page(
                    static_cast<std::size_t>(std::max(0, paint_tex_page)));
                if (paint_tid) {
                    const ImTextureID pt_id =
                        static_cast<ImTextureID>(static_cast<std::uintptr_t>(paint_tid));
                    constexpr float kAtlasSz = 144.0f;
                    const ImVec2 atlas_pos = ImGui::GetCursorScreenPos();
                    ImGui::Image(pt_id, ImVec2(kAtlasSz, kAtlasSz));
                    const ImVec2 atlas_max(atlas_pos.x + kAtlasSz, atlas_pos.y + kAtlasSz);
                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    if (paint_uv_mode == 2 || paint_uv_mode == 3) {
                        const int divs = (paint_uv_mode == 3) ? 4 : 2;
                        for (int g = 1; g < divs; ++g) {
                            const float off = kAtlasSz * (static_cast<float>(g) / divs);
                            dl->AddLine(ImVec2(atlas_pos.x + off, atlas_pos.y),
                                        ImVec2(atlas_pos.x + off, atlas_max.y),
                                        IM_COL32(255, 255, 255, 110), 1.0f);
                            dl->AddLine(ImVec2(atlas_pos.x, atlas_pos.y + off),
                                        ImVec2(atlas_max.x, atlas_pos.y + off),
                                        IM_COL32(255, 255, 255, 110), 1.0f);
                        }
                    }
                    if (paint_uv_mode != 0) {
                        const ImVec2 rmin(atlas_pos.x + (paint_uv_rect[0] / 256.0f) * kAtlasSz,
                                          atlas_pos.y + (paint_uv_rect[1] / 256.0f) * kAtlasSz);
                        const ImVec2 rmax(atlas_pos.x + (paint_uv_rect[2] / 256.0f) * kAtlasSz,
                                          atlas_pos.y + (paint_uv_rect[3] / 256.0f) * kAtlasSz);
                        dl->AddRect(rmin, rmax, IM_COL32(255, 225, 50, 255), 0.0f, 0, 2.5f);
                    } else {
                        dl->AddRect(atlas_pos, atlas_max, IM_COL32(160, 200, 255, 180), 0.0f, 0, 1.5f);
                    }
                    if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                        const ImVec2 mp = ImGui::GetIO().MousePos;
                        const float tx = std::clamp((mp.x - atlas_pos.x) / kAtlasSz * 256.0f,
                                                    0.0f, 255.0f);
                        const float ty = std::clamp((mp.y - atlas_pos.y) / kAtlasSz * 256.0f,
                                                    0.0f, 255.0f);
                        if (paint_uv_mode == 2) {
                            const float sx = std::floor(tx / 128.0f) * 128.0f;
                            const float sy = std::floor(ty / 128.0f) * 128.0f;
                            paint_uv_rect[0] = sx;
                            paint_uv_rect[1] = sy;
                            paint_uv_rect[2] = sx + 128.0f;
                            paint_uv_rect[3] = sy + 128.0f;
                        } else if (paint_uv_mode == 1) {
                            paint_uv_rect[0] = 0.0f;
                            paint_uv_rect[1] = 0.0f;
                            paint_uv_rect[2] = 256.0f;
                            paint_uv_rect[3] = 256.0f;
                        } else {
                            paint_uv_mode = 3;
                            const float sx = std::floor(tx / 64.0f) * 64.0f;
                            const float sy = std::floor(ty / 64.0f) * 64.0f;
                            paint_uv_rect[0] = sx;
                            paint_uv_rect[1] = sy;
                            paint_uv_rect[2] = sx + 64.0f;
                            paint_uv_rect[3] = sy + 64.0f;
                        }
                    }
                    attach_item_help(help_state, "Texture Page Atlas",
                                     "Click any tile on this 256x256 texture page to choose the exact sub-texture to paint.",
                                     nullptr, HelpTopic::material_paint);

                    ImGui::SameLine();
                    ImGui::BeginGroup();
                    ImGui::TextColored(ImVec4(1.0f, 0.88f, 0.42f, 1.0f), "Brush");
                    const f32 bu0 = (paint_uv_mode == 0 ? 0.0f : paint_uv_rect[0]) / 256.0f;
                    const f32 bv0 = (paint_uv_mode == 0 ? 0.0f : paint_uv_rect[1]) / 256.0f;
                    const f32 bu1 = (paint_uv_mode == 0 ? 256.0f : paint_uv_rect[2]) / 256.0f;
                    const f32 bv1 = (paint_uv_mode == 0 ? 256.0f : paint_uv_rect[3]) / 256.0f;
                    const ImVec2 bpos = ImGui::GetCursorScreenPos();
                    ImGui::Image(pt_id, ImVec2(76.0f, 76.0f), ImVec2(bu0, bv0), ImVec2(bu1, bv1));
                    dl->AddRect(bpos, ImVec2(bpos.x + 76.0f, bpos.y + 76.0f),
                                IM_COL32(255, 225, 50, 220), 0.0f, 0, 1.5f);
                    attach_item_help(help_state, "Selected Paint Brush Texture",
                                     "Zoomed preview of the exact sub-texture that will be painted when you left-click triangles in Paint mode.",
                                     nullptr, HelpTopic::material_paint);
                    ImGui::Text("Page #%d", paint_tex_page);
                    if (paint_uv_mode == 0) {
                        ImGui::TextDisabled("Keep UVs");
                    } else {
                        ImGui::TextDisabled("U:%d..%d\nV:%d..%d",
                                            static_cast<int>(paint_uv_rect[0]),
                                            static_cast<int>(paint_uv_rect[2]),
                                            static_cast<int>(paint_uv_rect[1]),
                                            static_cast<int>(paint_uv_rect[3]));
                    }
                    ImGui::EndGroup();
                }

                // Vertex Sculpt
                if (selected_vertex >= 0 && p.submesh_index >= 0 &&
                    static_cast<std::size_t>(p.submesh_index) < doc.submeshes.size()) {
                    const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
                    if (static_cast<std::size_t>(selected_vertex) < sm.vertices.size()) {
                        const auto& v = sm.vertices[static_cast<std::size_t>(selected_vertex)];
                        ImGui::SeparatorText("Selected Vertex");
                        ImGui::Text("Vert #%d | Local (%d, %d, %d)", selected_vertex, v.x, v.y, v.z);
                        ImGui::InputInt("Sculpt Step", &sculpt_delta_y);
                        if (ImGui::Button("Raise (+Y)")) {
                            auto edits = build_seam_locked_vertex_edits(
                                doc, selected_placement, selected_vertex, 0, -sculpt_delta_y, 0,
                                seam_lock);
                            commands.execute(std::make_unique<MoveVerticesCmd>(std::move(edits)),
                                             doc);
                            recompile_and_preview(true);
                        }
                        attach_item_help(help_state, "Raise Vertex (+Y)",
                                         "Raise the selected vertex (and SeamLock neighbors within 16u) by Sculpt Step.",
                                         nullptr, HelpTopic::vertex_sculpt);
                        ImGui::SameLine();
                        if (ImGui::Button("Lower (-Y)")) {
                            auto edits = build_seam_locked_vertex_edits(
                                doc, selected_placement, selected_vertex, 0, sculpt_delta_y, 0,
                                seam_lock);
                            commands.execute(std::make_unique<MoveVerticesCmd>(std::move(edits)),
                                             doc);
                            recompile_and_preview(true);
                        }
                        attach_item_help(help_state, "Lower Vertex (-Y)",
                                         "Lower the selected vertex (and SeamLock neighbors within 16u) by Sculpt Step.",
                                         nullptr, HelpTopic::vertex_sculpt);
                        ImGui::BeginDisabled(!cursor_3d_valid);
                        if (ImGui::Button("Move Vertex to 3D Cursor")) {
                            const f64 wx = static_cast<f64>(p.pos_x) + kWorldOffset + v.x;
                            const f64 wy = static_cast<f64>(p.pos_y) - v.y;
                            const f64 wz = static_cast<f64>(p.pos_z) + kWorldOffset + v.z;
                            const i32 dvx = static_cast<i32>(std::llround(cursor_3d[0] - wx));
                            const i32 dvy = static_cast<i32>(std::llround(wy - cursor_3d[1]));
                            const i32 dvz = static_cast<i32>(std::llround(cursor_3d[2] - wz));
                            auto edits = build_seam_locked_vertex_edits(
                                doc, selected_placement, selected_vertex, dvx, dvy, dvz,
                                seam_lock);
                            commands.execute(std::make_unique<MoveVerticesCmd>(std::move(edits)),
                                             doc);
                            recompile_and_preview(true);
                        }
                        attach_item_help(help_state, "Move Vertex to 3D Cursor",
                                         "Pull the selected vertex (and SeamLock neighbors) directly to the MMB 3D Crosshair.",
                                         nullptr, HelpTopic::vertex_sculpt);
                        ImGui::EndDisabled();
                    }
                }

                // .TRI AI Spline Editor
                if (static_cast<std::size_t>(selected_placement) < doc.tri_chunks.size()) {
                    ImGui::SeparatorText(".TRI AI Spline Chunk");
                    auto& tri = doc.tri_chunks[static_cast<std::size_t>(selected_placement)];
                    int tag = tri.tag, r0 = tri.rail0_vertex, r1 = tri.rail1_vertex, sp = tri.split;
                    bool tri_active = false;
                    bool tri_deact = false;
                    auto track_tri = [&](bool edited) {
                        if (ImGui::IsItemActivated()) {
                            insp_tri_editing = true;
                            insp_edit_plc = selected_placement;
                            insp_tri_start = tri;
                        }
                        if (ImGui::IsItemActive()) tri_active = true;
                        if (ImGui::IsItemDeactivatedAfterEdit()) tri_deact = true;
                        return edited;
                    };
                    if (track_tri(ImGui::InputInt("AI Tag", &tag))) {
                        tri.tag = static_cast<u8>(std::clamp(tag, 0, 255));
                    }
                    if (track_tri(ImGui::InputInt("Rail0 Vertex", &r0))) {
                        tri.rail0_vertex = static_cast<i16>(std::max(0, r0));
                    }
                    if (track_tri(ImGui::InputInt("Rail1 Vertex", &r1))) {
                        tri.rail1_vertex = static_cast<i16>(std::max(0, r1));
                    }
                    if (track_tri(ImGui::SliderInt("Split", &sp, 0, 2))) {
                        tri.split = static_cast<i8>(std::clamp(sp, 0, 2));
                    }
                    if (tri_deact && insp_tri_editing && insp_edit_plc == selected_placement) {
                        const auto after = tri;
                        tri = insp_tri_start;
                        commands.execute(
                            std::make_unique<EditTriChunkCmd>(selected_placement, insp_tri_start,
                                                              after),
                            doc);
                        recompile_and_preview(true);
                        insp_tri_editing = false;
                    } else if (!tri_active && insp_tri_editing &&
                               insp_edit_plc == selected_placement) {
                        insp_tri_editing = false;
                    }
                }

                // .POS Animation Editor
                ImGui::SeparatorText(".POS Keyframe Track");
                const formats::MshSubmesh* pos_sm =
                    (p.submesh_index >= 0 &&
                     static_cast<std::size_t>(p.submesh_index) < doc.submeshes.size())
                        ? &doc.submeshes[static_cast<std::size_t>(p.submesh_index)]
                        : nullptr;
                if (auto* tr = doc.find_pos_track(selected_placement)) {
                    if (!tr->frames.empty()) {
                        pos_frame_cursor = std::clamp(pos_frame_cursor, 0,
                                                      static_cast<i32>(tr->frames.size()) - 1);
                        ImGui::SliderInt("Frame", &pos_frame_cursor, 0,
                                         static_cast<int>(tr->frames.size()) - 1);
                        auto& kf = tr->frames[static_cast<std::size_t>(pos_frame_cursor)];
                        int kpos[3] = {kf.pos_x, kf.pos_y, kf.pos_z};
                        const bool kf_edited = ImGui::DragInt3("KF Pos", kpos, 4.0f);
                        if (ImGui::IsItemActivated()) {
                            insp_pos_editing = true;
                            insp_edit_plc = selected_placement;
                            insp_pos_start = *tr;
                        }
                        if (kf_edited) {
                            kf.pos_x = kpos[0];
                            kf.pos_y = kpos[1];
                            kf.pos_z = kpos[2];
                        }
                        if (ImGui::IsItemDeactivatedAfterEdit() && insp_pos_editing &&
                            insp_edit_plc == selected_placement) {
                            const auto after = *tr;
                            *tr = insp_pos_start;
                            commands.execute(std::make_unique<EditPosTrackCmd>(
                                                 selected_placement, true, insp_pos_start, true,
                                                 after),
                                             doc);
                            recompile_and_preview(true);
                            insp_pos_editing = false;
                        } else if (!ImGui::IsItemActive() && insp_pos_editing &&
                                   insp_edit_plc == selected_placement) {
                            insp_pos_editing = false;
                        }
                        ImGui::BeginDisabled(!cursor_3d_valid);
                        if (ImGui::Button("Move Frame to 3D Cursor")) {
                            const auto target = placement_pos_for_cursor(p, pos_sm);
                            auto before = *tr;
                            auto after = *tr;
                            after.frames[static_cast<std::size_t>(pos_frame_cursor)].pos_x =
                                target[0];
                            after.frames[static_cast<std::size_t>(pos_frame_cursor)].pos_y =
                                target[1];
                            after.frames[static_cast<std::size_t>(pos_frame_cursor)].pos_z =
                                target[2];
                            commands.execute(std::make_unique<EditPosTrackCmd>(
                                                 selected_placement, true, before, true, after),
                                             doc);
                            overlay_opts.show_pos_paths = true;
                            recompile_and_preview(true);
                        }
                        attach_item_help(help_state, "Move .POS Frame to 3D Cursor",
                                         "Set the selected keyframe's position to the MMB 3D Crosshair.",
                                         nullptr, HelpTopic::pos_anim);
                        ImGui::SameLine();
                        if (ImGui::Button("Add Keyframe at 3D Cursor")) {
                            const auto target = placement_pos_for_cursor(p, pos_sm);
                            auto before = *tr;
                            auto after = *tr;
                            formats::PosKeyframe nk =
                                after.frames[static_cast<std::size_t>(pos_frame_cursor)];
                            nk.pos_x = target[0];
                            nk.pos_y = target[1];
                            nk.pos_z = target[2];
                            after.frames.push_back(nk);
                            after.frame_count = static_cast<i32>(after.frames.size());
                            pos_frame_cursor = static_cast<i32>(after.frames.size()) - 1;
                            commands.execute(std::make_unique<EditPosTrackCmd>(
                                                 selected_placement, true, before, true, after),
                                             doc);
                            overlay_opts.show_pos_paths = true;
                            recompile_and_preview(true);
                        }
                        attach_item_help(help_state, "Add .POS Keyframe at 3D Cursor",
                                         "Append a new keyframe at the MMB 3D Crosshair position.",
                                         nullptr, HelpTopic::pos_anim);
                        ImGui::EndDisabled();
                        if (tr->frames.size() > 1 && ImGui::Button("Delete Frame")) {
                            auto before = *tr;
                            auto after = *tr;
                            after.frames.erase(after.frames.begin() + pos_frame_cursor);
                            after.frame_count = static_cast<i32>(after.frames.size());
                            pos_frame_cursor = std::clamp(
                                pos_frame_cursor, 0, static_cast<i32>(after.frames.size()) - 1);
                            commands.execute(std::make_unique<EditPosTrackCmd>(
                                                 selected_placement, true, before, true, after),
                                             doc);
                            recompile_and_preview(true);
                        }
                        attach_item_help(help_state, "Delete .POS Frame",
                                         "Remove the selected keyframe from this .POS animation track.",
                                         nullptr, HelpTopic::pos_anim);
                    }
                } else {
                    ImGui::TextDisabled("No .POS animation on this placement.");
                    ImGui::BeginDisabled(!cursor_3d_valid);
                    if (ImGui::Button("Create .POS Track (Here -> 3D Cursor)")) {
                        const auto target = placement_pos_for_cursor(p, pos_sm);
                        formats::PosTrack created{};
                        created.object_index = static_cast<u32>(selected_placement);
                        created.frame_count = 2;
                        created.current_frame = 0;
                        created.frames.push_back({p.pos_x, p.pos_y, p.pos_z, 0, 0, 0});
                        created.frames.push_back({target[0], target[1], target[2], 0, 0, 0});
                        commands.execute(std::make_unique<EditPosTrackCmd>(
                                             selected_placement, false, formats::PosTrack{}, true,
                                             created),
                                         doc);
                        pos_frame_cursor = 1;
                        overlay_opts.show_pos_paths = true;
                        recompile_and_preview(true);
                    }
                    attach_item_help(help_state, "Create .POS Track",
                                     "Start a new 2-keyframe .POS animation from this placement's position to the 3D Crosshair.",
                                     nullptr, HelpTopic::pos_anim);
                    ImGui::EndDisabled();
                }
                } else if (active_tool != EditTool::geometry) {
                    ImGui::TextDisabled("Select a placement in the viewport or Outliner.");
                }
            }
            ImGui::End();
        }

        // Textures & Prop Palette Window
        if (show_palette) {
            ImGui::Begin("Textures & Props", &show_palette);
            if (ImGui::BeginTabBar("PaletteTabs")) {
                if (ImGui::BeginTabItem("Texture Pages")) {
                    for (std::size_t i = 0; i < tex_cache.page_count(); ++i) {
                        const GLuint tid = tex_cache.texture_for_page(i);
                        if (!tid) continue;
                        ImGui::PushID(static_cast<int>(i));
                        const bool is_active = (static_cast<int>(i) == paint_tex_page);
                        if (is_active) {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.95f, 0.78f, 0.18f, 1.0f));
                        }
                        if (ImGui::ImageButton("tex", static_cast<ImTextureID>(static_cast<std::uintptr_t>(tid)),
                                               ImVec2(96, 96))) {
                            paint_tex_page = static_cast<int>(i);
                        }
                        if (is_active) ImGui::PopStyleColor();
                        attach_item_help(help_state, "Select Texture Page",
                                         "Set this 256x256 texture page as the active Material Painter atlas (then click a sub-texture tile in Inspector).",
                                         nullptr, HelpTopic::material_paint);
                        if ((i % 2) == 0) ImGui::SameLine();
                        ImGui::PopID();
                    }
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("Prop Palette")) {
                    if (cursor_3d_valid) {
                        ImGui::Text("Cursor: (%d, %d, %d)",
                                    static_cast<i32>(std::llround(cursor_3d[0] - kWorldOffset)),
                                    static_cast<i32>(std::llround(cursor_3d[1])),
                                    static_cast<i32>(std::llround(cursor_3d[2] - kWorldOffset)));
                        ImGui::SameLine();
                        if (ImGui::SmallButton("Focus")) {
                            camera.focus_on(cursor_3d[0], cursor_3d[1], cursor_3d[2], 700.0);
                        }
                        attach_item_help(help_state, "Focus on 3D Cursor",
                                         "Fly the viewport camera to the current 3D Crosshair position.",
                                         nullptr, HelpTopic::cursor_3d);
                    } else {
                        ImGui::TextDisabled("MMB click viewport to place 3D cursor");
                    }
                    ImGui::TextDisabled("MMB click: move 3D cursor | Click prop: spawn at cursor");

                    const char* cat_names[] = {"All", "Obst", "Scen", "Haz", "Emit"};
                    for (int c = 0; c < 5; ++c) {
                        if (c > 0) ImGui::SameLine();
                        const bool active = (prop_cat_filter == c);
                        if (active) {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.78f, 0.28f, 0.16f, 1.0f));
                        }
                        if (ImGui::SmallButton(cat_names[c])) prop_cat_filter = c;
                        if (active) ImGui::PopStyleColor();
                        attach_item_help(help_state, "Prop Category Filter",
                                         "Filter the Prop Palette by archetype class (Obstacles, Scenery, Hazards, Emitters/Audio).",
                                         nullptr, HelpTopic::prop_palette);
                    }
                    ImGui::SetNextItemWidth(-1.0f);
                    ImGui::InputTextWithHint("##prop_search", "Filter props (tag/name)...",
                                             prop_filter_buf.data(), prop_filter_buf.size());
                    const std::string_view pq(prop_filter_buf.data());

                    const float avail_w = ImGui::GetContentRegionAvail().x;
                    const int cols = std::max(2, static_cast<int>(avail_w / 96.0f));
                    if (ImGui::BeginTable("PropCardGrid", cols, ImGuiTableFlags_ScrollY)) {
                        int col_idx = 0;
                        for (std::size_t idx = 0; idx < prop_previews.items().size(); ++idx) {
                            const auto& item = prop_previews.items()[idx];
                            if (prop_cat_filter == 1 && item.category != PropCategory::obstacle) continue;
                            if (prop_cat_filter == 2 && item.category != PropCategory::scenery &&
                                item.category != PropCategory::anim_surface) continue;
                            if (prop_cat_filter == 3 && item.category != PropCategory::hazard) continue;
                            if (prop_cat_filter == 4 && item.category != PropCategory::emitter &&
                                item.category != PropCategory::sound) continue;
                            if (!pq.empty() && !icontains(item.detail_label, pq)) continue;

                            if (col_idx == 0) ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(col_idx);
                            ImGui::PushID(static_cast<int>(idx));

                            const ImTextureID tid = static_cast<ImTextureID>(
                                static_cast<std::uintptr_t>(item.texture));
                            if (ImGui::ImageButton("prop", tid, ImVec2(72.0f, 72.0f))) {
                                const auto& pr = theme_props_doc.placements[static_cast<std::size_t>(
                                    item.representative_plc_index)];
                                EditablePlacement np = pr;
                                if (cursor_3d_valid) {
                                    np.pos_x = snap_val(
                                        static_cast<i32>(std::llround(cursor_3d[0] - kWorldOffset)),
                                        snap_step);
                                    np.pos_z = snap_val(
                                        static_cast<i32>(std::llround(cursor_3d[2] - kWorldOffset)),
                                        snap_step);
                                    np.pos_y = static_cast<i32>(std::llround(cursor_3d[1])) +
                                               item.max_local_y;
                                } else {
                                    np.pos_x = static_cast<i32>(camera.position[0] - kWorldOffset);
                                    np.pos_y = static_cast<i32>(camera.position[1] - 200.0);
                                    np.pos_z = static_cast<i32>(camera.position[2] - kWorldOffset);
                                }
                                if (spline_mode_active) {
                                    SplinePropPlacement sp{};
                                    sp.source_submesh_index = item.submesh_index;
                                    sp.archetype_id = item.archetype_id;
                                    sp.pos = {static_cast<f64>(np.pos_x),
                                              static_cast<f64>(np.pos_y),
                                              static_cast<f64>(np.pos_z)};
                                    spline_proj.props.push_back(std::move(sp));
                                    std::string err;
                                    CompiledTrackBundle b;
                                    TrackStats cs;
                                    if (compile_spline_project(spline_proj, doc, b, cs,
                                                               &theme_props_doc, &err)) {
                                        last_bundle = std::move(b);
                                        has_compiled_bundle = true;
                                        rebuild_session_from_bundle(
                                            &last_bundle, doc.manifest.base_track, false, true);
                                    } else {
                                        status_msg = "Spline prop error: " + err;
                                    }
                                } else {
                                    const i32 sm_idx = static_cast<i32>(doc.submeshes.size());
                                    doc.submeshes.push_back(
                                        theme_props_doc.submeshes[static_cast<std::size_t>(
                                            item.submesh_index)]);
                                    np.submesh_index = sm_idx;
                                    auto cmd = std::make_unique<AddPlacementCmd>(np);
                                    auto* raw = cmd.get();
                                    commands.execute(std::move(cmd), doc);
                                    selected_placement = raw->inserted_index();
                                    recompile_and_preview(true);
                                }
                            }
                            if (ImGui::IsItemClicked(ImGuiMouseButton_Middle)) {
                                help_state.inspect(HelpTopic::prop_palette);
                            }
                            if (ImGui::IsItemHovered()) {
                                ImGui::SetTooltip(
                                    "%s\nInstances in theme: %d\nLeft-click: place at 3D Cursor\nMiddle-click: open Prop Palette guide",
                                    item.detail_label.c_str(), item.instance_count);
                            }
                            ImGui::TextWrapped("%s (%d)%s", item.short_label.c_str(),
                                               item.archetype_id,
                                               item.instance_count > 1
                                                   ? (" x" + std::to_string(item.instance_count)).c_str()
                                                   : "");
                            ImGui::PopID();
                            col_idx = (col_idx + 1) % cols;
                        }
                        ImGui::EndTable();
                    }
                    ImGui::EndTabItem();
                }
                ImGui::EndTabBar();
            }
            ImGui::End();
        }

        // Validation & Diagnostics Window
        if (show_diagnostics) {
            ImGui::Begin("Validation & Diagnostics", &show_diagnostics);
            ImGui::Text("Track %d: %s | .PLC: %zu | Spatial Remaining: %zu/1500",
                        stats.track_index, stats.name.c_str(), stats.plc_objects,
                        stats.remaining_spatial_slots);
            ImGui::Text("XZ: [%d..%d] x [%d..%d] | Drivable Y: [%d..%d] | Seam gaps: %zu",
                        stats.min_x, stats.max_x, stats.min_z, stats.max_z, stats.min_drivable_y,
                        stats.max_drivable_y, stats.seam_gap_count);
            ImGui::Separator();
            if (stats.warnings.empty()) {
                ImGui::TextColored(ImVec4(0.35f, 0.90f, 0.45f, 1.0f),
                                   "No validation issues detected.");
            } else {
                for (std::size_t i = 0; i < stats.warnings.size(); ++i) {
                    const auto& w = stats.warnings[i];
                    const ImVec4 col = (w.severity == WarningSeverity::error)
                                           ? ImVec4(1.0f, 0.35f, 0.35f, 1.0f)
                                       : (w.severity == WarningSeverity::warning)
                                           ? ImVec4(1.0f, 0.78f, 0.28f, 1.0f)
                                           : ImVec4(0.55f, 0.80f, 1.0f, 1.0f);
                    ImGui::TextColored(col, "%s", w.message.c_str());
                }
            }
            ImGui::End();
        }

        if (open_save_as_modal) {
            ImGui::OpenPopup("Save Overlay As");
            open_save_as_modal = false;
        }
        if (ImGui::BeginPopupModal("Save Overlay As", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextDisabled("Save a separate customization version under <profile>/tracks/<id>/");
            ImGui::InputText("Save ID", save_as_id_buf.data(), save_as_id_buf.size());
            const std::string sanitized = sanitize_track_id(save_as_id_buf.data());
            ImGui::TextDisabled("Folder: tracks/%s/", sanitized.c_str());
            ImGui::InputText("Display Name", save_as_name_buf.data(), save_as_name_buf.size());
            ImGui::Checkbox("Set as Active Enhanced Override", &save_as_activate);
            ImGui::Separator();
            if (ImGui::Button("Save")) {
                doc.manifest.id = sanitized;
                doc.manifest.display_name =
                    save_as_name_buf[0] ? std::string(save_as_name_buf.data()) : sanitized;
                if (spline_mode_active) {
                    doc.manifest.source = "spline_project";
                    spline_proj.id = doc.manifest.id;
                    spline_proj.display_name = doc.manifest.display_name;
                } else if (doc.manifest.id == fixed_standard_track_id(doc.manifest.base_track)) {
                    doc.manifest.source = "standard_fixed";
                } else {
                    doc.manifest.source = "retail_override";
                }
                save_current_overlay();
                if (save_as_activate) {
                    set_enhanced_track_override(doc.manifest.base_track, doc.manifest.id);
                }
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        if (open_remove_custom_modal) {
            ImGui::OpenPopup("Remove Standard Track Customizations");
            open_remove_custom_modal = false;
        }
        if (ImGui::BeginPopupModal("Remove Standard Track Customizations", nullptr,
                                   ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextWrapped(
                "Choose which saved standard track customizations to remove from <profile>/tracks/:");
            ImGui::BulletText("Extra Customizations: removes [CUS] retail_override saves (keeps your Fixed versions and Splines).");
            ImGui::BulletText("All Standard (incl. Fixed): removes both [CUS] and [FIX] saves and resets all 7 Enhanced slots to Retail.");
            ImGui::BulletText("Remove ALL: deletes every saved overlay including Splines.");
            ImGui::Separator();
            if (ImGui::Button("Remove Extra (Keep Fixed)")) {
                std::vector<std::string> removed_ids;
                std::string derr;
                const std::size_t removed = delete_track_overlays_by_source(
                    opts.profile_dir, "retail_override", &removed_ids, &derr);
                clear_enhanced_track_overrides(false, removed_ids);
                refresh_saved_overlays();
                if (doc.manifest.source == "retail_override") load_retail_track(active_track);
                status_msg = "Removed " + std::to_string(removed) +
                             " extra customization(s) (Fixed Standard Tracks kept)";
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Remove All Standard (incl. Fixed)")) {
                std::vector<std::string> removed_a, removed_b;
                std::string derr;
                const std::size_t r1 = delete_track_overlays_by_source(
                    opts.profile_dir, "retail_override", &removed_a, &derr);
                const std::size_t r2 = delete_track_overlays_by_source(
                    opts.profile_dir, "standard_fixed", &removed_b, &derr);
                clear_enhanced_track_overrides(true, {});
                refresh_saved_overlays();
                if (!spline_mode_active) load_retail_track(active_track);
                status_msg = "Removed " + std::to_string(r1 + r2) +
                             " standard customization(s) (incl. Fixed) and reset overrides to Retail";
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Remove ALL (incl. Splines)")) {
                std::vector<std::string> removed_ids;
                std::string derr;
                const std::size_t removed = delete_track_overlays_by_source(
                    opts.profile_dir, {}, &removed_ids, &derr);
                clear_enhanced_track_overrides(true, removed_ids);
                refresh_saved_overlays();
                load_retail_track(active_track);
                status_msg = "Removed all " + std::to_string(removed) +
                             " saved overlay(s) and reset overrides to Retail";
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        draw_tool_guide_panel(help_state, static_cast<int>(active_tool));
        draw_editor_manual_window(help_state);

        host.end_frame();
        ++frames;
    }

    prop_previews.shutdown();
    tex_cache.shutdown();
    overlays.shutdown();
    viewport.shutdown();
    frame_blitter.shutdown();
    race_renderer.shutdown();
    session.reset();

    if (host.owns_window()) {
        host.close();
    } else {
        host.detach();
    }
    return exit_action;
}

} // namespace rd::mod_tools
