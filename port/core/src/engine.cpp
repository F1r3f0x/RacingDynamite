#include <rd/core/hal/game_time.h>
#include <rd/core/gfx/menu_widgets.h>
#include "race/viewport.h"
#include <rd/core/engine.hpp>
#include <rd/core/audio/menu_audio.h>
#include <rd/core/audio/cd_transport.h>
#include <rd/core/gfx/transition.hpp>
#include <algorithm>
#include <rd/core/foundation/random.hpp>

namespace rd {
namespace {
const u8* identity_panel_lookup() {
    static const auto table = [] {
        std::array<u8, 65536> lut{};
        for (u32 s = 0; s < 256; ++s) {
            for (u32 d = 0; d < 256; ++d) {
                lut[(s << 8) | d] = static_cast<u8>(s ? s : d);
            }
        }
        return lut;
    }();
    return table.data();
}

RdSubsystems subsystems(EngineContext& ctx) {
    return {
        &ctx,
        [](void* p) {
            auto& surfaces = static_cast<EngineContext*>(p)->surfaces;
            surfaces.surface_width = 640;
            surfaces.surface_height = 480;
            surfaces.surface_bit_depth = 8;
            surfaces.backbuffer_count = 1;
            return surfaces.install();
        },
        [](void* p) -> i32 {
            auto& c = *static_cast<EngineContext*>(p);
            c.renderer_2d = {};
            c.sprites.init();
            return 1;
        },
        [](void* p) {
            auto& c = *static_cast<EngineContext*>(p);
            return (c.surfaces.*c.surfaces.dispatch.open)(c.primary_surface, c.services.video);
        },
        [](void* p) {
            auto& c = *static_cast<EngineContext*>(p);
            return (c.surfaces.*c.surfaces.dispatch.rebuild)(c.primary_surface, c.services.video);
        },
        [](void* p) {
            auto& c = *static_cast<EngineContext*>(p);
            c.primary_surface = {};
            return c.surfaces.shutdown();
        },
        rd_sprite_open, rd_sprite_shutdown,
        [](void* p) -> i32 {
            auto& c = *static_cast<EngineContext*>(p);
            if (c.services.clock)
                c.platform.last_frame_time_ms = static_cast<u32>(c.services.clock->monotonic_ms());
            c.input = input::InputState{c.platform.last_frame_time_ms};
            return 1;
        },
        [](void* p) -> i32 {
            static_cast<EngineContext*>(p)->input = input::InputState{};
            return 1;
        },
        [](void* p, const unsigned char* rgb) -> int {
            auto& c = *static_cast<EngineContext*>(p);
            return (c.surfaces.*c.surfaces.dispatch.set_palette)(c.primary_surface, rgb);
        }
    };
}

RdCdTable cd_table(CdState& cd) {
    return {cd.track_count, cd.track_start_frames.data(), cd.track_lengths.data()};
}
} // namespace

bool Engine::check_cd_media_present() {
    if (on_entry) on_entry("Audio_CheckCDMediaPresent", 0x00457b50);
    auto* cd = ctx_.services.cd_audio;
    if (!cd || !cd->probe_media()) {
        ctx_.cd.media_present = 0;
        ctx_.cd.is_playing = 0;
        return false;
    }
    ctx_.cd.media_present = 1;
    // The original atoi stops at the first colon of the MSF length reply.
    rd_cd_check_length(cd->total_length_frames() / 4500, &ctx_.cd.last_length_raw, &ctx_.cd.disc_changed);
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
    RdCdRequest request{};
    if (!cd || !rd_cd_seek(cd_table(ctx_.cd), &request, track) || !cd->seek_frame(request.first))
        return false;
    update_cd_position();
    return true;
}

bool Engine::play_cd_range(i32 first, i32 last) {
    auto* cd = ctx_.services.cd_audio;
    RdCdRequest request{};
    auto table = cd_table(ctx_.cd);
    const bool valid = first == last ? rd_cd_track(table, &request, first)
                                     : rd_cd_range(table, &request, first, last);
    if (!cd || !valid || !cd->play_range(request.first, request.last)) return false;
    update_cd_position();
    return true;
}

bool Engine::play_whole_cd() {
    auto* cd = ctx_.services.cd_audio;
    RdCdRequest request{};
    if (!cd || !ctx_.cd.track_count || !rd_cd_whole(cd_table(ctx_.cd), &request)) return false;
    // The file backend reports an absolute lead-out, including any lead-in.
    if (!cd->play_range(request.first, std::min(request.last, cd->total_length_frames() - 1)))
        return false;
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
        if (track > 1 && info.start_frame <= next.track_start_frames[track - 1]) return false;
    }
    // Each file TOC supplies an absolute lead-out. Start slot zero at zero
    // on every rebuild so reinitialization cannot add another lead-in.
    rd_cd_finish_table(cd_table(next));
    ctx_.cd = next;
    return true;
}

