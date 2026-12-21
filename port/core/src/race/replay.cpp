#include <cmath>
#include <rd/core/engine.hpp>
#include <rd/core/gfx/color.hpp>

namespace rd {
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
    if (!start_race(s)) return false;
    auto& w = ctx_.world;
    w.replay.ghost = std::move(recording);
    w.replay.draw = draw;
    return true;
}

bool Engine::advance_replay() {
    auto& w = ctx_.world;
    auto& replay = w.replay;
    if (replay.next >= replay.ghost.records.size()) return false;
    auto& lisa = ctx_.lisa;
    if (replay.draw && !replay.next) {
        auto name = std::string(w.track.name);
        auto base = "LEVELS/" + name + "/" + name;
        if (!ctx_.services.vfs->read_file(base + ".TAB", replay.table) ||
            !ctx_.services.vfs->read_file(base + ".SHD", replay.shade) ||
            !lisa.init_rasterizer_tables(320, 200)) {
            w.load_error = base + " replay tables";
            return false;
        }
        replay.transparency.resize(65536);
        gfx::generate_transparency_table(replay.transparency.data());
    }
    if (!w.advance_scenery(lisa, ctx_.platform.last_frame_time_ms)) {
        w.load_error = "animated scenery";
        return false;
    }
    auto& r = w.racers[0];
    auto& car = w.scene.vehicles[0];
    const auto& p = replay.ghost.records[replay.next];
    r.pos_x = p.x + 25600;
    r.pos_y = p.y;
    r.pos_z = p.z + 25600;
    r.yaw = p.heading / 1024.;
    r.pitch = p.pitch / 1024.;
    r.roll = p.roll / 1024.;
    // Race_UpdateGhostMotion converts radians to tenths of degrees.
    auto angle = [](double a) { return i32(a * 57.295779513082195 * 10); };
    auto move = [&](gfx::LisaObjectDescriptor& d) {
        d.position = {i32(r.pos_x), p.y, i32(r.pos_z)};
        d.parameter = {angle(r.pitch), angle(r.yaw), angle(r.roll)};
        if (lisa.update_object_spatial_grid(d)) return true;
        w.load_error = "ghost outside track grid";
        return false;
    };
    if (!move(car.body) || !move(car.shadow) || (replay.ghost.car == 7 && !move(car.projection)))
        return false;
    for (auto& wheel : car.wheels)
        if (!move(wheel)) return false;
    lisa.camera.position = {r.pos_x, r.pos_y, r.pos_z};
    lisa.collect_orthographic_visible_objects();
    if (!w.ground.run(lisa, car.body.position, false, 50)) {
        w.load_error = "invalid ground mesh";
        return false;
    }
    if (replay.draw) {
        // Viewer camera, independent of the Windows live driver camera.
        lisa.camera.position = {r.pos_x - 320 * std::sin(r.yaw), r.pos_y + 124,
                                r.pos_z - 320 * std::cos(r.yaw)};
        lisa.camera.target_position = car.body.position;
        auto& pixels = ctx_.primary_surface.pixels;
        std::fill(pixels.begin(), pixels.end(), 0);
        gfx::LisaRasterContext raster{pixels,       {0, 0, 319, 199}, replay.table,
                                      replay.shade, replay.shade,     replay.transparency};
        if (!lisa.render_scene(raster.clip) || !lisa.execute_raster_commands(raster)) {
            w.load_error = "ghost rendering at record " + std::to_string(replay.next);
            return false;
        }
    }
    ++replay.next;
    return true;
}
} // namespace rd
