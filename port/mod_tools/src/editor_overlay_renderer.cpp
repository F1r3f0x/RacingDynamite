#include <rd/mod_tools/editor_overlay_renderer.hpp>

#include <rd/core/formats/track_formats.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace rd::mod_tools {
namespace {

constexpr i32 kWorldOffset = 25600;

constexpr const char* kOverlayVs = R"(#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec4 aColor;
out vec4 vColor;
void main() {
    vColor = aColor;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

constexpr const char* kOverlayFs = R"(#version 330 core
in vec4 vColor;
out vec4 FragColor;
void main() {
    FragColor = vColor;
}
)";

std::array<f32, 4> material_color(u32 mat) noexcept {
    if (mat >= 80u) return {0.95f, 0.22f, 0.22f, 0.34f}; // barrier
    if (mat >= 40u) return {0.92f, 0.52f, 0.14f, 0.28f}; // off-road
    if (mat >= 10u && mat < 20u) return {0.35f, 0.85f, 1.0f, 0.26f}; // bridge/raised
    if (mat == 0u || mat == 1u) return {0.28f, 0.90f, 0.42f, 0.20f}; // asphalt
    return {0.72f, 0.92f, 0.32f, 0.22f}; // dirt/snow/other drivable
}

int archetype_group(i32 tag) noexcept {
    if (tag < 50) return 0;
    if (tag < 100) return 1;
    if (tag >= 150 && tag < 200) return 2;
    if (tag == 200) return 3;
    if (tag == 250) return 4;
    if (tag >= 300 && tag < 350) return 5;
    if (tag >= 350 && tag < 360) return 6;
    return 7;
}

std::array<f32, 4> archetype_color(i32 tag) noexcept {
    if (tag < 50) return {0.20f, 0.90f, 0.55f, 0.85f};
    if (tag < 100) return {0.55f, 0.72f, 0.95f, 0.80f};
    if (tag >= 150 && tag < 200) return {1.00f, 0.62f, 0.16f, 0.92f};
    if (tag == 200) return {0.36f, 0.95f, 0.52f, 0.78f};
    if (tag == 250) return {0.30f, 0.95f, 0.95f, 0.90f};
    if (tag >= 300 && tag < 350) return {1.00f, 0.24f, 0.45f, 0.95f};
    if (tag >= 350 && tag < 360) return {0.92f, 0.55f, 1.00f, 0.85f};
    if (tag >= 400 && tag < 500) return {0.40f, 0.85f, 1.00f, 0.90f};
    return {0.80f, 0.80f, 0.80f, 0.65f};
}

std::array<f64, 3> plc_world_center(const formats::PlcObject& po) noexcept {
    return {
        static_cast<f64>(po.pos_x) + static_cast<f64>(kWorldOffset),
        static_cast<f64>(po.pos_y),
        static_cast<f64>(po.pos_z) + static_cast<f64>(kWorldOffset),
    };
}

std::array<f64, 3> placement_world_origin(const EngineContext& ctx, std::size_t idx) noexcept {
    const auto& live = ctx.world.scene.placements;
    if (idx < live.size() && live[idx].object.valid()) {
        const auto& lp = live[idx].position;
        return {static_cast<f64>(lp[0]), static_cast<f64>(lp[1]), static_cast<f64>(lp[2])};
    }
    return plc_world_center(ctx.world.track.placements.objects[idx]);
}

i32 normalize_angle_tenths(i16 a) noexcept {
    i32 v = static_cast<i32>(a);
    if (v < 0) {
        v += ((3599 - v) / 3600) * 3600;
    } else if (v > 3600) {
        v -= ((v - 1) / 3600) * 3600;
    }
    return v;
}

std::array<f64, 3> transform_local_vertex(const formats::MshVertex& v,
                                          const std::array<u16, 3>& param) noexcept {
    if (param[0] == 0 && param[1] == 0 && param[2] == 0) {
        return {static_cast<f64>(v.x), -static_cast<f64>(v.y), static_cast<f64>(v.z)};
    }
    constexpr f64 kTenthsToRad = 0.1 * 0.017453292519943334;
    const i32 yaw = normalize_angle_tenths(static_cast<i16>(param[0]));
    const i32 roll = normalize_angle_tenths(static_cast<i16>(param[1]));
    const i32 pitch = normalize_angle_tenths(static_cast<i16>(param[2]));
    const f64 ay = static_cast<f64>(3600 - yaw) * kTenthsToRad;
    const f64 ar = static_cast<f64>(3600 - roll) * kTenthsToRad;
    const f64 ap = static_cast<f64>(pitch) * kTenthsToRad;
    const f64 cy = std::cos(ay), sy = std::sin(ay);
    const f64 cr = std::cos(ar), sr = std::sin(ar);
    const f64 cp = std::cos(ap), sp = std::sin(ap);
    const f64 t0 = sy * sr;
    const f64 r00 = cr * cp + sp * t0;
    const f64 r01 = t0 * cp - sp * cr;
    const f64 r02 = cy * sr;
    const f64 r10 = -(sp * cy);
    const f64 r11 = -(cy * cp);
    const f64 r12 = sy;
    const f64 t1 = sy * cr;
    const f64 r20 = t1 * sp - sr * cp;
    const f64 r21 = sr * sp + t1 * cp;
    const f64 r22 = cy * cr;
    const f64 vx = static_cast<f64>(v.x);
    const f64 vy = static_cast<f64>(v.y);
    const f64 vz = static_cast<f64>(v.z);
    return {
        r00 * vx + r01 * vy + r02 * vz,
        r10 * vx + r11 * vy + r12 * vz,
        r20 * vx + r21 * vy + r22 * vz,
    };
}

std::array<u16, 3> placement_world_param(const EngineContext& ctx, std::size_t idx) noexcept {
    const auto& live = ctx.world.scene.placements;
    if (idx < live.size() && live[idx].object.valid()) {
        const auto& p = live[idx].parameter;
        return {static_cast<u16>(p[0]), static_cast<u16>(p[1]), static_cast<u16>(p[2])};
    }
    return {0u, 0u, 0u};
}

void draw_submesh_highlight(EditorOverlayRenderer& self, const std::array<f64, 3>& origin,
                            const std::array<u16, 3>& param, const formats::MshSubmesh& sub,
                            const std::array<f32, 4>& fill_rgba,
                            const std::array<f32, 4>& wire_rgba) {
    bool drew_geom = false;
    std::array<f64, 3> bmin{1e30, 1e30, 1e30};
    std::array<f64, 3> bmax{-1e30, -1e30, -1e30};
    for (const auto& v : sub.vertices) {
        const auto lv = transform_local_vertex(v, param);
        const f64 wx = origin[0] + lv[0];
        const f64 wy = origin[1] + lv[1];
        const f64 wz = origin[2] + lv[2];
        bmin[0] = std::min(bmin[0], wx);
        bmin[1] = std::min(bmin[1], wy);
        bmin[2] = std::min(bmin[2], wz);
        bmax[0] = std::max(bmax[0], wx);
        bmax[1] = std::max(bmax[1], wy);
        bmax[2] = std::max(bmax[2], wz);
    }
    const f64 max_extent =
        sub.vertices.empty()
            ? 0.0
            : std::max({bmax[0] - bmin[0], bmax[1] - bmin[1], bmax[2] - bmin[2]});

    for (const auto& p : sub.polygons) {
        if (p.vi0 >= sub.vertices.size() || p.vi1 >= sub.vertices.size() ||
            p.vi2 >= sub.vertices.size()) {
            continue;
        }
        const auto wv = [&](u32 vi) -> std::array<f64, 3> {
            const auto lv = transform_local_vertex(sub.vertices[vi], param);
            return {origin[0] + lv[0], origin[1] + lv[1] + 1.5, origin[2] + lv[2]};
        };
        const auto a = wv(p.vi0);
        const auto b = wv(p.vi1);
        const auto c = wv(p.vi2);
        if (fill_rgba[3] > 0.001f) self.add_triangle(a, b, c, fill_rgba);
        self.add_line(a, b, wire_rgba);
        self.add_line(b, c, wire_rgba);
        self.add_line(c, a, wire_rgba);
        drew_geom = true;
    }

    if (!drew_geom || max_extent < 12.0) {
        constexpr f64 r = 24.0;
        self.add_box({origin[0] - r, origin[1] - r, origin[2] - r},
                     {origin[0] + r, origin[1] + r, origin[2] + r}, wire_rgba);
        self.add_cross(origin, 36.0, wire_rgba);
    }
}

} // namespace