void Engine::update_menu_music(int steps, bool apply) {
    if (!ctx_.services.automatic_music || !ctx_.services.cd_audio) return;
    const auto& menu = ctx_.menu;
    rd_menu_music(&music_, steps, apply, menu.active_page == 24, ctx_.intro.elapsed,
                  menu.values[11][0], menu.values[11][2], [](void* context, RdMusicOp op, i32 arg) -> i32 {
        auto& engine = *static_cast<Engine*>(context);
        auto& ctx = engine.ctx_;
        auto* drive = ctx.services.cd_audio;
        switch (op) {
        case RD_MUSIC_PLAYING:
            if (drive->is_playing()) drive->probe_media();
            return drive->is_playing();
        case RD_MUSIC_SILENCE: engine.silence_output(); break;
        case RD_MUSIC_MEDIA: return engine.check_cd_media_present();
        case RD_MUSIC_INIT: return engine.init_cd_tracks() ? ctx.cd.track_count : 0;
        case RD_MUSIC_RANDOM: return crt_random(ctx.world.ai_random);
        case RD_MUSIC_PLAY:
            if (!engine.play_cd_track(arg)) engine.stop_cd();
            break;
        case RD_MUSIC_ENABLE:
            return rd_cd_set_audio(arg, drive, [](void* device, i32 enabled) -> i32 {
                return static_cast<hal::ICdAudio*>(device)->set_audio_enabled(enabled != 0);
            });
        }
        return 0;
    }, this);
}

void Engine::select_race_music() {
    auto& w = ctx_.world;
    const auto count = ctx_.cd.track_count;
    int track = w.settings.cd_track_mode;
    if (track == 0) {
        constexpr int tracks[] = {2, 3, 4, 5, 6, 6, 7};
        track = std::min<i32>(count, tracks[w.track.index]);
    } else if (track == -1) {
        track = 1 + int(w.random_unit() * count);
    }
    ctx_.cd.race_track = track;
}

void Engine::start_race_music(bool probe) {
    if (!ctx_.services.automatic_music || !ctx_.services.cd_audio) return;
    if (probe && (!check_cd_media_present() || !init_cd_tracks())) return;
    // Windows uses physical track numbers. Track 1 contains game data.
    if (!ctx_.world.settings.cd_music_enabled || !play_cd_track(ctx_.cd.race_track)) stop_cd();
}

void Engine::poll_race_music(u32 delta_ms) {
    auto& cd = ctx_.cd;
    if (ctx_.platform.race_paused) cd.paused_ms += delta_ms;
    if (!ctx_.services.automatic_music || !ctx_.services.cd_audio ||
        !ctx_.world.settings.cd_music_enabled || cd.race_track <= 1) return;
    // Game_ProcessFrame polls in whole seconds, excluding time spent paused.
    int now = int((ctx_.platform.last_frame_time_ms - cd.paused_ms) / 1000);
    if (cd.last_check + 5 < now) {
        cd.last_check = now;
        if (!ctx_.services.cd_audio->is_playing()) play_cd_track(cd.race_track);
    }
}

