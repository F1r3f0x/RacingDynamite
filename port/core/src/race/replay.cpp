#include <algorithm>
#include <cmath>
#include <rd/core/engine.hpp>
#include <rd/core/gfx/color.hpp>
#include <rd/core/hal/vehicle_pose.h>
#include <rd/core/hal/body_motion.h>

namespace rd {
RdCaptureCar RacerState::capture_car() const {
    return {pos_x, pos_y, pos_z, pitch, yaw, roll, wrecked, road_section_index, completed_laps, lap_gate};
}

void RaceReplay::capture(const RacerState& racer, i32 sections, double elapsed, bool limit) {
    // A full vector represents the disabled cursor after its first wrap.
    if (captured.size() >= formats::kGstRecordCount) return;
    RdCaptureCursor cursor{static_cast<i32>(captured.size()), 0};
    const auto car = racer.capture_car();
    captured.emplace_back();
    rd_capture_frame(&car, sections, elapsed, limit, captured.data(), &cursor);
    if (!cursor.disabled) captured.resize(cursor.index);
}

formats::GstGhost RaceWorldState::record_trial() const {
    if (replay.captured.empty() || players.empty() || racers.empty()) return {};
    formats::GstGhost recording;
    recording.car = i16(players.front().car_model_id);
    recording.track = i16(track.index);
    recording.centiseconds = rd_ghost_centiseconds(racers.front().race_time_snapshot);
    std::copy_n(players.front().driver_name.begin(), 3, recording.name.begin());
    recording.records = replay.captured;
    // The save routine fills only the six pose words. Unused progress stays zero.
    recording.records.resize(formats::kGstRecordCount);
    rd_ghost_fill_tail(recording.records.data(), i32(replay.captured.size()));
    return recording;
}

std::vector<u8> RaceWorldState::export_trial() const {
    auto recording = record_trial();
    if (recording.records.empty()) return {};
    return formats::save_gst_ghost(recording);
}

bool RaceWorldState::beats_ghost(i32 best_centiseconds) const {
    // Race_CaptureGhostFrame disables saving when the write cursor wraps.
    if (replay.captured.empty() || racers.size() != 1 || !racers.front().has_quit_or_finished) return false;
    const bool disabled = !settings.ghost_car_enabled || replay.captured.size() >= formats::kGstRecordCount;
    return rd_ghost_is_best(settings.game_mode, disabled, best_centiseconds, racers.front().race_time_snapshot);
}

void Engine::finish_trial() {
    const auto& w = ctx_.world;
    if (w.settings.game_mode != 2) return;
    auto& saved = best_trials_.at(w.track.index);
    const auto& opponent = w.replay.opponent;
    const int best = opponent.records.empty() ? 3000000 : opponent.centiseconds;
    const int threshold = saved.records.empty() ? best : std::min(best, int(saved.centiseconds));
    if (w.beats_ghost(threshold)) {
        saved = w.record_trial();
        if (on_best_trial) on_best_trial(saved);
    }
    last_saved_track_ = saved.records.empty() ? -1 : w.track.index;
}

std::vector<u8> Engine::export_trial() const {
    // Keep diagnostic capture available during a live run, including at capacity.
    if (!ctx_.world.replay.captured.empty()) return ctx_.world.export_trial();
    if (last_saved_track_ < 0) return {};
    return formats::save_gst_ghost(best_trials_[last_saved_track_]);
}

bool Engine::import_best(std::size_t track, std::span<const u8> bytes) {
    formats::GstGhost ghost;
    if (track >= best_trials_.size() || !formats::load_gst_ghost(bytes, ghost) ||
        ghost.car < 0 || ghost.car >= 11 || ghost.track != int(track))
        return false;
    best_trials_[track] = std::move(ghost);
    return true;
}

bool Engine::start_trial(std::span<const u8> bytes) {
    formats::GstGhost recording;
    if (!initialized_ || ctx_.game.race_load_stage || ctx_.game.in_race ||
        !formats::load_gst_ghost(bytes, recording) || recording.car < 0 || recording.car >= 11 ||
        recording.track < 0 || recording.track >= 7)
        return false;
    auto settings = ctx_.menu.apply_settings();
    settings.game_mode = 2;
    settings.num_racers = 1;
    settings.game_splitscreen = 0;
    settings.ghost_car_enabled = 1;
    settings.track_index = recording.track;
    if (!start_race(settings)) return false;
    ctx_.world.replay.opponent = std::move(recording);
    return true;
}

const formats::GstCaptureRecord* RaceReplay::opponent_pose() const {
    return captured.size() < opponent.records.size() ? &opponent.records[captured.size()] : nullptr;
}

// Race_LoadGhostData stores compact lookup triangles. The vehicle loader has
// already moved each immutable wheel mesh to its hub.
bool RaceReplay::setup_opponent(gfx::LisaSystem& lisa, const VehicleModel& model) {
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const auto& source = i ? model.wheels[i - 1].mesh : model.body;
        if (source.polygons.empty()) return false;
        auto& stream = meshes[i];
        stream.resize(8 + source.vertices.size() * 12 + source.polygons.size() * 20);
        BinaryWriter writer(stream);
        writer.write_u32_le(source.vertices.size());
        writer.write_u32_le(source.polygons.size());
        for (auto v : source.vertices) {
            writer.write_i32_le(v.x);
            writer.write_i32_le(v.y);
            writer.write_i32_le(v.z);
        }
        for (const auto& f : source.polygons) {
            writer.write_u32_le(20);
            writer.write_u32_le(f.vi0);
            writer.write_u32_le(f.vi1);
            writer.write_u32_le(f.vi2);
            writer.write_u32_le(1);
        }
        if (!lisa.create_dynamic_object(parts[i], {stream, u32(i != 0), u16(i ? 200 : 110), 0, 0xffff}))
            return false;
    }
    return true;
}