EditorOverlayRenderer::~EditorOverlayRenderer() {
    shutdown();
}

bool EditorOverlayRenderer::init(const rd::ui::GlApi& gl, std::string* error) {
    shutdown();
    gl_ = &gl;
    program_ = rd::ui::link_gl_program(gl, kOverlayVs, kOverlayFs, error);
    if (!program_) {
        shutdown();
        return false;
    }
    gl.GenVertexArrays(1, &vao_);
    gl.GenBuffers(1, &vbo_);
    gl.BindVertexArray(vao_);
    gl.BindBuffer(GL_ARRAY_BUFFER, vbo_);
    gl.EnableVertexAttribArray(0);
    gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(OverlayVertex),
                           reinterpret_cast<const void*>(offsetof(OverlayVertex, x)));
    gl.EnableVertexAttribArray(1);
    gl.VertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(OverlayVertex),
                           reinterpret_cast<const void*>(offsetof(OverlayVertex, r)));
    gl.BindVertexArray(0);
    gl.BindBuffer(GL_ARRAY_BUFFER, 0);
    return true;
}

void EditorOverlayRenderer::shutdown() {
    if (gl_) {
        if (vbo_) gl_->DeleteBuffers(1, &vbo_);
        if (vao_) gl_->DeleteVertexArrays(1, &vao_);
        if (program_) gl_->DeleteProgram(program_);
    }
    gl_ = nullptr;
    program_ = 0;
    vao_ = 0;
    vbo_ = 0;
    vbo_capacity_ = 0;
    tri_verts_.clear();
    line_verts_.clear();
}

void EditorOverlayRenderer::begin(const enhanced::CameraBasis& basis) {
    basis_ = basis;
    tri_verts_.clear();
    line_verts_.clear();
}

