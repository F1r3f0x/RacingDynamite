#include <rd/enhanced/interpolation.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace rd::enhanced {

f64 lerp_scalar(f64 a, f64 b, f64 alpha) noexcept {
    return a + (b - a) * alpha;
}

f64 wrap_angle_tenths(f64 angle) noexcept {
    if (!std::isfinite(angle)) return 0.0;
    if (angle >= 0.0 && angle < 3600.0) return angle;
    if (angle >= -3600.0 && angle < 0.0) return angle + 3600.0;
    if (angle >= 3600.0 && angle < 7200.0) return angle - 3600.0;
    f64 w = std::fmod(angle, 3600.0);
    if (w < 0.0) w += 3600.0;
    if (w >= 3600.0) w = 0.0;
    return w;
}

f64 shortest_arc_delta_tenths(f64 from_tenths, f64 to_tenths) noexcept {
    const f64 a = wrap_angle_tenths(from_tenths);
    const f64 b = wrap_angle_tenths(to_tenths);
    f64 d = b - a;
    if (d > 1800.0) d -= 3600.0;
    else if (d < -1800.0) d += 3600.0;
    return d;
}

f64 lerp_angle_tenths(f64 from_tenths, f64 to_tenths, f64 alpha) noexcept {
    const f64 a = wrap_angle_tenths(from_tenths);
    const f64 b = wrap_angle_tenths(to_tenths);
    f64 d = b - a;
    if (d > 1800.0) d -= 3600.0;
    else if (d < -1800.0) d += 3600.0;
    return wrap_angle_tenths(a + d * alpha);
}

namespace {

void refresh_object(std::vector<ObjectSnap>& objects,
                    const std::vector<gfx::LisaSpatialObject>& objs, u32 handle) noexcept {
    if (handle >= objects.size() || handle >= objs.size()) return;
    const auto& src = objs[handle];
    objects[handle] = {
        src.position,
        src.parameter,
        src.linked && !src.released,
        InterpEntityKind::static_obj,
        0,
    };
}

void refresh_skid_range(std::vector<ObjectSnap>& objects,
                        const std::vector<gfx::LisaSpatialObject>& objs,
                        const std::vector<gfx::LisaObjectDescriptor>& skids,
                        std::size_t from_cursor, std::size_t to_cursor) noexcept {
    const std::size_t cap = skids.size();
    if (cap == 0) return;
    const std::size_t from = from_cursor % cap;
    const std::size_t to = to_cursor % cap;
    if (from == to) return;
    const std::size_t steps = (to > from) ? (to - from) : (cap - from + to);
    for (std::size_t s = 0; s < steps; ++s) {
        const auto& d = skids[(from + s) % cap];
        if (d.object.value == 0 && d.runtime_state == 0) continue;
        refresh_object(objects, objs, d.object.value);
    }
}

void refresh_and_tag(RaceSnapshot& out,
                     const std::vector<gfx::LisaSpatialObject>& objs, u32 handle,
                     InterpEntityKind kind, i32 aux_state) {
    if (handle >= out.objects.size() || handle >= objs.size()) return;
    const auto& src = objs[handle];
    out.objects[handle] = {
        src.position,
        src.parameter,
        src.linked && !src.released,
        kind,
        aux_state,
    };
    out.tagged_handles.push_back(handle);
}

i32 max_axis_delta_i32(const std::array<i32, 3>& a, const std::array<i32, 3>& b) noexcept {
    const i64 dx = std::abs(static_cast<i64>(b[0]) - static_cast<i64>(a[0]));
    const i64 dy = std::abs(static_cast<i64>(b[1]) - static_cast<i64>(a[1]));
    const i64 dz = std::abs(static_cast<i64>(b[2]) - static_cast<i64>(a[2]));
    return static_cast<i32>(std::max({dx, dy, dz}));
}

f64 max_axis_delta_f64(const std::array<f64, 3>& a, const std::array<f64, 3>& b) noexcept {
    return std::max({std::abs(b[0] - a[0]), std::abs(b[1] - a[1]), std::abs(b[2] - a[2])});
}

InterpObjectPose snap_pose(const ObjectSnap& s) noexcept {
    const bool has_rot = (s.parameter[0] != 0 || s.parameter[1] != 0 || s.parameter[2] != 0);
    return {
        {static_cast<f64>(s.position[0]), static_cast<f64>(s.position[1]),
         static_cast<f64>(s.position[2])},
        {
            has_rot ? static_cast<f64>(static_cast<i16>(s.parameter[0])) : 0.0,
            has_rot ? static_cast<f64>(static_cast<i16>(s.parameter[1])) : 0.0,
            has_rot ? static_cast<f64>(static_cast<i16>(s.parameter[2])) : 0.0,
        },
        has_rot,
    };
}

} // namespace