bool Engine::set_display_mode(i32 mode) {
    RdDisplayMode request{};
    // Game_SetDisplayResolution always returns zero. The error flag records failure.
    rd_set_resolution(mode, &request, [](void* data, const RdDisplayMode* display) -> i32 {
        auto& ctx = *static_cast<EngineContext*>(data);
        ctx.surfaces.surface_width = display->width;
        ctx.surfaces.surface_height = display->height;
        ctx.surfaces.surface_bit_depth = display->depth;
        ctx.surfaces.backbuffer_count = display->buffers;
        const auto ops = subsystems(ctx);
        // Loading and weather choose the frame colors before the deferred
        // rebuild. Upload them after the new surface creates its palette.
        const auto colors = ctx.primary_surface.palette;
        static_assert(sizeof(colors) == 768);
        if (!rd_gfx_rebuild(&ops)) return 0;
        return rd_gfx_set_palette(&ops, reinterpret_cast<const u8*>(&colors));
    }, &ctx_);
    if (request.failed || !request.width) {
        ctx_.world.load_error = request.error;
        return false;
    }
    return true;
}

i32 Engine::menu_service(void* context, RdMenuService op, i32 a, i32 b) {
    auto& self = *static_cast<Engine*>(context);
    auto& c = self.ctx_;
    auto& io = self.menu_io_;
    auto& frame = c.primary_surface;
    auto& banks = c.surfaces;
    auto& back = banks.type1[0];
    const auto& d = banks.dispatch;
    int ok = 0;
    switch (op) {
    case RD_MENU_MIX:
        if (!c.services.audio) return 0;
        c.services.audio->fill_audio(self);
        return 1;
    case RD_MENU_AUDIO_INIT:
        return c.services.audio != nullptr || c.mixer.disabled();
    case RD_MENU_BANK:
        return c.services.vfs && c.menu_samples.load_bank(*c.services.vfs, "BALTAZAR/DATA/SOUND", a);
    case RD_MENU_VOLUME:
        return c.mixer.set_master_volume(a);
    case RD_MENU_PALETTE: {
        const hal::Palette256 black{};
        ok = (banks.*d.set_palette)(frame, reinterpret_cast<const u8*>(black.data()));
        break;
    }
    case RD_MENU_CLEAR:
        ok = (banks.*d.clear)(back);
        break;
    case RD_MENU_REBUILD: {
        banks.surface_width = a;
        banks.surface_height = b;
        banks.surface_bit_depth = io.depth;
        banks.backbuffer_count = io.buffers;
        const auto ops = subsystems(c);
        ok = rd_gfx_rebuild(&ops);
        break;
    }
    case RD_MENU_COPY:
        if (a == frame.width && b == frame.height && a == i32(back.width) && b == i32(back.height) &&
            frame.pixels.size() == back.storage.size())
            ok = (banks.*d.copy_pixels)(frame.pixels.data(), a, 0, 0, a, b, back, 0, 0);
        break;
    case RD_MENU_PRESENT:
        if (!self.menu_io_failed_) ok = (banks.*d.present)(frame, c.services.video, back);
        break;
    }
    if (!ok) self.menu_io_failed_ = true;
    return ok;
}

bool Engine::flip_menu() {
    auto& frame = ctx_.primary_surface;
    const auto ops = subsystems(ctx_);
    if (!rd_gfx_set_palette(&ops, reinterpret_cast<const u8*>(frame.palette.data()))) return false;
    if (ctx_.services.skip_software_menu_3d && ctx_.menu_graphics.gpu_menu_active) {
        return true;
    }
    menu_io_failed_ = false;
    rd_menu_flip(&menu_io_);
    return !menu_io_failed_;
}