bool RaceReplay::advance_opponent(gfx::LisaSystem& lisa, double elapsed, bool limit) {
    const auto* pose = opponent_pose();
    if (limit || !pose) {
        for (auto& d : parts)
            if (!lisa.remove_object_from_cell(d)) return false;
        return true;
    }
    const auto angle = [](i16 n) { return i32(n / 1024. * 57.295779513082195 * 10); };
    for (std::size_t i = 0; i < parts.size(); ++i) {
        auto& stream = meshes[i];
        BinaryReader reader(stream);
        u32 vertices, faces;
        if (!reader.read_u32_le(vertices) || !reader.read_u32_le(faces) ||
            8 + std::size_t(vertices) * 12 + std::size_t(faces) * 20 != stream.size())
            return false;
        const auto shade = 49 + int(std::sin((elapsed + (i ? 9 : 0)) * (1. / 3)) * 3);
        // The original payload is a little-endian word initially set to one.
        for (std::size_t offset = 8 + vertices * 12 + 16; offset < stream.size(); offset += 20)
            stream[offset] = u8(shade);
        auto& d = parts[i];
        d.position = {pose->x + 25600, pose->y, pose->z + 25600};
        d.parameter = {angle(pose->pitch), angle(pose->heading), angle(pose->roll)};
        if (!(d.runtime_state ? lisa.update_object_spatial_grid(d) : lisa.move_dynamic_object(d)))
            return false;
    }
    return true;
}

bool Engine::start_replay(std::span<const u8> bytes, bool draw) {
    formats::GstGhost recording;
    if (!initialized_ || ctx_.game.race_load_stage || !formats::load_gst_ghost(bytes, recording) ||
        recording.car < 0 || recording.car >= 11 || recording.track < 0 || recording.track >= 7)
        return false;
    formats::BtzSettings s;
    s.game_mode = 2;
    s.num_racers = 1;
    s.track_index = recording.track;
    s.player_car_ids[0] = recording.car;
    if (!start_race(s, true)) return false;
    auto& w = ctx_.world;
    w.replay.ghost = std::move(recording);
    w.replay.draw = draw;
    return true;
}

