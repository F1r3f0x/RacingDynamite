#include <rd/mod_tools/viewport_picking.hpp>

#include <rd/core/formats/track_formats.hpp>

#include <algorithm>
#include <cmath>

namespace rd::mod_tools {
namespace {

constexpr i32 kWorldOffset = 25600;

int archetype_group(i32 tag) noexcept {
    if (tag < 50) return 0;      // road
    if (tag < 100) return 1;     // static world
    if (tag >= 150 && tag < 200) return 2; // obstacles
    if (tag == 200) return 3;    // scenery
    if (tag == 250) return 4;    // animated uv
    if (tag >= 300 && tag < 350) return 5; // hazards
    if (tag >= 350 && tag < 360) return 6; // emitters
    return 7;                    // audio / other
}

std::array<f64, 3> sub(const std::array<f64, 3>& a, const std::array<f64, 3>& b) noexcept {
    return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}

std::array<f64, 3> cross(const std::array<f64, 3>& a, const std::array<f64, 3>& b) noexcept {
    return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

f64 dot(const std::array<f64, 3>& a, const std::array<f64, 3>& b) noexcept {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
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

} // namespace

bool placement_matches_pick_filter(i32 model_type, PickFilter filter) noexcept {
    const i32 tag = model_type & 0x0FFF;
    if (filter == PickFilter::props_only) return tag >= 150;
    if (filter == PickFilter::road_only) return tag < 150;
    return true;
}

WorldRay screen_to_world_ray(const enhanced::CameraBasis& basis, f32 vp_x, f32 vp_y) noexcept {
    const auto& vm = basis.view_mat;
    const f64 dx_cam = (static_cast<f64>(vp_x) - basis.vp_w * 0.5) / basis.scale_x;
    const f64 dy_cam = (static_cast<f64>(vp_y) - basis.vp_h * 0.5) / basis.scale_y;
    const f64 dz_cam = 1.0;

    f64 rx = vm[0] * dx_cam + vm[3] * dy_cam + vm[6] * dz_cam;
    f64 ry = vm[1] * dx_cam + vm[4] * dy_cam + vm[7] * dz_cam;
    f64 rz = vm[2] * dx_cam + vm[5] * dy_cam + vm[8] * dz_cam;
    const f64 len = std::sqrt(rx * rx + ry * ry + rz * rz);
    if (len > 1e-12) {
        rx /= len;
        ry /= len;
        rz /= len;
    }

    // Account for depth_bias in w = depth_bias + zc
    return {
        {
            basis.cam_pos[0] - vm[6] * basis.depth_bias,
            basis.cam_pos[1] - vm[7] * basis.depth_bias,
            basis.cam_pos[2] - vm[8] * basis.depth_bias,
        },
        {rx, ry, rz},
    };
}

bool intersect_ray_aabb(const WorldRay& ray, const std::array<f64, 3>& bmin,
                        const std::array<f64, 3>& bmax, f64& out_t) noexcept {
    f64 tmin = 0.0;
    f64 tmax = std::numeric_limits<f64>::max();
    for (int a = 0; a < 3; ++a) {
        if (std::abs(ray.dir[a]) < 1e-12) {
            if (ray.origin[a] < bmin[a] || ray.origin[a] > bmax[a]) return false;
            continue;
        }
        const f64 inv = 1.0 / ray.dir[a];
        f64 t0 = (bmin[a] - ray.origin[a]) * inv;
        f64 t1 = (bmax[a] - ray.origin[a]) * inv;
        if (t0 > t1) std::swap(t0, t1);
        tmin = std::max(tmin, t0);
        tmax = std::min(tmax, t1);
        if (tmin > tmax) return false;
    }
    out_t = tmin;
    return true;
}

bool intersect_ray_triangle(const WorldRay& ray, const std::array<f64, 3>& v0,
                            const std::array<f64, 3>& v1, const std::array<f64, 3>& v2,
                            f64& out_t) noexcept {
    const auto e1 = sub(v1, v0);
    const auto e2 = sub(v2, v0);
    const auto h = cross(ray.dir, e2);
    const f64 a = dot(e1, h);
    if (std::abs(a) < 1e-9) return false;
    const f64 f = 1.0 / a;
    const auto s = sub(ray.origin, v0);
    const f64 u = f * dot(s, h);
    if (u < 0.0 || u > 1.0) return false;
    const auto q = cross(s, e1);
    const f64 v = f * dot(ray.dir, q);
    if (v < 0.0 || u + v > 1.0) return false;
    const f64 t = f * dot(e2, q);
    if (t <= 1e-4) return false;
    out_t = t;
    return true;
}

bool intersect_ray_plane_y(const WorldRay& ray, f64 plane_y, std::array<f64, 3>& out_hit) noexcept {
    if (std::abs(ray.dir[1]) < 1e-8) return false;
    const f64 t = (plane_y - ray.origin[1]) / ray.dir[1];
    if (t <= 0.0) return false;
    out_hit = {
        ray.origin[0] + ray.dir[0] * t,
        plane_y,
        ray.origin[2] + ray.dir[2] * t,
    };
    return true;
}

bool intersect_ray_plane(const WorldRay& ray, const std::array<f64, 3>& plane_origin,
                         const std::array<f64, 3>& plane_normal, std::array<f64, 3>& out_hit,
                         f64* out_t) noexcept {
    const f64 denom = dot(ray.dir, plane_normal);
    if (std::abs(denom) < 1e-8) return false;
    const f64 t = dot(sub(plane_origin, ray.origin), plane_normal) / denom;
    if (t <= 0.0) return false;
    out_hit = {
        ray.origin[0] + ray.dir[0] * t,
        ray.origin[1] + ray.dir[1] * t,
        ray.origin[2] + ray.dir[2] * t,
    };
    if (out_t) *out_t = t;
    return true;
}

bool closest_axis_param(const WorldRay& view_ray, const std::array<f64, 3>& axis_origin,
                        const std::array<f64, 3>& axis_dir, f64& out_t) noexcept {
    const auto w0 = sub(axis_origin, view_ray.origin);
    const f64 a = dot(axis_dir, axis_dir);
    const f64 b = dot(axis_dir, view_ray.dir);
    const f64 c = dot(view_ray.dir, view_ray.dir);
    const f64 d = dot(axis_dir, w0);
    const f64 e = dot(view_ray.dir, w0);
    const f64 denom = a * c - b * b;
    if (std::abs(denom) < 1e-8) return false;
    out_t = (b * e - c * d) / denom;
    return true;
}

i32 pick_translate_gizmo(const WorldRay& ray, const std::array<f64, 3>& origin,
                         f64 axis_length) noexcept {
    const f64 p0 = axis_length * 0.22;
    const f64 p1 = axis_length * 0.46;
    const f64 margin = axis_length * 0.03;

    // 1. Check the 3 planar squares first (XY=3/normal Z, XZ=4/normal Y, YZ=5/normal X)
    struct PlaneSpec {
        int a;
        int b;
        int n;
        i32 id;
    };
    static constexpr PlaneSpec kPlanes[3] = {
        {0, 1, 2, 3}, // XY plane (normal Z)
        {0, 2, 1, 4}, // XZ plane (normal Y)
        {1, 2, 0, 5}, // YZ plane (normal X)
    };
    i32 best_plane = -1;
    f64 best_plane_t = std::numeric_limits<f64>::max();
    for (const auto& pl : kPlanes) {
        if (std::abs(ray.dir[pl.n]) < 0.08) continue;
        std::array<f64, 3> normal{0.0, 0.0, 0.0};
        normal[pl.n] = 1.0;
        std::array<f64, 3> hit{};
        f64 t = 0.0;
        if (!intersect_ray_plane(ray, origin, normal, hit, &t)) continue;
        if (t <= 0.0 || t >= best_plane_t) continue;
        const f64 u = hit[pl.a] - origin[pl.a];
        const f64 v = hit[pl.b] - origin[pl.b];
        if (u >= p0 - margin && u <= p1 + margin && v >= p0 - margin && v <= p1 + margin) {
            best_plane_t = t;
            best_plane = pl.id;
        }
    }
    if (best_plane >= 0) return best_plane;

    // 2. Check the 3 single-axis arrows (0=X, 1=Y, 2=Z)
    static constexpr std::array<std::array<f64, 3>, 3> kAxes = {
        std::array<f64, 3>{1.0, 0.0, 0.0},
        std::array<f64, 3>{0.0, 1.0, 0.0},
        std::array<f64, 3>{0.0, 0.0, 1.0},
    };
    f64 best_dist = std::max(24.0, axis_length * 0.14);
    i32 best_axis = -1;
    for (int ax = 0; ax < 3; ++ax) {
        f64 t = 0.0;
        if (closest_axis_param(ray, origin, kAxes[ax], t) && t > axis_length * 0.10 &&
            t < axis_length * 1.18) {
            const std::array<f64, 3> pt{
                origin[0] + kAxes[ax][0] * t,
                origin[1] + kAxes[ax][1] * t,
                origin[2] + kAxes[ax][2] * t,
            };
            const f64 s = dot(sub(pt, ray.origin), ray.dir);
            if (s > 0.0) {
                const f64 dx = pt[0] - (ray.origin[0] + ray.dir[0] * s);
                const f64 dy = pt[1] - (ray.origin[1] + ray.dir[1] * s);
                const f64 dz = pt[2] - (ray.origin[2] + ray.dir[2] * s);
                const f64 d = std::sqrt(dx * dx + dy * dy + dz * dz);
                if (d < best_dist) {
                    best_dist = d;
                    best_axis = ax;
                }
            }
        }
    }
    return best_axis;
}

i32 pick_rotate_gizmo(const WorldRay& ray, const std::array<f64, 3>& origin,
                      f64 axis_length) noexcept {
    constexpr f64 kTwoPi = 6.28318530717958647692;
    const f64 R = axis_length * 0.85;
    const f64 tol = std::max(18.0, axis_length * 0.12);

    static constexpr std::array<std::array<f64, 3>, 3> kAxes = {
        std::array<f64, 3>{1.0, 0.0, 0.0},
        std::array<f64, 3>{0.0, 1.0, 0.0},
        std::array<f64, 3>{0.0, 0.0, 1.0},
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

    i32 best_axis = -1;
    f64 best_t = std::numeric_limits<f64>::max();

    for (int ax = 0; ax < 3; ++ax) {
        const f64 ndot = std::abs(dot(ray.dir, kAxes[ax]));
        if (ndot >= 0.08) {
            std::array<f64, 3> hit{};
            f64 t = 0.0;
            if (intersect_ray_plane(ray, origin, kAxes[ax], hit, &t) && t > 0.0 && t < best_t) {
                const auto d = sub(hit, origin);
                const f64 r = std::sqrt(dot(d, d));
                if (std::abs(r - R) <= tol) {
                    best_t = t;
                    best_axis = ax;
                }
            }
        }
        if (ndot < 0.22) {
            // Edge-on fallback: sample 32 points around the ring so low-angle rings stay clickable.
            constexpr int kSamples = 32;
            const auto& u = kRingU[ax];
            const auto& v = kRingV[ax];
            const f64 edge_tol = tol * 0.85;
            for (int k = 0; k < kSamples; ++k) {
                const f64 a = (kTwoPi * k) / kSamples;
                const f64 ca = std::cos(a), sa = std::sin(a);
                const std::array<f64, 3> pt{
                    origin[0] + (u[0] * ca + v[0] * sa) * R,
                    origin[1] + (u[1] * ca + v[1] * sa) * R,
                    origin[2] + (u[2] * ca + v[2] * sa) * R,
                };
                const f64 s = dot(sub(pt, ray.origin), ray.dir);
                if (s <= 0.0 || s >= best_t) continue;
                const std::array<f64, 3> closest{
                    ray.origin[0] + ray.dir[0] * s,
                    ray.origin[1] + ray.dir[1] * s,
                    ray.origin[2] + ray.dir[2] * s,
                };
                const auto diff = sub(pt, closest);
                const f64 dist = std::sqrt(dot(diff, diff));
                if (dist <= edge_tol) {
                    best_t = s;
                    best_axis = ax;
                }
            }
        }
    }
    return best_axis;
}

i32 pick_scale_gizmo(const WorldRay& ray, const std::array<f64, 3>& origin,
                     f64 axis_length) noexcept {
    const f64 cb = axis_length * 0.13;
    f64 t = 0.0;
    if (intersect_ray_aabb(ray, {origin[0] - cb, origin[1] - cb, origin[2] - cb},
                           {origin[0] + cb, origin[1] + cb, origin[2] + cb}, t)) {
        return 6;
    }
    return pick_translate_gizmo(ray, origin, axis_length);
}

PickResult pick_track_geometry(const TrackData& track, const WorldRay& ray,
                               bool pick_hidden_scenery,
                               const std::array<bool, 8>* group_visible, PickFilter filter,
                               const std::vector<gfx::LisaObjectDescriptor>* live_placements,
                               bool allow_prop_aabb_fallback) {
    PickResult best{};
    PickResult best_aabb{};
    const auto& objs = track.placements.objects;
    formats::MshSubmesh sub_mesh{};

    for (std::size_t i = 0; i < objs.size(); ++i) {
        const auto& po = objs[i];
        const i32 tag = po.model_type & 0x0FFF;
        if (!placement_matches_pick_filter(po.model_type, filter)) continue;
        if (!pick_hidden_scenery && tag >= 200) continue;
        if (group_visible && !(*group_visible)[static_cast<std::size_t>(archetype_group(tag))]) {
            continue;
        }
        if (po.submesh_offset < 0) continue;
        if (!formats::parse_msh_submesh(track.meshes, static_cast<u32>(po.submesh_offset), sub_mesh)) {
            continue;
        }
        f64 ox = static_cast<f64>(po.pos_x) + static_cast<f64>(kWorldOffset);
        f64 oy = static_cast<f64>(po.pos_y);
        f64 oz = static_cast<f64>(po.pos_z) + static_cast<f64>(kWorldOffset);
        std::array<u16, 3> param{0u, 0u, 0u};
        if (live_placements && i < live_placements->size() && (*live_placements)[i].object.valid()) {
            const auto& lp = (*live_placements)[i].position;
            ox = static_cast<f64>(lp[0]);
            oy = static_cast<f64>(lp[1]);
            oz = static_cast<f64>(lp[2]);
            const auto& prm = (*live_placements)[i].parameter;
            param = {static_cast<u16>(prm[0]), static_cast<u16>(prm[1]), static_cast<u16>(prm[2])};
        }

        if (sub_mesh.vertices.empty()) continue;

        const bool is_prop = (tag >= 150);
        const bool use_aabb_fallback = is_prop && (allow_prop_aabb_fallback || filter == PickFilter::props_only);

        // Quick AABB reject
        std::array<f64, 3> bmin{1e30, 1e30, 1e30};
        std::array<f64, 3> bmax{-1e30, -1e30, -1e30};
        for (const auto& v : sub_mesh.vertices) {
            const auto lv = transform_local_vertex(v, param);
            const f64 wx = ox + lv[0];
            const f64 wy = oy + lv[1];
            const f64 wz = oz + lv[2];
            bmin[0] = std::min(bmin[0], wx);
            bmin[1] = std::min(bmin[1], wy);
            bmin[2] = std::min(bmin[2], wz);
            bmax[0] = std::max(bmax[0], wx);
            bmax[1] = std::max(bmax[1], wy);
            bmax[2] = std::max(bmax[2], wz);
        }
        // Pad thin/point markers (sound emitters, triggers, small props)
        const f64 min_span = use_aabb_fallback ? 56.0 : 24.0;
        for (int a = 0; a < 3; ++a) {
            const f64 span = bmax[a] - bmin[a];
            if (span < min_span) {
                const f64 pad = 0.5 * (min_span - span);
                bmin[a] -= pad;
                bmax[a] += pad;
            }
        }
        f64 box_t = 0.0;
        if (!intersect_ray_aabb(ray, bmin, bmax, box_t) || box_t >= best.distance) {
            continue;
        }

        if (sub_mesh.polygons.empty()) {
            best.hit = true;
            best.placement_index = static_cast<i32>(i);
            best.poly_index = -1;
            best.vertex_index = 0;
            best.distance = box_t;
            best.world_pos = {ox, oy, oz};
            continue;
        }

        bool hit_tri_here = false;
        for (std::size_t p = 0; p < sub_mesh.polygons.size(); ++p) {
            const auto& poly = sub_mesh.polygons[p];
            if (poly.vi0 >= sub_mesh.vertices.size() || poly.vi1 >= sub_mesh.vertices.size() ||
                poly.vi2 >= sub_mesh.vertices.size()) {
                continue;
            }
            auto world_v = [&](u32 vi) -> std::array<f64, 3> {
                const auto lv = transform_local_vertex(sub_mesh.vertices[vi], param);
                return {ox + lv[0], oy + lv[1], oz + lv[2]};
            };
            const auto w0 = world_v(poly.vi0);
            const auto w1 = world_v(poly.vi1);
            const auto w2 = world_v(poly.vi2);
            f64 t = 0.0;
            if (!intersect_ray_triangle(ray, w0, w1, w2, t) || t >= best.distance) continue;

            const std::array<f64, 3> hp{
                ray.origin[0] + ray.dir[0] * t,
                ray.origin[1] + ray.dir[1] * t,
                ray.origin[2] + ray.dir[2] * t,
            };
            auto dist2 = [&](const std::array<f64, 3>& pt) {
                const f64 dx = hp[0] - pt[0];
                const f64 dy = hp[1] - pt[1];
                const f64 dz = hp[2] - pt[2];
                return dx * dx + dy * dy + dz * dz;
            };
            const f64 d0 = dist2(w0);
            const f64 d1 = dist2(w1);
            const f64 d2 = dist2(w2);
            u32 near_vi = poly.vi0;
            if (d1 < d0 && d1 <= d2) near_vi = poly.vi1;
            else if (d2 < d0 && d2 < d1) near_vi = poly.vi2;

            hit_tri_here = true;
            best.hit = true;
            best.placement_index = static_cast<i32>(i);
            best.poly_index = static_cast<i32>(p);
            best.vertex_index = static_cast<i32>(near_vi);
            best.distance = t;
            best.world_pos = hp;
        }

        if (!hit_tri_here && use_aabb_fallback && box_t < best_aabb.distance) {
            best_aabb.hit = true;
            best_aabb.placement_index = static_cast<i32>(i);
            best_aabb.poly_index = -1;
            best_aabb.vertex_index = -1;
            best_aabb.distance = box_t;
            best_aabb.world_pos = {
                ray.origin[0] + ray.dir[0] * box_t,
                ray.origin[1] + ray.dir[1] * box_t,
                ray.origin[2] + ray.dir[2] * box_t,
            };
        }
    }
    if (best.hit) return best;
    return best_aabb;
}

bool project_world_to_screen(const enhanced::CameraBasis& basis,
                             const std::array<f64, 3>& world_shifted, f64& out_sx, f64& out_sy,
                             f64& out_cam_z) noexcept {
    const f64 rx = world_shifted[0] - basis.cam_pos[0];
    const f64 ry = world_shifted[1] - basis.cam_pos[1];
    const f64 rz = world_shifted[2] - basis.cam_pos[2];
    const auto& vm = basis.view_mat;
    const f64 cx = vm[0] * rx + vm[1] * ry + vm[2] * rz;
    const f64 cy = vm[3] * rx + vm[4] * ry + vm[5] * rz;
    const f64 cz = vm[6] * rx + vm[7] * ry + vm[8] * rz;
    const f64 near_z = std::max(1.0, 20.0 - basis.depth_bias);
    if (cz < near_z) return false;
    const f64 denom = std::max(1.0, basis.depth_bias + cz);
    out_sx = basis.vp_w * 0.5 + (basis.scale_x * cx) / denom;
    out_sy = basis.vp_h * 0.5 + (basis.scale_y * cy) / denom;
    out_cam_z = cz;
    return true;
}

i32 pick_submesh_vertex_handle(const enhanced::CameraBasis& basis, f32 vp_x, f32 vp_y,
                               const EditableTrackDocument& doc, i32 placement_index,
                               f64 max_px_radius) noexcept {
    if (placement_index < 0 ||
        static_cast<std::size_t>(placement_index) >= doc.placements.size()) {
        return -1;
    }
    const auto& p = doc.placements[static_cast<std::size_t>(placement_index)];
    if (p.submesh_index < 0 || static_cast<std::size_t>(p.submesh_index) >= doc.submeshes.size()) {
        return -1;
    }
    const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
    i32 best_vi = -1;
    f64 best_score = std::numeric_limits<f64>::max();
    for (std::size_t vi = 0; vi < sm.vertices.size(); ++vi) {
        const auto& v = sm.vertices[vi];
        const std::array<f64, 3> ws{
            static_cast<f64>(p.pos_x + v.x + kWorldOffset),
            static_cast<f64>(p.pos_y - v.y),
            static_cast<f64>(p.pos_z + v.z + kWorldOffset),
        };
        f64 sx = 0.0, sy = 0.0, cz = 0.0;
        if (!project_world_to_screen(basis, ws, sx, sy, cz)) continue;
        const f64 dist_px = std::hypot(sx - static_cast<f64>(vp_x), sy - static_cast<f64>(vp_y));
        if (dist_px > max_px_radius) continue;
        const f64 score = cz * (1.0 + 0.08 * dist_px);
        if (score < best_score) {
            best_score = score;
            best_vi = static_cast<i32>(vi);
        }
    }
    return best_vi;
}

VertexSnapHit snap_screen_to_mesh_vertex(const enhanced::CameraBasis& basis, f32 vp_x, f32 vp_y,
                                         const EditableTrackDocument& doc, i32 ignore_placement,
                                         f64 max_px_radius, PickFilter filter) noexcept {
    VertexSnapHit best{};
    f64 best_score = std::numeric_limits<f64>::max();
    for (std::size_t pi = 0; pi < doc.placements.size(); ++pi) {
        if (static_cast<i32>(pi) == ignore_placement) continue;
        const auto& p = doc.placements[pi];
        if (!placement_matches_pick_filter(p.archetype_id, filter)) continue;
        if (p.submesh_index < 0 ||
            static_cast<std::size_t>(p.submesh_index) >= doc.submeshes.size()) {
            continue;
        }
        const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
        for (std::size_t vi = 0; vi < sm.vertices.size(); ++vi) {
            const auto& v = sm.vertices[vi];
            const std::array<i32, 3> wu{p.pos_x + v.x, p.pos_y - v.y, p.pos_z + v.z};
            const std::array<f64, 3> ws{
                static_cast<f64>(wu[0] + kWorldOffset),
                static_cast<f64>(wu[1]),
                static_cast<f64>(wu[2] + kWorldOffset),
            };
            f64 sx = 0.0, sy = 0.0, cz = 0.0;
            if (!project_world_to_screen(basis, ws, sx, sy, cz)) continue;
            if (sx < -max_px_radius || sx > basis.vp_w + max_px_radius ||
                sy < -max_px_radius || sy > basis.vp_h + max_px_radius) {
                continue;
            }
            const f64 dist_px =
                std::hypot(sx - static_cast<f64>(vp_x), sy - static_cast<f64>(vp_y));
            if (dist_px > max_px_radius) continue;
            const f64 score = cz * (1.0 + 0.08 * dist_px);
            if (score < best_score) {
                best_score = score;
                best.hit = true;
                best.placement_index = static_cast<i32>(pi);
                best.vertex_index = static_cast<i32>(vi);
                best.world_unshifted = wu;
                best.screen_dist_px = dist_px;
                best.cam_z = cz;
            }
        }
    }
    return best;
}

} // namespace rd::mod_tools
