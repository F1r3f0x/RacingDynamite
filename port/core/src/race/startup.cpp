#include <algorithm>
#include <rd/core/championship.h>
#include <rd/core/engine.hpp>

namespace rd {
bool Engine::start_race(const formats::BtzSettings& s, bool viewer) {
    constexpr std::string_view names[] = {"CANADA",  "USA",     "CARIB", "BRAZIL",
                                          "AUSTRIA", "ICELAND", "JAPAN"};
    auto fail = [&](std::string reason) {
        ctx_.world.load_error = std::move(reason);
        return false;
    };
    if (s.difficulty_tier < 0 || s.difficulty_tier > 3 || s.track_index < 0 || s.track_index >= 7 ||
        s.num_racers < 1 || s.num_racers > 8)
        return fail("Invalid track selection");
    for (i32 i = 0; i < s.num_racers; ++i) {
        if (s.player_car_ids[i] < 0 || s.player_car_ids[i] > 10)
            return fail("Invalid car selection");
    }
    RaceWorldState world;
    // Vehicle setup runs before the race configures its display.
    world.scene.projection = last_race_projection_;
    world.settings = s;
    world.tall_cars = ctx_.menu.codes[0];
    world.wave_view = ctx_.menu.codes[3];
    world.orbit_view = ctx_.menu.codes[5];
    world.pursuit.remaining = s.num_racers;
    auto& track = world.track;
    track.index = s.game_mode == 0 ? rd_course_sequence[s.difficulty_tier * 7 + s.track_index] : s.track_index;
    track.name = names[track.index];
    if (s.game_mode == 2 && s.num_racers == 1 && s.ghost_car_enabled)
        world.replay.opponent = best_trials_[track.index];
    // Race_LoadSavedSettings copies controls only for local players.
    world.players.resize(s.num_racers);
    for (i32 i = 0; i < s.num_racers; ++i) {
        auto& p = world.players[i];
        p.car_model_id = s.player_car_ids[i];
        p.controller_kind = s.driver_types[i];
        p.gearbox_or_status = s.player_active[i];
        const auto& name = i ? s.driver_names[i - 1] : s.player1_custom_name;
        std::copy(name.begin(), std::find(name.begin(), name.end(), '\0'), p.driver_name.begin());
        if (!i || (i == 1 && s.game_splitscreen)) {
            p.input_device = s.player_control_device[i];
            p.auto_accelerate = s.player_auto_accelerate[i];
            p.key_bindings = s.key_bindings[i];
            if (s.difficulty_tier == 3) std::swap(p.key_bindings[0], p.key_bindings[1]);
        }
    }
    // Race_LoadTrackAssets leaves spline and surface data for stage three.
    auto* fs = ctx_.services.vfs;
    const std::string name(track.name);
    const auto base = "LEVELS/" + name + "/" + name;
    std::vector<u8> bytes;
    if (!fs) return fail(base + ".COL");
    if (!viewer) {
        if (!prepare_loading(world, base)) return false;
    } else {
        if (!fs->read_file(base + ".COL", world.loading.colors)) return fail(base + ".COL");
        if (!fs->read_file(base + ".PAN", world.raster.panel_lookup)) return fail(base + ".PAN");
    }
    if (!fs->read_file(base + ".SHD", world.raster.shade)) return fail(base + ".SHD");
    if (!fs->read_file(base + ".TAB", world.raster.table)) return fail(base + ".TAB");
    draw_loading(world, 5);
    if (!fs->read_file(base + ".PLC", bytes) || !formats::load_plc_file(bytes, track.placements) ||
        !track.placements.object_count)
        return fail(base + ".PLC");
    if (!fs->read_file("CARS/CARS.PLC", world.loading.car_placements)) return fail("CARS/CARS.PLC");
    track.attributes = formats::unpack_plc_segments(track.placements);
    draw_loading(world, 12);
    if (!fs->read_file(base + ".MSH", track.meshes)) return fail(base + ".MSH");
    if (!fs->read_file("CARS/CARS.MSH", world.loading.car_meshes)) return fail("CARS/CARS.MSH");
    formats::MshSubmesh mesh;
    for (const auto& obj : track.placements.objects) {
        // Road meshes are decoded and checked during recentering.
        if (obj.model_type <= 50) continue;
        if (obj.submesh_offset < 0 || !formats::parse_msh_submesh(track.meshes, obj.submesh_offset, mesh))
            return fail(base + ".MSH");
    }
    draw_loading(world, 18);
    if (!world.loading.load_pages(*fs, base + ".TEX", ctx_.world.load_error)) return false;
    draw_loading(world, 25);
    if (!fs->read_file(base + ".POS", bytes) ||
        !formats::load_pos_file(bytes, track.placements.object_count, track.animations))
        return fail(base + ".POS");
    if (!viewer && !load_race_hud(world)) return false;
    draw_loading(world, 30);
    world.animation_start = ctx_.platform.last_frame_time_ms;
    world.ai_random = ctx_.world.ai_random;
    world.model_passing = ctx_.world.model_passing;
    world.scene.texture_ticks = ctx_.world.scene.texture_ticks;
    world.ground.result = ctx_.world.ground.result;
    ctx_.world = std::move(world);
    // Race_LoadSavedSettings chooses music before vehicle setup reseeds the generator.
    if (!viewer) select_race_music();
    ctx_.game.num_racers = s.num_racers;
    ctx_.game.championship_credits = 3;
    if (ctx_.game.menu_state) silence_output();
    release_menu_scene();
    ctx_.menu_samples.clear();
    ctx_.game.menu_state = 0;
    // Game_StateDispatcher publishes the next stage number on return.
    ctx_.game.race_load_stage = 2;
    return true;
}

bool Engine::load_retry_stage1() {
    // Dispatch stage one on the tick following Race_Teardown. The saved
    // settings, cup scores and trial opponent outlive the old scene.
    auto& w = ctx_.world;
    const auto settings = w.settings;
    const auto scores = w.results.scores;
    const auto credits = ctx_.game.championship_credits;
    auto opponent = std::move(w.replay.opponent);
    if (!set_display_mode(0) || !start_race(settings)) return false;
    ctx_.game.championship_credits = credits;
    w.results.scores = scores;
    auto& saved = w.replay.opponent;
    if (saved.records.empty() || (!opponent.records.empty() && opponent.centiseconds < saved.centiseconds))
        saved = std::move(opponent);
    return true;
}

bool Engine::load_race_stage2() {
    auto& w = ctx_.world;
    auto* fs = ctx_.services.vfs;
    if (!fs || !w.track.build_road_sequence()) {
        w.load_error = std::string(w.track.name) + " road sequence";
        return false;
    }
    draw_loading(w, 34);
    w.raster.transparency.resize(65536);
    gfx::generate_transparency_table(w.raster.transparency.data());
    draw_loading(w, 40);
    if (!w.setup_vehicles(*fs)) {
        w.load_error = "CARS/CARS.PLC or CARS/CARS.MSH";
        return false;
    }
    draw_loading(w, 46);
    draw_loading(w, 52);
    if (ctx_.services.audio && w.replay.ghost.records.empty() && !w.load_sounds(*fs, ctx_.mixer))
        return false;
    draw_loading(w, 60);
    if (!w.setup_scene(*fs, ctx_.lisa, ctx_.primary_surface.palette, ctx_.services.texture_cache)) return false;
    const auto mode = w.settings.multiplayer_mode;
    if ((mode == 3 || mode == 4) &&
        !w.draw_driver_names(ctx_.lisa, ctx_.fonts, ctx_.sprites, ctx_.menu_graphics.lookup)) {
        w.load_error = "multiplayer driver names";
        return false;
    }
    draw_loading(w, 70);
    ctx_.game.race_load_stage = 3;
    return true;
}

bool Engine::load_race_stage3(bool viewer) {
    auto& w = ctx_.world;
    auto& track = w.track;
    const auto name = std::string(track.name);
    const auto base = "LEVELS/" + name + "/" + name;
    auto* fs = ctx_.services.vfs;
    std::vector<u8> bytes;
    for (auto& stream : track.animations.tracks) {
        if (stream.frame_count <= 0 || stream.current_frame < 0 || stream.current_frame > stream.frame_count) {
            w.load_error = base + ".POS";
            return false;
        }
        formats::prepare_pos_cyclic_deltas(stream);
    }
    if (!fs || !fs->read_file(base + ".TRI", bytes) || !formats::load_tri_file(bytes, track.road) ||
        track.road.chunks.empty() || !track.build_splines()) {
        w.load_error = base + ".TRI";
        return false;
    }
    draw_loading(w, 75);
    if (!viewer && ctx_.services.audio && !w.start_scenery_sounds(ctx_.mixer)) return false;
    draw_loading(w, 78);
    if (!viewer && !prepare_raster()) return false;
    draw_loading(w, 81);
    draw_loading(w, 84);
    if (!w.scene.bind_texture_groups(track)) {
        w.load_error = "track texture groups";
        return false;
    }
    draw_loading(w, 90);
    if (!w.replay.opponent.records.empty()) {
        if (!w.replay.setup_opponent(ctx_.lisa, w.models.at(w.replay.opponent.car))) {
            w.load_error = "ghost scene objects";
            return false;
        }
        w.scene.object_count += w.replay.parts.size();
    }
    draw_loading(w, 95);
    if (!fs->read_file(base + ".SRF", bytes) || !formats::load_srf_file(bytes, track.surface)) {
        w.load_error = base + ".SRF";
        return false;
    }
    draw_loading(w, 100);
    if (viewer) return true;
    w.loading = {};
    if (!set_display_mode(w.settings.resolution_mode) || !reset_raster()) return false;
    if (w.settings.multiplayer_mode != 3 && w.settings.multiplayer_mode != 4) {
        start_race_music(true);
        w.begin_countdown(ctx_.platform);
    }
    ctx_.game.race_load_stage = 0;
    ctx_.game.in_race = 1;
    ctx_.game.state_flag = 0;
    return true;
}
} // namespace rd