bool RaceWorldState::move_vehicle(gfx::LisaSystem& lisa, std::size_t index) {
    auto& car = scene.vehicles.at(index);
    const auto& r = racers.at(index);
    if (timing.active) {
        if (players[index].car_model_id == 7) {
            // Leave the first vertex anchored. Rewrite the other three from
            // the current lean, without accumulating last frame's rounding.
            auto& mesh = scene.streams.at(car.projection_stream);
            if (mesh.size() != 35 * sizeof(i32)) {
                load_error = "invalid model 7 attachment";
                return false;
            }
            BinaryWriter vertices(std::span<u8>(mesh).subspan(20, 36));
            i32 points[9]{0, -25, 0, 0, -40, 0, 0, -55, 0};
            rd_attachment(r.lateral_lean, r.longitudinal_lean, points);
            for (auto value : points) vertices.write_i32_le(value);
        }
        const auto& model = models.at(players[index].car_model_id);
        const bool crushed = r.crushed_ticks != 0;
        const bool changed = car.crushed != crushed;
        if (changed) {
            auto& body = scene.streams.at(car.body_stream);
            BinaryWriter vertices(std::span<u8>(body).subspan(8));
            for (auto v : model.body.vertices) {
                if (!vertices.write_i32_le(crushed ? i32(v.x * 1.2) : v.x) ||
                    !vertices.write_i32_le(crushed ? i32(v.y * .2) : v.y) ||
                    !vertices.write_i32_le(crushed ? i32(v.z * 1.6) : v.z)) {
                    load_error = "truncated car body";
                    return false;
                }
            }
            if (!lisa.set_dynamic_object_mesh(car.body, {body, 1, u16(100 + index), 0, 0xffff})) {
                load_error = "car body replacement";
                return false;
            }
            car.crushed = crushed;
        }
        // Rotate each front wheel about its hub using the immutable model.
        // The Lisa binding borrows this car's packed stream, so keep it in place.
        const auto rad = r.wheel_angle * 0.017453292519943334;
        const auto c = std::cos(rad), s = std::sin(rad);
        for (int j = 0; j < (changed || crushed ? 4 : 2); ++j) {
            const auto& wheel = model.wheels[j];
            auto& stream = scene.streams.at(car.wheel_streams[j]);
            BinaryWriter vertices(std::span<u8>(stream).subspan(8));
            for (auto v : wheel.mesh.vertices) {
                const auto x = double(v.x) - wheel.offset_x, z = double(v.z) - wheel.offset_z;
                if (crushed) {
                    // The Windows flattened pose lays the wheels on their
                    // sides, swapping local Y and Z before spreading the hubs.
                    v.z = i32(v.y + wheel.offset_z * 1.5);
                    v.y = i32(z);
                } else if (j < 2) {
                    v.x = i32(x * c - z * s + wheel.offset_x);
                    v.z = i32(z * c + x * s + wheel.offset_z);
                }
                if (!vertices.write_i32_le(v.x) || !vertices.write_i32_le(v.y) ||
                    !vertices.write_i32_le(v.z)) {
                    load_error = "truncated wheel mesh";
                    return false;
                }
            }
        }
    }
    RdPartPose body{}, wheels{}, shadow{};
    if (timing.active) {
        const RdVehiclePose pose{r.pos_x, r.pos_y, r.pos_z, r.ground_y, r.pitch, r.yaw, r.roll,
                                 r.body_pitch, r.body_roll};
        i32 corners[12]{};
        rd_vehicle_pose(&pose, models.at(players[index].car_model_id).bounds.data(),
                        &body, &wheels, &shadow, corners);
        auto& mesh = scene.streams.at(car.shadow_stream);
        if (mesh.size() < 8 + sizeof(corners)) {
            load_error = "truncated car shadow";
            return false;
        }
        BinaryWriter vertices(std::span<u8>(mesh).subspan(8));
        for (auto v : corners) vertices.write_i32_le(v);
    } else {
        // Race_UpdateGhostMotion uses one pose for the whole vehicle.
        auto angle = [](double a) { return i32(a * 57.295779513082195 * 10); };
        body = {{i32(r.pos_x), i32(r.pos_y), i32(r.pos_z)}, {angle(r.pitch), angle(r.yaw), angle(r.roll)}};
        wheels = shadow = body;
    }
    auto move = [&](gfx::LisaObjectDescriptor& d, const RdPartPose& pose) {
        std::copy_n(pose.position, 3, d.position.begin());
        std::copy_n(pose.rotation, 3, d.parameter.begin());
        if (lisa.update_object_spatial_grid(d)) return true;
        load_error = "vehicle outside track grid";
        return false;
    };
    // Each cell is a head-inserted list. Preserve publication order on crossings.
    if (!move(car.body, body)) return false;
    if (!timing.active && !move(car.shadow, shadow)) return false;
    if (!timing.active && players[index].car_model_id == 7 && !move(car.projection, body)) return false;
    for (auto& wheel : car.wheels)
        if (!move(wheel, wheels)) return false;
    if (!timing.active) return true;
    if (players[index].car_model_id == 7 && !move(car.projection, body)) return false;
    if (!move(car.shadow, shadow)) return false;
    if (!car.name.object || r.wrecked || r.submerged) return true;
    car.name.position = {i32(r.pos_x), i32(r.pos_y), i32(r.pos_z)};
    return car.name.runtime_state ? lisa.update_object_spatial_grid(car.name)
                                  : lisa.move_dynamic_object(car.name);
}