void InterpolationState::reset() noexcept {
    prev_.valid = false;
    curr_.valid = false;
    prev_.track_index = -1;
    curr_.track_index = -1;
    prev_.tagged_handles.clear();
    curr_.tagged_handles.clear();
    prev_.skid_cursor = 0;
    curr_.skid_cursor = 0;
}

void InterpolationState::capture_snapshot(const EngineContext& ctx, RaceSnapshot& out,
                                          const RaceSnapshot* prev_hint,
                                          bool include_particles) {
    const auto& w = ctx.world;
    const auto& objs = ctx.lisa.spatial_objects;
    const bool full_rebuild =
        !out.valid || out.track_index != w.track.index || out.objects.size() != objs.size();
    out.valid = !w.racers.empty() && !w.cameras.empty();
    out.track_index = w.track.index;
    if (full_rebuild) {
        out.objects.resize(objs.size());
        for (std::size_t i = 0; i < objs.size(); ++i) {
            const auto& src = objs[i];
            out.objects[i] = {
                src.position,
                src.parameter,
                src.linked && !src.released,
                InterpEntityKind::static_obj,
                0,
            };
        }
        out.tagged_handles.clear();
        out.skid_cursor = w.scene.skid_cursor;
    } else {
        // Revert previously tagged dynamic handles back to static_obj with fresh pose/link state.
        for (u32 h : out.tagged_handles) {
            refresh_object(out.objects, objs, h);
        }
        out.tagged_handles.clear();
        if (prev_hint && prev_hint->valid && prev_hint->track_index == w.track.index) {
            for (u32 h : prev_hint->tagged_handles) {
                refresh_object(out.objects, objs, h);
            }
        }
        // Refresh non-interpolated dynamic descriptors that can move or relink between ticks.
        for (const auto& d : w.scene.arrows) {
            if (d.object.value == 0 && d.runtime_state == 0) continue;
            refresh_object(out.objects, objs, d.object.value);
        }
        for (const auto& d : w.scene.flares) {
            if (d.object.value == 0 && d.runtime_state == 0) continue;
            refresh_object(out.objects, objs, d.object.value);
        }
        if (!w.scene.skids.empty()) {
            const std::size_t mid_cur =
                (prev_hint && prev_hint->valid && prev_hint->track_index == w.track.index)
                    ? prev_hint->skid_cursor
                    : out.skid_cursor;
            refresh_skid_range(out.objects, objs, w.scene.skids, out.skid_cursor, mid_cur);
            refresh_skid_range(out.objects, objs, w.scene.skids, mid_cur, w.scene.skid_cursor);
            out.skid_cursor = w.scene.skid_cursor;
        }
    }

    // Tag vehicles (body, wheels, shadow, projection, name)
    for (std::size_t r = 0; r < w.scene.vehicles.size(); ++r) {
        const auto& v = w.scene.vehicles[r];
        i32 racer_flags = 0;
        if (r < w.racers.size()) {
            const auto& rs = w.racers[r];
            racer_flags = (rs.in_wreck() ? 1 : 0) | (rs.reset_to_road ? 2 : 0) |
                          (rs.recoveries << 8);
        }
        auto tag_desc = [&](const gfx::LisaObjectDescriptor& d) {
            if (d.object.value == 0 && d.runtime_state == 0) return;
            refresh_and_tag(out, objs, d.object.value, InterpEntityKind::vehicle,
                            (d.runtime_state << 4) | racer_flags);
        };
        tag_desc(v.body);
        for (const auto& wh : v.wheels) tag_desc(wh);
        tag_desc(v.shadow);
        tag_desc(v.projection);
        tag_desc(v.name);
    }

    // Tag live ghost parts
    if (!w.replay.opponent.records.empty()) {
        const i32 ghost_step = static_cast<i32>(w.replay.captured.size());
        for (const auto& part : w.replay.parts) {
            if (part.object.value == 0 && part.runtime_state == 0) continue;
            refresh_and_tag(out, objs, part.object.value, InterpEntityKind::ghost, ghost_step);
        }
    }

    // Tag animated .POS scenery
    for (const auto& tr : w.track.animations.tracks) {
        if (tr.object_index < w.scene.placements.size()) {
            const auto& d = w.scene.placements[tr.object_index];
            if (d.runtime_state == 1) {
                refresh_and_tag(out, objs, d.object.value, InterpEntityKind::animated_scenery,
                                tr.current_frame);
            }
        }
    }

    // Tag dynamic checkpoints
    for (const auto& cp : w.scene.checkpoints) {
        if (cp.placement >= 0 && static_cast<std::size_t>(cp.placement) < w.scene.placements.size()) {
            const auto& d = w.scene.placements[static_cast<std::size_t>(cp.placement)];
            refresh_and_tag(out, objs, d.object.value, InterpEntityKind::checkpoint,
                            cp.active ? 1 : 0);
        }
    }

    if (include_particles) {
        // Tag active particles
        const std::size_t pcount = std::min(w.scene.scenery_particles.size(),
                                            w.scene.particle_pool.size());
        for (std::size_t i = 0; i < pcount; ++i) {
            const auto& d = w.scene.scenery_particles[i];
            if (d.runtime_state == 0) continue;
            const auto& pt = w.scene.particle_pool[i];
            const u32 age_bits = static_cast<u32>(std::clamp(pt.age, 0, 0xFFFF));
            const u32 kind_bits = static_cast<u32>(pt.kind) & 0xFu;
            const u32 life_bits = static_cast<u32>(std::clamp(pt.lifetime, 0, 0xFFF));
            const i32 aux = static_cast<i32>(age_bits | (kind_bits << 16) | (life_bits << 20));
            refresh_and_tag(out, objs, d.object.value, InterpEntityKind::particle, aux);
        }

        // Tag weather cells
        for (const auto& d : w.scene.weather.objects) {
            if (d.object.value == 0 && d.runtime_state == 0) continue;
            refresh_and_tag(out, objs, d.object.value, InterpEntityKind::weather, 0);
        }
    }

    // Capture cameras read-only
    out.cameras = {};
    out.needle_angle = {};
    if (out.valid) {
        const std::size_t views = (w.racers.size() >= 2 && w.cameras.size() >= 2) ? 2 : 1;
        for (std::size_t v = 0; v < views; ++v) {
            gfx::LisaCamera cam = ctx.lisa.camera;
            w.set_race_view(cam, v);
            const std::size_t driver = v ? v : std::clamp<std::size_t>(w.results.leader, 0, w.racers.size() - 1);
            out.cameras[v] = {
                true,
                cam,
                w.racers[driver].rear_view,
                w.orbit_view,
                w.results.cinematic,
                w.results.angle,
                w.results.leader,
            };
            out.needle_angle[v] = w.racers[v].needle_angle;
        }
    }
    out.countdown = w.timing.countdown;
    out.results_fade = static_cast<f64>(w.results.fade);
}

