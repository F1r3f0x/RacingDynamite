#include <rd/core/engine.hpp>

namespace rd {

bool Engine::check_cd_media_present() {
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
    ctx_.cd.current_frame = cd->current_frame();
    ctx_.cd.current_track = cd->current_track();
    ctx_.cd.is_playing = cd->is_playing() ? 1 : 0;
    return true;
}

bool Engine::init_cd_tracks() {
    auto* cd = ctx_.services.cd_audio;
    if (!cd || !cd->media_present()) {
        return false;
    }
    const i32 count = cd->track_count();
    if (count < 0 || static_cast<std::size_t>(count + 2) >= CdState::kMaxSlots) {
        return false;
    }
    ctx_.cd.track_count = count;
    const i32 total_len = cd->total_length_frames();
    ctx_.cd.track_lengths[0] = total_len;

    for (i32 track = 1; track <= count; ++track) {
        hal::CdTrackInfo info{};
        if (!cd->query_track(track, info)) {
            return false;
        }
        ctx_.cd.track_start_frames[static_cast<std::size_t>(track)] = info.start_frame;
    }
    const i32 first_start = ctx_.cd.track_start_frames[0];
    ctx_.cd.track_start_frames[static_cast<std::size_t>(count + 1)] = first_start + total_len;
    for (i32 track = 1; track <= count; ++track) {
        const std::size_t idx = static_cast<std::size_t>(track);
        ctx_.cd.track_lengths[idx] =
            ctx_.cd.track_start_frames[idx + 1] - ctx_.cd.track_start_frames[idx];
    }
    if (count >= 1) {
        ctx_.cd.track_start_frames[0] = ctx_.cd.track_start_frames[1];
    }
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
    ctx_.menu = MenuState{};
    ctx_.cd = CdState{};
    ctx_.primary_surface.resize(640, 480);
    if (ctx_.services.video) {
        ctx_.services.video->set_mode(640, 480);
    }
    if (ctx_.services.clock) {
        ctx_.platform.last_frame_time_ms = static_cast<u32>(ctx_.services.clock->monotonic_ms());
    }
    // Mirror IGN_WIN.EXE startup sequence: enter init state, switch to 320x200x8, probe CD TOC.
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
    if (ctx_.platform.shutdown_guard != 0) {
        return false;
    }
    if (ctx_.services.clock) {
        ctx_.platform.last_frame_time_ms = static_cast<u32>(ctx_.services.clock->monotonic_ms());
    }
    if (ctx_.services.input) {
        ctx_.services.input->poll();
        if (ctx_.services.input->quit_requested()) {
            ctx_.platform.native_stage = 2;
            return false;
        }
    }
    if (ctx_.game.main_state == 1 && ctx_.game.menu_state == 0 && ctx_.game.in_race == 0) {
        ctx_.game.main_state = 0;
        ctx_.game.menu_state = 1;
    }
    if (ctx_.services.video) {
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
    ctx_.mixer.mix_frames(interleaved_stereo);
}

void Engine::shutdown() {
    ctx_.mixer = audio::AudioEngine{};
    if (ctx_.services.cd_audio) {
        ctx_.services.cd_audio->stop();
    }
    ctx_.platform.native_stage = 2;
    ctx_.platform.shutdown_guard = 1;
    initialized_ = false;
}

} // namespace rd
