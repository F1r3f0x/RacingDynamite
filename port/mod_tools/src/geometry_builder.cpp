#include <rd/mod_tools/geometry_builder.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <tuple>

namespace rd::mod_tools {
namespace {

constexpr f64 kPi = 3.14159265358979323846;

struct Vec3 {
    f64 x = 0.0;
    f64 y = 0.0;
    f64 z = 0.0;
};

Vec3 to_vec3(const std::array<i32, 3>& p) noexcept {
    return {static_cast<f64>(p[0]), static_cast<f64>(p[1]), static_cast<f64>(p[2])};
}

Vec3 operator+(Vec3 a, Vec3 b) noexcept { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 operator-(Vec3 a, Vec3 b) noexcept { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 operator*(Vec3 a, f64 s) noexcept { return {a.x * s, a.y * s, a.z * s}; }

Vec3 cross(Vec3 a, Vec3 b) noexcept {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

f64 dot(Vec3 a, Vec3 b) noexcept { return a.x * b.x + a.y * b.y + a.z * b.z; }

f64 length(Vec3 v) noexcept { return std::sqrt(dot(v, v)); }

std::array<i32, 3> to_i32_pt(Vec3 v) noexcept {
    return {
        static_cast<i32>(std::llround(v.x)),
        static_cast<i32>(std::llround(v.y)),
        static_cast<i32>(std::llround(v.z)),
    };
}

std::array<i32, 3> local_to_world_i32(const EditablePlacement& p,
                                      const formats::MshVertex& v) noexcept {
    return {p.pos_x + v.x, p.pos_y - v.y, p.pos_z + v.z};
}

bool within_seam_tol(const std::array<i32, 3>& a, const std::array<i32, 3>& b,
                     i32 tol = 15) noexcept {
    return std::abs(a[0] - b[0]) <= tol && std::abs(a[1] - b[1]) <= tol &&
           std::abs(a[2] - b[2]) <= tol;
}

std::array<f32, 4> inset_uv_rect(const std::array<f32, 4>& raw) noexcept {
    f32 u0 = std::clamp(std::min(raw[0], raw[2]), 0.0f, 255.0f);
    f32 u1 = std::clamp(std::max(raw[0], raw[2]), u0 + 1.0f, 256.0f);
    f32 v0 = std::clamp(std::min(raw[1], raw[3]), 0.0f, 255.0f);
    f32 v1 = std::clamp(std::max(raw[1], raw[3]), v0 + 1.0f, 256.0f);
    const bool is_subtile = (u0 > 0.5f || v0 > 0.5f || u1 < 255.5f || v1 < 255.5f);
    if (is_subtile) {
        if (u1 - u0 >= 4.0f) {
            u0 += 1.0f;
            u1 -= 1.0f;
        }
        if (v1 - v0 >= 4.0f) {
            v0 += 1.0f;
            v1 -= 1.0f;
        }
    } else {
        u1 = std::min(u1, 255.0f);
        v1 = std::min(v1, 255.0f);
    }
    return {u0, v0, u1, v1};
}

std::array<i32, 2> uv_fixed88(const std::array<f32, 4>& rect, f64 s, f64 t) noexcept {
    const f64 sc = std::clamp(s, 0.0, 1.0);
    const f64 tc = std::clamp(t, 0.0, 1.0);
    const f64 u = static_cast<f64>(rect[0]) + (static_cast<f64>(rect[2]) - rect[0]) * sc;
    const f64 v = static_cast<f64>(rect[1]) + (static_cast<f64>(rect[3]) - rect[1]) * tc;
    return {
        std::clamp(static_cast<i32>(std::llround(u * 256.0)), 0, 65535),
        std::clamp(static_cast<i32>(std::llround(v * 256.0)), 0, 65535),
    };
}

u32 brush_header(const GeometryBrush& b) noexcept {
    const u8 op = (b.opcode == 0) ? 0x11u : b.opcode;
    return (b.material << 16) | static_cast<u32>(op);
}

u32 brush_page_offset(const GeometryBrush& b) noexcept { return b.tex_page * 65536u; }

WorldTriangle make_tri(const std::array<i32, 3>& a, const std::array<i32, 3>& b,
                       const std::array<i32, 3>& c, const std::array<i32, 2>& uva,
                       const std::array<i32, 2>& uvb, const std::array<i32, 2>& uvc,
                       const GeometryBrush& brush, const std::array<f64, 3>& desired_normal) {
    WorldTriangle t{};
    t.v = {a, b, c};
    t.uv = {uva, uvb, uvc};
    t.header = brush_header(brush);
    t.page_offset = brush_page_offset(brush);
    orient_world_triangle(t, desired_normal);
    return t;
}

void emit_quad(std::vector<WorldTriangle>& out, const std::array<i32, 3>& p00,
               const std::array<i32, 3>& p10, const std::array<i32, 3>& p11,
               const std::array<i32, 3>& p01, const GeometryBrush& brush,
               const std::array<f64, 3>& desired_normal) {
    const auto rect = inset_uv_rect(brush.uv_rect);
    const auto uv00 = uv_fixed88(rect, 0.0, 0.0);
    const auto uv10 = uv_fixed88(rect, 1.0, 0.0);
    const auto uv11 = uv_fixed88(rect, 1.0, 1.0);
    const auto uv01 = uv_fixed88(rect, 0.0, 1.0);
    out.push_back(make_tri(p00, p10, p11, uv00, uv10, uv11, brush, desired_normal));
    out.push_back(make_tri(p00, p11, p01, uv00, uv11, uv01, brush, desired_normal));
}

struct DirectedEdge {
    std::array<i32, 3> a{};
    std::array<i32, 3> b{};
};

std::vector<DirectedEdge> collect_chunk_drivable_edges(const EditableTrackDocument& doc,
                                                       i32 plc_idx, Vec3* out_centroid = nullptr) {
    std::vector<DirectedEdge> edges;
    if (plc_idx < 0 || static_cast<std::size_t>(plc_idx) >= doc.placements.size()) return edges;
    const auto& p = doc.placements[static_cast<std::size_t>(plc_idx)];
    if (p.submesh_index < 0 || static_cast<std::size_t>(p.submesh_index) >= doc.submeshes.size()) {
        return edges;
    }
    const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
    Vec3 sum{};
    int count = 0;
    for (const auto& poly : sm.polygons) {
        if ((poly.header >> 16) >= 40u) continue;
        if (poly.vi0 >= sm.vertices.size() || poly.vi1 >= sm.vertices.size() ||
            poly.vi2 >= sm.vertices.size()) {
            continue;
        }
        const auto w0 = local_to_world_i32(p, sm.vertices[poly.vi0]);
        const auto w1 = local_to_world_i32(p, sm.vertices[poly.vi1]);
        const auto w2 = local_to_world_i32(p, sm.vertices[poly.vi2]);
        edges.push_back({w0, w1});
        edges.push_back({w1, w2});
        edges.push_back({w2, w0});
        sum = sum + to_vec3(w0) + to_vec3(w1) + to_vec3(w2);
        count += 3;
    }
    if (out_centroid && count > 0) {
        *out_centroid = sum * (1.0 / static_cast<f64>(count));
    }
    return edges;
}

std::vector<DirectedEdge> filter_open_edges_against_world(
    const EditableTrackDocument& doc, i32 self_idx, i32 partner_idx,
    const std::vector<DirectedEdge>& self_edges) {
    // 1. Cancel internal reversed edges within self_edges (<= 15u tolerance).
    std::vector<bool> cancelled(self_edges.size(), false);
    for (std::size_t i = 0; i < self_edges.size(); ++i) {
        if (cancelled[i]) continue;
        for (std::size_t j = i + 1; j < self_edges.size(); ++j) {
            if (cancelled[j]) continue;
            if (within_seam_tol(self_edges[i].a, self_edges[j].b) &&
                within_seam_tol(self_edges[i].b, self_edges[j].a)) {
                cancelled[i] = true;
                cancelled[j] = true;
                break;
            }
        }
    }

    std::vector<DirectedEdge> open;
    open.reserve(self_edges.size());
    for (std::size_t i = 0; i < self_edges.size(); ++i) {
        if (!cancelled[i]) open.push_back(self_edges[i]);
    }
    if (open.empty()) return open;

    // 2. Exclude edges already stitched to any third drivable chunk k != self_idx, partner_idx.
    std::vector<bool> stitched_elsewhere(open.size(), false);
    for (std::size_t k = 0; k < doc.placements.size(); ++k) {
        const i32 ki = static_cast<i32>(k);
        if (ki == self_idx || ki == partner_idx) continue;
        const auto& kp = doc.placements[k];
        if (kp.archetype_id >= 100 || kp.submesh_index < 0 ||
            static_cast<std::size_t>(kp.submesh_index) >= doc.submeshes.size()) {
            continue;
        }
        const auto other_edges = collect_chunk_drivable_edges(doc, ki);
        for (std::size_t oi = 0; oi < open.size(); ++oi) {
            if (stitched_elsewhere[oi]) continue;
            for (const auto& oe : other_edges) {
                if (within_seam_tol(open[oi].a, oe.b) && within_seam_tol(open[oi].b, oe.a)) {
                    stitched_elsewhere[oi] = true;
                    break;
                }
            }
        }
    }

    std::vector<DirectedEdge> result;
    for (std::size_t oi = 0; oi < open.size(); ++oi) {
        if (!stitched_elsewhere[oi]) result.push_back(open[oi]);
    }
    return result;
}

std::vector<std::array<i32, 3>> extract_facing_chain(const std::vector<DirectedEdge>& open_edges,
                                                     Vec3 facing_dir, Vec3 right_dir,
                                                     Vec3 other_centroid) {
    // Select edges whose outward XZ normal faces along facing_dir.
    // For upward-wound triangles (cross(B-A, C-A).y > 0), outward XZ normal of edge a->b is
    // (-(b.z - a.z), 0, (b.x - a.x)).
    std::vector<DirectedEdge> facing;
    for (const auto& e : open_edges) {
        const f64 dx = static_cast<f64>(e.b[0] - e.a[0]);
        const f64 dz = static_cast<f64>(e.b[2] - e.a[2]);
        const f64 elen = std::hypot(dx, dz);
        if (elen < 1e-3) continue;
        const Vec3 n_out{-dz / elen, 0.0, dx / elen};
        if (dot(n_out, facing_dir) > 0.25) {
            facing.push_back(e);
        }
    }

    const std::vector<DirectedEdge>& pool = facing.empty() ? open_edges : facing;
    if (pool.empty()) return {};

    // Group connected edges within 16u into components, then pick the component closest
    // to other_centroid so side edges / far edges are ignored.
    std::vector<int> comp(pool.size(), -1);
    int comp_count = 0;
    for (std::size_t i = 0; i < pool.size(); ++i) {
        if (comp[i] >= 0) continue;
        std::vector<std::size_t> q{i};
        comp[i] = comp_count;
        for (std::size_t qi = 0; qi < q.size(); ++qi) {
            const auto& cur = pool[q[qi]];
            for (std::size_t j = 0; j < pool.size(); ++j) {
                if (comp[j] >= 0) continue;
                const auto& cand = pool[j];
                if (within_seam_tol(cur.a, cand.a) || within_seam_tol(cur.a, cand.b) ||
                    within_seam_tol(cur.b, cand.a) || within_seam_tol(cur.b, cand.b)) {
                    comp[j] = comp_count;
                    q.push_back(j);
                }
            }
        }
        ++comp_count;
    }

    int best_comp = 0;
    f64 best_dist2 = std::numeric_limits<f64>::max();
    for (int c = 0; c < comp_count; ++c) {
        Vec3 mid{};
        int n = 0;
        for (std::size_t i = 0; i < pool.size(); ++i) {
            if (comp[i] != c) continue;
            mid = mid + to_vec3(pool[i].a) + to_vec3(pool[i].b);
            n += 2;
        }
        if (n == 0) continue;
        mid = mid * (1.0 / static_cast<f64>(n));
        const Vec3 d = mid - other_centroid;
        const f64 d2 = d.x * d.x + d.z * d.z;
        if (d2 < best_dist2) {
            best_dist2 = d2;
            best_comp = c;
        }
    }

    std::vector<std::array<i32, 3>> pts;
    auto push_unique = [&](const std::array<i32, 3>& pt) {
        for (const auto& existing : pts) {
            if (existing == pt) return;
        }
        pts.push_back(pt);
    };
    for (std::size_t i = 0; i < pool.size(); ++i) {
        if (comp[i] == best_comp) {
            push_unique(pool[i].a);
            push_unique(pool[i].b);
        }
    }

    // Order monotonically along right_dir so stitching A -> B never twists into a bowtie.
    std::sort(pts.begin(), pts.end(), [&](const std::array<i32, 3>& p0, const std::array<i32, 3>& p1) {
        return dot(to_vec3(p0), right_dir) < dot(to_vec3(p1), right_dir);
    });
    return pts;
}

std::array<f64, 3> auto_desired_normal(const std::array<i32, 3>& a, const std::array<i32, 3>& b,
                                       const std::array<i32, 3>& c,
                                       const std::array<f64, 3>& camera_forward) noexcept {
    const Vec3 n = cross(to_vec3(b) - to_vec3(a), to_vec3(c) - to_vec3(a));
    const f64 nlen = length(n);
    if (nlen > 1e-6 && std::abs(n.y) >= 0.25 * nlen) {
        return {0.0, 1.0, 0.0};
    }
    return {-camera_forward[0], -camera_forward[1], -camera_forward[2]};
}

u32 find_or_add_local_vertex(std::vector<formats::MshVertex>& verts,
                             std::map<std::tuple<i32, i32, i32>, u32>& lookup,
                             const formats::MshVertex& v) {
    const auto key = std::make_tuple(v.x, v.y, v.z);
    if (const auto it = lookup.find(key); it != lookup.end()) {
        return it->second;
    }
    const u32 idx = static_cast<u32>(verts.size());
    verts.push_back(v);
    lookup.emplace(key, idx);
    return idx;
}

} // namespace

void orient_world_triangle(WorldTriangle& tri, const std::array<f64, 3>& desired_normal) noexcept {
    const Vec3 n = cross(to_vec3(tri.v[1]) - to_vec3(tri.v[0]),
                         to_vec3(tri.v[2]) - to_vec3(tri.v[0]));
    const Vec3 d{desired_normal[0], desired_normal[1], desired_normal[2]};
    if (dot(n, d) < 0.0) {
        std::swap(tri.v[1], tri.v[2]);
        std::swap(tri.uv[1], tri.uv[2]);
    }
}

bool build_auto_bridge_between_chunks(const EditableTrackDocument& doc, i32 chunk_a, i32 chunk_b,
                                      const GeometryBrush& road_brush,
                                      const GeometryBrush& wall_brush, bool include_side_walls,
                                      f64 wall_height, std::vector<WorldTriangle>& out_tris,
                                      std::string* error) {
    out_tris.clear();
    if (chunk_a == chunk_b) {
        if (error) *error = "Chunk A and Chunk B must be different placements";
        return false;
    }
    if (chunk_a < 0 || static_cast<std::size_t>(chunk_a) >= doc.placements.size() ||
        chunk_b < 0 || static_cast<std::size_t>(chunk_b) >= doc.placements.size()) {
        if (error) *error = "Invalid Chunk A or Chunk B index";
        return false;
    }

    Vec3 ca{}, cb{};
    const auto edges_a = collect_chunk_drivable_edges(doc, chunk_a, &ca);
    const auto edges_b = collect_chunk_drivable_edges(doc, chunk_b, &cb);
    if (edges_a.empty() || edges_b.empty()) {
        if (error) *error = "Both chunks must contain drivable triangles (material < 40)";
        return false;
    }

    Vec3 gap = cb - ca;
    gap.y = 0.0;
    const f64 gap_len = length(gap);
    if (gap_len < 1e-3) {
        if (error) *error = "Chunk A and Chunk B overlap horizontally";
        return false;
    }
    const Vec3 gap_dir = gap * (1.0 / gap_len);
    const Vec3 right_dir{-gap_dir.z, 0.0, gap_dir.x};

    const auto open_a = filter_open_edges_against_world(doc, chunk_a, chunk_b, edges_a);
    const auto open_b = filter_open_edges_against_world(doc, chunk_b, chunk_a, edges_b);
    if (open_a.empty() || open_b.empty()) {
        if (error) *error = "No open drivable boundary edges found on one or both chunks";
        return false;
    }

    const auto chain_a = extract_facing_chain(open_a, gap_dir, right_dir, cb);
    const auto chain_b = extract_facing_chain(open_b, gap_dir * -1.0, right_dir, ca);
    if (chain_a.size() < 2 || chain_b.size() < 2) {
        if (error) *error = "Could not find at least 2 boundary vertices on each chunk";
        return false;
    }

    const auto rect = inset_uv_rect(road_brush.uv_rect);
    const std::size_t na = chain_a.size();
    const std::size_t nb = chain_b.size();
    auto uv_a = [&](std::size_t i) {
        const f64 s = (na > 1) ? static_cast<f64>(i) / static_cast<f64>(na - 1) : 0.0;
        return uv_fixed88(rect, s, 0.0);
    };
    auto uv_b = [&](std::size_t i) {
        const f64 s = (nb > 1) ? static_cast<f64>(i) / static_cast<f64>(nb - 1) : 0.0;
        return uv_fixed88(rect, s, 1.0);
    };

    std::size_t ia = 0;
    std::size_t ib = 0;
    while (ia + 1 < na || ib + 1 < nb) {
        const bool can_a = (ia + 1 < na);
        const bool can_b = (ib + 1 < nb);
        bool step_a = false;
        if (can_a && can_b) {
            const f64 prog_a = static_cast<f64>(ia + 1) / static_cast<f64>(na - 1);
            const f64 prog_b = static_cast<f64>(ib + 1) / static_cast<f64>(nb - 1);
            step_a = (prog_a <= prog_b);
        } else {
            step_a = can_a;
        }
        if (step_a) {
            out_tris.push_back(make_tri(chain_a[ia], chain_a[ia + 1], chain_b[ib], uv_a(ia),
                                        uv_a(ia + 1), uv_b(ib), road_brush, {0.0, 1.0, 0.0}));
            ++ia;
        } else {
            out_tris.push_back(make_tri(chain_a[ia], chain_b[ib + 1], chain_b[ib], uv_a(ia),
                                        uv_b(ib + 1), uv_b(ib), road_brush, {0.0, 1.0, 0.0}));
            ++ib;
        }
    }

    if (include_side_walls && wall_height > 4.0) {
        GeometryBrush wb = wall_brush;
        if (wb.material < 80u) wb.material = 80u;
        const i32 wh = static_cast<i32>(std::llround(wall_height));

        // Left wall (front of chains, facing inward along +right_dir).
        const auto l0 = chain_a.front();
        const auto l1 = chain_b.front();
        const std::array<i32, 3> l0_top{l0[0], l0[1] + wh, l0[2]};
        const std::array<i32, 3> l1_top{l1[0], l1[1] + wh, l1[2]};
        emit_quad(out_tris, l0, l1, l1_top, l0_top, wb, {right_dir.x, 0.0, right_dir.z});

        // Right wall (back of chains, facing inward along -right_dir).
        const auto r0 = chain_a.back();
        const auto r1 = chain_b.back();
        const std::array<i32, 3> r0_top{r0[0], r0[1] + wh, r0[2]};
        const std::array<i32, 3> r1_top{r1[0], r1[1] + wh, r1[2]};
        emit_quad(out_tris, r1, r0, r0_top, r1_top, wb, {-right_dir.x, 0.0, -right_dir.z});
    }

    if (out_tris.empty()) {
        if (error) *error = "Bridge generation produced no triangles";
        return false;
    }
    return true;
}

void build_primitive_triangles(PrimitiveKind kind, const std::array<i32, 3>& origin_unshifted,
                               const PrimitiveParams& params, const GeometryBrush& road_brush,
                               const GeometryBrush& wall_brush,
                               std::vector<WorldTriangle>& out_tris) {
    out_tris.clear();
    const f64 rad = params.yaw_deg * (kPi / 180.0);
    const Vec3 fwd{std::sin(rad), 0.0, std::cos(rad)};
    const Vec3 right{std::cos(rad), 0.0, -std::sin(rad)};
    const Vec3 up{0.0, 1.0, 0.0};
    const Vec3 org = to_vec3(origin_unshifted);

    const f64 hw = std::max(16.0, params.width) * 0.5;
    const f64 hl = std::max(16.0, params.length) * 0.5;
    const f64 h = std::max(8.0, params.height);
    const f64 wh = std::max(16.0, params.wall_height);

    GeometryBrush wb = wall_brush;
    if (wb.material < 80u) wb.material = 80u;

    const auto b_fl = to_i32_pt(org - right * hw - fwd * hl);
    const auto b_fr = to_i32_pt(org + right * hw - fwd * hl);
    const auto b_br = to_i32_pt(org + right * hw + fwd * hl);
    const auto b_bl = to_i32_pt(org - right * hw + fwd * hl);

    if (kind == PrimitiveKind::road_quad) {
        emit_quad(out_tris, b_fl, b_fr, b_br, b_bl, road_brush, {0.0, 1.0, 0.0});
        if (params.side_walls) {
            const auto l0t = to_i32_pt(to_vec3(b_fl) + up * wh);
            const auto l1t = to_i32_pt(to_vec3(b_bl) + up * wh);
            const auto r0t = to_i32_pt(to_vec3(b_fr) + up * wh);
            const auto r1t = to_i32_pt(to_vec3(b_br) + up * wh);
            emit_quad(out_tris, b_fl, b_bl, l1t, l0t, wb, {right.x, 0.0, right.z});
            emit_quad(out_tris, b_br, b_fr, r0t, r1t, wb, {-right.x, 0.0, -right.z});
        }
    } else if (kind == PrimitiveKind::ramp) {
        const auto t_bl = to_i32_pt(to_vec3(b_bl) + up * h);
        const auto t_br = to_i32_pt(to_vec3(b_br) + up * h);
        // Sloped drivable top.
        emit_quad(out_tris, b_fl, b_fr, t_br, t_bl, road_brush, {0.0, 1.0, 0.0});
        // Solid triangular side skirts + back face.
        const auto wrect = inset_uv_rect(wb.uv_rect);
        const auto uv00 = uv_fixed88(wrect, 0.0, 0.0);
        const auto uv10 = uv_fixed88(wrect, 1.0, 0.0);
        const auto uv11 = uv_fixed88(wrect, 1.0, 1.0);
        out_tris.push_back(
            make_tri(b_fl, b_bl, t_bl, uv00, uv10, uv11, wb, {-right.x, 0.0, -right.z}));
        out_tris.push_back(
            make_tri(b_fr, t_br, b_br, uv00, uv11, uv10, wb, {right.x, 0.0, right.z}));
        emit_quad(out_tris, b_bl, b_br, t_br, t_bl, wb, {fwd.x, 0.0, fwd.z});
        if (params.side_walls) {
            const auto l0t = to_i32_pt(to_vec3(b_fl) + up * wh);
            const auto l1t = to_i32_pt(to_vec3(t_bl) + up * wh);
            const auto r0t = to_i32_pt(to_vec3(b_fr) + up * wh);
            const auto r1t = to_i32_pt(to_vec3(t_br) + up * wh);
            emit_quad(out_tris, b_fl, t_bl, l1t, l0t, wb, {right.x, 0.0, right.z});
            emit_quad(out_tris, t_br, b_fr, r0t, r1t, wb, {-right.x, 0.0, -right.z});
        }
    } else {
        // Box / Wall (5 outward-facing faces: top + 4 sides, sitting flush on origin_y).
        const auto t_fl = to_i32_pt(to_vec3(b_fl) + up * h);
        const auto t_fr = to_i32_pt(to_vec3(b_fr) + up * h);
        const auto t_br = to_i32_pt(to_vec3(b_br) + up * h);
        const auto t_bl = to_i32_pt(to_vec3(b_bl) + up * h);
        emit_quad(out_tris, t_fl, t_fr, t_br, t_bl, road_brush, {0.0, 1.0, 0.0});
        emit_quad(out_tris, b_fl, b_fr, t_fr, t_fl, road_brush, {-fwd.x, 0.0, -fwd.z});
        emit_quad(out_tris, b_br, b_bl, t_bl, t_br, road_brush, {fwd.x, 0.0, fwd.z});
        emit_quad(out_tris, b_bl, b_fl, t_fl, t_bl, road_brush, {-right.x, 0.0, -right.z});
        emit_quad(out_tris, b_fr, b_br, t_br, t_fr, road_brush, {right.x, 0.0, right.z});
    }
}

bool build_plotted_triangles(std::span<const std::array<i32, 3>> world_pts, PlotMode mode,
                             const GeometryBrush& brush, const std::array<f64, 3>& camera_forward,
                             std::vector<WorldTriangle>& out_tris, std::string* error) {
    out_tris.clear();
    const auto rect = inset_uv_rect(brush.uv_rect);
    const auto uv00 = uv_fixed88(rect, 0.0, 0.0);
    const auto uv10 = uv_fixed88(rect, 1.0, 0.0);
    const auto uv11 = uv_fixed88(rect, 1.0, 1.0);
    const auto uv01 = uv_fixed88(rect, 0.0, 1.0);

    if (mode == PlotMode::triangles) {
        if (world_pts.size() < 3) {
            if (error) *error = "Plot at least 3 points for Triangles mode";
            return false;
        }
        for (std::size_t i = 0; i + 2 < world_pts.size(); i += 3) {
            const auto& a = world_pts[i];
            const auto& b = world_pts[i + 1];
            const auto& c = world_pts[i + 2];
            const auto dn = auto_desired_normal(a, b, c, camera_forward);
            out_tris.push_back(make_tri(a, b, c, uv00, uv10, uv11, brush, dn));
        }
    } else if (mode == PlotMode::quads) {
        if (world_pts.size() < 4) {
            if (error) *error = "Plot at least 4 points for Quads mode";
            return false;
        }
        for (std::size_t i = 0; i + 3 < world_pts.size(); i += 4) {
            const auto& p0 = world_pts[i];
            const auto& p1 = world_pts[i + 1];
            const auto& p2 = world_pts[i + 2];
            const auto& p3 = world_pts[i + 3];
            const auto dn = auto_desired_normal(p0, p1, p2, camera_forward);
            out_tris.push_back(make_tri(p0, p1, p2, uv00, uv10, uv11, brush, dn));
            out_tris.push_back(make_tri(p0, p2, p3, uv00, uv11, uv01, brush, dn));
        }
    } else {
        if (world_pts.size() < 4) {
            if (error) *error = "Plot at least 4 points for Quad Strip mode";
            return false;
        }
        for (std::size_t i = 0; i + 3 < world_pts.size(); i += 2) {
            const auto& p0 = world_pts[i];
            const auto& p1 = world_pts[i + 1];
            const auto& p2 = world_pts[i + 2];
            const auto& p3 = world_pts[i + 3];
            const auto dn = auto_desired_normal(p0, p1, p3, camera_forward);
            out_tris.push_back(make_tri(p0, p1, p3, uv00, uv10, uv11, brush, dn));
            out_tris.push_back(make_tri(p0, p3, p2, uv00, uv11, uv01, brush, dn));
        }
    }
    return !out_tris.empty();
}

formats::MshSubmesh append_world_triangles_to_submesh(const EditablePlacement& target_plc,
                                                      const formats::MshSubmesh& base_sub,
                                                      std::span<const WorldTriangle> tris) {
    formats::MshSubmesh out = base_sub;
    std::map<std::tuple<i32, i32, i32>, u32> lookup;
    for (std::size_t i = 0; i < out.vertices.size(); ++i) {
        const auto& v = out.vertices[i];
        lookup.emplace(std::make_tuple(v.x, v.y, v.z), static_cast<u32>(i));
    }

    for (const auto& t : tris) {
        u32 idx[3]{};
        for (int k = 0; k < 3; ++k) {
            const formats::MshVertex lv{
                t.v[k][0] - target_plc.pos_x,
                target_plc.pos_y - t.v[k][1],
                t.v[k][2] - target_plc.pos_z,
            };
            idx[k] = find_or_add_local_vertex(out.vertices, lookup, lv);
        }
        formats::MshPolygon poly{};
        poly.header = t.header;
        poly.vi0 = idx[0];
        poly.vi1 = idx[1];
        poly.vi2 = idx[2];
        poly.tu0 = t.uv[0][0];
        poly.tv0 = t.uv[0][1];
        poly.tu1 = t.uv[1][0];
        poly.tv1 = t.uv[1][1];
        poly.tu2 = t.uv[2][0];
        poly.tv2 = t.uv[2][1];
        poly.page_offset = t.page_offset;
        out.polygons.push_back(poly);
    }
    return out;
}

void create_standalone_submesh_from_world_triangles(std::span<const WorldTriangle> tris,
                                                    formats::MshSubmesh& out_sub,
                                                    std::array<i32, 3>& out_origin) {
    out_sub = {};
    out_origin = {0, 0, 0};
    if (tris.empty()) return;

    i32 min_x = std::numeric_limits<i32>::max(), max_x = std::numeric_limits<i32>::min();
    i32 min_y = std::numeric_limits<i32>::max(), max_y = std::numeric_limits<i32>::min();
    i32 min_z = std::numeric_limits<i32>::max(), max_z = std::numeric_limits<i32>::min();
    for (const auto& t : tris) {
        for (const auto& p : t.v) {
            min_x = std::min(min_x, p[0]);
            max_x = std::max(max_x, p[0]);
            min_y = std::min(min_y, p[1]);
            max_y = std::max(max_y, p[1]);
            min_z = std::min(min_z, p[2]);
            max_z = std::max(max_z, p[2]);
        }
    }
    out_origin = {(min_x + max_x) / 2, (min_y + max_y) / 2, (min_z + max_z) / 2};
    EditablePlacement tmp{};
    tmp.pos_x = out_origin[0];
    tmp.pos_y = out_origin[1];
    tmp.pos_z = out_origin[2];
    out_sub = append_world_triangles_to_submesh(tmp, out_sub, tris);
}

bool collect_unique_vertices_from_faces(const EditableTrackDocument& doc,
                                        std::span<const SelectedFace> faces,
                                        std::vector<SelectedVertexRef>& out_verts,
                                        std::array<i32, 3>& out_center) {
    out_verts.clear();
    out_center = {0, 0, 0};
    if (faces.empty()) return false;

    std::set<std::pair<i32, i32>> seen;
    i32 min_x = std::numeric_limits<i32>::max(), max_x = std::numeric_limits<i32>::min();
    i32 min_y = std::numeric_limits<i32>::max(), max_y = std::numeric_limits<i32>::min();
    i32 min_z = std::numeric_limits<i32>::max(), max_z = std::numeric_limits<i32>::min();

    for (const auto& f : faces) {
        if (f.placement_index < 0 ||
            static_cast<std::size_t>(f.placement_index) >= doc.placements.size()) {
            continue;
        }
        const auto& p = doc.placements[static_cast<std::size_t>(f.placement_index)];
        if (p.submesh_index < 0 ||
            static_cast<std::size_t>(p.submesh_index) >= doc.submeshes.size()) {
            continue;
        }
        const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
        if (f.poly_index < 0 || static_cast<std::size_t>(f.poly_index) >= sm.polygons.size()) {
            continue;
        }
        const auto& poly = sm.polygons[static_cast<std::size_t>(f.poly_index)];
        const u32 vis[3] = {poly.vi0, poly.vi1, poly.vi2};
        for (u32 vi : vis) {
            if (vi >= sm.vertices.size()) continue;
            const i32 vi32 = static_cast<i32>(vi);
            if (!seen.insert({f.placement_index, vi32}).second) continue;
            out_verts.push_back({f.placement_index, vi32});
            const auto wp = local_to_world_i32(p, sm.vertices[vi]);
            min_x = std::min(min_x, wp[0]);
            max_x = std::max(max_x, wp[0]);
            min_y = std::min(min_y, wp[1]);
            max_y = std::max(max_y, wp[1]);
            min_z = std::min(min_z, wp[2]);
            max_z = std::max(max_z, wp[2]);
        }
    }

    if (out_verts.empty()) return false;
    out_center = {(min_x + max_x) / 2, (min_y + max_y) / 2, (min_z + max_z) / 2};
    return true;
}

std::vector<VertexEdit> build_face_group_vertex_edits(const EditableTrackDocument& doc,
                                                      std::span<const SelectedFace> faces,
                                                      i32 dx, i32 dy_up, i32 dz,
                                                      bool seam_lock) {
    std::vector<VertexEdit> edits;
    std::vector<SelectedVertexRef> base_verts;
    std::array<i32, 3> center{};
    if (!collect_unique_vertices_from_faces(doc, faces, base_verts, center)) {
        return edits;
    }

    const i32 ldx = dx;
    const i32 ldy = -dy_up; // LISA local Y is negated relative to world up
    const i32 ldz = dz;

    std::set<std::pair<i32, i32>> emitted;
    auto emit_vert = [&](i32 plc_idx, i32 vert_idx) {
        if (!emitted.insert({plc_idx, vert_idx}).second) return;
        const auto& p = doc.placements[static_cast<std::size_t>(plc_idx)];
        const auto& v = doc.submeshes[static_cast<std::size_t>(p.submesh_index)]
                            .vertices[static_cast<std::size_t>(vert_idx)];
        edits.push_back({plc_idx, vert_idx, v, {v.x + ldx, v.y + ldy, v.z + ldz}});
    };

    std::vector<std::array<i32, 3>> road_world_pts;
    for (const auto& ref : base_verts) {
        emit_vert(ref.placement_index, ref.vertex_index);
        if (seam_lock) {
            const auto& p = doc.placements[static_cast<std::size_t>(ref.placement_index)];
            if (p.archetype_id < 100) {
                const auto& v = doc.submeshes[static_cast<std::size_t>(p.submesh_index)]
                                    .vertices[static_cast<std::size_t>(ref.vertex_index)];
                road_world_pts.push_back(local_to_world_i32(p, v));
            }
        }
    }

    if (seam_lock && !road_world_pts.empty()) {
        for (std::size_t pi = 0; pi < doc.placements.size(); ++pi) {
            const auto& p = doc.placements[pi];
            if (p.archetype_id >= 100 || p.submesh_index < 0 ||
                static_cast<std::size_t>(p.submesh_index) >= doc.submeshes.size()) {
                continue;
            }
            const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
            for (std::size_t vi = 0; vi < sm.vertices.size(); ++vi) {
                const i32 pi32 = static_cast<i32>(pi);
                const i32 vi32 = static_cast<i32>(vi);
                if (emitted.count({pi32, vi32})) continue;
                const auto wp = local_to_world_i32(p, sm.vertices[vi]);
                for (const auto& rw : road_world_pts) {
                    if (within_seam_tol(wp, rw, 15)) {
                        emit_vert(pi32, vi32);
                        break;
                    }
                }
            }
        }
    }

    return edits;
}

std::array<i32, 3> rotate_point_around_axis(const std::array<i32, 3>& pt,
                                            const std::array<f64, 3>& pivot, int axis,
                                            f64 angle_rad) noexcept {
    if (axis < 0 || axis > 2 || std::abs(angle_rad) <= 1e-12) return pt;
    const f64 dx = static_cast<f64>(pt[0]) - pivot[0];
    const f64 dy = static_cast<f64>(pt[1]) - pivot[1];
    const f64 dz = static_cast<f64>(pt[2]) - pivot[2];
    const f64 c = std::cos(angle_rad);
    const f64 s = std::sin(angle_rad);
    f64 rx = dx, ry = dy, rz = dz;
    if (axis == 0) {
        // u=(0,1,0), v=(0,0,1), u x v = +X
        ry = dy * c - dz * s;
        rz = dy * s + dz * c;
    } else if (axis == 1) {
        // u=(0,0,1), v=(1,0,0), u x v = +Y
        rz = dz * c - dx * s;
        rx = dz * s + dx * c;
    } else {
        // u=(1,0,0), v=(0,1,0), u x v = +Z
        rx = dx * c - dy * s;
        ry = dx * s + dy * c;
    }
    return {
        static_cast<i32>(std::llround(pivot[0] + rx)),
        static_cast<i32>(std::llround(pivot[1] + ry)),
        static_cast<i32>(std::llround(pivot[2] + rz)),
    };
}

std::array<i32, 3> scale_point_around_pivot(const std::array<i32, 3>& pt,
                                            const std::array<f64, 3>& pivot,
                                            const std::array<f64, 3>& scale) noexcept {
    const f64 sx = std::clamp(scale[0], 0.05, 20.0);
    const f64 sy = std::clamp(scale[1], 0.05, 20.0);
    const f64 sz = std::clamp(scale[2], 0.05, 20.0);
    return {
        static_cast<i32>(std::llround(pivot[0] + (static_cast<f64>(pt[0]) - pivot[0]) * sx)),
        static_cast<i32>(std::llround(pivot[1] + (static_cast<f64>(pt[1]) - pivot[1]) * sy)),
        static_cast<i32>(std::llround(pivot[2] + (static_cast<f64>(pt[2]) - pivot[2]) * sz)),
    };
}

formats::MshSubmesh transform_submesh_around_pivot(const EditablePlacement& plc,
                                                   const formats::MshSubmesh& base_sub,
                                                   const std::array<f64, 3>& pivot_unshifted,
                                                   int rotate_axis, f64 rotate_angle_rad,
                                                   const std::array<f64, 3>& scale) {
    formats::MshSubmesh out = base_sub;
    const bool do_rot = (rotate_axis >= 0 && rotate_axis <= 2 && std::abs(rotate_angle_rad) > 1e-9);
    const bool do_scl = (std::abs(scale[0] - 1.0) > 1e-9 || std::abs(scale[1] - 1.0) > 1e-9 ||
                         std::abs(scale[2] - 1.0) > 1e-9);
    if (!do_rot && !do_scl) return out;
    for (auto& v : out.vertices) {
        std::array<i32, 3> wp = local_to_world_i32(plc, v);
        if (do_rot) wp = rotate_point_around_axis(wp, pivot_unshifted, rotate_axis, rotate_angle_rad);
        if (do_scl) wp = scale_point_around_pivot(wp, pivot_unshifted, scale);
        v.x = wp[0] - plc.pos_x;
        v.y = plc.pos_y - wp[1];
        v.z = wp[2] - plc.pos_z;
    }
    return out;
}

std::vector<VertexEdit> build_face_group_transform_edits(const EditableTrackDocument& doc,
                                                         std::span<const SelectedFace> faces,
                                                         const std::array<f64, 3>& pivot_unshifted,
                                                         int rotate_axis, f64 rotate_angle_rad,
                                                         const std::array<f64, 3>& scale,
                                                         bool seam_lock) {
    std::vector<VertexEdit> edits;
    std::vector<SelectedVertexRef> base_verts;
    std::array<i32, 3> center{};
    if (!collect_unique_vertices_from_faces(doc, faces, base_verts, center)) {
        return edits;
    }
    const bool do_rot = (rotate_axis >= 0 && rotate_axis <= 2 && std::abs(rotate_angle_rad) > 1e-9);
    const bool do_scl = (std::abs(scale[0] - 1.0) > 1e-9 || std::abs(scale[1] - 1.0) > 1e-9 ||
                         std::abs(scale[2] - 1.0) > 1e-9);
    if (!do_rot && !do_scl) return edits;

    std::set<std::pair<i32, i32>> emitted;
    auto emit_vert = [&](i32 plc_idx, i32 vert_idx) {
        if (!emitted.insert({plc_idx, vert_idx}).second) return;
        const auto& p = doc.placements[static_cast<std::size_t>(plc_idx)];
        const auto& v = doc.submeshes[static_cast<std::size_t>(p.submesh_index)]
                            .vertices[static_cast<std::size_t>(vert_idx)];
        std::array<i32, 3> wp = local_to_world_i32(p, v);
        if (do_rot) wp = rotate_point_around_axis(wp, pivot_unshifted, rotate_axis, rotate_angle_rad);
        if (do_scl) wp = scale_point_around_pivot(wp, pivot_unshifted, scale);
        const formats::MshVertex nv{wp[0] - p.pos_x, p.pos_y - wp[1], wp[2] - p.pos_z};
        if (nv.x != v.x || nv.y != v.y || nv.z != v.z) {
            edits.push_back({plc_idx, vert_idx, v, nv});
        }
    };

    std::vector<std::array<i32, 3>> road_world_pts;
    for (const auto& ref : base_verts) {
        emit_vert(ref.placement_index, ref.vertex_index);
        if (seam_lock) {
            const auto& p = doc.placements[static_cast<std::size_t>(ref.placement_index)];
            if (p.archetype_id < 100) {
                const auto& v = doc.submeshes[static_cast<std::size_t>(p.submesh_index)]
                                    .vertices[static_cast<std::size_t>(ref.vertex_index)];
                road_world_pts.push_back(local_to_world_i32(p, v));
            }
        }
    }

    if (seam_lock && !road_world_pts.empty()) {
        for (std::size_t pi = 0; pi < doc.placements.size(); ++pi) {
            const auto& p = doc.placements[pi];
            if (p.archetype_id >= 100 || p.submesh_index < 0 ||
                static_cast<std::size_t>(p.submesh_index) >= doc.submeshes.size()) {
                continue;
            }
            const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
            for (std::size_t vi = 0; vi < sm.vertices.size(); ++vi) {
                const i32 pi32 = static_cast<i32>(pi);
                const i32 vi32 = static_cast<i32>(vi);
                if (emitted.count({pi32, vi32})) continue;
                const auto wp = local_to_world_i32(p, sm.vertices[vi]);
                for (const auto& rw : road_world_pts) {
                    if (within_seam_tol(wp, rw, 15)) {
                        emit_vert(pi32, vi32);
                        break;
                    }
                }
            }
        }
    }

    return edits;
}

bool extract_world_triangles_from_faces(const EditableTrackDocument& doc,
                                        std::span<const SelectedFace> faces,
                                        std::vector<WorldTriangle>& out_tris,
                                        std::array<i32, 3>& out_center) {
    out_tris.clear();
    out_center = {0, 0, 0};
    if (faces.empty()) return false;

    std::vector<SelectedFace> unique_faces;
    unique_faces.reserve(faces.size());
    for (const auto& f : faces) {
        if (std::find(unique_faces.begin(), unique_faces.end(), f) == unique_faces.end()) {
            unique_faces.push_back(f);
        }
    }

    i32 min_x = std::numeric_limits<i32>::max(), max_x = std::numeric_limits<i32>::min();
    i32 min_y = std::numeric_limits<i32>::max(), max_y = std::numeric_limits<i32>::min();
    i32 min_z = std::numeric_limits<i32>::max(), max_z = std::numeric_limits<i32>::min();

    for (const auto& f : unique_faces) {
        if (f.placement_index < 0 ||
            static_cast<std::size_t>(f.placement_index) >= doc.placements.size()) {
            continue;
        }
        const auto& p = doc.placements[static_cast<std::size_t>(f.placement_index)];
        if (p.submesh_index < 0 ||
            static_cast<std::size_t>(p.submesh_index) >= doc.submeshes.size()) {
            continue;
        }
        const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
        if (f.poly_index < 0 || static_cast<std::size_t>(f.poly_index) >= sm.polygons.size()) {
            continue;
        }
        const auto& poly = sm.polygons[static_cast<std::size_t>(f.poly_index)];
        if (poly.vi0 >= sm.vertices.size() || poly.vi1 >= sm.vertices.size() ||
            poly.vi2 >= sm.vertices.size()) {
            continue;
        }
        WorldTriangle t{};
        t.v[0] = local_to_world_i32(p, sm.vertices[poly.vi0]);
        t.v[1] = local_to_world_i32(p, sm.vertices[poly.vi1]);
        t.v[2] = local_to_world_i32(p, sm.vertices[poly.vi2]);
        t.uv[0] = {poly.tu0, poly.tv0};
        t.uv[1] = {poly.tu1, poly.tv1};
        t.uv[2] = {poly.tu2, poly.tv2};
        t.header = poly.header;
        t.page_offset = poly.page_offset;
        for (const auto& wp : t.v) {
            min_x = std::min(min_x, wp[0]);
            max_x = std::max(max_x, wp[0]);
            min_y = std::min(min_y, wp[1]);
            max_y = std::max(max_y, wp[1]);
            min_z = std::min(min_z, wp[2]);
            max_z = std::max(max_z, wp[2]);
        }
        out_tris.push_back(t);
    }

    if (out_tris.empty()) return false;
    out_center = {(min_x + max_x) / 2, (min_y + max_y) / 2, (min_z + max_z) / 2};
    return true;
}

std::vector<WorldTriangle> translate_world_triangles(std::span<const WorldTriangle> tris,
                                                     const std::array<i32, 3>& delta) {
    std::vector<WorldTriangle> out;
    out.reserve(tris.size());
    for (auto t : tris) {
        for (auto& wp : t.v) {
            wp[0] += delta[0];
            wp[1] += delta[1];
            wp[2] += delta[2];
        }
        out.push_back(t);
    }
    return out;
}

bool delete_polygons_from_submesh(const formats::MshSubmesh& base_sub,
                                  std::span<const i32> poly_indices,
                                  formats::MshSubmesh& out_sub) {
    if (poly_indices.empty() || base_sub.polygons.empty()) return false;
    std::vector<bool> drop(base_sub.polygons.size(), false);
    std::size_t dropped = 0;
    for (i32 idx : poly_indices) {
        if (idx >= 0 && static_cast<std::size_t>(idx) < drop.size() &&
            !drop[static_cast<std::size_t>(idx)]) {
            drop[static_cast<std::size_t>(idx)] = true;
            ++dropped;
        }
    }
    if (dropped == 0) return false;

    out_sub = {};
    out_sub.vertices = base_sub.vertices;
    out_sub.polygons.reserve(base_sub.polygons.size() - dropped);
    for (std::size_t i = 0; i < base_sub.polygons.size(); ++i) {
        if (!drop[i]) out_sub.polygons.push_back(base_sub.polygons[i]);
    }

    // Compact orphaned vertices and remap remaining polygon indices.
    std::vector<bool> used(out_sub.vertices.size(), false);
    for (const auto& poly : out_sub.polygons) {
        if (poly.vi0 < used.size()) used[poly.vi0] = true;
        if (poly.vi1 < used.size()) used[poly.vi1] = true;
        if (poly.vi2 < used.size()) used[poly.vi2] = true;
    }
    std::vector<u32> remap(out_sub.vertices.size(), 0u);
    std::vector<formats::MshVertex> compacted;
    compacted.reserve(out_sub.vertices.size());
    for (std::size_t i = 0; i < out_sub.vertices.size(); ++i) {
        if (used[i]) {
            remap[i] = static_cast<u32>(compacted.size());
            compacted.push_back(out_sub.vertices[i]);
        }
    }
    for (auto& poly : out_sub.polygons) {
        if (poly.vi0 < remap.size()) poly.vi0 = remap[poly.vi0];
        if (poly.vi1 < remap.size()) poly.vi1 = remap[poly.vi1];
        if (poly.vi2 < remap.size()) poly.vi2 = remap[poly.vi2];
    }
    out_sub.vertices = std::move(compacted);
    return true;
}

bool flip_polygons_winding(const formats::MshSubmesh& base_sub,
                           std::span<const i32> poly_indices,
                           formats::MshSubmesh& out_sub) {
    if (poly_indices.empty() || base_sub.polygons.empty()) return false;
    std::vector<bool> mark(base_sub.polygons.size(), false);
    std::size_t flipped = 0;
    for (i32 idx : poly_indices) {
        if (idx >= 0 && static_cast<std::size_t>(idx) < mark.size() &&
            !mark[static_cast<std::size_t>(idx)]) {
            mark[static_cast<std::size_t>(idx)] = true;
            ++flipped;
        }
    }
    if (flipped == 0) return false;
    out_sub = base_sub;
    for (std::size_t i = 0; i < out_sub.polygons.size(); ++i) {
        if (!mark[i]) continue;
        auto& poly = out_sub.polygons[i];
        std::swap(poly.vi1, poly.vi2);
        std::swap(poly.tu1, poly.tu2);
        std::swap(poly.tv1, poly.tv2);
    }
    return true;
}

bool delete_polygon_from_submesh(const formats::MshSubmesh& base_sub, i32 poly_index,
                                 formats::MshSubmesh& out_sub) {
    const std::array<i32, 1> single{poly_index};
    return delete_polygons_from_submesh(base_sub, single, out_sub);
}

bool flip_polygon_winding(const formats::MshSubmesh& base_sub, i32 poly_index,
                          formats::MshSubmesh& out_sub) {
    const std::array<i32, 1> single{poly_index};
    return flip_polygons_winding(base_sub, single, out_sub);
}

bool subdivide_polygon(const formats::MshSubmesh& base_sub, i32 poly_index,
                       formats::MshSubmesh& out_sub) {
    if (poly_index < 0 || static_cast<std::size_t>(poly_index) >= base_sub.polygons.size()) {
        return false;
    }
    const auto& src = base_sub.polygons[static_cast<std::size_t>(poly_index)];
    if (src.vi0 >= base_sub.vertices.size() || src.vi1 >= base_sub.vertices.size() ||
        src.vi2 >= base_sub.vertices.size()) {
        return false;
    }
    out_sub = base_sub;
    std::map<std::tuple<i32, i32, i32>, u32> lookup;
    for (std::size_t i = 0; i < out_sub.vertices.size(); ++i) {
        const auto& v = out_sub.vertices[i];
        lookup.emplace(std::make_tuple(v.x, v.y, v.z), static_cast<u32>(i));
    }

    const auto& v0 = base_sub.vertices[src.vi0];
    const auto& v1 = base_sub.vertices[src.vi1];
    const auto& v2 = base_sub.vertices[src.vi2];
    auto mid_v = [](const formats::MshVertex& a, const formats::MshVertex& b) {
        return formats::MshVertex{
            static_cast<i32>(std::llround((static_cast<f64>(a.x) + b.x) * 0.5)),
            static_cast<i32>(std::llround((static_cast<f64>(a.y) + b.y) * 0.5)),
            static_cast<i32>(std::llround((static_cast<f64>(a.z) + b.z) * 0.5)),
        };
    };

    const u32 m01 = find_or_add_local_vertex(out_sub.vertices, lookup, mid_v(v0, v1));
    const u32 m12 = find_or_add_local_vertex(out_sub.vertices, lookup, mid_v(v1, v2));
    const u32 m20 = find_or_add_local_vertex(out_sub.vertices, lookup, mid_v(v2, v0));

    const i32 u01 = (src.tu0 + src.tu1) / 2, tv01 = (src.tv0 + src.tv1) / 2;
    const i32 u12 = (src.tu1 + src.tu2) / 2, tv12 = (src.tv1 + src.tv2) / 2;
    const i32 u20 = (src.tu2 + src.tu0) / 2, tv20 = (src.tv2 + src.tv0) / 2;

    auto make_sub = [&](u32 a, i32 ua, i32 va, u32 b, i32 ub, i32 vb, u32 c, i32 uc, i32 vc) {
        formats::MshPolygon p = src;
        p.vi0 = a;
        p.vi1 = b;
        p.vi2 = c;
        p.tu0 = ua;
        p.tv0 = va;
        p.tu1 = ub;
        p.tv1 = vb;
        p.tu2 = uc;
        p.tv2 = vc;
        return p;
    };

    // Replace src with corner 0, append the other 3 sub-triangles.
    out_sub.polygons[static_cast<std::size_t>(poly_index)] =
        make_sub(src.vi0, src.tu0, src.tv0, m01, u01, tv01, m20, u20, tv20);
    out_sub.polygons.push_back(make_sub(m01, u01, tv01, src.vi1, src.tu1, src.tv1, m12, u12, tv12));
    out_sub.polygons.push_back(make_sub(m20, u20, tv20, m12, u12, tv12, src.vi2, src.tu2, src.tv2));
    out_sub.polygons.push_back(make_sub(m01, u01, tv01, m12, u12, tv12, m20, u20, tv20));
    return true;
}

bool find_nearest_mesh_vertex(const EditableTrackDocument& doc,
                              const std::array<f64, 3>& world_unshifted, f64 max_radius,
                              i32 ignore_placement, std::array<i32, 3>& out_world_pt,
                              i32* out_placement, i32* out_vertex) {
    f64 best_d2 = max_radius * max_radius;
    bool found = false;
    i32 best_plc = -1;
    i32 best_vert = -1;
    std::array<i32, 3> best_pt{};

    for (std::size_t pi = 0; pi < doc.placements.size(); ++pi) {
        if (static_cast<i32>(pi) == ignore_placement) continue;
        const auto& p = doc.placements[pi];
        if (p.submesh_index < 0 ||
            static_cast<std::size_t>(p.submesh_index) >= doc.submeshes.size()) {
            continue;
        }
        const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
        for (std::size_t vi = 0; vi < sm.vertices.size(); ++vi) {
            const auto wp = local_to_world_i32(p, sm.vertices[vi]);
            const f64 dx = static_cast<f64>(wp[0]) - world_unshifted[0];
            const f64 dy = static_cast<f64>(wp[1]) - world_unshifted[1];
            const f64 dz = static_cast<f64>(wp[2]) - world_unshifted[2];
            const f64 d2 = dx * dx + dy * dy + dz * dz;
            if (d2 <= best_d2) {
                best_d2 = d2;
                best_pt = wp;
                best_plc = static_cast<i32>(pi);
                best_vert = static_cast<i32>(vi);
                found = true;
            }
        }
    }
    if (!found) return false;
    out_world_pt = best_pt;
    if (out_placement) *out_placement = best_plc;
    if (out_vertex) *out_vertex = best_vert;
    return true;
}

i32 find_nearest_road_vis_region(const EditableTrackDocument& doc,
                                 const std::array<f64, 3>& world_unshifted) {
    f64 best_d2 = std::numeric_limits<f64>::max();
    i32 best_vis = 0;
    for (const auto& p : doc.placements) {
        if (p.archetype_id > 50) continue;
        const f64 dx = static_cast<f64>(p.pos_x) - world_unshifted[0];
        const f64 dy = static_cast<f64>(p.pos_y) - world_unshifted[1];
        const f64 dz = static_cast<f64>(p.pos_z) - world_unshifted[2];
        const f64 d2 = dx * dx + dy * dy + dz * dz;
        if (d2 < best_d2) {
            best_d2 = d2;
            best_vis = p.vis_region;
        }
    }
    return best_vis;
}

} // namespace rd::mod_tools
