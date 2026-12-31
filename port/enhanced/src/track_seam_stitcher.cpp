#include <rd/enhanced/track_seam_stitcher.hpp>

#include <rd/core/foundation/chunk_reader.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace rd::enhanced {
namespace {

using Vec3 = std::array<f64, 3>;

inline Vec3 vsub(const Vec3& a, const Vec3& b) noexcept {
    return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}

inline Vec3 vadd(const Vec3& a, const Vec3& b) noexcept {
    return {a[0] + b[0], a[1] + b[1], a[2] + b[2]};
}

inline Vec3 vscale(const Vec3& a, f64 s) noexcept {
    return {a[0] * s, a[1] * s, a[2] * s};
}

inline f64 vdot(const Vec3& a, const Vec3& b) noexcept {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

inline Vec3 vcross(const Vec3& a, const Vec3& b) noexcept {
    return {
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    };
}

inline f64 vnorm(const Vec3& a) noexcept {
    return std::sqrt(vdot(a, a));
}

inline f64 vdist(const Vec3& a, const Vec3& b) noexcept {
    return vnorm(vsub(a, b));
}

inline bool vnormalize(const Vec3& a, Vec3& out) noexcept {
    const f64 len = vnorm(a);
    if (len <= 1e-6) {
        out = {0.0, 0.0, 0.0};
        return false;
    }
    const f64 inv = 1.0 / len;
    out = {a[0] * inv, a[1] * inv, a[2] * inv};
    return true;
}

inline i32 floor_div(i32 coord, i32 cell) noexcept {
    return (coord >= 0) ? (coord / cell) : -((-coord + cell - 1) / cell);
}

inline i32 floor_div_f64(f64 coord, i32 cell) noexcept {
    return static_cast<i32>(std::floor(coord / static_cast<f64>(cell)));
}

inline f64 project_clamped_t(const Vec3& p, const Vec3& a, const Vec3& b) noexcept {
    const Vec3 ab = vsub(b, a);
    const f64 l2 = vdot(ab, ab);
    if (l2 < 1e-9) return 0.0;
    return std::clamp(vdot(vsub(p, a), ab) / l2, 0.0, 1.0);
}

inline f64 point_to_segment_dist(const Vec3& p, const Vec3& a, const Vec3& b) noexcept {
    const f64 t = project_clamped_t(p, a, b);
    const Vec3 q = vadd(a, vscale(vsub(b, a), t));
    return vdist(p, q);
}

inline i32 polygon_vertex_count(u8 opcode) noexcept {
    switch (opcode) {
    case 1:
    case 2:
    case 7:
    case 8: return 1;
    case 11:
    case 12:
    case 13: return 2;
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23: return 3;
    default: return 0;
    }
}

struct Cell3Key {
    i32 x = 0, y = 0, z = 0;
    bool operator==(const Cell3Key&) const = default;
};

struct Cell3Hash {
    std::size_t operator()(const Cell3Key& k) const noexcept {
        std::size_t h = static_cast<std::size_t>(k.x) * 73856093u;
        h ^= static_cast<std::size_t>(k.y) * 19349663u;
        h ^= static_cast<std::size_t>(k.z) * 83492791u;
        return h;
    }
};

struct Cell2Key {
    i32 x = 0, z = 0;
    bool operator==(const Cell2Key&) const = default;
};

struct Cell2Hash {
    std::size_t operator()(const Cell2Key& k) const noexcept {
        std::size_t h = static_cast<std::size_t>(k.x) * 73856093u;
        h ^= static_cast<std::size_t>(k.z) * 83492791u;
        return h;
    }
};

inline u64 pack_edge(u32 u, u32 v) noexcept {
    return (static_cast<u64>(u) << 32) | static_cast<u64>(v);
}

inline u32 edge_u(u64 key) noexcept { return static_cast<u32>(key >> 32); }
inline u32 edge_v(u64 key) noexcept { return static_cast<u32>(key & 0xffffffffu); }

struct EdgeInfo {
    u32 count = 0;
    u32 src_obj_idx = 0;
    u32 src_uv_byte_offset = 0;
    std::array<u8, 3> edge_vi{};
    Vec3 pa{};
    Vec3 pb{};
    Vec3 normal{};
    i32 bucket_bias = 0;
};

StitchTriangle make_stitch_tri(const Vec3& p0, const Vec3& p1, const Vec3& p2,
                               const EdgeInfo& src) noexcept {
    StitchTriangle st{};
    st.world_pos = {p0, p1, p2};
    st.src_obj_idx = src.src_obj_idx;
    st.src_uv_byte_offset = src.src_uv_byte_offset;
    st.edge_vi = src.edge_vi;
    st.uv_t = {
        static_cast<f32>(project_clamped_t(p0, src.pa, src.pb)),
        static_cast<f32>(project_clamped_t(p1, src.pa, src.pb)),
        static_cast<f32>(project_clamped_t(p2, src.pa, src.pb)),
    };
    st.bucket_bias = src.bucket_bias;
    return st;
}

struct RibbonCandidate {
    f64 max_d = 0.0;
    std::size_t i = 0;
    std::size_t j = 0;
    f64 t_lo = 0.0;
    f64 t_hi = 0.0;
    f64 s_lo = 0.0;
    f64 s_hi = 0.0;
    Vec3 a0{};
    Vec3 a1{};
    Vec3 b0{};
    Vec3 b1{};
    f64 d0 = 0.0;
    f64 d1 = 0.0;
    u64 key_uv = 0;
    u64 key_pq = 0;
};

f64 covered_fraction(const std::vector<std::pair<f64, f64>>& intervals, f64 lo, f64 hi) noexcept {
    const f64 span = hi - lo;
    if (span <= 1e-6) return 1.0;
    f64 cov = 0.0;
    for (const auto& [a, b] : intervals) {
        const f64 ov = std::min(hi, b) - std::max(lo, a);
        if (ov > 0.0) cov += ov;
    }
    return cov / span;
}

inline void fnv1a_byte(u64& h, u8 b) noexcept {
    h ^= static_cast<u64>(b);
    h *= 1099511628211ull;
}

inline void fnv1a_u64(u64& h, u64 v) noexcept {
    for (int i = 0; i < 8; ++i) {
        fnv1a_byte(h, static_cast<u8>((v >> (i * 8)) & 0xFFu));
    }
}

u64 hash_mesh_sample(std::span<const u8> data) noexcept {
    u64 h = 14695981039346656037ull;
    fnv1a_u64(h, static_cast<u64>(data.size()));
    if (data.empty()) return h;
    fnv1a_byte(h, data.front());
    const std::size_t step = std::max<std::size_t>(1, data.size() / 1024) | 1u;
    for (std::size_t i = 0; i < data.size(); i += step) {
        fnv1a_byte(h, data[i]);
    }
    fnv1a_byte(h, data.back());
    return h;
}

} // namespace

void TrackSeamStitcher::clear() noexcept {
    key_ = CacheKey{};
    valid_ = false;
    tris_.clear();
    obj_ranges_.clear();
    stats_ = StitchBuildStats{};
}

StitchObjectRange TrackSeamStitcher::range_for_object(u32 obj_idx) const noexcept {
    if (obj_idx >= obj_ranges_.size()) return {};
    return obj_ranges_[obj_idx];
}

bool TrackSeamStitcher::ensure_built(const EngineContext& ctx) {
    const auto& track = ctx.world.track;
    const auto& scene = ctx.world.scene;
    const auto& lisa = ctx.lisa;
    const bool adaptive = lisa.textures.adaptive_batches();

    u64 content_hash = hash_mesh_sample(track.meshes);
    const std::size_t plc_count = track.placements.objects.size();
    for (std::size_t plc = 0; plc < plc_count; ++plc) {
        if (track.placements.objects[plc].model_type > 50) continue;
        if (plc < track.animations.offsets.size() && track.animations.offsets[plc] != -1) {
            continue;
        }
        if (plc >= scene.placements.size()) continue;
        const gfx::LisaHandle h = scene.placements[plc].object;
        if (!h.valid() || h.value >= lisa.spatial_objects.size()) continue;
        const auto& obj = lisa.spatial_objects[h.value];
        if (!obj.linked || obj.released || obj.binding.mesh.empty()) continue;
        if (obj.parameter[0] != 0 || obj.parameter[1] != 0 || obj.parameter[2] != 0) continue;
        fnv1a_u64(content_hash, h.value);
        fnv1a_u64(content_hash, static_cast<u32>(obj.position[0]));
        fnv1a_u64(content_hash, static_cast<u32>(obj.position[1]));
        fnv1a_u64(content_hash, static_cast<u32>(obj.position[2]));
        fnv1a_u64(content_hash, static_cast<u64>(obj.binding.mesh.size()));
        fnv1a_byte(content_hash, obj.binding.mesh.front());
        fnv1a_byte(content_hash, obj.binding.mesh.back());
    }

    const CacheKey next_key{
        track.index,
        track.meshes.data(),
        track.meshes.size(),
        scene.placements.size(),
        lisa.spatial_objects.data(),
        lisa.spatial_objects.size(),
        adaptive,
        content_hash,
    };
    if (valid_ && next_key == key_) {
        return false;
    }

    std::vector<StitchInputMesh> inputs;
    inputs.reserve(plc_count);
    for (std::size_t plc = 0; plc < plc_count; ++plc) {
        if (track.placements.objects[plc].model_type > 50) continue;
        if (plc < track.animations.offsets.size() && track.animations.offsets[plc] != -1) {
            continue;
        }
        if (plc >= scene.placements.size()) continue;
        const gfx::LisaHandle h = scene.placements[plc].object;
        if (!h.valid() || h.value >= lisa.spatial_objects.size()) continue;
        const auto& obj = lisa.spatial_objects[h.value];
        if (!obj.linked || obj.released || obj.binding.mesh.empty()) continue;
        if (obj.parameter[0] != 0 || obj.parameter[1] != 0 || obj.parameter[2] != 0) continue;
        inputs.push_back({h.value, obj.position, obj.binding.mesh, adaptive});
    }

    build_from_meshes(inputs, static_cast<u32>(lisa.spatial_objects.size()));
    key_ = next_key;
    valid_ = true;
    return true;
}

void TrackSeamStitcher::build_from_meshes(std::span<const StitchInputMesh> meshes,
                                          u32 spatial_object_count) {
    tris_.clear();
    obj_ranges_.assign(spatial_object_count, {});
    stats_ = StitchBuildStats{};
    if (meshes.empty()) return;

    // Step 1: Extract world-space vertices & weld topology within < 3.0 world units (d^2 < 9.0)
    constexpr i32 kWeldCell = 4;
    constexpr f64 kWeldDist2 = 9.0;
    std::vector<Vec3> welded_pts;
    std::unordered_map<Cell3Key, std::vector<u32>, Cell3Hash> weld_grid;
    welded_pts.reserve(meshes.size() * 20);

    auto get_welded_id = [&](const Vec3& p) -> u32 {
        const i32 gx = floor_div(static_cast<i32>(std::floor(p[0])), kWeldCell);
        const i32 gy = floor_div(static_cast<i32>(std::floor(p[1])), kWeldCell);
        const i32 gz = floor_div(static_cast<i32>(std::floor(p[2])), kWeldCell);
        i32 best_idx = -1;
        f64 best_d2 = kWeldDist2;
        for (i32 dx = -1; dx <= 1; ++dx) {
            for (i32 dy = -1; dy <= 1; ++dy) {
                for (i32 dz = -1; dz <= 1; ++dz) {
                    const auto it = weld_grid.find({gx + dx, gy + dy, gz + dz});
                    if (it == weld_grid.end()) continue;
                    for (u32 idx : it->second) {
                        const Vec3& q = welded_pts[idx];
                        const f64 ddx = p[0] - q[0];
                        const f64 ddy = p[1] - q[1];
                        const f64 ddz = p[2] - q[2];
                        const f64 d2 = ddx * ddx + ddy * ddy + ddz * ddz;
                        if (d2 < best_d2) {
                            best_d2 = d2;
                            best_idx = static_cast<i32>(idx);
                        }
                    }
                }
            }
        }
        if (best_idx >= 0) return static_cast<u32>(best_idx);
        const u32 new_id = static_cast<u32>(welded_pts.size());
        welded_pts.push_back(p);
        weld_grid[{gx, gy, gz}].push_back(new_id);
        return new_id;
    };

    // Step 2: Parse opaque op=17/21 triangles and count directed half-edges
    std::unordered_map<u64, EdgeInfo> dir_edges;
    dir_edges.reserve(meshes.size() * 48);

    std::vector<Vec3> local_wverts;
    std::vector<u32> local_vids;

    for (const auto& m : meshes) {
        if (m.mesh.empty()) continue;
        BinaryReader reader(m.mesh);
        u32 vcount = 0, pcount = 0;
        if (!reader.read_u32_le(vcount) || !reader.read_u32_le(pcount) ||
            vcount > reader.remaining() / 12u) {
            continue;
        }
        local_wverts.resize(vcount);
        local_vids.resize(vcount);
        for (u32 vi = 0; vi < vcount; ++vi) {
            i32 vx = 0, vy = 0, vz = 0;
            reader.read_i32_le(vx);
            reader.read_i32_le(vy);
            reader.read_i32_le(vz);
            const Vec3 wp{
                static_cast<f64>(m.position[0]) + static_cast<f64>(vx),
                static_cast<f64>(m.position[1]) - static_cast<f64>(vy),
                static_cast<f64>(m.position[2]) + static_cast<f64>(vz),
            };
            local_wverts[vi] = wp;
            local_vids[vi] = get_welded_id(wp);
        }

        bool extended_run = false;
        for (u32 pi = 0; pi < pcount; ++pi) {
            u32 header = 0;
            if (!reader.read_u32_le(header)) break;
            const u8 op = static_cast<u8>(header);
            const i32 nverts = polygon_vertex_count(op);
            if (nverts == 0) break;

            u32 vi[3]{};
            bool valid_indices = true;
            for (i32 j = 0; j < nverts; ++j) {
                if (!reader.read_u32_le(vi[j]) || vi[j] >= vcount) {
                    valid_indices = false;
                    break;
                }
            }
            if (!valid_indices) break;

            if (op != 17) extended_run = (op == 21 && m.adaptive_batches);

            if (op == 1 || op == 2) {
                if (!reader.skip(4u)) break;
            } else if (op == 11 || op == 12) {
                if (!reader.skip(4u)) break;
            } else if (op == 13) {
                if (!reader.skip(12u)) break;
            } else if (op == 7 || op == 8) {
                if (!reader.skip(28u)) break;
            } else if (op == 15 || op == 16 || op == 20) {
                if (!reader.skip(4u)) break;
            } else {
                // Opcodes 17, 18, 19, 21, 22, 23: 6*i32 UVs + u32 page_offset = 28 bytes
                const std::size_t uv_off = reader.tell();
                if (!reader.skip(28u)) break;
                if (op != 17 && op != 21) continue;

                const u32 a = local_vids[vi[0]];
                const u32 b = local_vids[vi[1]];
                const u32 c = local_vids[vi[2]];
                if (a == b || b == c || c == a) continue;

                const Vec3& p0 = local_wverts[vi[0]];
                const Vec3& p1 = local_wverts[vi[1]];
                const Vec3& p2 = local_wverts[vi[2]];
                Vec3 n{};
                if (!vnormalize(vcross(vsub(p1, p0), vsub(p2, p0)), n)) continue;

                const i32 bias = (op == 21 || extended_run) ? -80 : 0;
                const u32 uv_off_u32 = static_cast<u32>(uv_off);

                const struct {
                    u32 u, v;
                    std::array<u8, 3> evi;
                    Vec3 pa, pb;
                } halfs[3] = {
                    {a, b, {0, 1, 2}, p0, p1},
                    {b, c, {1, 2, 0}, p1, p2},
                    {c, a, {2, 0, 1}, p2, p0},
                };
                for (const auto& hf : halfs) {
                    const u64 ekey = pack_edge(hf.u, hf.v);
                    auto [it, inserted] = dir_edges.try_emplace(ekey);
                    ++it->second.count;
                    if (inserted) {
                        it->second.src_obj_idx = m.src_obj_idx;
                        it->second.src_uv_byte_offset = uv_off_u32;
                        it->second.edge_vi = hf.evi;
                        it->second.pa = hf.pa;
                        it->second.pb = hf.pb;
                        it->second.normal = n;
                        it->second.bucket_bias = bias;
                    }
                }
            }
        }
    }

    // Step 3: Collect open boundary directed edges (u -> v with no reverse v -> u)
    std::vector<u64> b_edges;
    b_edges.reserve(dir_edges.size() / 4);
    std::unordered_map<u32, std::vector<u32>> b_out;
    for (const auto& [ekey, info] : dir_edges) {
        const u32 u = edge_u(ekey);
        const u32 v = edge_v(ekey);
        const auto rev = dir_edges.find(pack_edge(v, u));
        if (rev == dir_edges.end() || rev->second.count < info.count) {
            b_edges.push_back(ekey);
            b_out[u].push_back(v);
        }
    }
    // Sort for deterministic loop tracing and ribbon claiming
    std::sort(b_edges.begin(), b_edges.end());
    for (auto& [_u, list] : b_out) {
        std::sort(list.begin(), list.end());
    }

    std::unordered_set<u64> visited_e;
    std::unordered_set<u64> sealed_e;
    visited_e.reserve(b_edges.size());
    sealed_e.reserve(b_edges.size());

    // Step 4: Pass A — Closed 3- and 4-edge narrow sliver loops
    for (const u64 start_key : b_edges) {
        if (visited_e.count(start_key)) continue;
        const u32 u0 = edge_u(start_key);
        const u32 v0 = edge_v(start_key);

        std::vector<u32> loop;
        loop.reserve(5);
        loop.push_back(u0);
        loop.push_back(v0);
        std::vector<u64> loop_edges;
        loop_edges.reserve(5);
        loop_edges.push_back(start_key);

        u32 cur = v0;
        bool closed = false;
        for (int step = 0; step < 5; ++step) {
            const auto out_it = b_out.find(cur);
            if (out_it == b_out.end()) break;
            u32 next_v = 0;
            int cand_count = 0;
            for (u32 w : out_it->second) {
                const u64 ek = pack_edge(cur, w);
                if (visited_e.count(ek)) continue;
                if (std::find(loop_edges.begin(), loop_edges.end(), ek) != loop_edges.end()) {
                    continue;
                }
                next_v = w;
                ++cand_count;
                if (cand_count > 1) break;
            }
            if (cand_count != 1) break;
            loop_edges.push_back(pack_edge(cur, next_v));
            if (next_v == u0) {
                closed = true;
                break;
            }
            loop.push_back(next_v);
            cur = next_v;
        }
        if (!closed) continue;

        for (u64 ek : loop_edges) visited_e.insert(ek);

        if (loop.size() == 3) {
            const u32 a = loop[0], b = loop[1], c = loop[2];
            const Vec3& pa = welded_pts[a];
            const Vec3& pb = welded_pts[b];
            const Vec3& pc = welded_pts[c];
            const f64 eab = vdist(pa, pb);
            const f64 ebc = vdist(pb, pc);
            const f64 eca = vdist(pc, pa);

            f64 longest = eab;
            f64 h = point_to_segment_dist(pc, pa, pb);
            u64 long_key = pack_edge(a, b);
            if (ebc > longest) {
                longest = ebc;
                h = point_to_segment_dist(pa, pb, pc);
                long_key = pack_edge(b, c);
            }
            if (eca > longest) {
                longest = eca;
                h = point_to_segment_dist(pb, pc, pa);
                long_key = pack_edge(c, a);
            }

            if (h > 24.0 || longest / std::max(h, 0.01) < 4.0) continue;

            // Reversed winding (pa, pc, pb) matches adjacent outward normals
            Vec3 sn{};
            if (!vnormalize(vcross(vsub(pc, pa), vsub(pb, pa)), sn)) continue;

            const u64 ekeys[3] = {pack_edge(a, b), pack_edge(b, c), pack_edge(c, a)};
            f64 best_dot = -2.0;
            u64 best_key = long_key;
            for (u64 ek : ekeys) {
                const f64 d = vdot(sn, dir_edges.at(ek).normal);
                if (d > best_dot) {
                    best_dot = d;
                    best_key = ek;
                }
            }
            if (best_dot <= 0.25) continue;

            // Prefer the longest edge if its normal is compatible; otherwise use best-aligned edge
            const u64 src_key =
                (vdot(sn, dir_edges.at(long_key).normal) > 0.15) ? long_key : best_key;
            tris_.push_back(make_stitch_tri(pa, pc, pb, dir_edges.at(src_key)));
            ++stats_.loop3_tris;
            for (u64 ek : ekeys) sealed_e.insert(ek);
        } else if (loop.size() == 4) {
            const Vec3& p0 = welded_pts[loop[0]];
            const Vec3& p1 = welded_pts[loop[1]];
            const Vec3& p2 = welded_pts[loop[2]];
            const Vec3& p3 = welded_pts[loop[3]];

            const f64 d1 = std::max(point_to_segment_dist(p2, p0, p1),
                                    point_to_segment_dist(p3, p0, p1));
            const f64 d2 = std::max(point_to_segment_dist(p0, p1, p2),
                                    point_to_segment_dist(p3, p1, p2));
            const f64 min_w = std::min(d1, d2);
            const f64 max_l = std::max({vdist(p0, p1), vdist(p1, p2), vdist(p2, p3), vdist(p3, p0)});
            if (min_w > 20.0 || max_l / std::max(min_w, 0.01) < 4.0) continue;

            const u64 ekeys[4] = {
                pack_edge(loop[0], loop[1]),
                pack_edge(loop[1], loop[2]),
                pack_edge(loop[2], loop[3]),
                pack_edge(loop[3], loop[0]),
            };

            const Vec3 opp_n0 = dir_edges.at(d1 <= d2 ? ekeys[0] : ekeys[1]).normal;
            const Vec3 opp_n1 = dir_edges.at(d1 <= d2 ? ekeys[2] : ekeys[3]).normal;
            if (vdot(opp_n0, opp_n1) < -0.25) continue;

            // Split reversed quad (p0, p3, p2, p1) along shorter diagonal
            std::array<std::array<Vec3, 3>, 2> quad_tris{};
            if (vdist(p0, p2) <= vdist(p1, p3)) {
                quad_tris[0] = {p0, p3, p2};
                quad_tris[1] = {p0, p2, p1};
            } else {
                quad_tris[0] = {p0, p3, p1};
                quad_tris[1] = {p1, p3, p2};
            }

            Vec3 sn[2]{};
            if (!vnormalize(vcross(vsub(quad_tris[0][1], quad_tris[0][0]),
                                   vsub(quad_tris[0][2], quad_tris[0][0])),
                            sn[0]) ||
                !vnormalize(vcross(vsub(quad_tris[1][1], quad_tris[1][0]),
                                   vsub(quad_tris[1][2], quad_tris[1][0])),
                            sn[1])) {
                continue;
            }

            f64 best_dot[2] = {-2.0, -2.0};
            u64 best_key[2] = {ekeys[0], ekeys[0]};
            for (int t = 0; t < 2; ++t) {
                for (u64 ek : ekeys) {
                    const f64 d = vdot(sn[t], dir_edges.at(ek).normal);
                    if (d > best_dot[t]) {
                        best_dot[t] = d;
                        best_key[t] = ek;
                    }
                }
            }
            if (best_dot[0] <= 0.25 || best_dot[1] <= 0.25) continue;

            for (int t = 0; t < 2; ++t) {
                tris_.push_back(make_stitch_tri(quad_tris[t][0], quad_tris[t][1], quad_tris[t][2],
                                                dir_edges.at(best_key[t])));
                ++stats_.loop4_tris;
            }
            for (u64 ek : ekeys) sealed_e.insert(ek);
        }
    }

    // Step 5: Pass B — Anti-parallel open boundary ribbons (closest-first interval claiming)
    std::vector<u64> rem_edges;
    rem_edges.reserve(b_edges.size());
    for (u64 ek : b_edges) {
        if (!sealed_e.count(ek)) rem_edges.push_back(ek);
    }

    constexpr i32 kBinCell = 64;
    constexpr f64 kBinPad = 20.0;
    std::unordered_map<Cell2Key, std::vector<std::size_t>, Cell2Hash> ebins;
    ebins.reserve(rem_edges.size() * 2);
    for (std::size_t idx = 0; idx < rem_edges.size(); ++idx) {
        const Vec3& pu = welded_pts[edge_u(rem_edges[idx])];
        const Vec3& pv = welded_pts[edge_v(rem_edges[idx])];
        const i32 x0 = floor_div_f64(std::min(pu[0], pv[0]) - kBinPad, kBinCell);
        const i32 x1 = floor_div_f64(std::max(pu[0], pv[0]) + kBinPad, kBinCell);
        const i32 z0 = floor_div_f64(std::min(pu[2], pv[2]) - kBinPad, kBinCell);
        const i32 z1 = floor_div_f64(std::max(pu[2], pv[2]) + kBinPad, kBinCell);
        for (i32 gx = x0; gx <= x1; ++gx) {
            for (i32 gz = z0; gz <= z1; ++gz) {
                ebins[{gx, gz}].push_back(idx);
            }
        }
    }

    std::vector<RibbonCandidate> cands;
    std::unordered_set<u64> seen_pairs;
    seen_pairs.reserve(rem_edges.size() * 2);
    std::vector<std::size_t> local_cands;

    for (std::size_t i = 0; i < rem_edges.size(); ++i) {
        const u64 key_uv = rem_edges[i];
        const Vec3& pu = welded_pts[edge_u(key_uv)];
        const Vec3& pv = welded_pts[edge_v(key_uv)];
        const Vec3 uv = vsub(pv, pu);
        const f64 len_uv = vnorm(uv);
        if (len_uv < 20.0) continue;
        const Vec3 dir_uv = vscale(uv, 1.0 / len_uv);
        const EdgeInfo& info_uv = dir_edges.at(key_uv);

        local_cands.clear();
        const i32 x0 = floor_div_f64(std::min(pu[0], pv[0]) - kBinPad, kBinCell);
        const i32 x1 = floor_div_f64(std::max(pu[0], pv[0]) + kBinPad, kBinCell);
        const i32 z0 = floor_div_f64(std::min(pu[2], pv[2]) - kBinPad, kBinCell);
        const i32 z1 = floor_div_f64(std::max(pu[2], pv[2]) + kBinPad, kBinCell);
        for (i32 gx = x0; gx <= x1; ++gx) {
            for (i32 gz = z0; gz <= z1; ++gz) {
                const auto it = ebins.find({gx, gz});
                if (it == ebins.end()) continue;
                for (std::size_t j : it->second) {
                    if (j > i) local_cands.push_back(j);
                }
            }
        }

        const f64 min_yu = std::min(pu[1], pv[1]);
        const f64 max_yu = std::max(pu[1], pv[1]);
        for (std::size_t j : local_cands) {
            const u64 pair_key =
                (static_cast<u64>(i) << 32) | static_cast<u64>(j);
            if (!seen_pairs.insert(pair_key).second) continue;

            const u64 key_pq = rem_edges[j];
            const Vec3& pp = welded_pts[edge_u(key_pq)];
            const Vec3& pq = welded_pts[edge_v(key_pq)];
            if (std::max(pp[1], pq[1]) < min_yu - 20.0 ||
                std::min(pp[1], pq[1]) > max_yu + 20.0) {
                continue;
            }
            const Vec3 pqv = vsub(pq, pp);
            const f64 len_pq = vnorm(pqv);
            if (len_pq < 20.0) continue;
            const Vec3 dir_pq = vscale(pqv, 1.0 / len_pq);
            if (vdot(dir_uv, dir_pq) > -0.85) continue;

            const f64 tp = vdot(vsub(pp, pu), dir_uv) / len_uv;
            const f64 tq = vdot(vsub(pq, pu), dir_uv) / len_uv;
            const f64 t_lo = std::max(0.0, std::min(tp, tq));
            const f64 t_hi = std::min(1.0, std::max(tp, tq));
            const f64 ov = (t_hi - t_lo) * len_uv;
            if (ov < 25.0) continue;

            const Vec3 a0 = vadd(pu, vscale(uv, t_lo));
            const Vec3 a1 = vadd(pu, vscale(uv, t_hi));
            const f64 dt = tq - tp;
            const f64 s0 =
                (std::abs(dt) > 1e-6) ? std::clamp((t_lo - tp) / dt, 0.0, 1.0) : 0.0;
            const f64 s1 =
                (std::abs(dt) > 1e-6) ? std::clamp((t_hi - tp) / dt, 0.0, 1.0) : 1.0;
            const Vec3 b0 = vadd(pp, vscale(pqv, s0));
            const Vec3 b1 = vadd(pp, vscale(pqv, s1));

            const f64 d0 = vdist(a0, b0);
            const f64 d1 = vdist(a1, b1);
            const f64 max_d = std::max(d0, d1);
            if (max_d > 16.0 || max_d < 0.25) continue;
            if (ov / std::max(max_d, 0.01) < 4.5) continue;

            const EdgeInfo& info_pq = dir_edges.at(key_pq);
            if (vdot(info_uv.normal, info_pq.normal) < -0.25) continue;

            cands.push_back({
                max_d,
                i,
                j,
                t_lo,
                t_hi,
                std::min(s0, s1),
                std::max(s0, s1),
                a0,
                a1,
                b0,
                b1,
                d0,
                d1,
                key_uv,
                key_pq,
            });
        }
    }

    std::sort(cands.begin(), cands.end(), [](const RibbonCandidate& a, const RibbonCandidate& b) {
        if (a.max_d != b.max_d) return a.max_d < b.max_d;
        if (a.i != b.i) return a.i < b.i;
        return a.j < b.j;
    });

    std::vector<std::vector<std::pair<f64, f64>>> claimed(rem_edges.size());
    for (const auto& c : cands) {
        if (covered_fraction(claimed[c.i], c.t_lo, c.t_hi) > 0.5 ||
            covered_fraction(claimed[c.j], c.s_lo, c.s_hi) > 0.5) {
            continue;
        }
        const EdgeInfo& info_uv = dir_edges.at(c.key_uv);
        const EdgeInfo& info_pq = dir_edges.at(c.key_pq);
        bool emitted = false;

        const struct {
            Vec3 p0, p1, p2;
            f64 dchk;
        } pair_tris[2] = {
            {c.a1, c.a0, c.b0, c.d0},
            {c.a1, c.b0, c.b1, c.d1},
        };
        for (const auto& pt : pair_tris) {
            if (pt.dchk <= 0.25) continue;
            Vec3 sn{};
            if (!vnormalize(vcross(vsub(pt.p1, pt.p0), vsub(pt.p2, pt.p0)), sn)) continue;
            const f64 d_uv = vdot(sn, info_uv.normal);
            const f64 d_pq = vdot(sn, info_pq.normal);
            if (std::max(d_uv, d_pq) <= 0.15) continue;
            const EdgeInfo& src = (d_uv >= d_pq) ? info_uv : info_pq;
            tris_.push_back(make_stitch_tri(pt.p0, pt.p1, pt.p2, src));
            ++stats_.ribbon_tris;
            emitted = true;
        }
        if (emitted) {
            claimed[c.i].emplace_back(c.t_lo, c.t_hi);
            claimed[c.j].emplace_back(c.s_lo, c.s_hi);
        }
    }

    // Step 6: Sort by src_obj_idx and build O(1) per-object ranges
    std::stable_sort(tris_.begin(), tris_.end(),
                     [](const StitchTriangle& a, const StitchTriangle& b) {
                         return a.src_obj_idx < b.src_obj_idx;
                     });
    for (u32 idx = 0; idx < static_cast<u32>(tris_.size()); ++idx) {
        const u32 oid = tris_[idx].src_obj_idx;
        if (oid >= obj_ranges_.size()) continue;
        auto& r = obj_ranges_[oid];
        if (r.count == 0) r.first = idx;
        ++r.count;
    }
}

} // namespace rd::enhanced