std::array<f64, 3> EditorOverlayRenderer::to_cam(const std::array<f64, 3>& w) const noexcept {
    const f64 rx = w[0] - basis_.cam_pos[0];
    const f64 ry = w[1] - basis_.cam_pos[1];
    const f64 rz = w[2] - basis_.cam_pos[2];
    const auto& vm = basis_.view_mat;
    return {
        vm[0] * rx + vm[1] * ry + vm[2] * rz,
        vm[3] * rx + vm[4] * ry + vm[5] * rz,
        vm[6] * rx + vm[7] * ry + vm[8] * rz,
    };
}

OverlayVertex EditorOverlayRenderer::to_ndc(const std::array<f64, 3>& c,
                                            const std::array<f32, 4>& rgba) const noexcept {
    const f64 w = std::max(1.0, basis_.depth_bias + c[2]);
    const f64 ndc_x = ((2.0 * basis_.scale_x / basis_.vp_w) * c[0]) / w;
    const f64 ndc_y = -((2.0 * basis_.scale_y / basis_.vp_h) * c[1]) / w;
    return {static_cast<f32>(ndc_x), static_cast<f32>(ndc_y), rgba[0], rgba[1], rgba[2], rgba[3]};
}

bool EditorOverlayRenderer::clip_and_project_line(const std::array<f64, 3>& a,
                                                  const std::array<f64, 3>& b,
                                                  OverlayVertex& out_a, OverlayVertex& out_b,
                                                  const std::array<f32, 4>& rgba) const noexcept {
    auto ca = to_cam(a);
    auto cb = to_cam(b);
    const f64 near_z = std::max(1.0, 20.0 - basis_.depth_bias);
    if (ca[2] < near_z && cb[2] < near_z) return false;
    if (ca[2] < near_z) {
        const f64 t = (near_z - ca[2]) / (cb[2] - ca[2]);
        ca = {ca[0] + (cb[0] - ca[0]) * t, ca[1] + (cb[1] - ca[1]) * t, near_z};
    } else if (cb[2] < near_z) {
        const f64 t = (near_z - cb[2]) / (ca[2] - cb[2]);
        cb = {cb[0] + (ca[0] - cb[0]) * t, cb[1] + (ca[1] - cb[1]) * t, near_z};
    }
    out_a = to_ndc(ca, rgba);
    out_b = to_ndc(cb, rgba);
    return true;
}

void EditorOverlayRenderer::add_line(const std::array<f64, 3>& a, const std::array<f64, 3>& b,
                                     const std::array<f32, 4>& rgba) {
    OverlayVertex va{}, vb{};
    if (clip_and_project_line(a, b, va, vb, rgba)) {
        line_verts_.push_back(va);
        line_verts_.push_back(vb);
    }
}

void EditorOverlayRenderer::add_triangle(const std::array<f64, 3>& a, const std::array<f64, 3>& b,
                                         const std::array<f64, 3>& c,
                                         const std::array<f32, 4>& rgba) {
    const auto ca = to_cam(a);
    const auto cb = to_cam(b);
    const auto cc = to_cam(c);
    const f64 near_z = std::max(1.0, 20.0 - basis_.depth_bias);
    if (ca[2] < near_z || cb[2] < near_z || cc[2] < near_z) return;
    tri_verts_.push_back(to_ndc(ca, rgba));
    tri_verts_.push_back(to_ndc(cb, rgba));
    tri_verts_.push_back(to_ndc(cc, rgba));
}

