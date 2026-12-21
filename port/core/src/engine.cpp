#include <rd/core/engine.hpp>
#include <rd/core/gfx/transition.hpp>
#include <algorithm>

namespace rd {

bool Engine::check_cd_media_present() {
    if (on_entry) on_entry("Audio_CheckCDMediaPresent", 0x00457b50);
    auto* cd = ctx_.services.cd_audio;
    if (!cd || !cd->media_present()) {
        ctx_.cd.media_present = 0;
        return false;
    }
    ctx_.cd.media_present = 1;
    const i32 total_len = cd->total_length_frames();
    if (ctx_.cd.last_length_raw == total_len) {
        ctx_.cd.disc_changed = 0;
    } else {
        ctx_.cd.disc_changed = 1;
        ctx_.cd.last_length_raw = total_len;
    }
    update_cd_position();
    return true;
}

void Engine::update_cd_position() {
    auto* cd = ctx_.services.cd_audio;
    ctx_.cd.current_frame = cd->current_frame();
    ctx_.cd.current_track = cd->current_track();
    ctx_.cd.is_playing = cd->is_playing() ? 1 : 0;
    hal::CdTrackInfo info{};
    ctx_.cd.elapsed_frames =
        cd->query_track(ctx_.cd.current_track, info) ? ctx_.cd.current_frame - info.start_frame : 0;
    ctx_.cd.position = hal::CdMsf::from_frames(ctx_.cd.current_frame);
    ctx_.cd.elapsed = hal::CdMsf::from_frames(ctx_.cd.elapsed_frames);
}

bool Engine::seek_cd_track(i32 track) {
    auto* cd = ctx_.services.cd_audio;
    if (!cd || track < 1 || track > ctx_.cd.track_count ||
        !cd->seek_frame(ctx_.cd.track_start_frames[track]))
        return false;
    update_cd_position();
    return true;
}

bool Engine::play_cd_range(i32 first, i32 last) {
    auto* cd = ctx_.services.cd_audio;
    if (!cd || first < 1 || first > last || last > ctx_.cd.track_count) return false;
    const auto end = ctx_.cd.track_start_frames[last + 1] - 1;
    if (!cd->play_range(ctx_.cd.track_start_frames[first], end)) return false;
    update_cd_position();
    return true;
}

void Engine::stop_cd() {
    if (auto* cd = ctx_.services.cd_audio) {
        cd->stop();
        update_cd_position();
    }
}

bool Engine::resume_cd() {
    auto* cd = ctx_.services.cd_audio;
    if (!cd || !cd->resume()) return false;
    update_cd_position();
    return true;
}

bool Engine::init_cd_tracks() {
    if (on_entry) on_entry("Audio_InitCDTracks", 0x00457da0);
    auto* cd = ctx_.services.cd_audio;
    if (!cd || !cd->media_present()) {
        return false;
    }
    const i32 count = cd->track_count();
    if (count < 1 || std::size_t(count) + 1 >= CdState::kMaxSlots) return false;
    auto next = ctx_.cd;
    next.track_count = count;
    next.track_lengths.fill(0);
    next.track_start_frames.fill(0);
    next.track_lengths[0] = cd->total_length_frames();
    for (i32 track = 1; track <= count; ++track) {
        hal::CdTrackInfo info{};
        if (!cd->query_track(track, info) || info.start_frame < 0 || info.length_frames <= 0 ||
            i64(info.start_frame) + info.length_frames > next.track_lengths[0])
            return false;
        next.track_start_frames[track] = info.start_frame;
        next.track_lengths[track] = info.length_frames;
    }
    next.track_start_frames[0] = next.track_start_frames[1];
    next.track_start_frames[count + 1] = next.track_lengths[0];
    ctx_.cd = next;
    return true;
}

bool Engine::init() {
    if (initialized_) {
        return true;
    }
    const auto rate = ctx_.services.audio ? ctx_.services.audio->sample_rate() : 22050u;
    if (!ctx_.mixer.configure(rate, 2)) return false;
    ctx_.platform = PlatformState{};
    ctx_.game = GameCoreState{};
    ctx_.lisa.free_engine_memory();
    ctx_.world = RaceWorldState{};
    best_trials_ = {};
    last_saved_track_ = -1;
    ctx_.menu = MenuState{};
    ctx_.intro = {};
    ctx_.cd = CdState{};
    ctx_.primary_surface.resize(640, 480);
    if (ctx_.services.video) {
        ctx_.services.video->set_mode(640, 480);
    }
    if (ctx_.services.clock) {
        ctx_.platform.last_frame_time_ms = static_cast<u32>(ctx_.services.clock->monotonic_ms());
    }
    ctx_.input = input::InputState{ctx_.platform.last_frame_time_ms};
    // Mirror IGN_WIN.EXE startup sequence: enter init state, switch to 320x200x8, probe CD TOC.
    if (on_entry) on_entry("Game_ProcessFrame", 0x00412230);
    ctx_.platform.init_guard = 1;
    ctx_.game.main_state = 2;
    ctx_.primary_surface.resize(320, 200);
    if (ctx_.services.video) {
        ctx_.services.video->set_mode(320, 200);
    }
    check_cd_media_present();
    init_cd_tracks();
    ctx_.game.main_state = 1;
    ctx_.game.state_flag = 1;
    ctx_.platform.native_stage = 1;
    initialized_ = true;
    return true;
}

bool Engine::tick() {
    if (!initialized_ && !init()) {
        return false;
    }
    const auto previous = ctx_.platform.last_frame_time_ms;
    if (ctx_.platform.shutdown_guard != 0 || ctx_.menu.exit_requested || !ctx_.world.load_error.empty()) {
        return false;
    }
    if (on_entry) on_entry("Game_ProcessFrame", 0x00412230);
    if (ctx_.services.clock) {
        ctx_.platform.last_frame_time_ms = static_cast<u32>(ctx_.services.clock->monotonic_ms());
    }
    if (ctx_.services.input) {
        ctx_.input.poll(*ctx_.services.input, ctx_.platform.last_frame_time_ms);
        if (ctx_.services.input->quit_requested()) {
            ctx_.platform.native_stage = 2;
            return false;
        }
    }
    if (ctx_.game.main_state == 1 && ctx_.game.menu_state == 0 && ctx_.game.in_race == 0 &&
        !ctx_.game.race_load_stage) {
        ctx_.game.main_state = 0;
        ctx_.game.menu_state = 1;
    }
    if (ctx_.game.race_load_stage == 2 && ctx_.world.replay.ghost.records.empty()) {
        draw_loading(ctx_.world, 75);
        if (!prepare_raster()) return false;
        draw_loading(ctx_.world, 78);
        draw_loading(ctx_.world, 81);
        if (ctx_.services.audio && !ctx_.world.load_sounds(*ctx_.services.vfs, ctx_.mixer)) return false;
        ctx_.world.begin_countdown(ctx_.platform);
        draw_loading(ctx_.world, 84);
        draw_loading(ctx_.world, 90);
        draw_loading(ctx_.world, 95);
        draw_loading(ctx_.world, 100);
        ctx_.world.loading = {};
        ctx_.game.race_load_stage = 0;
        ctx_.game.in_race = 1;
        ctx_.game.state_flag = 0;
    }
    if (ctx_.game.race_load_stage == 1) {
        draw_loading(ctx_.world, 34);
        draw_loading(ctx_.world, 40);
        if (!ctx_.services.vfs || !ctx_.world.setup_vehicles(*ctx_.services.vfs)) {
            ctx_.world.load_error = "CARS/CARS.PLC or CARS/CARS.MSH";
            return false;
        }
        draw_loading(ctx_.world, 46);
        draw_loading(ctx_.world, 52);
        draw_loading(ctx_.world, 60);
        if (!ctx_.world.setup_scene(*ctx_.services.vfs, ctx_.lisa, ctx_.primary_surface.palette)) return false;
        draw_loading(ctx_.world, 70);
        ctx_.game.race_load_stage = 2;
    }
    if (!ctx_.world.replay.ghost.records.empty() && !advance_replay()) return false;
    if (ctx_.world.timing.active && !process_pause()) return false;
    if (ctx_.world.timing.active && ctx_.world.advance_clock(ctx_.platform)) {
        if (!ctx_.world.step_drivers(ctx_.lisa, ctx_.input)) return false;
        ctx_.world.animation_start = ctx_.world.timing.origin_ms;
        if (!ctx_.world.advance_scenery(ctx_.lisa, ctx_.platform.last_frame_time_ms)) {
            ctx_.world.load_error = "animated scenery";
            return false;
        }
        auto& w = ctx_.world;
        auto& weather = w.scene.weather;
        const auto locals = std::span(w.racers).first(1 + w.settings.game_splitscreen);
        weather.advance(locals, w.timing.elapsed, w.timing.finish, w.ai_random,
                        ctx_.primary_surface.palette, 65535, 65535);
        for (const auto& object : weather.objects)
            if (!ctx_.lisa.update_object_spatial_grid(object)) {
                w.load_error = "weather grid";
                return false;
            }
        if (ctx_.services.audio) ctx_.world.update_sounds(ctx_.mixer);
        ctx_.world.update_results();
        if (ctx_.world.publish_records()) ctx_.menu.sync_records(ctx_.world.settings);
        auto wave = [&](double progress) {
            return gfx::draw_wave(ctx_.primary_surface.pixels, 320, 200, w.raster.panel_lookup,
                                  gfx::Wave::race, progress);
        };
        const double countdown = w.timing.countdown;
        if (!render_grid() || (countdown >= 0 && countdown < 100 && !wave(countdown)) ||
            (w.results.page && !draw_results()) ||
            (w.results.exit != RaceWorldState::Results::none && !wave(w.results.fade))) {
            ctx_.world.load_error = "race frame rendering";
            return false;
        }
    }
    if (ctx_.world.results.fade <= 0) {
        using Results = RaceWorldState::Results;
        auto exit = ctx_.world.results.exit;
        finish_trial();
        if (!leave_race(exit != Results::quit, exit == Results::advance)) return false;
    }
    if (ctx_.game.menu_state == 1 && !ctx_.game.in_race) {
        if (on_entry) on_entry("Menu_Tick", 0x00402c00);
        auto& menu = ctx_.menu;
        if (ctx_.intro.elapsed > 0) {
            if (!update_intro(ctx_.platform.last_frame_time_ms - previous)) return false;
        } else if (!menu.pending_callback) {
            const auto page = menu.active_page;
            menu.process_controls(ctx_.input);
            if (ctx_.intro.requested && page == 24 && menu.active_page == 23 && !update_intro(0))
                return false;
            if (menu.callback == 1 || menu.callback == 2) {
                menu.pending_callback = menu.callback;
                menu.transition_time = 0.01;
            }
        } else {
            menu.callback = 0;
            // Menu_GetDeltaTime uses 36 units per second and limits long frames.
            const auto elapsed = ctx_.platform.last_frame_time_ms - previous;
            menu.transition_time += elapsed ? std::min(10.8, elapsed * 0.036) : 0.01;
            if (menu.transition_time >= 28.8) {
                const auto settings = menu.apply_settings();
                if (menu.pending_callback == 1) menu.exit_requested = true;
                else if (!start_race(settings)) return false;
                menu.pending_callback = 0;
            }
        }
        if (ctx_.services.vfs && !ctx_.intro.elapsed && !menu.exit_requested && !ctx_.game.race_load_stage &&
            !draw_menu(ctx_.platform.last_frame_time_ms - previous))
            return false;
        if (menu.exit_requested) {
            ctx_.platform.native_stage = 2;
            ctx_.game.menu_state = 0;
            return false;
        }
    }
    if (ctx_.services.video && ctx_.world.loading.top.empty()) {
        hal::FrameView view{};
        view.width = static_cast<u32>(ctx_.primary_surface.width);
        view.height = static_cast<u32>(ctx_.primary_surface.height);
        view.pitch_bytes = static_cast<u32>(ctx_.primary_surface.width);
        view.pixels = ctx_.primary_surface.pixels;
        view.palette = &ctx_.primary_surface.palette;
        ctx_.services.video->present(view);
    }
    return true;
}

void Engine::mix_audio(std::span<i16> interleaved_stereo) {
    if (ctx_.platform.race_paused) std::ranges::fill(interleaved_stereo, 0);
    else ctx_.mixer.mix_frames(interleaved_stereo);
    auto* cd = ctx_.services.cd_audio;
    if (initialized_ && cd && cd->is_playing()) {
        cd->mix_into(interleaved_stereo, ctx_.mixer.sample_rate());
        update_cd_position();
    }
}

void Engine::shutdown() {
    ctx_.input = input::InputState{};
    ctx_.lisa.free_engine_memory();
    ctx_.world = RaceWorldState{};
    ctx_.mixer = audio::AudioEngine{};
    stop_cd();
    ctx_.platform.native_stage = 2;
    ctx_.platform.shutdown_guard = 1;
    initialized_ = false;
}

} // namespace rd