bool Engine::advance_replay() {
    auto& w = ctx_.world;
    auto& replay = w.replay;
    if (replay.next >= replay.ghost.records.size()) return false;
    auto& lisa = ctx_.lisa;
    if (replay.draw && !replay.next && !prepare_raster()) return false;
    if (!w.advance_scenery(lisa, ctx_.platform.last_frame_time_ms)) {
        w.load_error = "animated scenery";
        return false;
    }
    auto& r = w.racers[0];
    auto& car = w.scene.vehicles[0];
    const auto& p = replay.ghost.records[replay.next];
    // Wheel rays precede integration and capture. Use the previous pose and
    // estimate its speed from the recorded displacement (GST omits velocity).
    if (replay.next == 0) {
        r.pos_x = p.x + 25600;
        r.pos_y = p.y;
        r.pos_z = p.z + 25600;
        r.yaw = p.heading / 1024.;
    }
    if (!w.sample_wheels(lisa, 0)) {
        w.load_error = "ghost wheel surface query";
        return false;
    }
    r.vel_x = p.x + 25600 - r.pos_x;
    r.vel_y = p.y - r.pos_y;
    r.vel_z = p.z + 25600 - r.pos_z;
    r.speed_metric = std::hypot(r.vel_x, r.vel_z) * 72. / 21.76 * 3.6;
    r.pos_x = p.x + 25600;
    r.pos_y = p.y;
    r.pos_z = p.z + 25600;
    r.yaw = p.heading / 1024.;
    r.pitch = p.pitch / 1024.;
    r.roll = p.roll / 1024.;
    if (!w.move_vehicle(lisa, 0)) return false;
    lisa.camera.position = {r.pos_x, r.pos_y, r.pos_z};
    lisa.collect_orthographic_visible_objects();
    if (!w.ground.run(lisa, car.body.position, false, 50)) {
        w.load_error = "invalid ground mesh";
        return false;
    }
    // Capture advances once per half-unit of the 36 Hz simulation clock.
    const double seconds = replay.next / 72.;
    if (!r.has_quit_or_finished) {
        r.race_time_snapshot = seconds;
        r.lap_elapsed = seconds - r.lap_start;
    }
    w.update_lap(0, seconds);
    if (replay.draw) {
        // Viewer camera, independent of the Windows live driver camera.
        lisa.camera.position = {r.pos_x - 320 * std::sin(r.yaw), r.pos_y + 124,
                                r.pos_z - 320 * std::cos(r.yaw)};
        lisa.camera.target_position = car.body.position;
        auto& pixels = ctx_.primary_surface.pixels;
        std::fill(pixels.begin(), pixels.end(), 0);
        gfx::LisaRasterContext raster{pixels,         {0, 0, 319, 199}, w.raster.table,
                                      w.raster.shade, w.raster.panel_lookup, w.raster.transparency};
        if (!lisa.render_scene(raster.clip) || !lisa.execute_raster_commands(raster)) {
            w.load_error = "ghost rendering at record " + std::to_string(replay.next);
            return false;
        }
    }
    ++replay.next;
    return true;
}
} // namespace rd