bool Engine::init() {
    if (initialized_) {
        return true;
    }
    const auto rate = ctx_.services.audio ? ctx_.services.audio->sample_rate() : 22050u;
    if (!ctx_.mixer.configure(rate, 2, !ctx_.services.audio_device_failed)) return false;
    ctx_.platform = PlatformState{};
    ctx_.game = GameCoreState{};
    ctx_.lisa.free_engine_memory();
    ctx_.world = RaceWorldState{};
    last_race_projection_ = {};
    best_trials_ = {};
    last_saved_track_ = -1;
    ctx_.menu = MenuState{};
    menu_io_ = {};
    menu_io_.context = this;
    menu_io_.call = menu_service;
    ctx_.intro = {};
    ctx_.menu_samples = {};
    ctx_.cd = CdState{};
    const auto ops = subsystems(ctx_);
    if (!rd_init_subsystems(&ops, &ctx_.platform.native_initialized)) return false;
    // Mirror IGN_WIN.EXE startup sequence: enter init state, switch to 320x200x8, probe CD TOC.
    if (on_entry) on_entry("Game_ProcessFrame", 0x00412230);
    ctx_.platform.init_guard = 1;
    ctx_.game.main_state = 2;
    if (!set_display_mode(0)) return false;
    rd_init_state(this, [](void* p) { static_cast<Engine*>(p)->check_cd_media_present(); },
                  [](void* p) { static_cast<Engine*>(p)->init_cd_tracks(); },
                  &ctx_.cd.media_present, ctx_.cd.track_lengths.data(), &ctx_.world.camera_shake,
                  &ctx_.game.state_flag, &ctx_.game.main_state);
    ctx_.platform.native_stage = 1;
    initialized_ = true;
    return true;
}

bool Engine::refresh_race_display() {
    auto& w = ctx_.world;
    if (!w.raster.display_dirty) return true;
    if (!prepare_raster(true)) return false;
    auto& surface = ctx_.primary_surface;
    if (surface.width != w.raster.width || surface.height != w.raster.height) {
        if (!set_display_mode(w.settings.resolution_mode)) return false;
    }
    std::ranges::fill(surface.pixels, 0);
    if (!reset_raster()) return false;
    w.pause.backdrop.clear();
    w.raster.display_dirty = false;
    return true;
}

void Engine::present_primary_surface() {
    if (auto* video = ctx_.services.video) {
        const auto& surface = ctx_.primary_surface;
        video->present({u32(surface.width), u32(surface.height), u32(surface.width), surface.pixels, &surface.palette});
    }
}

bool Engine::render_race_frame(bool expand_results) {
    auto& w = ctx_.world;
    const bool skip_sw = ctx_.services.skip_software_race_render && !expand_results;
    ctx_.lisa.set_skip_render_only_grid_links(skip_sw);
    auto wave = [&](double progress) {
        return gfx::draw_wave(ctx_.primary_surface.pixels, ctx_.primary_surface.width,
                              ctx_.primary_surface.height, w.raster.panel_lookup,
                              gfx::Wave::race, progress);
    };
    const double countdown = w.timing.countdown;
    const bool border = (!w.settings.screen_size || w.results.page) &&
                        (!w.settings.game_splitscreen || w.timing.merged_view);
    const int size = w.results.page && !expand_results ? 0 : w.settings.screen_size;
    if (skip_sw) {
        if (!render_grid(size)) {
            w.load_error = "race viewport rendering";
            return false;
        }
        if (w.results.page && !w.results_fading()) {
            std::ranges::fill(ctx_.primary_surface.pixels, 0);
            if (!draw_results(identity_panel_lookup())) {
                w.load_error = "race frame rendering";
                return false;
            }
        }
        return true;
    }
    if (!render_grid(size) || (countdown >= 0 && countdown < 100 && !wave(countdown))) {
        w.load_error = "race viewport rendering";
        return false;
    }
    if (expand_results) {
        // Race_UpdateResultsUi rebuilds after the viewport passes. Its first
        // board therefore composites onto a cleared surface for one update.
        auto& surface = ctx_.primary_surface;
        w.scene.weather.restore_resolution_palette(surface.palette, w.settings.game_splitscreen);
        if (!prepare_raster(true) || !reset_raster()) return false;
        w.raster.set_viewports(0, w.settings.game_splitscreen && !w.timing.merged_view);
        w.timing.sample(ctx_.platform, w.settings.multiplayer_mode);
    }
    const bool fading = w.results_fading();
    if ((w.results.page && !fading && !draw_results()) ||
        (border && !draw_screen_corners(w.raster.panel_lookup)) ||
        (fading && !wave(w.results.fade))) {
        ctx_.world.load_error = "race frame rendering";
        return false;
    }
    // Windows puts the divider over both views, including transitions.
    if (w.raster.view_count == 2)
        rd_viewport_divider(ctx_.primary_surface.pixels.data(), w.raster.width, w.raster.height);
    return true;
}