void EditorOverlayRenderer::add_box(const std::array<f64, 3>& bmin, const std::array<f64, 3>& bmax,
                                    const std::array<f32, 4>& rgba) {
    const std::array<f64, 3> c[8] = {
        {bmin[0], bmin[1], bmin[2]}, {bmax[0], bmin[1], bmin[2]},
        {bmax[0], bmax[1], bmin[2]}, {bmin[0], bmax[1], bmin[2]},
        {bmin[0], bmin[1], bmax[2]}, {bmax[0], bmin[1], bmax[2]},
        {bmax[0], bmax[1], bmax[2]}, {bmin[0], bmax[1], bmax[2]},
    };
    constexpr int e[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6},
                              {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    for (const auto& seg : e) {
        add_line(c[seg[0]], c[seg[1]], rgba);
    }
}

void EditorOverlayRenderer::add_cross(const std::array<f64, 3>& center, f64 half_size,
                                      const std::array<f32, 4>& rgba) {
    add_line({center[0] - half_size, center[1], center[2]},
             {center[0] + half_size, center[1], center[2]}, rgba);
    add_line({center[0], center[1] - half_size, center[2]},
             {center[0], center[1] + half_size, center[2]}, rgba);
    add_line({center[0], center[1], center[2] - half_size},
             {center[0], center[1], center[2] + half_size}, rgba);
}

void EditorOverlayRenderer::draw_cursor_3d(const std::array<f64, 3>& world_pos, f64 radius) {
    const f64 r = std::clamp(radius, 30.0, 400.0);
    const f64 gap = r * 0.22;
    const f64 y = world_pos[1] + 4.0;
    const std::array<f32, 4> cyan{0.15f, 0.96f, 1.00f, 1.00f};
    const std::array<f32, 4> white{1.00f, 1.00f, 1.00f, 0.95f};
    const std::array<f32, 4> ring_col{1.00f, 0.35f, 0.72f, 0.95f};

    // 3D crosshair arms with small center gap
    add_line({world_pos[0] - r, y, world_pos[2]}, {world_pos[0] - gap, y, world_pos[2]}, cyan);
    add_line({world_pos[0] + gap, y, world_pos[2]}, {world_pos[0] + r, y, world_pos[2]}, cyan);
    add_line({world_pos[0], y, world_pos[2] - r}, {world_pos[0], y, world_pos[2] - gap}, cyan);
    add_line({world_pos[0], y, world_pos[2] + gap}, {world_pos[0], y, world_pos[2] + r}, cyan);
    add_line({world_pos[0], y, world_pos[2]}, {world_pos[0], y + r * 1.15, world_pos[2]}, white);

    // 12-segment ground ring on XZ plane
    constexpr int kSegs = 12;
    const f64 ring_r = r * 0.58;
    for (int i = 0; i < kSegs; ++i) {
        const f64 a0 = (2.0 * 3.14159265358979323846 * i) / kSegs;
        const f64 a1 = (2.0 * 3.14159265358979323846 * (i + 1)) / kSegs;
        add_line({world_pos[0] + std::cos(a0) * ring_r, y, world_pos[2] + std::sin(a0) * ring_r},
                 {world_pos[0] + std::cos(a1) * ring_r, y, world_pos[2] + std::sin(a1) * ring_r},
                 ring_col);
    }
}

void EditorOverlayRenderer::draw_track_overlays(
    const EngineContext& ctx, const OverlaySettings& opts,
    std::span<const EdgeSegment3D> open_walls, i32 selected_placement, i32 selected_poly,
    i32 selected_vertex, const GizmoState& gizmo, i32 hovered_placement, PickFilter pick_filter,
    const std::array<f64, 3>* selected_pos_override) {
    const auto& trk = ctx.world.track;
    const auto& objs = trk.placements.objects;

    // 1. .SRF 512x512 grid
    if (opts.show_srf_grid) {
        const f64 gy = basis_.cam_pos[1] > 100.0 ? 0.0 : -50.0;
        const std::array<f32, 4> col{0.32f, 0.52f, 0.72f, 0.28f};
        constexpr i32 kStep = 1024;
        for (i32 x = 0; x <= 51200; x += kStep) {
            add_line({static_cast<f64>(x), gy, 0.0}, {static_cast<f64>(x), gy, 51200.0}, col);
        }
        for (i32 z = 0; z <= 51200; z += kStep) {
            add_line({0.0, gy, static_cast<f64>(z)}, {51200.0, gy, static_cast<f64>(z)}, col);
        }
    }

    // 2. Surface material overlay
    if (opts.show_srf_materials) {
        formats::MshSubmesh sub{};
        for (const auto& po : objs) {
            if (po.model_type >= 100 || po.submesh_offset < 0) continue;
            if (!formats::parse_msh_submesh(trk.meshes, static_cast<u32>(po.submesh_offset), sub)) {
                continue;
            }
            const f64 ox = static_cast<f64>(po.pos_x) + static_cast<f64>(kWorldOffset);
            const f64 oy = static_cast<f64>(po.pos_y);
            const f64 oz = static_cast<f64>(po.pos_z) + static_cast<f64>(kWorldOffset);
            for (const auto& poly : sub.polygons) {
                if (poly.vi0 >= sub.vertices.size() || poly.vi1 >= sub.vertices.size() ||
                    poly.vi2 >= sub.vertices.size()) {
                    continue;
                }
                const auto wv = [&](u32 vi) -> std::array<f64, 3> {
                    const auto& v = sub.vertices[vi];
                    return {ox + v.x, oy - v.y + 4.0, oz + v.z};
                };
                add_triangle(wv(poly.vi0), wv(poly.vi1), wv(poly.vi2),
                             material_color(poly.header >> 16));
            }
        }
    }

    // 3. Road sequence graph
    if (opts.show_road_sequence && trk.sequence.size() > 1) {
        const auto n = trk.sequence.size();
        for (std::size_t i = 0; i < n; ++i) {
            const auto& cur = trk.sequence[i];
            const auto& nxt = trk.sequence[(i + 1) % n];
            if (cur.forward.placement >= 0 &&
                static_cast<std::size_t>(cur.forward.placement) < objs.size() &&
                nxt.forward.placement >= 0 &&
                static_cast<std::size_t>(nxt.forward.placement) < objs.size()) {
                auto a = plc_world_center(objs[static_cast<std::size_t>(cur.forward.placement)]);
                auto b = plc_world_center(objs[static_cast<std::size_t>(nxt.forward.placement)]);
                a[1] += 40.0;
                b[1] += 40.0;
                const i32 tag = objs[static_cast<std::size_t>(cur.forward.placement)].model_type;
                const std::array<f32, 4> col =
                    (tag == 0)   ? std::array<f32, 4>{0.20f, 1.00f, 0.35f, 1.00f}
                    : (tag == 7) ? std::array<f32, 4>{1.00f, 0.92f, 0.18f, 1.00f}
                    : (cur.alternate.placement >= 0)
                        ? std::array<f32, 4>{0.20f, 0.90f, 1.00f, 0.95f}
                        : std::array<f32, 4>{0.98f, 0.85f, 0.25f, 0.90f};
                add_line(a, b, col);
                add_cross(a, 24.0, col);
            }
            if (cur.alternate.placement >= 0 &&
                static_cast<std::size_t>(cur.alternate.placement) < objs.size()) {
                const i32 nxt_alt = nxt.alternate.placement >= 0 ? nxt.alternate.placement
                                                               : nxt.forward.placement;
                if (nxt_alt >= 0 && static_cast<std::size_t>(nxt_alt) < objs.size()) {
                    auto a = plc_world_center(objs[static_cast<std::size_t>(cur.alternate.placement)]);
                    auto b = plc_world_center(objs[static_cast<std::size_t>(nxt_alt)]);
                    a[1] += 45.0;
                    b[1] += 45.0;
                    add_line(a, b, {1.00f, 0.30f, 0.92f, 0.95f});
                }
            }
        }
    }

    // 4. AI .TRI spline rails
    if (opts.show_ai_splines) {
        const std::array<f32, 4> rail0_col{0.25f, 0.95f, 0.95f, 0.90f};
        const std::array<f32, 4> rail1_col{1.00f, 0.45f, 0.85f, 0.90f};
        const std::array<f32, 4> inset_col{0.95f, 0.95f, 0.35f, 0.75f};
        for (const auto& pair : trk.splines) {
            for (int r = 0; r < 2; ++r) {
                const auto& node = pair[r];
                if (node.kind != SplineNode::Kind::road) continue;
                const auto& col = (r == 0) ? rail0_col : rail1_col;
                const std::array<f64, 3> s{static_cast<f64>(node.start[0]),
                                           static_cast<f64>(node.start[1]) + 28.0,
                                           static_cast<f64>(node.start[2])};
                const std::array<f64, 3> e{static_cast<f64>(node.end[0]),
                                           static_cast<f64>(node.end[1]) + 28.0,
                                           static_cast<f64>(node.end[2])};
                add_line(s, e, col);
                add_line({static_cast<f64>(node.inset[0]), s[1] + 8.0,
                          static_cast<f64>(node.inset[1])},
                         {static_cast<f64>(node.inset[2]), e[1] + 8.0,
                          static_cast<f64>(node.inset[3])},
                         inset_col);
            }
        }
    }

    // 5. Auto-derived open wall edges
    if (opts.show_open_walls) {
        const std::array<f32, 4> wall_col{1.00f, 0.25f, 0.20f, 0.92f};
        for (const auto& e : open_walls) {
            add_line({e.a[0], e.a[1] + 12.0, e.a[2]}, {e.b[0], e.b[1] + 12.0, e.b[2]}, wall_col);
        }
    }

    // 6. .PLC markers
    if (opts.show_plc_markers) {
        for (const auto& po : objs) {
            const auto c = plc_world_center(po);
            const auto col = archetype_color(po.model_type);
            add_cross(c, po.model_type >= 150 ? 48.0 : 28.0, col);
        }
    }

    // 7. .POS animation paths
    if (opts.show_pos_paths) {
        const std::array<f32, 4> path_col{0.25f, 0.95f, 1.00f, 0.90f};
        for (const auto& tr : trk.animations.tracks) {
            if (tr.frames.size() < 2) continue;
            for (std::size_t k = 0; k + 1 < tr.frames.size(); ++k) {
                const auto& f0 = tr.frames[k];
                const auto& f1 = tr.frames[k + 1];
                add_line({static_cast<f64>(f0.pos_x) + kWorldOffset, static_cast<f64>(f0.pos_y),
                          static_cast<f64>(f0.pos_z) + kWorldOffset},
                         {static_cast<f64>(f1.pos_x) + kWorldOffset, static_cast<f64>(f1.pos_y),
                          static_cast<f64>(f1.pos_z) + kWorldOffset},
                         path_col);
            }
        }
    }

    // 7b. Selectable props full-geometry highlight
    if (opts.show_selectable_highlight &&
        (pick_filter == PickFilter::all || pick_filter == PickFilter::props_only)) {
        const f32 wire_a = (pick_filter == PickFilter::props_only) ? 0.82f : 0.58f;
        const f32 fill_a = (pick_filter == PickFilter::props_only) ? 0.18f : 0.12f;
        formats::MshSubmesh sub{};
        for (std::size_t i = 0; i < objs.size(); ++i) {
            if (static_cast<i32>(i) == selected_placement ||
                static_cast<i32>(i) == hovered_placement) {
                continue;
            }
            const auto& po = objs[i];
            const i32 tag = po.model_type & 0x0FFF;
            if (tag < 150) continue;
            if (!opts.group_visible[static_cast<std::size_t>(archetype_group(tag))]) continue;
            if (po.submesh_offset < 0) continue;
            const auto origin = placement_world_origin(ctx, i);
            if (!enhanced::is_object_in_frustum_f64(basis_, origin, 1200.0)) continue;
            if (!formats::parse_msh_submesh(trk.meshes, static_cast<u32>(po.submesh_offset), sub)) {
                continue;
            }
            const auto base = archetype_color(tag);
            const auto param = placement_world_param(ctx, i);
            draw_submesh_highlight(*this, origin, param, sub, {base[0], base[1], base[2], fill_a},
                                   {base[0], base[1], base[2], wire_a});
        }
    }

    // 8a. Hovered placement full-geometry highlight
    if (opts.show_selection && hovered_placement >= 0 && hovered_placement != selected_placement &&
        static_cast<std::size_t>(hovered_placement) < objs.size()) {
        const auto& po = objs[static_cast<std::size_t>(hovered_placement)];
        formats::MshSubmesh sub{};
        if (po.submesh_offset >= 0 &&
            formats::parse_msh_submesh(trk.meshes, static_cast<u32>(po.submesh_offset), sub)) {
            const auto hidx = static_cast<std::size_t>(hovered_placement);
            const auto origin = placement_world_origin(ctx, hidx);
            const auto param = placement_world_param(ctx, hidx);
            draw_submesh_highlight(*this, origin, param, sub, {0.20f, 0.88f, 1.00f, 0.24f},
                                   {0.35f, 0.96f, 1.00f, 0.95f});
        }
    }

    // 8b. Selected placement / polygon / vertex full-geometry highlight
    if (opts.show_selection && selected_placement >= 0 &&
        static_cast<std::size_t>(selected_placement) < objs.size()) {
        const auto& po = objs[static_cast<std::size_t>(selected_placement)];
        formats::MshSubmesh sub{};
        if (po.submesh_offset >= 0 &&
            formats::parse_msh_submesh(trk.meshes, static_cast<u32>(po.submesh_offset), sub)) {
            const auto sidx = static_cast<std::size_t>(selected_placement);
            const std::array<f64, 3> origin =
                selected_pos_override ? *selected_pos_override : placement_world_origin(ctx, sidx);
            const auto param = placement_world_param(ctx, sidx);
            draw_submesh_highlight(*this, origin, param, sub, {1.00f, 0.78f, 0.12f, 0.26f},
                                   {1.00f, 0.92f, 0.25f, 0.98f});
            if (selected_poly >= 0 &&
                static_cast<std::size_t>(selected_poly) < sub.polygons.size()) {
                const auto& p = sub.polygons[static_cast<std::size_t>(selected_poly)];
                if (p.vi0 < sub.vertices.size() && p.vi1 < sub.vertices.size() &&
                    p.vi2 < sub.vertices.size()) {
                    const auto wv = [&](u32 vi) -> std::array<f64, 3> {
                        const auto lv = transform_local_vertex(sub.vertices[vi], param);
                        return {origin[0] + lv[0], origin[1] + lv[1] + 4.0, origin[2] + lv[2]};
                    };
                    const auto a = wv(p.vi0);
                    const auto b = wv(p.vi1);
                    const auto c = wv(p.vi2);
                    add_triangle(a, b, c, {1.00f, 0.55f, 0.08f, 0.45f});
                    add_line(a, b, {1.00f, 1.00f, 0.45f, 1.00f});
                    add_line(b, c, {1.00f, 1.00f, 0.45f, 1.00f});
                    add_line(c, a, {1.00f, 1.00f, 0.45f, 1.00f});
                }
            }
            if (selected_vertex >= 0 &&
                static_cast<std::size_t>(selected_vertex) < sub.vertices.size()) {
                const auto lv = transform_local_vertex(
                    sub.vertices[static_cast<std::size_t>(selected_vertex)], param);
                add_cross({origin[0] + lv[0], origin[1] + lv[1], origin[2] + lv[2]}, 32.0,
                          {0.20f, 1.00f, 0.95f, 1.00f});
            }
        }
    }

    // 9. 3D Transform Gizmo (Translate / Rotate / Scale)
    if (opts.show_gizmo && gizmo.visible) {
        const auto& o = gizmo.origin;
        const f64 L = gizmo.axis_length;
        const int hi = gizmo.active_axis >= 0 ? gizmo.active_axis : gizmo.hovered_axis;
        const std::array<f32, 4> c_hi{1.0f, 0.95f, 0.35f, 1.0f};

        auto draw_plane_square = [&](int a, int b, int plane_id, const std::array<f32, 3>& rgb) {
            const f64 p0 = L * 0.22;
            const f64 p1 = L * 0.46;
            const bool active = (hi == plane_id || (gizmo.mode == GizmoMode::scale && hi == 6));
            const std::array<f32, 4> fill = active
                                                ? std::array<f32, 4>{1.0f, 0.95f, 0.40f, 0.65f}
                                                : std::array<f32, 4>{rgb[0], rgb[1], rgb[2], 0.34f};
            const std::array<f32, 4> edge = active
                                                ? std::array<f32, 4>{1.0f, 0.98f, 0.55f, 1.00f}
                                                : std::array<f32, 4>{rgb[0], rgb[1], rgb[2], 0.95f};
            std::array<f64, 3> q00 = o, q10 = o, q11 = o, q01 = o;
            q00[a] += p0;
            q00[b] += p0;
            q10[a] += p1;
            q10[b] += p0;
            q11[a] += p1;
            q11[b] += p1;
            q01[a] += p0;
            q01[b] += p1;
            add_triangle(q00, q10, q11, fill);
            add_triangle(q00, q11, q01, fill);
            add_line(q00, q10, edge);
            add_line(q10, q11, edge);
            add_line(q11, q01, edge);
            add_line(q01, q00, edge);
        };

        if (gizmo.mode == GizmoMode::translate) {
            const bool hi_x = (hi == 0 || hi == 3 || hi == 4);
            const bool hi_y = (hi == 1 || hi == 3 || hi == 5);
            const bool hi_z = (hi == 2 || hi == 4 || hi == 5);
            const auto c_x = hi_x ? c_hi : std::array<f32, 4>{1.0f, 0.24f, 0.24f, 1.0f};
            const auto c_y = hi_y ? c_hi : std::array<f32, 4>{0.25f, 1.0f, 0.34f, 1.0f};
            const auto c_z = hi_z ? c_hi : std::array<f32, 4>{0.28f, 0.58f, 1.0f, 1.0f};

            auto draw_arrow = [&](int ax, const std::array<f32, 4>& col) {
                std::array<f64, 3> tip = o;
                std::array<f64, 3> base = o;
                tip[ax] += L;
                base[ax] += L * 0.85;
                add_line(o, tip, col);
                const int u = (ax + 1) % 3;
                const int v = (ax + 2) % 3;
                const f64 r = L * 0.055;
                std::array<f64, 3> f0 = base, f1 = base, f2 = base, f3 = base;
                f0[u] += r;
                f1[u] -= r;
                f2[v] += r;
                f3[v] -= r;
                add_line(tip, f0, col);
                add_line(tip, f1, col);
                add_line(tip, f2, col);
                add_line(tip, f3, col);
                add_line(f0, f2, col);
                add_line(f2, f1, col);
                add_line(f1, f3, col);
                add_line(f3, f0, col);
            };
            draw_arrow(0, c_x);
            draw_arrow(1, c_y);
            draw_arrow(2, c_z);

            // Normal-axis color convention: each plane square is colored by its normal axis.
            draw_plane_square(0, 1, 3, {0.28f, 0.58f, 1.00f}); // XY (normal Z = blue)
            draw_plane_square(0, 2, 4, {0.25f, 1.00f, 0.34f}); // XZ (normal Y = green)
            draw_plane_square(1, 2, 5, {1.00f, 0.24f, 0.24f}); // YZ (normal X = red)

            if (gizmo.active_axis >= 3 && gizmo.active_axis <= 5) {
                constexpr int kPlaneAxes[3][2] = {{0, 1}, {0, 2}, {1, 2}};
                const auto& pair = kPlaneAxes[gizmo.active_axis - 3];
                const std::array<f32, 4> guide{1.0f, 0.95f, 0.45f, 0.45f};
                for (int k = 0; k < 2; ++k) {
                    std::array<f64, 3> ga = o, gb = o;
                    ga[pair[k]] -= L * 2.0;
                    gb[pair[k]] += L * 2.0;
                    add_line(ga, gb, guide);
                }
            }
        } else if (gizmo.mode == GizmoMode::rotate) {
            constexpr f64 kTwoPi = 6.28318530717958647692;
            constexpr int kSegs = 48;
            const f64 R = L * 0.85;
            // Right-handed ring bases (u x v = +axis):
            // 0 (X): u=(0,1,0), v=(0,0,1)
            // 1 (Y): u=(0,0,1), v=(1,0,0)
            // 2 (Z): u=(1,0,0), v=(0,1,0)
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
            static constexpr std::array<std::array<f32, 3>, 3> kRingRgb = {
                std::array<f32, 3>{1.00f, 0.24f, 0.24f},
                std::array<f32, 3>{0.25f, 1.00f, 0.34f},
                std::array<f32, 3>{0.28f, 0.58f, 1.00f},
            };
            const std::array<f64, 3> to_eye{
                basis_.cam_pos[0] - o[0],
                basis_.cam_pos[1] - o[1],
                basis_.cam_pos[2] - o[2],
            };
            for (int ax = 0; ax < 3; ++ax) {
                const bool is_hi = (hi == ax);
                const auto& u = kRingU[ax];
                const auto& v = kRingV[ax];
                const auto rgb = is_hi ? std::array<f32, 3>{1.0f, 0.95f, 0.35f} : kRingRgb[ax];
                for (int s = 0; s < kSegs; ++s) {
                    const f64 a0 = (kTwoPi * s) / kSegs;
                    const f64 a1 = (kTwoPi * (s + 1)) / kSegs;
                    const f64 c0 = std::cos(a0), s0 = std::sin(a0);
                    const f64 c1 = std::cos(a1), s1 = std::sin(a1);
                    const std::array<f64, 3> p0{
                        o[0] + (u[0] * c0 + v[0] * s0) * R,
                        o[1] + (u[1] * c0 + v[1] * s0) * R,
                        o[2] + (u[2] * c0 + v[2] * s0) * R,
                    };
                    const std::array<f64, 3> p1{
                        o[0] + (u[0] * c1 + v[0] * s1) * R,
                        o[1] + (u[1] * c1 + v[1] * s1) * R,
                        o[2] + (u[2] * c1 + v[2] * s1) * R,
                    };
                    const f64 mx = (p0[0] + p1[0]) * 0.5 - o[0];
                    const f64 my = (p0[1] + p1[1]) * 0.5 - o[1];
                    const f64 mz = (p0[2] + p1[2]) * 0.5 - o[2];
                    const f64 facing = mx * to_eye[0] + my * to_eye[1] + mz * to_eye[2];
                    const f32 alpha = (is_hi || facing >= 0.0) ? 1.0f : 0.32f;
                    add_line(p0, p1, {rgb[0], rgb[1], rgb[2], alpha});
                }
            }
            // Active rotation sweep wedge
            if (gizmo.active_axis >= 0 && gizmo.active_axis <= 2) {
                const int ax = gizmo.active_axis;
                const auto& u = kRingU[ax];
                const auto& v = kRingV[ax];
                const f64 ru = gizmo.active_ref_dir[0] * u[0] + gizmo.active_ref_dir[1] * u[1] +
                               gizmo.active_ref_dir[2] * u[2];
                const f64 rv = gizmo.active_ref_dir[0] * v[0] + gizmo.active_ref_dir[1] * v[1] +
                               gizmo.active_ref_dir[2] * v[2];
                const f64 a_start = std::atan2(rv, ru);
                const f64 sweep = gizmo.active_angle_rad;
                auto ring_pt = [&](f64 ang) -> std::array<f64, 3> {
                    const f64 ca = std::cos(ang), sa = std::sin(ang);
                    return {
                        o[0] + (u[0] * ca + v[0] * sa) * R,
                        o[1] + (u[1] * ca + v[1] * sa) * R,
                        o[2] + (u[2] * ca + v[2] * sa) * R,
                    };
                };
                const auto p_start = ring_pt(a_start);
                const auto p_end = ring_pt(a_start + sweep);
                add_line(o, p_start, {1.0f, 0.95f, 0.45f, 0.65f});
                add_line(o, p_end, {1.0f, 0.98f, 0.35f, 1.00f});
                if (std::abs(sweep) > 1e-3) {
                    const int steps = std::clamp(
                        static_cast<int>(std::ceil(std::abs(sweep) / 0.15)), 4, 32);
                    const f64 clamped_sweep = std::clamp(sweep, -kTwoPi, kTwoPi);
                    for (int k = 0; k < steps; ++k) {
                        const f64 t0 = a_start + (clamped_sweep * k) / steps;
                        const f64 t1 = a_start + (clamped_sweep * (k + 1)) / steps;
                        add_triangle(o, ring_pt(t0), ring_pt(t1), {1.0f, 0.92f, 0.30f, 0.32f});
                    }
                }
            }
        } else {
            // GizmoMode::scale: 3 cube-tipped axes + 3 planar squares + center uniform cube (6)
            const bool hi_x = (hi == 0 || hi == 3 || hi == 4 || hi == 6);
            const bool hi_y = (hi == 1 || hi == 3 || hi == 5 || hi == 6);
            const bool hi_z = (hi == 2 || hi == 4 || hi == 5 || hi == 6);
            const auto c_x = hi_x ? c_hi : std::array<f32, 4>{1.0f, 0.24f, 0.24f, 1.0f};
            const auto c_y = hi_y ? c_hi : std::array<f32, 4>{0.25f, 1.0f, 0.34f, 1.0f};
            const auto c_z = hi_z ? c_hi : std::array<f32, 4>{0.28f, 0.58f, 1.0f, 1.0f};

            auto draw_scale_handle = [&](int ax, const std::array<f32, 4>& col) {
                const f64 stretch = std::clamp(gizmo.active_scale[ax], 0.25, 2.5);
                std::array<f64, 3> tip = o;
                tip[ax] += L * stretch;
                add_line(o, tip, col);
                const f64 b = L * 0.065;
                add_box({tip[0] - b, tip[1] - b, tip[2] - b},
                        {tip[0] + b, tip[1] + b, tip[2] + b}, col);
            };
            draw_scale_handle(0, c_x);
            draw_scale_handle(1, c_y);
            draw_scale_handle(2, c_z);

            draw_plane_square(0, 1, 3, {0.28f, 0.58f, 1.00f}); // XY
            draw_plane_square(0, 2, 4, {0.25f, 1.00f, 0.34f}); // XZ
            draw_plane_square(1, 2, 5, {1.00f, 0.24f, 0.24f}); // YZ

            // Center uniform XYZ scale cube (handle 6)
            const f64 cb = L * 0.10;
            const std::array<f32, 4> c_center =
                (hi == 6) ? c_hi : std::array<f32, 4>{0.95f, 0.95f, 0.95f, 0.90f};
            add_box({o[0] - cb, o[1] - cb, o[2] - cb}, {o[0] + cb, o[1] + cb, o[2] + cb}, c_center);
        }
    }
}

void EditorOverlayRenderer::flush(GLuint target_fbo, i32 vp_w, i32 vp_h) {
    if (!gl_ || !program_ || (tri_verts_.empty() && line_verts_.empty())) return;

    auto upload_and_draw = [&](const std::vector<OverlayVertex>& verts, GLenum mode) {
        if (verts.empty()) return;
        const std::size_t bytes = verts.size() * sizeof(OverlayVertex);
        if (bytes > vbo_capacity_) {
            vbo_capacity_ = std::max(bytes, vbo_capacity_ * 2 + 4096);
            gl_->BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vbo_capacity_), nullptr,
                            GL_DYNAMIC_DRAW);
        }
        gl_->BufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(bytes), verts.data());
        gl_->DrawArrays(mode, 0, static_cast<GLsizei>(verts.size()));
    };

    gl_->BindFramebuffer(GL_FRAMEBUFFER, target_fbo);
    gl_->Viewport(0, 0, vp_w, vp_h);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Enable(GL_BLEND);
    gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    gl_->UseProgram(program_);
    gl_->BindVertexArray(vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, vbo_);

    upload_and_draw(tri_verts_, GL_TRIANGLES);
    upload_and_draw(line_verts_, GL_LINES);

    gl_->BindBuffer(GL_ARRAY_BUFFER, 0);
    gl_->BindVertexArray(0);
    gl_->UseProgram(0);
    gl_->Disable(GL_BLEND);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
}

} // namespace rd::mod_tools