void InterpolationState::capture_before_tick(const EngineContext& ctx) {
    if (curr_.valid && curr_.track_index == ctx.world.track.index &&
        curr_.objects.size() == ctx.lisa.spatial_objects.size()) {
        std::swap(prev_, curr_);
        return;
    }
    capture_snapshot(ctx, prev_, nullptr, include_particles_);
}

void InterpolationState::capture_after_tick(const EngineContext& ctx) {
    capture_snapshot(ctx, curr_, &prev_, include_particles_);
    if (!prev_.valid || prev_.track_index != curr_.track_index ||
        prev_.objects.size() != curr_.objects.size()) {
        prev_ = curr_;
    }
}

gfx::LisaCamera InterpolationState::interpolated_camera(std::size_t view_idx,
                                                        f64 alpha) const noexcept {
    if (view_idx >= 2) return {};
    const auto& c = curr_.cameras[view_idx];
    if (!c.valid) return {};
    const f64 t = std::clamp(alpha, 0.0, 1.0);
    if (t >= 1.0 || !prev_.valid) return c.cam;
    const auto& p = prev_.cameras[view_idx];
    if (!p.valid || p.rear_view != c.rear_view || p.orbit_view != c.orbit_view ||
        p.cinematic != c.cinematic || p.results_angle != c.results_angle ||
        p.results_leader != c.results_leader || (p.cam.zoom <= 0.0) != (c.cam.zoom <= 0.0) ||
        max_axis_delta_f64(p.cam.position, c.cam.position) > 500.0) {
        return c.cam;
    }

    gfx::LisaCamera out = c.cam;
    for (int i = 0; i < 3; ++i) {
        out.position[i] = lerp_scalar(p.cam.position[i], c.cam.position[i], t);
        out.rotation[i] = lerp_angle_tenths(p.cam.rotation[i], c.cam.rotation[i], t);
    }
    out.zoom = lerp_scalar(p.cam.zoom, c.cam.zoom, t);
    return out;
}