void Engine::silence_output() {
    ctx_.mixer.discard_pending_frames();
    if (ctx_.services.audio) ctx_.services.audio->discard_queued_audio();
}

u32 Engine::play_menu_sound(int slot, int volume, int frequency) {
    auto submit = [](void* data, const RdMenuRequest* r) -> i32 {
        auto& ctx = *static_cast<EngineContext*>(data);
        return i32(ctx.mixer.submit(ctx.menu_samples, *r));
    };
    const bool enabled = menu_io_.enabled;
    const auto handle = rd_menu_play_sound(enabled, 0, slot, volume, frequency, submit, &ctx_);
    return handle < 0 ? 0 : u32(handle);
}

bool Engine::wait_for_peers() {
    auto* link = ctx_.services.network;
    auto& menu = ctx_.menu;
    if (!link || !link->active() || menu.session.stage < 2) {
        ctx_.world.load_error = "Multiplayer session unavailable";
        return false;
    }
    if (menu.session.stage == 2) {
        auto& frame = ctx_.primary_surface;
        auto& renderer = ctx_.renderer_2d;
        const int w = frame.width, h = frame.height;
        std::ranges::fill(frame.pixels, 0);
        if (!renderer.configure(frame.pixels.data(), w, w, h, 8) || !renderer.set_clip(0, 0, w, h))
            return false;
        renderer.set_render_lookup(ctx_.world.raster.panel_lookup.data());
        int x, y;
        const auto* text = rd_waiting_label(ctx_.world.settings.language_id, w, h, &x, &y);
        const int id = ctx_.fonts.system_fonts[7];
        ctx_.fonts.fonts[id].alignment = 1;
        auto result = ctx_.fonts.draw_text(ctx_.sprites, renderer, text, id, x, y);
        ctx_.fonts.fonts[id].alignment = 0;
        if (result != 1) return false;
        menu.tick_ready(*link);
        if (menu.session.stage == 3) start_race_music(true);
    }
    // Windows checks the next barrier on the same frame as the load reply.
    if (menu.session.stage == 3) {
        menu.tick_ready(*link);
        if (menu.session.stage == 4) ctx_.world.begin_countdown(ctx_.platform);
    }
    return true;
}

