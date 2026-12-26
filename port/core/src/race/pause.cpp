#include "race_display.h"
#include "race_joystick.h"
#include "shade_c.h"
#include "pause_c.h"
#include <rd/core/gfx/menu_panel.hpp>
#include <algorithm>
#include <rd/core/championship.h>
#include <rd/core/engine.hpp>
#include <rd/core/foundation/random.hpp>
#include <rd/core/race/race_settings.h>
#include <rd/core/formats/images.hpp>

namespace rd {

bool MenuState::sync_race_settings(RaceWorldState& world) {
    auto& s = world.settings;
    if (world.racers.size() > s.driver_order.size()) return false;
    rd_save_race_settings(s.game_mode, int(world.racers.size()), s.multiplayer_mode,
                          s.driver_order.data(), &world.ai_random,
                          [](u32* seed) { return random_unit_float(*seed); },
                          s.screen_size, s.resolution_mode, &settings_.screen_size, &settings_.resolution_mode);
    settings_.driver_order = s.driver_order;
    if (!s.game_mode) settings_.track_index = s.track_index;
    values[10][0] = settings_.resolution_mode;
    values[10][1] = 3 - settings_.screen_size;
    values[11][2] = s.cd_track_mode;
    return true;
}

bool Engine::leave_race(bool restart, bool advance) {
    auto& w = ctx_.world;
    auto& settings = w.settings;
    auto scores = w.results.scores;
    if (advance) {
        std::array<i32, 8> places{};
        if (w.racers.size() > places.size()) return false;
        for (std::size_t i = 0; i < w.racers.size(); ++i)
            places[i] = w.racers[i].finish_position;
        settings.track_index = rd_advance_round(settings.track_index, int(w.racers.size()), places.data(),
                                                scores.data(), settings.driver_order.data());
    }
    // Race_SaveGhostAndStandings saves after updating the grid at fade-out.
    // Race_Teardown saves again, including on direct pause-menu exits.
    if (w.results.fade <= 0) {
        if (!ctx_.menu.sync_race_settings(w)) return false;
        if (on_menu_settings_applied) on_menu_settings_applied();
    }
    auto opponent = std::move(w.replay.opponent);
    if (!rd_teardown(this, [](void* data, RdTeardownOp op, int slot) -> int {
        auto& engine = *static_cast<Engine*>(data);
        auto& ctx = engine.ctx_;
        auto& world = ctx.world;
        switch (op) {
        case RD_Gfx_SetPaletteNative:
            // Publish the black startup palette before both teardown presents.
            ctx.primary_surface.palette = {};
            break;
        case RD_Race_PresentScreenThunk: {
            auto& surface = ctx.primary_surface;
            std::ranges::fill(surface.pixels, 0);
            engine.present_primary_surface();
            break;
        }
        case RD_Audio_StopCD: engine.stop_cd(); break;
        case RD_Menu_FreeSpatialGrid: world.track.surface = {}; break;
        case RD_Race_ReleaseHudAssets: world.raster = {}; break;
        case RD_Menu_FreeTrackSplineData: decltype(world.track.splines){}.swap(world.track.splines); break;
        case RD_Lisa_FreeEngineMemory: ctx.lisa.free_engine_memory(); break;
        case RD_Audio_ShutdownSoundSystem:
            engine.silence_output();
            if (!ctx.mixer.configure(ctx.mixer.sample_rate(), 2, !ctx.services.audio_device_failed)) return 0;
            world.sounds = {};
            break;
        case RD_Race_SaveSettings:
            if (!ctx.menu.sync_race_settings(world)) return 0;
            if (engine.on_menu_settings_applied) engine.on_menu_settings_applied();
            break;
        case RD_Mem_Free: world.loading = {}; break;
        case RD_Font_Unload: {
            auto& font = world.instrument_slot(slot);
            if (font >= 0) ctx.fonts.unload(ctx.sprites, font);
            font = -1;
            break;
        }
        case RD_Menu_ClearItemGroupsAlt:
            decltype(world.scene.texture_groups){}.swap(world.scene.texture_groups);
            break;
        case RD_File_Write:
            if (engine.on_menu_settings_applied) engine.on_menu_settings_applied();
            break;
        case RD_Mem_DestroyPool: {
            // Release the old track. Keep the saved settings and the original
            // process-wide state that the next race reads during startup.
            RaceWorldState next;
            next.settings = world.settings;
            next.ai_random = world.ai_random;
            next.model_passing = world.model_passing;
            next.scene.texture_ticks = world.scene.texture_ticks;
            next.ground.result = world.ground.result;
            world = std::move(next);
            break;
        }
        }
        return 1;
    })) return false;
    ctx_.platform.race_paused = 0;
    ctx_.game.in_race = 0;
    ctx_.game.num_racers = 0;
    if (restart) {
        if (settings.multiplayer_mode == 3 || settings.multiplayer_mode == 4) {
            auto& session = ctx_.menu.session;
            session.stage = 2;
            session.retry = 0;
            std::ranges::fill(session.active, 0);
        }
        w.results.scores = scores;
        w.replay.opponent = std::move(opponent);
        ctx_.game.race_load_stage = 1;
    } else {
        if (!set_display_mode(0)) return false;
        if (settings.multiplayer_mode == 3 || settings.multiplayer_mode == 4) {
            if (ctx_.services.network) ctx_.services.network->close_session();
            ctx_.menu.session = {};
        }
        const auto ground_result = w.ground.result;
        w = {};
        w.ground.result = ground_result;
        ctx_.menu.reset_navigation();
        ctx_.game.main_state = 1;
        ctx_.game.state_flag = 1;
        ctx_.input = input::InputState(ctx_.platform.last_frame_time_ms);
    }
    return true;
}

// Local branch of Input_ProcessRaceHotkeys. Held keys share a single latch.
bool Engine::process_pause() {
    auto& w = ctx_.world;
    auto& p = w.pause;
    auto& paused = ctx_.platform.race_paused;
    auto& result = w.results;
    using Results = RaceWorldState::Results;
    if (w.results_fading()) return true;
    const auto language = std::min<u32>(5u, w.settings.language_id);
    auto held = [&](int key) { return ctx_.input.key(key).held; };
    // Race_UpdateResultsUi leaves the client's confirmation pending flag clear.
    const auto network = w.settings.multiplayer_mode;
    const bool play_again = result.page && !paused && w.settings.game_mode != 0 && network != 4;
    bool saw = false;
    auto edge = [&](int key) {
        saw = true;
        if (p.last == key) return false;
        p.last = key;
        return true;
    };
    auto toggle = [&] {
        paused ^= 1;
        p.selection = p.prompt = 0;
    };
    if (held(25) && edge(25)) toggle();
    u8 keys[256]{};
    for (int scan : {88, 78, 74, 13, 12}) keys[scan] = held(scan);
    auto& settings = w.settings;
    const int size = result.page ? 0 : settings.screen_size;
    RdDisplayKeys display{settings.resolution_mode, size, settings.screen_size,
                          p.last, saw, 0, 0, 0, 0, 0};
    rd_display_keys(&display, keys, w.timing.finish);
    p.last = display.last;
    saw = display.saw;
    if (display.capture && on_screenshot) {
        // Screenshot_SaveTGA reads the track COL, even during weather fades.
        // Capture before committing any simultaneous resolution request.
        const auto& frame = ctx_.primary_surface;
        on_screenshot(formats::encode_tga_screenshot(frame.width, frame.height,
                                                     w.scene.weather.clear_palette, frame.pixels));
    }
    if (display.resolution_changes)
        w.scene.weather.restore_resolution_palette(ctx_.primary_surface.palette, settings.game_splitscreen);
    if (display.rebuilds) {
        settings.resolution_mode = display.resolution;
        settings.screen_size = display.shadow;
        settings.menu_lap_count = 3 - display.shadow;
        w.raster.display_dirty = true;
    }
    if (held(1)) {
        bool first = edge(1);
        if (p.prompt)
            p.prompt = 0;
        else if (play_again) {
            w.timing.trial_limit = 1;
            result.exit = Results::quit;
        } else if (first)
            toggle();
    }
    bool enter = (held(28) || held(156)) && edge(28);
    const int result_page = result.page;
    if (!paused && result_page && !w.settings.game_mode && enter) {
        w.accept_results(ctx_.game.championship_credits, p.prompt);
        if (result_page == 5 && result.page == 7) {
            ctx_.menu.sync_unlocks(w.settings);
            if (ctx_.services.automatic_music && w.settings.cd_music_enabled) play_cd_track(8);
        }
    }
    // Run after pause navigation, in the Windows scan order. A request to
    // construct the retry page does not make its shortcuts active yet.
    if (held(15) && edge(15) && !w.timing.trial_limit) result.cycle_camera();
    if (held(41) && edge(41)) result.visible = !result.visible;
    if (enter && paused) {
        if (!p.selection) paused = 0;
        if (p.selection == 1 && (w.settings.game_mode || ctx_.game.championship_credits > 0 ||
                                 w.timing.trial_ticks || ctx_.game.is_attract_demo_mode))
            p.prompt = 2;
        if (p.selection == 2) p.prompt = 1;
    }
    if (paused && !p.prompt) {
        if (held(200) || held(208)) {
            int direction = held(200) ? -1 : 1;
            if (edge(direction < 0 ? 200 : 208)) {
                p.selection = (p.selection + direction + 4) % 4;
                if (p.selection == 1 && (w.settings.multiplayer_mode == 4 || w.timing.trial_ticks == 1 ||
                                         ctx_.game.is_attract_demo_mode == 1 ||
                                         ctx_.game.championship_credits < 1 || result.page > 5))
                    p.selection += direction;
            }
        } else if (held(203) || held(205)) {
            int direction = held(203) ? -1 : 1;
            if (edge(direction < 0 ? 203 : 205) && p.selection == 3 && check_cd_media_present() &&
                init_cd_tracks()) {
                auto& mode = w.settings.cd_track_mode;
                mode = std::clamp<i32>(mode + direction, -1, ctx_.cd.track_count);
                select_race_music();
                start_race_music();
            }
        }
    }
    RdResultsKeys choice{};
    choice.page = result_page == result.page ? result.page : 0;
    choice.paused = paused;
    choice.mode = settings.game_mode;
    choice.limit = w.timing.trial_limit;
    choice.prompt = p.prompt;
    choice.selection = result.selection;
    choice.last = p.last;
    choice.saw = saw;
    keys[200] = held(200);
    keys[208] = held(208);
    rd_results_choose(&choice, keys);
    result.selection = choice.selection;
    p.last = choice.last;
    saw = choice.saw;
    for (int scan : {21, 36, 31, 24, 49}) keys[scan] = held(scan);
    RdConfirmation answer{
        .last = p.last, .saw = saw, .pending = p.prompt || play_again, .prompt = p.prompt,
        .language = int(language), .mode = settings.game_mode, .network = network,
        .credits = ctx_.game.championship_credits,
        .event = 0, .quitting = 0, .quit = 0, .restart = 0, .request = 0, .limit = 0, .exit_flag = 0, .demo = 0,
    };
    rd_confirmation(&answer, keys);
    p.last = answer.last;
    p.prompt = answer.prompt;
    ctx_.game.championship_credits = answer.credits;
    if (answer.event) {
        w.packets.event = answer.event;
        w.packets.quitting = answer.quitting;
        if (answer.quit) w.packets.host_quit = answer.quit;
        if (answer.restart) w.packets.host_restart = answer.restart;
        p.prompt = paused = 0;
        p.backdrop.clear();
        return true;
    }
    if (answer.limit) {
        w.timing.trial_limit = 1;
        result.exit = answer.request == 1 ? Results::retry : Results::quit;
    }
    if (w.results_fading()) return true;
    if (answer.exit_flag || answer.demo) return leave_race(answer.request == 1);
    // The paused dispatcher polls player one after the hotkeys. Active
    // control dispatch can also reach the retry screen through player two,
    // but both branches in Input_PollJoystickControls sample device zero.
    const bool retry_page = result.page == 7 && !w.qualified();
    const bool poll = paused ? !w.timing.trial_ticks && !ctx_.game.is_attract_demo_mode &&
                                   !w.players.empty() && w.players[0].input_device > 0
                             : retry_page && std::ranges::any_of(w.players, [](const auto& player) {
                                   return player.controller_kind == 0 && player.input_device > 0;
                               });
    if (poll) {
        const auto stick = ctx_.input.joystick(0);
        RdRaceJoystick state{
            .paused = paused, .selection = p.selection, .prompt = p.prompt, .last = p.last,
            .page = result.page, .retry_available = retry_page, .choice = result.selection,
            .credits = ctx_.game.championship_credits, .mode = w.settings.game_mode,
            .network = w.settings.multiplayer_mode, .trial = w.timing.trial_ticks,
            .demo = ctx_.game.is_attract_demo_mode, .limit = w.timing.trial_limit,
            .x = stick.x, .y = stick.y, .button = int(stick.buttons & 1),
            .previous_x = p.previous_x, .previous_y = p.previous_y,
            .music = w.settings.cd_track_mode, .screen_size = w.settings.screen_size,
            .restart = 0, .pending = 0, .change_music = 0, .clear = 0,
        };
        rd_race_joystick(&state, [](void* context) -> i32 {
            auto& engine = *static_cast<Engine*>(context);
            return engine.check_cd_media_present() && engine.init_cd_tracks()
                       ? engine.context().cd.track_count : 0;
        }, this);
        p.previous_x = state.previous_x;
        p.previous_y = state.previous_y;
        p.selection = state.selection;
        p.prompt = state.prompt;
        p.last = state.last;
        paused = state.paused;
        if (state.clear) {
            p.backdrop.clear();
            std::ranges::fill(ctx_.primary_surface.pixels, 0);
        }
        if (state.change_music) {
            w.settings.cd_track_mode = state.music;
            select_race_music();
            start_race_music();
        }
        result.selection = state.choice;
        if (state.restart) {
            ctx_.game.championship_credits = state.credits;
            w.timing.trial_ticks = state.trial;
            result.exit = Results::retry;
        } else if (state.limit && !w.timing.trial_limit) {
            w.timing.trial_limit = state.limit;
            result.exit = Results::quit;
        }
        // The C poll can request a results exit while a pause row is
        // selected. Linux advances the exit fade only on running frames.
        if (result.exit != Results::none) paused = 0;
    }
    if (!paused) {
        if (!p.backdrop.empty()) {
            std::ranges::copy(p.backdrop, ctx_.primary_surface.pixels.begin());
            p.backdrop.clear();
        }
        return true;
    }
    // The local dispatcher renders a fresh viewport before composing the
    // pause menu. Network pauses use the already running race viewport.
    const bool local = network != 3 && network != 4;
    const bool redraw = local || w.raster.display_dirty;
    if (redraw && (!refresh_race_display() || !render_race_frame())) return false;
    if (!ctx_.services.skip_software_race_render && (redraw || p.backdrop.empty()))
        p.backdrop = ctx_.primary_surface.pixels;
    if (draw_pause()) return true;
    w.load_error = "pause overlay";
    return false;
}

bool Engine::draw_pause() {
    auto& w = ctx_.world;
    auto& p = w.pause;
    auto& surface = ctx_.primary_surface;
    auto& pixels = surface.pixels;
    if (ctx_.services.skip_software_race_render) {
        std::ranges::fill(pixels, 0);
    } else {
        std::ranges::copy(p.backdrop, pixels.begin());
    }
    const int width = surface.width, height = surface.height;
    PauseInput input{width, height, int(std::min<u32>(5u, w.settings.language_id)), w.settings.game_mode,
                     w.settings.multiplayer_mode, w.timing.trial_ticks, ctx_.game.is_attract_demo_mode,
                     w.results.page, ctx_.game.championship_credits, p.selection, p.prompt,
                     w.settings.cd_track_mode, ctx_.cd.race_track, &ctx_,
                     [](void* opaque, const char* text, int slot) -> int {
                         auto& ctx = *static_cast<EngineContext*>(opaque);
                         return ctx.fonts.get_text_width(text, ctx.fonts.system_fonts[slot]);
                     }};
    PauseLayout layout{};
    p.scratch.resize(PAUSE_BYTES);
    if (!rd_pause_layout(&input, &layout, p.scratch.data())) return false;
    auto layer = std::span(p.scratch).subspan(PAUSE_OFFSET);
    auto& g = ctx_.menu_graphics;
    gfx::MenuPanel rows[5];
    for (int i = 0; i < layout.panels_used; ++i) {
        const auto& node = layout.panels[i];
        rows[i] = {node.x, node.cell, node.width, node.offset, bool(node.alternate)};
    }
    auto panels = std::span(rows).first(layout.panels_used);
    if (!gfx::draw_menu_panels(layer, 320, g.panel_tiles, panels.first(layout.first_batch)) ||
        !gfx::draw_menu_panels(layer, 320, g.panel_tiles, panels.subspan(layout.first_batch)))
        return false;
    auto& renderer = ctx_.renderer_2d;
    if (!renderer.configure(layer.data(), 320, 320, 100, 8) || !renderer.set_clip(0, 0, 320, 100))
        return false;
    renderer.set_render_lookup(g.lookup.data());
    bool ok = true;
    for (int i = 0; i < layout.labels_used; ++i) {
        const auto& label = layout.labels[i];
        const int id = ctx_.fonts.system_fonts[label.font];
        auto& alignment = ctx_.fonts.fonts[id].alignment;
        alignment = label.alignment;
        if (ctx_.fonts.draw_text(ctx_.sprites, renderer, label.text, id, label.x, label.y) != 1) ok = false;
        alignment = 0;
    }
    for (int i = 0; i < layout.icons_used; ++i) {
        const auto& icon = layout.icons[i];
        renderer.draw_sprite(*w.raster.result_sprites, w.raster.credit, {icon.x, icon.y});
    }
    if (ctx_.services.skip_software_race_render) {
        for (int y = 0; y < layout.rows; ++y) {
            const int dy = layout.top + y;
            if (dy < 0 || dy >= height) continue;
            const u8* src_row = layer.data() + std::size_t(y) * 320u;
            u8* dst_row = pixels.data() + std::size_t(dy) * std::size_t(width);
            for (int x = 0; x < 320; ++x) {
                const int dx = layout.left + x;
                if (dx >= 0 && dx < width && src_row[x]) dst_row[dx] = src_row[x];
            }
        }
    } else {
        Race_ShadeBlit(layer.data(), 0, 0, 320, layout.rows, pixels.data(), layout.left, layout.top,
                       w.raster.panel_lookup.data(), 320, width);
    }
    renderer.set_render_lookup(w.raster.panel_lookup.data());
    return renderer.configure(pixels.data(), width, width, height, 8) &&
           renderer.set_clip(0, 0, width, height) && ok;
}
} // namespace rd