InterpObjectPose InterpolationState::interpolated_object(u32 handle, f64 alpha) const noexcept {
    if (handle >= curr_.objects.size()) return {};
    const auto& c = curr_.objects[handle];
    const f64 t = std::clamp(alpha, 0.0, 1.0);
    if (t >= 1.0 || !prev_.valid || handle >= prev_.objects.size()) return snap_pose(c);
    const auto& p = prev_.objects[handle];
    if (!p.linked || !c.linked || p.kind != c.kind || c.kind == InterpEntityKind::static_obj) {
        return snap_pose(c);
    }

    const i32 max_delta = max_axis_delta_i32(p.position, c.position);
    bool should_snap = false;
    switch (c.kind) {
    case InterpEntityKind::vehicle:
        should_snap = (c.aux_state != p.aux_state) || (max_delta > 500);
        break;
    case InterpEntityKind::ghost:
    case InterpEntityKind::animated_scenery:
        should_snap = (c.aux_state < p.aux_state) || (max_delta > 500);
        break;
    case InterpEntityKind::checkpoint:
        should_snap = (c.aux_state != p.aux_state) || (max_delta > 500);
        break;
    case InterpEntityKind::particle: {
        const u32 pu = static_cast<u32>(p.aux_state);
        const u32 cu = static_cast<u32>(c.aux_state);
        const u32 p_sig = pu >> 16;
        const u32 c_sig = cu >> 16;
        const u32 p_age = pu & 0xFFFFu;
        const u32 c_age = cu & 0xFFFFu;
        should_snap = (c_sig != p_sig) || (c_age <= p_age) || (c_age > p_age + 2u) || (max_delta > 500);
        break;
    }
    case InterpEntityKind::weather:
        should_snap = (max_delta > 400);
        break;
    case InterpEntityKind::static_obj:
        should_snap = true;
        break;
    }
    if (should_snap) return snap_pose(c);

    InterpObjectPose out{};
    for (int i = 0; i < 3; ++i) {
        out.position[i] = lerp_scalar(static_cast<f64>(p.position[i]),
                                      static_cast<f64>(c.position[i]), t);
    }
    const bool has_rot = (p.parameter[0] != 0 || p.parameter[1] != 0 || p.parameter[2] != 0 ||
                          c.parameter[0] != 0 || c.parameter[1] != 0 || c.parameter[2] != 0);
    out.has_rotation = has_rot;
    if (has_rot) {
        for (int i = 0; i < 3; ++i) {
            out.angles_tenths[i] = lerp_angle_tenths(
                static_cast<f64>(static_cast<i16>(p.parameter[i])),
                static_cast<f64>(static_cast<i16>(c.parameter[i])), t);
        }
    }
    return out;
}

f64 InterpolationState::interpolated_needle(std::size_t view_idx, f64 alpha) const noexcept {
    if (view_idx >= 2) return 0.0;
    const f64 t = std::clamp(alpha, 0.0, 1.0);
    if (t >= 1.0 || !prev_.valid || !curr_.valid) return curr_.needle_angle[view_idx];
    return lerp_scalar(prev_.needle_angle[view_idx], curr_.needle_angle[view_idx], t);
}

f64 InterpolationState::interpolated_countdown(f64 alpha) const noexcept {
    const f64 t = std::clamp(alpha, 0.0, 1.0);
    if (t >= 1.0 || !prev_.valid || !curr_.valid) return curr_.countdown;
    if (prev_.countdown < 0.0 || curr_.countdown < 0.0 || curr_.countdown < prev_.countdown ||
        (curr_.countdown - prev_.countdown) >= 20.0) {
        return curr_.countdown;
    }
    return lerp_scalar(prev_.countdown, curr_.countdown, t);
}

f64 InterpolationState::interpolated_results_fade(f64 alpha) const noexcept {
    const f64 t = std::clamp(alpha, 0.0, 1.0);
    if (t >= 1.0 || !prev_.valid || !curr_.valid) return curr_.results_fade;
    if (std::abs(curr_.results_fade - prev_.results_fade) >= 20.0) return curr_.results_fade;
    return lerp_scalar(prev_.results_fade, curr_.results_fade, t);
}

void InterpolationState::set_snapshots_for_test(RaceSnapshot prev, RaceSnapshot curr) {
    prev_ = std::move(prev);
    curr_ = std::move(curr);
}

} // namespace rd::enhanced
