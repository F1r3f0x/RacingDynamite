#include <rd/mod_tools/spline_track_compiler.hpp>

#include <algorithm>
#include <cmath>

namespace rd::mod_tools {
namespace {

constexpr f64 kDegToRad = 3.14159265358979323846 / 180.0;

struct SampleNode {
    std::array<f64, 3> pos{}; // world unshifted (x, y_up, z)
    std::array<f64, 3> fwd{0.0, 0.0, 1.0};
    f64 half_width = 220.0;
    f64 banking_deg = 0.0;
    u32 surface_material = 0;
    u32 texture_page = 0;
    f32 uv_v_scale = 1.0f;
    i32 cam_height = 0;
    i32 hud_sign = 0;
    f64 left_skirt = 140.0;
    f64 right_skirt = 140.0;
    std::size_t source_cp = 0;
};

struct CrossSection {
    // 5 vertices: left_barrier_top, left_road, center_road, right_road, right_barrier_top
    std::array<std::array<i32, 3>, 5> world_v{};
};

f64 pt_dist(const std::array<f64, 3>& a, const std::array<f64, 3>& b) noexcept {
    const f64 dx = b[0] - a[0];
    const f64 dy = b[1] - a[1];
    const f64 dz = b[2] - a[2];
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

std::array<f64, 3> barry_goldman_centripetal(const std::array<f64, 3>& p0,
                                             const std::array<f64, 3>& p1,
                                             const std::array<f64, 3>& p2,
                                             const std::array<f64, 3>& p3,
                                             f64 u) noexcept {
    constexpr f64 kMinDt = 1e-4;
    const f64 t0 = 0.0;
    const f64 t1 = t0 + std::max(kMinDt, std::sqrt(pt_dist(p0, p1)));
    const f64 t2 = t1 + std::max(kMinDt, std::sqrt(pt_dist(p1, p2)));
    const f64 t3 = t2 + std::max(kMinDt, std::sqrt(pt_dist(p2, p3)));
    const f64 t = t1 + std::clamp(u, 0.0, 1.0) * (t2 - t1);

    auto lerp3 = [kMinDt](const std::array<f64, 3>& a, const std::array<f64, 3>& b,
                          f64 ta, f64 tb, f64 tv) -> std::array<f64, 3> {
        const f64 d = std::max(kMinDt, tb - ta);
        const f64 w0 = (tb - tv) / d;
        const f64 w1 = (tv - ta) / d;
        return {a[0] * w0 + b[0] * w1, a[1] * w0 + b[1] * w1, a[2] * w0 + b[2] * w1};
    };

    const auto a1 = lerp3(p0, p1, t0, t1, t);
    const auto a2 = lerp3(p1, p2, t1, t2, t);
    const auto a3 = lerp3(p2, p3, t2, t3, t);
    const auto b1 = lerp3(a1, a2, t0, t2, t);
    const auto b2 = lerp3(a2, a3, t1, t3, t);
    return lerp3(b1, b2, t1, t2, t);
}

SplineControlPoint eval_catmull_point(const SplineControlPoint& p0, const SplineControlPoint& p1,
                                      const SplineControlPoint& p2, const SplineControlPoint& p3,
                                      f64 t) noexcept {
    SplineControlPoint out{};
    out.pos = barry_goldman_centripetal(p0.pos, p1.pos, p2.pos, p3.pos, t);
    out.half_width = p1.half_width + (p2.half_width - p1.half_width) * t;
    out.banking_deg = p1.banking_deg + (p2.banking_deg - p1.banking_deg) * t;
    out.surface_material = (t < 0.5) ? p1.surface_material : p2.surface_material;
    out.texture_page = (t < 0.5) ? p1.texture_page : p2.texture_page;
    out.uv_v_scale = p1.uv_v_scale + (p2.uv_v_scale - p1.uv_v_scale) * static_cast<f32>(t);
    out.cam_height = (t < 0.5) ? p1.cam_height : p2.cam_height;
    out.hud_sign = (t < 0.5) ? p1.hud_sign : p2.hud_sign;
    out.left_skirt = p1.left_skirt + (p2.left_skirt - p1.left_skirt) * t;
    out.right_skirt = p1.right_skirt + (p2.right_skirt - p1.right_skirt) * t;
    return out;
}

std::vector<SplineControlPoint> dedup_points(const std::vector<SplineControlPoint>& raw,
                                             bool closed) {
    std::vector<SplineControlPoint> out;
    out.reserve(raw.size());
    for (const auto& cp : raw) {
        if (!out.empty() && pt_dist(out.back().pos, cp.pos) < 1e-3) continue;
        out.push_back(cp);
    }
    if (closed && out.size() > 1 && pt_dist(out.back().pos, out.front().pos) < 1e-3) {
        out.pop_back();
    }
    return out;
}

std::vector<SampleNode> sample_closed_spline(const std::vector<SplineControlPoint>& raw_cps,
                                             f64 target_len,
                                             std::vector<std::size_t>* cp_to_sample = nullptr) {
    const auto cps = dedup_points(raw_cps, true);
    const std::size_t n = cps.size();
    std::vector<SampleNode> out;
    if (cp_to_sample) cp_to_sample->assign(raw_cps.size(), 0u);
    if (n < 4) return out;
    std::vector<std::size_t> dedup_start(n, 0u);
    const f64 seg_target = std::max(140.0, target_len);
    for (std::size_t i = 0; i < n; ++i) {
        dedup_start[i] = out.size();
        const auto& p0 = cps[(i + n - 1) % n];
        const auto& p1 = cps[i];
        const auto& p2 = cps[(i + 1) % n];
        const auto& p3 = cps[(i + 2) % n];
        const f64 approx = pt_dist(p1.pos, p2.pos);
        const int steps = std::clamp(static_cast<int>(std::lround(approx / seg_target)), 1, 16);
        for (int s = 0; s < steps; ++s) {
            const f64 t = static_cast<f64>(s) / static_cast<f64>(steps);
            const auto sp = eval_catmull_point(p0, p1, p2, p3, t);
            SampleNode node{};
            node.pos = sp.pos;
            node.half_width = sp.half_width;
            node.banking_deg = sp.banking_deg;
            node.surface_material = sp.surface_material;
            node.texture_page = sp.texture_page;
            node.uv_v_scale = sp.uv_v_scale;
            node.cam_height = sp.cam_height;
            node.hud_sign = sp.hud_sign;
            node.left_skirt = sp.left_skirt;
            node.right_skirt = sp.right_skirt;
            node.source_cp = i;
            out.push_back(node);
        }
    }
    if (cp_to_sample) {
        for (std::size_t ri = 0; ri < raw_cps.size(); ++ri) {
            std::size_t best_d = 0;
            f64 best_dist = pt_dist(raw_cps[ri].pos, cps[0].pos);
            for (std::size_t di = 1; di < n; ++di) {
                const f64 d = pt_dist(raw_cps[ri].pos, cps[di].pos);
                if (d < best_dist) {
                    best_dist = d;
                    best_d = di;
                }
            }
            (*cp_to_sample)[ri] = dedup_start[best_d];
        }
    }
    const std::size_t m = out.size();
    for (std::size_t i = 0; i < m; ++i) {
        const auto& prev = out[(i + m - 1) % m].pos;
        const auto& next = out[(i + 1) % m].pos;
        f64 fx = next[0] - prev[0];
        f64 fy = next[1] - prev[1];
        f64 fz = next[2] - prev[2];
        const f64 flen = std::sqrt(fx * fx + fy * fy + fz * fz);
        if (flen > 1e-6) {
            out[i].fwd = {fx / flen, fy / flen, fz / flen};
        }
    }
    return out;
}

std::vector<SampleNode> sample_open_spline(const std::vector<SplineControlPoint>& raw_cps,
                                           f64 target_len) {
    const auto cps = dedup_points(raw_cps, false);
    const std::size_t n = cps.size();
    std::vector<SampleNode> out;
    if (n < 2) return out;
    const f64 seg_target = std::max(140.0, target_len);
    auto make_ghost = [](const SplineControlPoint& a,
                         const SplineControlPoint& b) -> SplineControlPoint {
        SplineControlPoint g = a;
        for (int k = 0; k < 3; ++k) g.pos[k] = a.pos[k] - (b.pos[k] - a.pos[k]);
        return g;
    };
    const SplineControlPoint head_ghost = make_ghost(cps[0], cps[1]);
    const SplineControlPoint tail_ghost = make_ghost(cps[n - 1], cps[n - 2]);
    for (std::size_t i = 0; i + 1 < n; ++i) {
        const auto& p0 = (i == 0) ? head_ghost : cps[i - 1];
        const auto& p1 = cps[i];
        const auto& p2 = cps[i + 1];
        const auto& p3 = (i + 2 < n) ? cps[i + 2] : tail_ghost;
        const f64 approx = pt_dist(p1.pos, p2.pos);
        const int steps = std::clamp(static_cast<int>(std::lround(approx / seg_target)), 1, 16);
        for (int s = 0; s < steps; ++s) {
            const f64 t = static_cast<f64>(s) / static_cast<f64>(steps);
            const auto sp = eval_catmull_point(p0, p1, p2, p3, t);
            SampleNode node{};
            node.pos = sp.pos;
            node.half_width = sp.half_width;
            node.banking_deg = sp.banking_deg;
            node.surface_material = sp.surface_material;
            node.texture_page = sp.texture_page;
            node.uv_v_scale = sp.uv_v_scale;
            node.left_skirt = sp.left_skirt;
            node.right_skirt = sp.right_skirt;
            out.push_back(node);
        }
    }
    SampleNode last{};
    last.pos = cps[n - 1].pos;
    last.half_width = cps[n - 1].half_width;
    last.banking_deg = cps[n - 1].banking_deg;
    last.surface_material = cps[n - 1].surface_material;
    last.texture_page = cps[n - 1].texture_page;
    last.uv_v_scale = cps[n - 1].uv_v_scale;
    last.left_skirt = cps[n - 1].left_skirt;
    last.right_skirt = cps[n - 1].right_skirt;
    out.push_back(last);

    const std::size_t m = out.size();
    for (std::size_t i = 0; i < m; ++i) {
        const auto& prev = out[i == 0 ? 0 : i - 1].pos;
        const auto& next = out[i + 1 < m ? i + 1 : i].pos;
        f64 fx = next[0] - prev[0];
        f64 fy = next[1] - prev[1];
        f64 fz = next[2] - prev[2];
        const f64 flen = std::sqrt(fx * fx + fy * fy + fz * fz);
        if (flen > 1e-6) {
            out[i].fwd = {fx / flen, fy / flen, fz / flen};
        }
    }
    return out;
}

CrossSection make_cross_section(const SampleNode& s, f64 wall_height) {
    // Right vector in XZ perpendicular to forward: (fz, 0, -fx)
    f64 rx = s.fwd[2];
    f64 rz = -s.fwd[0];
    const f64 rlen = std::hypot(rx, rz);
    if (rlen > 1e-6) {
        rx /= rlen;
        rz /= rlen;
    } else {
        rx = 1.0;
        rz = 0.0;
    }

    const f64 bank = s.banking_deg * kDegToRad;
    const f64 dy_edge = std::sin(bank) * s.half_width;
    const f64 hw = std::cos(bank) * s.half_width;

    auto round_pt = [](f64 x, f64 y, f64 z) -> std::array<i32, 3> {
        return {static_cast<i32>(std::llround(x)), static_cast<i32>(std::llround(y)),
                static_cast<i32>(std::llround(z))};
    };

    const f64 lx = s.pos[0] - rx * hw;
    const f64 ly = s.pos[1] - dy_edge;
    const f64 lz = s.pos[2] - rz * hw;

    const f64 cx = s.pos[0];
    const f64 cy = s.pos[1];
    const f64 cz = s.pos[2];

    const f64 rpx = s.pos[0] + rx * hw;
    const f64 rpy = s.pos[1] + dy_edge;
    const f64 rpz = s.pos[2] + rz * hw;

    CrossSection cs{};
    cs.world_v[0] = round_pt(lx - rx * s.left_skirt * 0.45, ly + wall_height, lz - rz * s.left_skirt * 0.45);
    cs.world_v[1] = round_pt(lx, ly, lz);
    cs.world_v[2] = round_pt(cx, cy, cz);
    cs.world_v[3] = round_pt(rpx, rpy, rpz);
    cs.world_v[4] = round_pt(rpx + rx * s.right_skirt * 0.45, rpy + wall_height, rpz + rz * s.right_skirt * 0.45);
    return cs;
}

void emit_ribbon_chunk(EditableTrackDocument& doc, const CrossSection& a, const CrossSection& b,
                       i32 tag, u32 mat_road, u32 tex_page, f32 uv_v_scale,
                       i32 cam_height, i32 hud_sign, bool emit_left_wall, bool emit_right_wall) {
    // Placement origin at average of road corners (integer)
    const i32 ox = (a.world_v[1][0] + a.world_v[3][0] + b.world_v[1][0] + b.world_v[3][0]) / 4;
    const i32 oy = (a.world_v[1][1] + a.world_v[3][1] + b.world_v[1][1] + b.world_v[3][1]) / 4;
    const i32 oz = (a.world_v[1][2] + a.world_v[3][2] + b.world_v[1][2] + b.world_v[3][2]) / 4;

    // Store local vertices using EXACT inverse of (ox + lx, oy - ly, oz + lz)
    // so adjacent chunks share bit-identical world integer coordinates!
    formats::MshSubmesh sub{};
    sub.vertices.reserve(10);
    auto push_v = [&](const std::array<i32, 3>& w) {
        sub.vertices.push_back({w[0] - ox, oy - w[1], w[2] - oz});
    };
    for (int k = 0; k < 5; ++k) push_v(a.world_v[k]); // 0..4
    for (int k = 0; k < 5; ++k) push_v(b.world_v[k]); // 5..9

    const u32 page_off = tex_page * 65536u;
    const i32 uv_v = static_cast<i32>(std::clamp(uv_v_scale, 0.25f, 4.0f) * 62.0f * 256.0f);
    constexpr i32 kUvMax = 254 * 256;
    constexpr i32 kUvMid = 128 * 256;

    auto add_tri = [&](u32 i0, u32 i1, u32 i2, i32 u0, i32 v0, i32 u1, i32 v1, i32 u2, i32 v2,
                       u32 mat) {
        formats::MshPolygon poly{};
        poly.header = (mat << 16) | 0x11u; // opaque textured
        poly.vi0 = i0;
        poly.vi1 = i1;
        poly.vi2 = i2;
        poly.tu0 = u0;
        poly.tv0 = v0;
        poly.tu1 = u1;
        poly.tv1 = v1;
        poly.tu2 = u2;
        poly.tv2 = v2;
        poly.page_offset = page_off;
        sub.polygons.push_back(poly);
    };

    // Winding matches upward-facing road normal in LISA (local Y negated).
    // Left road lane (1, 2, 7, 6)
    add_tri(1, 6, 7, 0, 0, 0, uv_v, kUvMid, uv_v, mat_road);
    add_tri(1, 7, 2, 0, 0, kUvMid, uv_v, kUvMid, 0, mat_road);
    // Right road lane (2, 3, 8, 7)
    add_tri(2, 7, 8, kUvMid, 0, kUvMid, uv_v, kUvMax, uv_v, mat_road);
    add_tri(2, 8, 3, kUvMid, 0, kUvMax, uv_v, kUvMax, 0, mat_road);

    constexpr u32 kBarrierMat = 80u;
    if (emit_left_wall) {
        // Left sloped barrier/bank (0, 1, 6, 5)
        add_tri(0, 5, 6, 0, 0, 0, uv_v, kUvMid, uv_v, kBarrierMat);
        add_tri(0, 6, 1, 0, 0, kUvMid, uv_v, kUvMid, 0, kBarrierMat);
    }
    if (emit_right_wall) {
        // Right sloped barrier/bank (3, 4, 9, 8)
        add_tri(3, 8, 9, kUvMid, 0, kUvMid, uv_v, kUvMax, uv_v, kBarrierMat);
        add_tri(3, 9, 4, kUvMid, 0, kUvMax, uv_v, kUvMax, 0, kBarrierMat);
    }

    const i32 sm_idx = static_cast<i32>(doc.submeshes.size());
    doc.submeshes.push_back(std::move(sub));

    EditablePlacement ep{};
    ep.submesh_index = sm_idx;
    ep.archetype_id = tag;
    ep.vis_region = 0;
    ep.cam_height = cam_height;
    ep.hud_sign = hud_sign;
    ep.pos_x = ox;
    ep.pos_y = oy;
    ep.pos_z = oz;
    doc.placements.push_back(ep);

    // AI .TRI rail vertices are the exact left/right road edges of the leading cross-section.
    formats::TriChunk tri{};
    tri.tag = static_cast<u8>(std::min<u32>(255u, mat_road));
    tri.rail0_vertex = 1; // left_road
    tri.rail1_vertex = 3; // right_road
    tri.split = 0;
    doc.tri_chunks.push_back(tri);
}

} // namespace

bool build_document_from_spline(const SplineTrackProject& project,
                                EditableTrackDocument& out_doc,
                                const EditableTrackDocument* theme_props_source,
                                std::string* error) {
    if (project.mainline.size() < 4) {
        if (error) *error = "Spline mainline requires at least 4 control points";
        return false;
    }
    std::vector<std::size_t> cp_to_sample;
    const auto samples =
        sample_closed_spline(project.mainline, project.target_chunk_length, &cp_to_sample);
    if (samples.size() < 6) {
        if (error) *error = "Sampled spline has fewer than 6 chunks";
        return false;
    }
    if (samples.size() > 440) {
        if (error) *error = "Sampled spline exceeds safe road-chunk budget (440); increase chunk length";
        return false;
    }

    EditableTrackDocument built;
    built.manifest.schema_version = 1;
    built.manifest.id = project.id;
    built.manifest.display_name = project.display_name;
    built.manifest.base_track = std::clamp(project.base_track, 0, 6);
    built.manifest.source = "spline_project";

    // Precompute exact cross-sections once so chunk i's tail == chunk i+1's head.
    std::vector<CrossSection> sections;
    sections.reserve(samples.size());
    for (const auto& s : samples) {
        sections.push_back(make_cross_section(s, project.wall_height));
    }

    const std::size_t n = samples.size();
    std::vector<bool> open_left_wall(n, false);
    std::vector<bool> open_right_wall(n, false);

    auto fork_side_on_right = [&](std::size_t sample_idx, const std::array<f64, 3>& target_pt) {
        const auto& s = samples[sample_idx];
        f64 rx = s.fwd[2];
        f64 rz = -s.fwd[0];
        const f64 dx = target_pt[0] - s.pos[0];
        const f64 dz = target_pt[2] - s.pos[2];
        return (dx * rx + dz * rz) >= 0.0;
    };

    for (const auto& fk : project.forks) {
        if (fk.control_points.empty() || fk.start_node >= project.mainline.size() ||
            fk.end_node >= project.mainline.size() || fk.start_node == fk.end_node) {
            continue;
        }
        const std::size_t si = cp_to_sample[fk.start_node] % n;
        const std::size_t ei = cp_to_sample[fk.end_node] % n;
        const bool start_right = fork_side_on_right(si, fk.control_points.front().pos);
        const bool end_right = fork_side_on_right(ei, fk.control_points.back().pos);
        if (start_right) open_right_wall[si] = true;
        else open_left_wall[si] = true;
        if (end_right) open_right_wall[ei] = true;
        else open_left_wall[ei] = true;
    }

    std::vector<i32> tags(n, 2);
    tags[0] = 0; // Start/finish
    tags[1] = 1; // Direction chunk

    for (std::size_t i = 0; i < n; ++i) {
        const auto& s = samples[i];
        emit_ribbon_chunk(built, sections[i], sections[(i + 1) % n], tags[i],
                          s.surface_material, s.texture_page, s.uv_v_scale, s.cam_height,
                          s.hud_sign, !open_left_wall[i], !open_right_wall[i]);
    }

    // Emit fork shortcuts as auxiliary road chunks (tag 8) with welded start/end edges.
    for (const auto& fk : project.forks) {
        if (fk.control_points.empty() || fk.start_node >= project.mainline.size() ||
            fk.end_node >= project.mainline.size() || fk.start_node == fk.end_node) {
            continue;
        }
        std::vector<SplineControlPoint> path;
        path.push_back(project.mainline[fk.start_node]);
        for (const auto& cp : fk.control_points) path.push_back(cp);
        path.push_back(project.mainline[fk.end_node]);

        const auto fnodes = sample_open_spline(path, project.target_chunk_length);
        if (fnodes.size() < 2) continue;

        std::vector<CrossSection> fsecs;
        fsecs.reserve(fnodes.size());
        for (const auto& sn : fnodes) {
            fsecs.push_back(make_cross_section(sn, project.wall_height * 0.6));
        }

        const std::size_t si = cp_to_sample[fk.start_node] % n;
        const std::size_t ei = cp_to_sample[fk.end_node] % n;
        fsecs.front().world_v[1] = sections[si].world_v[1];
        fsecs.front().world_v[2] = sections[si].world_v[2];
        fsecs.front().world_v[3] = sections[si].world_v[3];
        fsecs.back().world_v[1] = sections[ei].world_v[1];
        fsecs.back().world_v[2] = sections[ei].world_v[2];
        fsecs.back().world_v[3] = sections[ei].world_v[3];

        for (std::size_t k = 0; k + 1 < fsecs.size(); ++k) {
            emit_ribbon_chunk(built, fsecs[k], fsecs[k + 1], 8,
                              fnodes[k].surface_material, fnodes[k].texture_page,
                              fnodes[k].uv_v_scale, 0, 0, false, false);
        }
    }

    // Optional theme props & .POS keyframes
    if (theme_props_source) {
        for (const auto& pr : project.props) {
            if (pr.source_submesh_index < 0 ||
                static_cast<std::size_t>(pr.source_submesh_index) >=
                    theme_props_source->submeshes.size()) {
                continue;
            }
            const i32 sm_idx = static_cast<i32>(built.submeshes.size());
            built.submeshes.push_back(
                theme_props_source->submeshes[static_cast<std::size_t>(pr.source_submesh_index)]);
            const i32 plc_idx = static_cast<i32>(built.placements.size());
            EditablePlacement ep{};
            ep.submesh_index = sm_idx;
            ep.archetype_id = pr.archetype_id;
            ep.pos_x = static_cast<i32>(std::llround(pr.pos[0]));
            ep.pos_y = static_cast<i32>(std::llround(pr.pos[1]));
            ep.pos_z = static_cast<i32>(std::llround(pr.pos[2]));
            built.placements.push_back(ep);
            built.tri_chunks.push_back({});
            if (!pr.keyframes.empty()) {
                formats::PosTrack tr{};
                tr.object_index = static_cast<u32>(plc_idx);
                tr.frame_count = static_cast<i32>(pr.keyframes.size());
                tr.current_frame = 0;
                tr.frames = pr.keyframes;
                built.pos_tracks.push_back(std::move(tr));
            }
        }
    }

    out_doc = std::move(built);
    return true;
}

bool compile_spline_project(const SplineTrackProject& project,
                            EditableTrackDocument& out_doc,
                            CompiledTrackBundle& out_bundle,
                            TrackStats& out_stats,
                            const EditableTrackDocument* theme_props_source,
                            std::string* error) {
    if (!build_document_from_spline(project, out_doc, theme_props_source, error)) {
        return false;
    }
    return compile_editable_track(out_doc, out_bundle, out_stats, error);
}

} // namespace rd::mod_tools
