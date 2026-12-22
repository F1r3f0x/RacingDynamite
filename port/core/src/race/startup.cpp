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
    if (s.difficulty_tier < 0 || s.difficulty_tier > 3 || s.track_index < 0 || s.track_index >= 7)
        return fail("Invalid track selection");
    RaceWorldState world;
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
    // Publish the roster and track together, after validating all five files.
    auto* fs = ctx_.services.vfs;
    const std::string name(track.name);
    const auto base = "LEVELS/" + name + "/" + name;
    std::vector<u8> bytes;
    if (!fs || !fs->read_file(base + ".PLC", bytes) || !formats::load_plc_file(bytes, track.placements) ||
        !track.placements.object_count)
        return fail(base + ".PLC");
    if (!viewer && !prepare_loading(world, base)) return false;
    draw_loading(world, 5);
    track.attributes = formats::unpack_plc_segments(track.placements);
    draw_loading(world, 12);
    if (!fs->read_file(base + ".MSH", track.meshes)) return fail(base + ".MSH");
    formats::MshSubmesh mesh;
    for (const auto& obj : track.placements.objects) {
        // Road meshes are decoded and checked during recentering.
        if (obj.model_type <= 50) continue;
        if (obj.submesh_offset < 0 || !formats::parse_msh_submesh(track.meshes, obj.submesh_offset, mesh))
            return fail(base + ".MSH");
    }
    draw_loading(world, 18);
    if (!fs->read_file(base + ".TRI", bytes) || !formats::load_tri_file(bytes, track.road) ||
        track.road.chunks.empty())
        return fail(base + ".TRI");
    if (!fs->read_file(base + ".SRF", bytes) || !formats::load_srf_file(bytes, track.surface))
        return fail(base + ".SRF");
    draw_loading(world, 25);
    if (!fs->read_file(base + ".POS", bytes) ||
        !formats::load_pos_file(bytes, track.placements.object_count, track.animations))
        return fail(base + ".POS");
    if (!track.build_road_sequence()) return fail(base + " road sequence");
    if (!track.build_splines()) return fail(base + " splines");
    for (auto& stream : track.animations.tracks) {
        if (stream.frame_count <= 0 || stream.current_frame < 0 || stream.current_frame > stream.frame_count)
            return fail(base + ".POS");
        formats::prepare_pos_cyclic_deltas(stream);
    }
    draw_loading(world, 30);
    world.animation_start = ctx_.platform.last_frame_time_ms;
    world.ai_random = ctx_.world.ai_random;
    world.model_passing = ctx_.world.model_passing;
    world.scene.texture_ticks = ctx_.world.scene.texture_ticks;
    ctx_.world = std::move(world);
    // Race_LoadSavedSettings chooses music before vehicle setup reseeds the generator.
    if (!viewer) select_race_music();
    ctx_.game.num_racers = s.num_racers;
    ctx_.game.championship_credits = 3;
    if (ctx_.game.menu_state) silence_output();
    ctx_.menu_samples.clear();
    ctx_.game.menu_state = 0;
    ctx_.game.race_load_stage = 1;
    return true;
}
} // namespace rd