bool Engine::process_cd_prompt() {
    if (on_entry) on_entry("Game_ProcessCDPrompt", 0x004182d0);
    auto& frame = ctx_.primary_surface;
    const i32 width = i32(frame.width);
    const i32 height = i32(frame.height);
    RdCdPromptLayout layout{};
    rd_cd_prompt_layout(ctx_.menu.values[24][0], width, height, &layout);
    const bool can_draw = ctx_.services.vfs && ctx_.services.video && ensure_system_resources();
    if (can_draw) {
        ctx_.menu_graphics.invalidate_overlay_cache();
        auto& renderer = ctx_.renderer_2d;
        const int font_id = ctx_.fonts.system_fonts[6];
        if (!renderer.configure(frame.pixels.data(), width, width, height, 8) ||
            !renderer.set_clip(0, 0, width, height)) {
            return false;
        }
        renderer.set_render_lookup(ctx_.menu_graphics.lookup.data());
        ctx_.fonts.fonts[font_id].alignment = 1;
        ctx_.fonts.draw_text(ctx_.sprites, renderer, layout.line1, font_id, layout.x, layout.y1);
        ctx_.fonts.draw_text(ctx_.sprites, renderer, layout.line2, font_id, layout.x, layout.y2);
        ctx_.fonts.fonts[font_id].alignment = 0;
        present_primary_surface();
    }
    if (ctx_.input.key(0x1C).held) {
        rd_init_state(this, [](void* p) { static_cast<Engine*>(p)->check_cd_media_present(); },
                      [](void* p) { static_cast<Engine*>(p)->init_cd_tracks(); },
                      &ctx_.cd.media_present, ctx_.cd.track_lengths.data(), &ctx_.world.camera_shake,
                      &ctx_.game.state_flag, &ctx_.game.main_state);
    }
    if (ctx_.input.key(0x01).held) {
        ctx_.platform.native_stage = 2;
        ctx_.game.main_state = 0;
        ctx_.game.state_flag = 0;
        return false;
    }
    if (ctx_.game.state_flag != 1) return true;
    std::ranges::fill(frame.pixels, 0);
    if (can_draw) {
        auto& renderer = ctx_.renderer_2d;
        const int font_id = ctx_.fonts.system_fonts[6];
        ctx_.fonts.fonts[font_id].alignment = 1;
        ctx_.fonts.draw_text(ctx_.sprites, renderer, layout.loading, font_id, layout.x, layout.y_loading);
        ctx_.fonts.fonts[font_id].alignment = 0;
        present_primary_surface();
    }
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
    if (auto* net = ctx_.services.network; net && net->active()) {
        net->service();
        if (net->disconnected() && !ctx_.game.race_load_stage) {
            net->close_session();
            ctx_.menu.session = {};
            if (ctx_.game.in_race) return leave_race(false);
            ctx_.menu.reset_navigation();
        }
    }
    if (on_entry) on_entry("Game_ProcessFrame", 0x00412230);
    if (ctx_.services.clock) {
        ctx_.platform.last_frame_time_ms = static_cast<u32>(ctx_.services.clock->monotonic_ms());
    }
    if (ctx_.services.input) {
        input::MenuDevices pads;
        if (!ctx_.game.in_race && !ctx_.game.race_load_stage) {
            pads.page = ctx_.menu.preview_state.saved_current_page;
            for (int i = 0; i < 2; ++i) pads.enabled[i] = ctx_.menu.values[12 + i][2] > 0;
        }
        ctx_.input.poll(*ctx_.services.input, ctx_.platform.last_frame_time_ms, pads);
        if (ctx_.services.input->quit_requested()) {
            ctx_.platform.native_stage = 2;
            return false;
        }
    }
    if (ctx_.game.main_state == 2 && ctx_.game.menu_state == 0 && ctx_.game.in_race == 0 &&
        !ctx_.game.race_load_stage) {
        return process_cd_prompt();
    }
    if (ctx_.game.main_state == 1 && ctx_.game.menu_state == 0 && ctx_.game.in_race == 0 &&
        !ctx_.game.race_load_stage) {
        menu_io_.enabled = 0;
        menu_io_.mode = 0;
        menu_io_.skip = 1;
        menu_io_failed_ = false;
        rd_menu_init_display(&menu_io_);
        if (menu_io_failed_) {
            ctx_.world.load_error = "Cannot use this graphics mode.\n";
            return false;
        }
        if (!present_menu_loading()) return false;
        rd_menu_init_audio(&menu_io_);
        menu_io_.preview_audio = menu_io_.enabled;
        ctx_.memory_pools.create_pool(0, "menu");
        ctx_.game.main_state = 0;
        ctx_.game.menu_state = 1;
        music_ = {0, -99, -99};
        // Prime both timestamps on entry so a race never counts as menu time.
        rd_menu_delta(i32(previous), &menu_time_);
        rd_preview_delta(i32(previous), &control_time_);
    }
    if (ctx_.game.race_load_stage == 3 && ctx_.world.replay.ghost.records.empty()) {
        if (!load_race_stage3(false)) return false;
    } else if (ctx_.game.race_load_stage == 2) {
        if (!load_race_stage2()) return false;
        // The standalone viewer samples its first wheels on this same tick.
        if (!ctx_.world.replay.ghost.records.empty() && !load_race_stage3(true)) return false;
    } else if (ctx_.game.race_load_stage == 1) {
        if (!load_retry_stage1()) return false;
    }
    if (!ctx_.world.replay.ghost.records.empty() && !advance_replay()) return false;
    const auto multiplayer = ctx_.world.settings.multiplayer_mode;
    const bool network = multiplayer == 3 || multiplayer == 4;
    const bool waiting = ctx_.game.in_race && !ctx_.world.timing.active && network;
    if (waiting && !wait_for_peers()) return false;
    if (!waiting && ctx_.world.timing.active && !network && !process_pause()) return false;
    const bool running = !waiting && ctx_.world.timing.active;
    if (running) poll_race_music(ctx_.platform.last_frame_time_ms - previous);
    const bool advanced = running && ctx_.world.advance_clock(ctx_.platform, ctx_.primary_surface.palette);
    // In Game_StateDispatcher a network pause does not stop the clock.
    // Advance outstanding decisions and send packets before reading new ones.
    if (running && network) {
        if (advanced && ctx_.menu.session.stage == 4 && ctx_.services.network)
            ctx_.world.exchange_race(ctx_.menu.session, *ctx_.services.network);
        if (!process_pause()) return false;
    }
    if (advanced) {
        ctx_.lisa.set_skip_render_only_grid_links(ctx_.services.skip_software_race_render);
        if (!ctx_.world.step_drivers(ctx_.lisa, ctx_.input, &ctx_.mixer)) return false;
        auto& w = ctx_.world;
        if (ctx_.services.audio) ctx_.world.update_sounds(ctx_.mixer);
        // The dispatcher presents the previous viewport after any display
        // rebuild and before effects and the next viewport are drawn.
        if (!refresh_race_display()) return false;
        if (!ctx_.services.skip_software_race_render) {
            present_primary_surface();
        }
        if (!w.update_emitters(ctx_.lisa, &ctx_.mixer, &ctx_.primary_surface.palette, &ctx_.input)) {
            if (w.load_error.empty()) w.load_error = "particle update";
            return false;
        }
        w.animation_start = w.timing.origin_ms;
        if (!w.advance_scenery(ctx_.lisa, ctx_.platform.last_frame_time_ms)) {
            w.load_error = "animated scenery";
            return false;
        }
        if (on_entry) on_entry("Race_RenderViewportFrame", 0x00436990);
        const bool reduced = !w.results.page && w.settings.screen_size != 0;
        w.update_results();
        if (ctx_.world.publish_records()) ctx_.menu.sync_records(ctx_.world.settings);
        if (!render_race_frame(reduced && w.results.page)) return false;
        // A multiplayer pause leaves the race running behind the menu.
        if (ctx_.platform.race_paused) {
            if (!ctx_.services.skip_software_race_render) w.pause.backdrop = ctx_.primary_surface.pixels;
            if (!draw_pause()) return false;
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
        // The original scales absolute timestamps before subtraction. Share
        // the rounded delta across the whole frame, including its final step.
        const auto now = i32(ctx_.platform.last_frame_time_ms);
        const double frame_delta = std::max(0., rd_menu_delta(now, &menu_time_));
        const double control_delta = rd_preview_delta(now, &control_time_);
        if (!ctx_.intro.elapsed) update_menu_music(1 + int(frame_delta), true);
        rd_menu_volume(&menu_io_, menu.values[11][1]);
        menu.advance_preview(frame_delta);
        menu.opening_timer = rd_menu_opening_step(menu.opening_timer, frame_delta);
        if (!ctx_.intro.elapsed)
            menu.idle_time = rd_menu_idle(menu.idle_time, frame_delta, menu.active_page, &menu.motion.redraw);
        if (ctx_.intro.elapsed > 0) {
            if (!update_intro(frame_delta, control_delta)) return false;
        } else if (!menu.pending_callback) {
            const auto page = menu.active_page;
            menu.process_controls(ctx_.input, control_delta, ctx_.services.network);
            for (auto [slot, volume] : menu.sound_events)
                play_menu_sound(slot, volume, 22000);
            if (page == 24 && menu.active_page == 23) {
                if (menu.returning_from_race) {
                    menu.returning_from_race = false;
                    menu.opening_timer = 0.01;
                    ctx_.menu_samples.erase(0, 0, 3);
                } else if (ctx_.intro.requested) {
                    if (!update_intro(0)) return false;
                } else {
                    ctx_.menu_samples.erase(0, 0, 3);
                }
            }
            if (menu.callback == 5) {
                best_trials_ = {};
                last_saved_track_ = -1;
            }
        } else {
            menu.callback = 0;
            rd_preview_controls(control_delta, &menu.control_delay, &menu.preview_steps, nullptr, nullptr);
            auto& timer = menu.transition_timers[menu.pending_callback - 1];
            timer += frame_delta;
            if (timer >= 28.8) {
                timer = 0;
                menu.control_delay = 0;
                const bool lobby = menu.active_page == 14 && ctx_.services.network && ctx_.services.network->active();
                if (lobby) menu.tick_lobby(*ctx_.services.network, true);
                const auto settings = lobby ? menu.saved_settings() : menu.apply_settings();
                // Menu_Tick commits the applied choices before loading the track or quitting.
                if (on_menu_settings_applied) on_menu_settings_applied();
                if (menu.pending_callback == 1) menu.exit_requested = true;
                else if (!start_race(settings)) return false;
                menu.pending_callback = 0;
            }
        }
        if (menu.active_page == 14 && ctx_.services.network && !ctx_.game.race_load_stage)
            menu.tick_lobby(*ctx_.services.network);
        if (!menu.exit_requested && !ctx_.game.race_load_stage) {
            // Menu_DrawPageFrame writes a Right edge for the next control poll.
            if (rd_menu_track_limit(ctx_.cd.track_count, menu.values[11][2], &menu.cd_track_limit))
                menu.pending_track_right = true;
            rd_menu_poll_audio(&menu_io_);
            if (ctx_.services.vfs) {
                if (!draw_menu(frame_delta)) return false;
                if (ctx_.world.loading.top.empty()) return flip_menu();
            }
        }
        if (menu.exit_requested) {
            ctx_.platform.native_stage = 2;
            ctx_.game.menu_state = 0;
            return false;
        }
    }
    if ((!running || (ctx_.platform.race_paused && !ctx_.services.skip_software_race_render)) &&
        ctx_.game.race_load_stage != 1 && ctx_.world.loading.top.empty())
        present_primary_surface();
    return true;
}

void Engine::mix_audio(std::span<i16> interleaved_stereo) {
    // The dispatcher initializes engine loops in stage two but only mixes
    // them once loading is complete. Do not consume the first sample early.
    if (ctx_.platform.race_paused || ctx_.game.race_load_stage ||
        (ctx_.game.menu_state && menu_io_.initialized && !menu_io_.enabled))
        std::ranges::fill(interleaved_stereo, 0);
    else ctx_.mixer.mix_frames(interleaved_stereo);
    auto* cd = ctx_.services.cd_audio;
    if (initialized_ && cd && cd->is_playing()) {
        cd->mix_into(interleaved_stereo, ctx_.mixer.sample_rate());
        update_cd_position();
    }
}

void Engine::shutdown() {
    if (ctx_.services.network) ctx_.services.network->close_session();
    ctx_.lisa.free_engine_memory();
    ctx_.world = RaceWorldState{};
    silence_output();
    release_menu_scene();
    ctx_.renderer_2d = {};
    ctx_.menu_graphics = {};
    ctx_.fonts.shutdown(ctx_.sprites);
    ctx_.fonts = {};
    const auto ops = subsystems(ctx_);
    rd_shutdown_subsystems(&ops);
    ctx_.sprites.shutdown();
    ctx_.mixer.shutdown();
    ctx_.menu_samples.clear();
    stop_cd();
    if (auto* cd = ctx_.services.cd_audio) {
        cd->set_audio_enabled(true);
        if (on_entry) on_entry("Audio_CloseCD", 0x004580a0);
        cd->close();
    }
    ctx_.platform.native_stage = 2;
    ctx_.platform.shutdown_guard = 1;
    initialized_ = false;
}

} // namespace rd
