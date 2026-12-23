#include <rd/core/context.hpp>

#include <cmath>
#include <iomanip>
#include <sstream>

namespace rd {

namespace {

void write_f64(std::ostringstream& os, f64 v, int precision = 9) {
    if (!std::isfinite(v) || v > 1e300 || v < -1e300) {
        os << "null";
        return;
    }
    os << std::setprecision(precision) << v;
}

void write_json_string(std::ostringstream& os, std::string_view s) {
    os << '"';
    for (char ch : s) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (c == '"' || c == '\\') {
            os << '\\' << ch;
        } else if (c >= 0x20) {
            os << ch;
        }
    }
    os << '"';
}

} // namespace

std::string EngineContext::to_trace_json(u64 tick, std::string_view site, u64 elapsed_ms) const {
    std::ostringstream os;
    os << "{\"tick\":" << tick
       << ",\"elapsed_ms\":" << elapsed_ms
       << ",\"site\":";
    write_json_string(os, site);
    os << ",\"scalars\":{"
       << "\"g_nativeStage\":" << platform.native_stage
       << ",\"g_gameMainState\":" << game.main_state
       << ",\"g_gameMenuState\":" << game.menu_state
       << ",\"g_gameMenuSelected\":" << game.menu_selected
       << ",\"g_gameRaceLoadStage\":" << game.race_load_stage
       << ",\"g_gameInRace\":" << game.in_race
       << ",\"g_IsAttractDemoMode\":" << game.is_attract_demo_mode
       << ",\"g_NumRacers\":" << game.num_racers
       << ",\"g_nativeLastFrameTime\":" << platform.last_frame_time_ms
       << ",\"g_racePaused\":" << platform.race_paused
       << ",\"g_timerFrameRateEstimate\":" << platform.timer_frame_rate_estimate
       << ",\"g_timerFrameDeltaAccumulator\":";
    write_f64(os, platform.timer_frame_delta_accumulator);
    os << ",\"g_gameStateFlag\":" << game.state_flag
       << ",\"g_cdAudioMediaPresent\":" << cd.media_present
       << ",\"g_cdDiscChanged\":" << cd.disc_changed
       << ",\"g_cdCurrentFrame\":" << cd.current_frame
       << ",\"g_cdCurrentTrack\":" << cd.current_track
       << ",\"g_cdIsPlaying\":" << cd.is_playing
       << ",\"g_cdTrackCount\":" << cd.track_count
       << ",\"g_pGameRacerStates\":\"0x00000000\""
       << ",\"g_pVehicleCameraStates\":\"0x00000000\""
       << ",\"g_pVehicleConfigs\":\"0x00000000\""
       << ",\"g_pRacerStats\":\"0x00000000\""
       << ",\"g_pGamePlayers\":\"0x00000000\""
       << "},\"menu\":{\"page\":" << menu.active_page
       << ",\"selection\":" << menu.selected_item
       << ",\"depth\":" << menu.depth
       << ",\"value\":" << menu.values.at(menu.active_page).at(menu.selected_item)
       << ",\"idle_time\":" << menu.idle_time
       << ",\"control_delay\":" << menu.control_delay
       << ",\"callback\":" << menu.callback
       << ",\"exit_requested\":" << menu.exit_requested
       << "},\"surface\":{"
       << "\"active\":" << primary_surface.active
       << ",\"locked\":" << primary_surface.locked
       << ",\"pitch\":" << primary_surface.pitch_bytes
       << ",\"width\":" << primary_surface.width
       << ",\"height\":" << primary_surface.height
       << ",\"bpp\":" << primary_surface.bit_depth
       << ",\"kind\":" << primary_surface.storage_kind
       << "}";

    if (game.menu_state && menu.active_page >= 15 && menu.active_page <= 17) {
        os << ",\"preview\":[" << menu.preview_timer() << ',' << menu_graphics.preview_image << ',';
        write_f64(os, menu_graphics.preview_scale);
        os << ']';
    }
    if (game.menu_state && menu_graphics.models && (menu.active_page == 16 || menu.active_page == 17)) {
        const auto& camera = menu_graphics.models->scene.camera;
        os << ",\"preview_camera\":[" << i32(camera.position[1]) << ',' << i32(camera.position[2]) << ']';
        os << ",\"menu_cars\":[";
        const auto& models = *menu_graphics.models;
        for (int i = 0; i < models.pass_count; ++i) {
            if (i) os << ',';
            const auto& pass = models.passes[i];
            os << '[' << pass.model << ',' << models.car(pass.model).parameter[1] << ','
               << pass.rotation << ',';
            write_f64(os, pass.distance);
            os << ',' << pass.x << ',' << pass.y << ']';
        }
        os << ']';
    }
    if (intro.elapsed > 0) {
        u32 pixels = 0, palette = 0;
        for (auto b : primary_surface.pixels) pixels = pixels * 31 + b;
        for (auto c : primary_surface.palette)
            palette = ((palette * 31 + c.r) * 31 + c.g) * 31 + c.b;
        os << ",\"intro\":{\"clip\":" << intro.clip << ",\"frame\":" << intro.frame
           << ",\"elapsed\":" << intro.elapsed
           << ",\"final_frame_hash\":" << intro.final_frame_hash
           << ",\"pixels\":" << pixels << ",\"palette\":" << palette << '}';
    }
    if (world.track.index >= 0) {
        os << ",\"race_setup\":{\"track\":" << world.track.index
           << ",\"hud_layout\":" << world.raster.layout
           << ",\"mode\":" << world.settings.game_mode
           << ",\"name\":\"" << world.track.name << "\",\"placements\":" << world.track.placements.object_count
           << ",\"scene_objects\":" << world.scene.object_count
           << ",\"checkpoints\":" << world.scene.checkpoints.size()
           << ",\"road_steps\":" << world.track.sequence.size()
           << ",\"spline_sections\":" << world.track.splines.size()
           << ",\"road_candidates\":" << world.track.road_candidates
           << ",\"road_chunks\":" << world.track.road.chunks.size()
           << ",\"surface_cells\":" << world.track.surface.cells.size()
           << ",\"animations\":" << world.track.animations.tracks.size()
           << ",\"viewports\":[";
        for (int i = 0; i < world.raster.view_count; ++i) {
            const auto& v = world.raster.viewports[i];
            if (i) os << ',';
            os << '[' << v.left << ',' << v.top << ',' << v.right + 1 << ',' << v.bottom + 1 << ']';
        }
        os << "],\"players\":[";
        for (std::size_t i = 0; i < world.players.size(); ++i) {
            if (i) os << ',';
            const auto& p = world.players[i];
            os << "{\"car\":" << p.car_model_id << ",\"controller\":" << p.controller_kind
               << ",\"device\":" << p.input_device << ",\"left\":" << unsigned(p.key_bindings[0])
               << ",\"right\":" << unsigned(p.key_bindings[1]) << '}';
        }
        os << "]}";
    }

    if (world.results.page) {
        os << ",\"results\":{\"page\":" << world.results.page
           << ",\"selection\":" << world.results.selection
           << ",\"fade\":" << world.results.fade << '}';
    }
    if (world.timing.active && world.settings.game_mode == 3) {
        os << ",\"pursuit\":{\"remaining\":" << world.pursuit.remaining
           << ",\"last\":" << world.pursuit.last << '}';
    }
    if (world.timing.active) {
        os << ",\"pause\":{\"selection\":" << world.pause.selection
           << ",\"prompt\":" << world.pause.prompt
           << ",\"credits\":" << game.championship_credits
           << ",\"music\":" << world.settings.cd_track_mode
           << ",\"track\":" << cd.race_track << '}';
        const auto& t = world.timing;
        os << ",\"race_clock\":{\"countdown\":";
        write_f64(os, t.countdown);
        os << ",\"seconds\":";
        write_f64(os, t.seconds);
        os << ",\"elapsed\":";
        write_f64(os, t.elapsed);
        os << ",\"finish\":";
        write_f64(os, t.finish);
        os << ",\"updates\":" << t.updates
           << ",\"physics_steps\":" << t.physics_steps
           << ",\"random_seed\":" << world.ai_random
           << ",\"captured\":" << world.replay.captured.size()
           << ",\"start_signal\":" << world.racers.front().start_signal << '}';
    }
    if (world.timing.active && world.timing.updates) {
        const auto& c = lisa.camera;
        os << ",\"camera\":{\"pos\":[";
        write_f64(os, c.position[0]); os << ','; write_f64(os, c.position[1]); os << ','; write_f64(os, c.position[2]);
        os << "],\"angles\":[";
        write_f64(os, c.rotation[0]); os << ','; write_f64(os, c.rotation[1]); os << ','; write_f64(os, c.rotation[2]);
        os << "],\"zoom\":";
        write_f64(os, c.zoom);
        os << ",\"projection\":[" << c.projection_scale_x << ',' << c.projection_scale_y << ',' << c.depth_bias
           << ',' << c.screen_center_x << ',' << c.screen_center_y << ',' << c.projection_mode
           << "],\"region\":" << lisa.visibility_region << ",\"counts\":[" << c.transformed_vertex_count
           << ',' << c.visible_object_count << ',' << c.depth_command_count << ',' << c.secondary_command_count << "]}";
        const int views = world.settings.game_splitscreen && !world.timing.merged_view ? 2 : 1;
        os << ",\"view_hashes\":[";
        for (int i = 0; i < views; ++i) {
            const auto width = primary_surface.width / views;
            const auto start = (views - i - 1) * width;
            u32 hash = 0;
            for (int y = 0; y < primary_surface.height; ++y)
                for (int x = start; x < start + width; ++x)
                    hash = hash * 31 + primary_surface.pixels[y * primary_surface.width + x];
            if (i) os << ',';
            os << hash;
        }
        os << ']';
    }
    if (world.replay.parts[0].runtime_state) {
        const auto& d = world.replay.parts[0];
        os << ",\"trial_ghost\":{\"record\":" << world.replay.captured.size()
           << ",\"car\":" << world.replay.opponent.car << ",\"position\":["
           << d.position[0] << ',' << d.position[1] << ',' << d.position[2]
           << "],\"angles\":[" << d.parameter[0] << ',' << d.parameter[1] << ',' << d.parameter[2]
           << "],\"shades\":[" << unsigned(world.replay.meshes[0].at(world.replay.meshes[0].size()-4))
           << ',' << unsigned(world.replay.meshes[1].at(world.replay.meshes[1].size()-4))
           << "],\"result\":" << world.ghost_result << '}';
    }
    if (world.replay.next) {
        const auto& d = lisa.spatial_objects.at(world.scene.vehicles[0].body.object.value);
        os << ",\"ghost_record\":" << world.replay.next - 1
           << ",\"ground_material\":" << world.ground.result.material
           << ",\"ghost_position\":[" << d.position[0] << ',' << d.position[1] << ',' << d.position[2] << ']'
           << ",\"ghost_angles\":[" << d.parameter[0] << ',' << d.parameter[1] << ',' << d.parameter[2] << ']';
        if (world.replay.draw) {
            u32 hash = 0;
            for (auto pixel : primary_surface.pixels) hash = hash * 31 + pixel;
            os << ",\"ghost_frame_hash\":" << hash;
        }
    }
    if (game.num_racers > 0 && !world.racers.empty()) {
        const std::size_t count = std::min(static_cast<std::size_t>(game.num_racers), world.racers.size());
        os << ",\"racers\":[";
        for (std::size_t i = 0; i < count; ++i) {
            const RacerState& r = world.racers[i];
            if (i > 0) os << ',';
            os << "{\"i\":" << i;
            if (i < world.wheel_surfaces.size()) {
                os << ",\"wheel_materials\":[";
                for (int j = 0; j < 4; ++j) {
                    if (j) os << ',';
                    os << world.wheel_surfaces[i][j].outer_material;
                }
                os << "],\"suspension_materials\":[";
                for (int j = 0; j < 4; ++j) {
                    if (j) os << ',';
                    os << world.wheel_surfaces[i][j].hit.material;
                }
                os << ']';
            }
            os << ",\"pos\":[";
            write_f64(os, r.pos_x); os << ',';
            write_f64(os, r.pos_y); os << ',';
            write_f64(os, r.pos_z); os << "],\"vel\":[";
            write_f64(os, r.vel_x); os << ',';
            write_f64(os, r.vel_y); os << ',';
            write_f64(os, r.vel_z); os << "],\"yaw\":";
            write_f64(os, r.yaw);
            os << ",\"gear\":" << r.gear
               << ",\"rpm\":";
            write_f64(os, r.rpm);
            if (world.timing.active && i < world.physics.size()) {
                os << ",\"needle_angle\":";
                write_f64(os, r.needle_angle, 17);
                os << ",\"steering\":";
                write_f64(os, world.physics[i].smoothed_steering);
                os << ",\"grip\":";
                write_f64(os, r.grip);
                os << ",\"speed\":";
                write_f64(os, world.physics[i].speed);
                os << ",\"start_panel\":" << r.start_panel << ",\"gear_frame\":" << i32(r.gear_frame)
                   << ",\"turbo_icon\":" << r.turbo_icon;
                os << ",\"wrong_way_timer\":" << r.wrong_way_timer << ",\"sign_tile\":" << r.sign_tile;
                os << ",\"turbo_active\":" << r.turbo_active << ",\"turbo_charge\":";
                write_f64(os, r.turbo_charge);
                os << ",\"pair_contacts\":" << world.physics[i].pair_contacts
                   << ",\"last_impact\":";
                write_f64(os, world.physics[i].last_impact);
                os << ",\"wall_contacts\":" << world.physics[i].wall_contacts
                   << ",\"wall_impact\":";
                write_f64(os, world.physics[i].last_wall_impact);
                os << ",\"finish_position\":" << r.finish_position
                   << ",\"recoveries\":" << r.recoveries
                   << ",\"rolling\":" << r.rolling;
                if (world.settings.game_mode == 3)
                    os << ",\"eliminated\":" << r.eliminated;
                const auto& vehicle = world.scene.vehicles.at(i);
                os << ",\"body_y\":" << vehicle.body.position[1]
                   << ",\"shadow_y\":" << vehicle.shadow.position[1];
                os << ",\"ground_y\":";
                write_f64(os, r.ground_y);
                os << ",\"airborne\":" << r.airborne << ",\"landing\":" << r.landing_impact;
            }
            if (world.timing.active && i < world.ai_stats.size() && world.players[i].controller_kind == 1) {
                const auto& ai = world.ai_stats[i];
                os << ",\"ai_control\":{\"step\":" << ai.decision_step << ",\"progress\":";
                write_f64(os, ai.segment_lateral_progress, 17);
                os << ",\"recovery\":" << ai.stuck_recovery_ticks << ",\"steering\":";
                write_f64(os, ai.smoothed_steering, 17);
                os << ",\"controls\":[" << ai.controls.throttle << ',' << ai.controls.brake
                   << ',' << ai.controls.steering << ',' << ai.controls.action << "]}";
            }
            if (i < world.wheel_surfaces.size())
                os << ",\"section\":" << r.road_section_index << ",\"lap_gate\":" << r.lap_gate;
            os << ",\"laps\":" << r.completed_laps
               << ",\"rank\":" << r.current_standing_rank
               << '}';
        }
        os << ']';
    }

    os << '}';
    return os.str();
}

} // namespace rd
