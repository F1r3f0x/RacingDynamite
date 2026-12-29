#include "../backends/headless/headless_backend.hpp"
#include "sdl_backend.hpp"
#include "../apps/racing_dynamite/profile.hpp"
#include "../launcher/src/browse_dialog.hpp"
#include <rd/core/engine.hpp>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <source_location>
#include <stdexcept>

namespace {
void check(bool ok, std::source_location where = std::source_location::current()) {
    if (!ok) throw std::runtime_error(std::to_string(where.line()) + " " + SDL_GetError());
}

// Seed just the last frame of a trial. Exercise the production fade exit,
// file writer and subsequent reload without simulating the drive here.
void trial(const char* path, double seconds, bool finished) {
    rd::sdl::Profile profile(path);
    rd::EngineContext ctx;
    rd::Engine engine(ctx);
    check(engine.init());
    profile.load(engine);
    engine.on_best_trial = [&](const auto& best) { profile.save_trial(best); };
    auto& w = ctx.world;
    w.settings.game_mode = 2;
    w.settings.ghost_car_enabled = 1;
    w.track.index = 0;
    w.replay.opponent = engine.best_trials()[0];
    auto& player = w.players.emplace_back();
    player.car_model_id = 9;
    player.driver_name = {'A', 'B', 'C'};
    auto& car = w.racers.emplace_back();
    car.pos_y = -4;
    car.pos_z = 25617;
    car.pitch = 91. / 1024;
    car.yaw = 31. / 1024;
    car.roll = 35. / 1024;
    car.lap_gate = 1;
    for (int i = 0; i < 97; ++i) {
        car.pos_x = 25600 + i * 3;
        car.road_section_index = i;
        w.replay.capture(car, 179, i / 72., false);
    }
    car.has_quit_or_finished = finished;
    car.race_time_snapshot = seconds;
    w.results.exit = rd::RaceWorldState::Results::quit;
    w.results.fade = 0;
    check(engine.tick());
    check(ctx.world.racers.empty());
    profile.store(engine);
}

// Replay the same split-screen Canada route and confirmation clock as the
// Windows capture. Save through the application's profile callback.
void pursue_exit(const char* path, const std::filesystem::path& assets, bool retry, rd::u32 confirmation_clock,
                 const char* keyboard_mask = nullptr, rd::u32 board_clock = 274112) {
    rd::sdl::Backend backend;
    check(backend.open());
    rd::headless::FixedStepClock clock(16);
    rd::headless::PosixCaseInsensitiveVfs files(assets / "data");
    rd::headless::TocCdAudio cd(assets / "toc.json");
    rd::sdl::Profile profile(path);
    rd::EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.input = &backend;
    ctx.services.video = &backend;
    ctx.services.vfs = &files;
    ctx.services.cd_audio = &cd;
    rd::Engine engine(ctx);
    check(engine.init());
    profile.load(engine);
    ctx.intro.requested = false;
    engine.on_menu_settings_applied = [&] { profile.store(engine); };

    const auto confirmation = retry ? SDL_SCANCODE_Y : SDL_SCANCODE_N;
    check(confirmation_clock > board_clock && confirmation_clock % 32 == 0);
    const rd::u32 confirm_tick = confirmation_clock / 16 - 1;
    constexpr std::array taps{SDL_SCANCODE_RETURN, SDL_SCANCODE_DOWN, SDL_SCANCODE_RETURN, SDL_SCANCODE_RETURN,
                              SDL_SCANCODE_RETURN, SDL_SCANCODE_RETURN, SDL_SCANCODE_RETURN, SDL_SCANCODE_RETURN};
    const auto push_key = [](SDL_Scancode scan, bool down) {
        SDL_Event event{};
        event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        event.key.scancode = scan;
        event.key.down = down;
        check(SDL_PushEvent(&event));
    };
    constexpr std::array drive_keys{SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN,
                                    SDL_SCANCODE_C, SDL_SCANCODE_B, SDL_SCANCODE_F, SDL_SCANCODE_V};
    std::ifstream drive_schedule;
    rd::u32 key_clock = 0;
    unsigned mask = 0, previous_mask = 0;
    const auto read_mask = [&] {
        const auto previous_clock = key_clock;
        key_clock = mask = 0;
        if (!(drive_schedule >> std::ws).eof())
            check(bool(drive_schedule >> key_clock >> mask) && key_clock > previous_clock &&
                  key_clock % 32 == 0 && mask <= 255);
    };
    if (keyboard_mask) {
        drive_schedule.open(keyboard_mask);
        check(bool(drive_schedule));
        read_mask();
    }
    bool saw_board = false;
    bool saw_grid = false;
    bool saw_retry_pending = false;
    for (rd::u32 tick = 0; tick < confirm_tick + 600; ++tick) {
        const auto now = clock.monotonic_ms();
        if (tick / 2 < taps.size()) push_key(taps[tick / 2], tick % 2 == 0);
        for (const rd::u32 enter : {75u, 135u, 200u}) {
            if (tick == enter || tick == enter + 1) push_key(SDL_SCANCODE_RETURN, tick == enter);
        }
        if (keyboard_mask && ((key_clock > 0 && now == key_clock) || (!key_clock && previous_mask))) {
            for (std::size_t i = 0; i < drive_keys.size(); ++i) {
                const unsigned bit = 1u << i;
                if ((mask ^ previous_mask) & bit) push_key(drive_keys[i], (mask & bit) != 0);
            }
            previous_mask = mask;
            if (key_clock) read_mask();
        }
        if (tick == confirm_tick || tick == confirm_tick + 5) push_key(confirmation, tick == confirm_tick);
        check(backend.begin_frame() && engine.tick());
        if (ctx.game.race_load_stage == 2) {
            check(ctx.world.settings.game_mode == 3 && ctx.world.settings.game_splitscreen);
            if (saw_board) check(retry && saw_retry_pending);
            for (std::size_t i = 0; i < 2; ++i) {
                auto& player = ctx.world.players.at(i);
                if (keyboard_mask) check(!player.controller_kind && !player.input_device);
                else player.controller_kind = 1;
            }
        }
        if (ctx.game.race_load_stage == 1) {
            check(retry && saw_board && !saw_retry_pending && !ctx.game.in_race && ctx.world.loading.top.empty());
            saw_retry_pending = true;
        }
        if (!saw_board && ctx.world.results.page) {
            check(now == board_clock && ctx.world.results.page == 1);
            saw_board = true;
        }
        if (now >= confirm_tick * 16 - 2048)
            std::cout << ctx.to_trace_json(tick, "Engine_Tick", now) << '\n';
        if (saw_board && retry) {
            saw_grid |= ctx.world.timing.countdown > 0;
            if (saw_grid && ctx.world.timing.countdown < 0) break;
        } else if (saw_board && ctx.game.menu_state == 1 && ctx.menu.active_page == 23) {
            break;
        }
        clock.advance();
    }
    check(!key_clock && saw_board && (retry ? saw_grid && ctx.world.timing.countdown < 0
                                           : ctx.game.menu_state == 1 && ctx.menu.active_page == 23));
    engine.shutdown();
}

using BoardClocks = std::map<std::pair<int, int>, std::array<rd::u32, 2>>;

// Each row gives the round, retry, and the two absolute result-board clocks.
BoardClocks read_board_clocks(const char* path) {
    if (!path) return {};
    std::ifstream input(path);
    check(bool(input));
    BoardClocks clocks;
    int round, retry;
    std::array<rd::u32, 2> frames;
    while (input >> round) {
        check(bool(input >> retry >> frames[0] >> frames[1]));
        check(round >= 0 && retry >= 0 && frames[0] >= 28 && frames[1] > frames[0]);
        check(clocks.try_emplace({round, retry}, frames).second);
    }
    check(input.eof());
    return clocks;
}

bool play_championship(const std::filesystem::path& path, rd::EngineContext& ctx, int tier,
                       const BoardClocks& board_clocks, auto& step, auto& tap) {
    const auto wait_for = [&](auto ready) {
        for (int i = 0; i < 18000 && !ready(); ++i) step();
        check(ready());
    };
    auto& world = ctx.world;
    constexpr std::array points{0, 10, 7, 5, 3, 2, 1};
    const int courses = std::min(5 + tier, 7);
    const int next_tier = std::min(tier + 1, 3);
    std::array<rd::i32, 6> scores{};
    std::array<rd::i32, 6> previous_places{};
    int retries = 0;
    int round = 0;
    for (; round < courses;) {
        wait_for([&] {
            return ctx.game.in_race && world.timing.updates && !world.results.page &&
                   world.settings.track_index == round;
        });
        check(!world.settings.game_mode && world.settings.difficulty_tier == tier &&
              world.players.size() == 6 && world.racers.size() == 6);
        if (round)
            for (std::size_t driver = 0; driver < scores.size(); ++driver)
                check(world.settings.driver_order[driver] == 6 - previous_places[driver]);
        auto round_profile = "round-" + std::to_string(round + 1);
        if (retries) round_profile += "-retry-" + std::to_string(retries);
        check(std::filesystem::copy_file(path / "IGN_WIN.BTZ", path / (round_profile + "-start.btz")));

        wait_for([&] { return world.results.page == 1; });
        const auto& driver = world.racers.front();
        check(driver.completed_laps == 3 && world.players.front().controller_kind == 0);
        const auto schedule = board_clocks.find({round, retries});
        const auto tap_board = [&](int index) {
            // The recorded frame includes the key press. Queue it before
            // the matching SDL tick so unfinished opponents can keep racing.
            if (schedule != board_clocks.end())
                wait_for([&] { return ctx.platform.last_frame_time_ms >= schedule->second[index] - 28; });
            tap(SDL_SCANCODE_RETURN);
        };
        tap_board(0);
        check(world.results.page == 3);
        tap_board(1);
        const bool qualified = world.qualified();
        check(world.results.page == (qualified ? 5 : 7));
        std::cout << (qualified ? "round " : "retry ") << round << ' ' << world.track.index << ' '
                  << int(world.players.front().car_model_id) << ' '
                  << ctx.game.championship_credits << ' ' << std::setprecision(17)
                  << driver.race_time_snapshot;
        for (double lap : driver.splits) std::cout << ' ' << lap;
        for (std::size_t i = 0; i < scores.size(); ++i) check(world.results.scores[i] == scores[i]);
        const int credits = ctx.game.championship_credits;
        tap(SDL_SCANCODE_RETURN);
        std::array<rd::i32, 6> settled{};
        if (qualified && round + 1 < courses) {
            // Unfinished AI cars keep racing during the 50-frame fade-out until
            // leave_race() passes finish_position to rd_advance_round().
            for (int i = 0; i < 200 && ctx.game.in_race; ++i) {
                for (std::size_t j = 0; j < settled.size(); ++j)
                    settled[j] = world.racers[j].finish_position;
                step();
            }
            check(!ctx.game.in_race);
        } else {
            for (std::size_t j = 0; j < settled.size(); ++j)
                settled[j] = world.racers[j].finish_position;
        }
        for (std::size_t i = 0; i < scores.size(); ++i) {
            const auto place = settled[i];
            if (qualified) {
                check(place >= 1 && place <= 6);
                previous_places[i] = place;
                scores[i] += points[place];
            }
            std::cout << ' ' << place;
        }
        std::cout << std::endl;
        if (qualified) {
            ++round;
            retries = 0;
        } else {
            if (!credits) break;
            check(ctx.game.championship_credits == credits - 1);
            ++retries;
        }
    }
    const bool completed = round == courses;
    const bool won = completed && world.championship_place(0) == 1;
    const int saved_tier = won ? next_tier : tier;
    check(world.results.page == 7 && world.settings.difficulty_tier == saved_tier);
    if (completed) {
        check(world.results.award_tier == tier);
        std::cout << "award " << tier << ' ' << world.championship_place(0) << ' ' << saved_tier << '\n';
        tap(SDL_SCANCODE_RETURN);
    } else {
        std::cout << "game-over " << tier << ' ' << round << '\n';
    }
    wait_for([&] { return !ctx.game.in_race && ctx.game.menu_state == 1; });
    return won;
}

// Run the menu, the normal race loop, and the results fade with SDL input
// and presentation. Use the same fixed clock and computer driver as rd_headless.
void live_race(const char* path, const char* assets, const char* recording, std::string_view route,
               int car_steps = 0, const char* board_clocks = nullptr, const char* trial_clocks = nullptr,
               const char* restart_clocks = nullptr) {
    const bool single = route == "single";
    const bool championship = route == "championship";
    const bool reload = route == "reload";
    const bool retry = route == "retry-saved";
    const bool saved_route = route != "drive";
    std::ifstream trial_schedule;
    rd::u32 confirmation_clock = 0, next_trial_clock = 0;
    const auto read_trial_clock = [&] {
        next_trial_clock = 0;
        if (!(trial_schedule >> std::ws).eof()) check(bool(trial_schedule >> next_trial_clock));
    };
    if (trial_clocks) {
        check(route == "drive-saved" || retry);
        trial_schedule.open(trial_clocks);
        check(bool(trial_schedule));
        // The optional confirmation clock specifies when Windows accepted
        // the key. Without it, answer on the next frame after the board.
        if (retry) {
            check(bool(trial_schedule >> confirmation_clock) && confirmation_clock > 0);
        } else if (trial_schedule.peek() == '#') {
            std::string marker;
            check(bool(trial_schedule >> marker >> confirmation_clock) &&
                  marker == "#confirm" && confirmation_clock > 0);
        }
        read_trial_clock();
    }
    rd::sdl::Backend backend;
    check(backend.open());
    rd::headless::FixedStepClock clock(championship ? 28 : 16);
    rd::headless::PosixCaseInsensitiveVfs files(assets);
    rd::sdl::Profile profile(path);
    rd::EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.input = &backend;
    ctx.services.video = &backend;
    ctx.services.vfs = &files;
    rd::Engine engine(ctx);
    check(engine.init());
    profile.load(engine);
    const int selected_track = ctx.menu.saved_settings().menu_setting_choice[6];
    ctx.intro.requested = false;
    engine.on_menu_settings_applied = [&] { profile.store(engine); };

    bool saved = false;
    engine.on_best_trial = [&](const auto& best) {
        check(!single && !championship && !reload && !saved);
        const auto& w = ctx.world;
        const auto& r = w.racers.front();
        check(r.completed_laps == 3 && r.has_quit_or_finished && w.results.page != 0);
        const auto records = std::as_bytes(std::span(w.replay.captured));
        std::ofstream file(recording, std::ios::binary);
        file.write(reinterpret_cast<const char*>(records.data()), records.size());
        file.close();
        check(bool(file));
        std::cout << best.car << ' ' << best.track << ' ' << std::setprecision(17) << r.race_time_snapshot
                  << ' ' << w.replay.captured.size() << '\n';
        profile.save_trial(best);
        saved = true;
    };

    const bool drive_saved = saved_route && !reload;
    if (trial_clocks) {
        // The Windows probe changes the driver at viewport entry. The
        // frame after the first board still runs physics with the AI.
        engine.on_entry = [&](std::string_view entry, rd::u32) {
            if (entry == "Race_RenderViewportFrame" && !saved)
                ctx.world.players.at(0).controller_kind = ctx.world.results.page ? 0 : 1;
        };
    }
    int fade_updates = 0;
    bool replaying_trial = false;
    auto step = [&] {
        if (trial_clocks && (replaying_trial || ctx.game.race_load_stage == 3)) {
            replaying_trial = true;
            check(next_trial_clock > ctx.platform.last_frame_time_ms);
            clock.set_ms(next_trial_clock);
            read_trial_clock();
        }
        const bool was_racing = ctx.game.in_race;
        const int fade = ctx.world.results.fade;
        check(backend.begin_frame() && engine.tick());
        if (ctx.world.results.fade < fade || (was_racing && !ctx.game.in_race)) ++fade_updates;
        if (drive_saved) {
            if (!trial_clocks && !saved && ctx.world.timing.active && ctx.world.timing.updates)
                ctx.world.players.at(0).controller_kind = ctx.world.results.page ? 0 : 1;
        } else if (ctx.game.race_load_stage == 2) {
            ctx.world.players.at(0).controller_kind = 1;
        }
        clock.advance();
    };
    const auto push_key = [](SDL_Scancode scan, bool down) {
        SDL_Event key{};
        key.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        key.key.scancode = scan;
        key.key.down = down;
        check(SDL_PushEvent(&key));
    };
    auto tap = [&](SDL_Scancode scan) {
        for (bool down : {true, false}) {
            push_key(scan, down);
            step();
        }
    };
    tap(SDL_SCANCODE_RETURN);
    tap(SDL_SCANCODE_RETURN);
    // The settings file retains the selection for the mode page.
    if (!saved_route) {
        tap(SDL_SCANCODE_DOWN);
        tap(SDL_SCANCODE_DOWN);
    }
    tap(SDL_SCANCODE_RETURN);
    if (championship) {
        check(ctx.menu.active_page == 17 && car_steps >= 0 && car_steps < ctx.menu.available_cars);
        for (int i = 0; i < car_steps; ++i) {
            tap(SDL_SCANCODE_RIGHT);
            for (int frame = 0; frame < 120 && ctx.menu.control_delay; ++frame) step();
            check(!ctx.menu.control_delay);
        }
    }
    if (!saved_route) {
        tap(SDL_SCANCODE_RIGHT);
        for (int i = 0; i < 16; ++i) step();
    }
    tap(SDL_SCANCODE_RETURN);
    if (championship) {
        const int tier = ctx.menu.saved_settings().difficulty_tier;
        check(tier >= 0 && tier <= 3);
        const bool won = play_championship(path, ctx, tier, read_board_clocks(board_clocks), step, tap);
        engine.shutdown();
        rd::EngineContext restarted;
        restarted.services = ctx.services;
        rd::Engine next(restarted);
        check(next.init());
        profile.load(next);
        restarted.intro.requested = false;
        const auto tap_after_restart = [&](SDL_Scancode scan) {
            for (bool down : {true, false}) {
                push_key(scan, down);
                check(backend.begin_frame() && next.tick());
                clock.advance();
            }
        };
        tap_after_restart(SDL_SCANCODE_RETURN);
        const int unlocks = tier + int(won);
        const int courses = std::min(5 + unlocks, 7);
        check(restarted.menu.course_count() == courses && restarted.menu.available_cars == 7 + unlocks);
        tap_after_restart(SDL_SCANCODE_RETURN);
        tap_after_restart(SDL_SCANCODE_DOWN); // Single Race
        tap_after_restart(SDL_SCANCODE_RETURN);
        tap_after_restart(SDL_SCANCODE_RETURN); // Keep the selected car
        check(restarted.menu.active_page == 15);
        for (int i = 0; i < courses - 1; ++i) tap_after_restart(SDL_SCANCODE_DOWN);
        check(restarted.menu.selected_item == courses - 1);
        tap_after_restart(SDL_SCANCODE_DOWN);
        check(restarted.menu.selected_item == 0);
        std::cout << "profile " << restarted.menu.course_count() << ' '
                  << restarted.menu.available_cars << '\n';
        next.shutdown();
        return;
    }
    tap(SDL_SCANCODE_RETURN);
    auto& w = ctx.world;
    for (int i = 0; i < 15000; ++i) {
        step();
        if (ctx.game.in_race) {
            check(w.settings.game_mode == (single ? 1 : 2) && w.track.index == selected_track);
            if (reload && w.replay.captured.size() >= 128) break;
            if (w.results.page) break;
        }
    }
    check(ctx.game.in_race && !saved);
    if (confirmation_clock) {
        check(w.results.page == 1 && w.racers.front().completed_laps == 3);
        while (next_trial_clock && next_trial_clock < confirmation_clock) step();
        check(next_trial_clock == confirmation_clock);
    }
    if (reload) {
        const auto& best = engine.best_trials()[selected_track];
        const auto* pose = w.replay.opponent_pose();
        check(best.records.size() == rd::formats::kGstRecordCount && w.replay.captured.size() >= 128 && pose);
        check(rd::formats::save_gst_ghost(best) == rd::formats::save_gst_ghost(w.replay.opponent));
        check(pose == &w.replay.opponent.records[w.replay.captured.size()]);
        std::cout << "Reloaded saved trial as the moving ghost opponent.\n";
    } else if (retry) {
        tap(SDL_SCANCODE_Y);
        for (int i = 0; i < 200 && ctx.game.in_race; ++i) step();
        check(saved && !ctx.game.in_race && ctx.game.race_load_stage && !next_trial_clock);
        std::cout << "retry " << ctx.platform.last_frame_time_ms << ' ' << fade_updates << '\n';

        trial_schedule.close();
        trial_schedule.open(restart_clocks);
        check(bool(trial_schedule));
        read_trial_clock();
        replaying_trial = false;
        for (int i = 0; i < 1000 && next_trial_clock; ++i) {
            step();
            if (w.timing.updates)
                std::cout << ctx.to_trace_json(w.timing.updates, "retry", ctx.platform.last_frame_time_ms) << '\n';
        }
        check(!next_trial_clock && ctx.game.in_race && w.timing.countdown < 0 &&
              w.replay.opponent_pose() && w.replay.captured.size() >= 128);
        check(rd::formats::save_gst_ghost(engine.best_trials()[selected_track]) ==
              rd::formats::save_gst_ghost(w.replay.opponent));
        engine.shutdown();
        return;
    } else {
        check(w.results.page == 1 && w.racers.front().completed_laps == 3);
        if (single) {
            for (int i = 0; i < 8 && !w.results.published[0]; ++i) step();
            check(w.results.published[0]);
            const auto& car = w.racers.front();
            const auto& player = w.players.front();
            check(w.racers.size() == 6 && player.controller_kind == 0 && car.has_quit_or_finished);
            std::cout << player.car_model_id << ' ' << w.track.index << ' ' << car.finish_position
                      << ' ' << std::setprecision(17) << car.race_time_snapshot;
            for (double lap : car.splits) std::cout << ' ' << lap;
        }
        tap(drive_saved ? SDL_SCANCODE_N : SDL_SCANCODE_ESCAPE);
        for (int i = 0; i < 200 && (ctx.game.in_race || ctx.game.menu_state != 1); ++i) step();
        check(saved != single && !ctx.game.in_race && ctx.game.menu_state == 1);
        if (single) std::cout << ' ' << fade_updates << '\n';
    }
    if (trial_clocks) {
        // The original capture stops after the return to menu, before any
        // settings written during application shutdown.
        check(!next_trial_clock);
        std::cout << "menu " << ctx.platform.last_frame_time_ms << ' ' << fade_updates << '\n';
    } else if (!single) {
        profile.store(engine);
    }
    engine.shutdown();
}

void live_single_race_retry(const char* path, const char* assets) {
    rd::sdl::Backend backend;
    check(backend.open());
    rd::headless::FixedStepClock clock(16);
    rd::headless::PosixCaseInsensitiveVfs files(assets);
    rd::sdl::Profile profile(path);
    rd::EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.input = &backend;
    ctx.services.video = &backend;
    ctx.services.vfs = &files;
    rd::Engine engine(ctx);
    check(engine.init());
    profile.load(engine);
    ctx.intro.requested = false;
    engine.on_menu_settings_applied = [&] { profile.store(engine); };

    int fade_updates = 0;
    auto step = [&] {
        const bool was_racing = ctx.game.in_race;
        const int fade = ctx.world.results.fade;
        check(backend.begin_frame() && engine.tick());
        if (ctx.world.results.fade < fade || (was_racing && !ctx.game.in_race)) ++fade_updates;
        if (ctx.world.timing.active && ctx.world.timing.updates)
            ctx.world.players.at(0).controller_kind = ctx.world.results.page ? 0 : 1;
        clock.advance();
    };
    const auto push_key = [](SDL_Scancode scan, bool down) {
        SDL_Event key{};
        key.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        key.key.scancode = scan;
        key.key.down = down;
        check(SDL_PushEvent(&key));
    };
    auto tap = [&](SDL_Scancode scan) {
        for (bool down : {true, false}) {
            push_key(scan, down);
            step();
        }
    };
    auto wait_menu = [&] {
        for (int f = 0; f < 120 && ctx.menu.control_delay; ++f) step();
        check(!ctx.menu.control_delay);
    };

    tap(SDL_SCANCODE_RETURN); // language (24) -> main (23)
    tap(SDL_SCANCODE_RETURN); // main (23) -> race_mode (18)
    check(ctx.menu.active_page == 18);
    for (int guard = 0; guard < 4 && ctx.menu.selected_item != 1; ++guard) {
        tap(SDL_SCANCODE_DOWN);
        wait_menu();
    }
    check(ctx.menu.selected_item == 1);
    tap(SDL_SCANCODE_RETURN); // Single Race -> car select (16/17)
    check(ctx.menu.active_page == 16 || ctx.menu.active_page == 17);
    for (int guard = 0; guard < 12 && ctx.menu.values[ctx.menu.active_page][0] != 0; ++guard) {
        tap(SDL_SCANCODE_LEFT);
        wait_menu();
    }
    tap(SDL_SCANCODE_RETURN); // car -> track select (15)
    check(ctx.menu.active_page == 15);
    for (int guard = 0; guard < 8 && ctx.menu.selected_item != 0; ++guard) {
        tap(SDL_SCANCODE_UP);
        wait_menu();
    }
    check(ctx.menu.selected_item == 0);
    tap(SDL_SCANCODE_RETURN); // track 0 (Canada) -> race load

    auto& w = ctx.world;
    auto run_to_board = [&] {
        for (int i = 0; i < 15000 && !(ctx.game.in_race && w.results.page == 1); ++i) step();
        check(ctx.game.in_race && w.settings.game_mode == 1 && w.track.index == 0 && w.results.page == 1);
        // Wait for an advanced results-board frame with controller_kind == 0 and
        // !results_fading() so publish_records() commits the lap/race times.
        for (int i = 0; i < 8 && !w.results.published[0]; ++i) step();
        check(w.results.published[0]);
        check(w.racers.size() == 6 && w.racers.front().completed_laps == 3 && w.racers.front().has_quit_or_finished);
        const auto& c = w.racers.front();
        return std::pair{c.race_time_snapshot, c.splits};
    };

    const auto initial_records = ctx.menu.saved_settings().track_records[0];
    const auto [total1, laps1] = run_to_board();
    const auto grid1 = w.settings.driver_order;
    std::cout << "race1 " << std::setprecision(17) << total1;
    for (double lap : laps1) std::cout << ' ' << lap;
    std::cout << " place=" << w.racers.front().finish_position << std::endl;

    fade_updates = 0;
    tap(SDL_SCANCODE_Y);
    for (int i = 0; i < 200 && ctx.game.in_race; ++i) step();
    check(!ctx.game.in_race && ctx.game.race_load_stage && fade_updates == 50);
    for (int i = 0; i < 2000 && !(ctx.game.in_race && w.timing.countdown < 0); ++i) step();
    check(ctx.game.in_race && w.timing.countdown < 0 && w.track.index == 0);
    const auto grid2 = w.settings.driver_order;
    check(grid2 == ctx.menu.saved_settings().driver_order);
    std::array<bool, 6> seen{};
    for (int i = 0; i < 6; ++i) {
        check(grid2[i] >= 0 && grid2[i] < 6 && !seen[grid2[i]]);
        seen[grid2[i]] = true;
    }

    (void)grid1;
    const auto [total2, laps2] = run_to_board();
    std::cout << "race2 " << std::setprecision(17) << total2;
    for (double lap : laps2) std::cout << ' ' << lap;
    std::cout << " place=" << w.racers.front().finish_position << std::endl;

    fade_updates = 0;
    tap(SDL_SCANCODE_N);
    for (int i = 0; i < 200 && (ctx.game.in_race || ctx.game.menu_state != 1); ++i) step();
    check(!ctx.game.in_race && ctx.game.menu_state == 1 && fade_updates == 50);
    profile.store(engine);
    engine.shutdown();

    rd::EngineContext restarted;
    restarted.services = ctx.services;
    rd::Engine next(restarted);
    check(next.init());
    profile.load(next);
    const auto& records = restarted.menu.saved_settings().track_records[0];
    auto expected = initial_records;
    auto insert_sorted = [](rd::formats::TrackRecordEntry& table, double t) {
        if (t >= table.times.back()) return;
        table.times.back() = t;
        for (std::size_t i = table.times.size() - 1; i > 0; --i)
            if (table.times[i] < table.times[i - 1]) std::swap(table.times[i], table.times[i - 1]);
    };
    insert_sorted(expected[0], total1);
    insert_sorted(expected[0], total2);
    for (double lap : laps1) insert_sorted(expected[1], lap);
    for (double lap : laps2) insert_sorted(expected[1], lap);
    check(std::is_sorted(records[0].times.begin(), records[0].times.end()));
    check(std::is_sorted(records[1].times.begin(), records[1].times.end()));
    for (std::size_t i = 0; i < records[0].times.size(); ++i) {
        check(std::abs(records[0].times[i] - expected[0].times[i]) < 1e-9);
        check(std::abs(records[1].times[i] - expected[1].times[i]) < 1e-9);
    }
    std::cout << "relaunch_ok race_top=" << std::setprecision(17) << records[0].times[0]
              << " lap_top=" << records[1].times[0] << " fade1=50 fade2=50" << std::endl;
    next.shutdown();
}

void live_time_trial_course(const char* path, const char* assets, int track_index, int res_mode) {
    check(track_index >= 0 && track_index < 7 && res_mode >= 0 && res_mode <= 2);
    constexpr std::array widths{320, 640, 800};
    constexpr std::array heights{200, 480, 600};
    const int expected_w = widths[res_mode];
    const int expected_h = heights[res_mode];

    // Pre-configure resolution and track in the profile's IGN_WIN.BTZ so the
    // run enters through the normal menu loader and persisted settings path.
    const std::filesystem::path profile_dir(path);
    {
        const auto btz_path = profile_dir / "IGN_WIN.BTZ";
        std::ifstream in(btz_path, std::ios::binary);
        std::vector<rd::u8> bytes(rd::formats::kBtzFileSize);
        check(bool(in.read(reinterpret_cast<char*>(bytes.data()), bytes.size())));
        rd::formats::BtzSettings s;
        check(rd::formats::load_btz_settings(bytes, s));
        s.resolution_mode = res_mode;
        s.menu_setting_choice[6] = track_index;
        s.track_index = track_index;
        const auto out_bytes = rd::formats::save_btz_settings(s);
        std::ofstream out(btz_path, std::ios::binary);
        out.write(reinterpret_cast<const char*>(out_bytes.data()), out_bytes.size());
        check(bool(out));
    }

    auto run_session = [&](bool reload, std::vector<rd::u8>& saved_gst) {
        rd::sdl::Backend backend;
        check(backend.open());
        rd::headless::FixedStepClock clock(16);
        rd::headless::PosixCaseInsensitiveVfs files(assets);
        rd::sdl::Profile profile(path);
        rd::EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.input = &backend;
        ctx.services.video = &backend;
        ctx.services.vfs = &files;
        rd::Engine engine(ctx);
        check(engine.init());
        profile.load(engine);
        ctx.intro.requested = false;
        engine.on_menu_settings_applied = [&] { profile.store(engine); };
        bool saved = false;
        engine.on_best_trial = [&](const auto& best) {
            check(!reload && !saved);
            saved_gst = rd::formats::save_gst_ghost(best);
            check(saved_gst.size() == rd::formats::kGstFileSize);
            profile.save_trial(best);
            saved = true;
            std::cout << "saved track=" << best.track << " car=" << best.car
                      << " res=" << expected_w << 'x' << expected_h
                      << " gst_bytes=" << saved_gst.size()
                      << " time=" << std::setprecision(17) << ctx.world.racers.front().race_time_snapshot << '\n';
        };
        int fade_updates = 0;
        auto step = [&] {
            const bool was_racing = ctx.game.in_race;
            const int fade = ctx.world.results.fade;
            check(backend.begin_frame() && engine.tick());
            if (ctx.world.results.fade < fade || (was_racing && !ctx.game.in_race)) ++fade_updates;
            if (!reload && !saved && ctx.world.timing.active && ctx.world.timing.updates)
                ctx.world.players.at(0).controller_kind = ctx.world.results.page ? 0 : 1;
            else if (reload && ctx.game.race_load_stage == 2)
                ctx.world.players.at(0).controller_kind = 1;
            clock.advance();
        };
        const auto push_key = [](SDL_Scancode scan, bool down) {
            SDL_Event key{};
            key.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
            key.key.scancode = scan;
            key.key.down = down;
            check(SDL_PushEvent(&key));
        };
        auto tap = [&](SDL_Scancode scan) {
            for (bool down : {true, false}) {
                push_key(scan, down);
                step();
            }
        };
        auto wait_menu = [&] {
            for (int f = 0; f < 120 && ctx.menu.control_delay; ++f) step();
            check(!ctx.menu.control_delay);
        };
        tap(SDL_SCANCODE_RETURN); // language -> main
        tap(SDL_SCANCODE_RETURN); // main -> race_mode
        check(ctx.menu.active_page == 18);
        for (int guard = 0; guard < 4 && ctx.menu.selected_item != 2; ++guard) {
            tap(SDL_SCANCODE_DOWN);
            wait_menu();
        }
        check(ctx.menu.selected_item == 2);
        tap(SDL_SCANCODE_RETURN); // Time Trial -> car select
        tap(SDL_SCANCODE_RETURN); // car -> track select
        check(ctx.menu.active_page == 15 && ctx.menu.selected_item == track_index);
        tap(SDL_SCANCODE_RETURN); // start race

        auto& w = ctx.world;
        for (int i = 0; i < 15000; ++i) {
            step();
            if (ctx.game.in_race) {
                check(w.settings.game_mode == 2 && w.track.index == track_index);
                check(w.raster.width == expected_w && w.raster.height == expected_h);
                if (reload && w.replay.captured.size() >= 128) break;
                if (!reload && w.results.page == 1) break;
            }
        }
        check(ctx.game.in_race && w.raster.width == expected_w && w.raster.height == expected_h);
        if (reload) {
            const auto& best = engine.best_trials()[track_index];
            const auto* pose = w.replay.opponent_pose();
            check(best.records.size() == rd::formats::kGstRecordCount && w.replay.captured.size() >= 128 && pose);
            check(rd::formats::save_gst_ghost(best) == saved_gst);
            check(rd::formats::save_gst_ghost(w.replay.opponent) == saved_gst);
            check(pose == &w.replay.opponent.records[w.replay.captured.size()]);
            std::cout << "reloaded track=" << track_index << " res=" << expected_w << 'x' << expected_h
                      << " captured=" << w.replay.captured.size() << " ghost_match=exact\n";
        } else {
            check(w.results.page == 1 && w.racers.front().completed_laps == 3);
            fade_updates = 0;
            tap(SDL_SCANCODE_N);
            for (int i = 0; i < 200 && (ctx.game.in_race || ctx.game.menu_state != 1); ++i) step();
            check(saved && !ctx.game.in_race && ctx.game.menu_state == 1 && fade_updates == 50);
            std::cout << "menu_return track=" << track_index << " fade=50\n";
            profile.store(engine);
        }
        engine.shutdown();
    };

    std::vector<rd::u8> saved_gst;
    run_session(false, saved_gst);
    run_session(true, saved_gst);
}

void check_profile_start(const char* path, const char* assets, int expected_cars, int car_steps) {
    rd::sdl::Backend backend;
    check(backend.open());
    rd::headless::FixedStepClock clock(28);
    rd::headless::PosixCaseInsensitiveVfs files(assets);
    rd::sdl::Profile profile(path);
    rd::EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.input = &backend;
    ctx.services.video = &backend;
    ctx.services.vfs = &files;
    rd::Engine engine(ctx);
    check(engine.init());
    profile.load(engine);
    ctx.intro.requested = false;

    auto step = [&] {
        check(backend.begin_frame() && engine.tick());
        clock.advance();
    };
    const auto push_key = [](SDL_Scancode scan, bool down) {
        SDL_Event key{};
        key.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        key.key.scancode = scan;
        key.key.down = down;
        check(SDL_PushEvent(&key));
    };
    auto tap = [&](SDL_Scancode scan) {
        for (bool down : {true, false}) {
            push_key(scan, down);
            step();
        }
    };
    tap(SDL_SCANCODE_RETURN); // language -> main (calls configure_cars())
    check(ctx.menu.course_count() == 7 && ctx.menu.available_cars == expected_cars);
    tap(SDL_SCANCODE_RETURN); // main -> race_mode
    tap(SDL_SCANCODE_RETURN); // Championship -> car select (17)
    check(ctx.menu.active_page == 17 && car_steps >= 0 && car_steps < ctx.menu.available_cars);
    for (int i = 0; i < car_steps; ++i) {
        tap(SDL_SCANCODE_RIGHT);
        for (int f = 0; f < 120 && ctx.menu.control_delay; ++f) step();
        check(!ctx.menu.control_delay);
    }
    tap(SDL_SCANCODE_RETURN); // start Mirror round 1
    auto& w = ctx.world;
    for (int i = 0; i < 2000 && !(ctx.game.in_race && w.timing.countdown < 0); ++i) step();
    check(ctx.game.in_race && w.timing.countdown < 0);
    check(w.settings.game_mode == 0 && w.settings.difficulty_tier == 3 && w.track.index == 5);
    check(int(w.players.front().car_model_id) == car_steps);
    std::cout << "profile_start_ok courses=" << ctx.menu.course_count()
              << " available_cars=" << ctx.menu.available_cars
              << " tier=" << w.settings.difficulty_tier
              << " track=" << w.track.index
              << " car=" << int(w.players.front().car_model_id) << '\n';
    engine.shutdown();
}

void test_browse_dialog() {
    rd::launcher::BrowseDialog dialog;
    dialog.open([](SDL_DialogFileCallback done, void* data) {
        SDL_SetError("no portal");
        done(data, nullptr, -1);
    });
    auto result = dialog.poll();
    check(result && result->error == "no portal" && !dialog.poll());
    SDL_ClearError();

    SDL_DialogFileCallback callback = nullptr;
    void* userdata = nullptr;
    auto defer = [&](SDL_DialogFileCallback done, void* data) {
        callback = done;
        userdata = data;
    };
    dialog.open(defer);
    check(!dialog.poll());
    dialog.open([](auto, void*) { check(false); }); // Only one outstanding dialog.
    const char* paths[] = {"/selected/assets", nullptr};
    callback(userdata, paths, 0);
    result = dialog.poll();
    check(result && result->selected_path == paths[0] && result->error.empty());

    {
        rd::launcher::BrowseDialog closing;
        closing.open(defer);
    }
    callback(userdata, paths, 0); // No launcher state remains when SDL completes.
}

SDL_VirtualJoystickDesc virtual_pad() {
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = 15;
    desc.axis_mask = (1u << SDL_GAMEPAD_AXIS_COUNT) - 1u;
    desc.button_mask = (1u << 15) - 1u;
    return desc;
}

void test_startup_gamepads() {
    int count = 0;
    auto* ids = SDL_GetJoysticks(&count);
    check(ids);
    SDL_free(ids);
    if (count != 0) return; // Requires both slots free for virtual devices.
    const auto desc = virtual_pad();
    for (const bool picker : {false, true}) {
        auto id = SDL_AttachVirtualJoystick(&desc);
        check(id && SDL_IsGamepad(id));
        if (picker) {
            auto* pad = SDL_OpenGamepad(id);
            check(pad);
            SDL_Event event;
            while (SDL_PollEvent(&event)) {}
            SDL_CloseGamepad(pad);
        }
        rd::sdl::Backend backend;
        check(backend.open() && backend.has_gamepad(0));
        backend.poll();
        check(backend.axes(0).present && !backend.axes(1).present);
        const auto second = SDL_AttachVirtualJoystick(&desc);
        check(second && second != id);
        backend.poll();
        check(backend.has_gamepad(1));
        check(SDL_DetachVirtualJoystick(id));
        backend.poll();
        check(!backend.axes(0).present && backend.has_gamepad(1));
        id = SDL_AttachVirtualJoystick(&desc);
        check(id);
        backend.poll();
        check(backend.has_gamepad(0) && backend.has_gamepad(1));
        check(SDL_DetachVirtualJoystick(id) && SDL_DetachVirtualJoystick(second));
        backend.poll();
        check(!backend.axes(0).present && !backend.axes(1).present);
    }
}

void test() {
    rd::sdl::Backend backend;
    check(backend.open());
    std::vector<rd::i16> sound(88200, 2000);
    backend.submit_pcm_s16(sound);
    check(backend.queued_audio_bytes() > 0);
    backend.discard_queued_audio();
    check(backend.queued_audio_bytes() == 0);
    // Ignore any physical controllers already present on this machine.
    SDL_FlushEvent(SDL_EVENT_JOYSTICK_ADDED);
    int connected = 0;
    auto* devices = SDL_GetJoysticks(&connected);
    check(devices);
    for (int i = 0; i < connected; ++i) {
        SDL_Event removed{};
        removed.type = SDL_EVENT_JOYSTICK_REMOVED;
        removed.jdevice.which = devices[i];
        check(SDL_PushEvent(&removed));
    }
    SDL_free(devices);
    SDL_Event event{};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.down = true;
    event.key.scancode = SDL_SCANCODE_UP;
    check(SDL_PushEvent(&event));
    event.key.repeat = true;
    check(SDL_PushEvent(&event));
    backend.poll();
    rd::hal::KeyEvent key;
    check(backend.is_key_held(200) && backend.pop_key_event(key) && key.pc_scancode == 200 && key.pressed);
    check(!backend.pop_key_event(key));
    event.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    check(SDL_PushEvent(&event));
    backend.poll();
    check(!backend.is_key_held(200) && backend.pop_key_event(key) && !key.pressed);

    auto refocus = [&] {
        check(!backend.begin_frame());
        event = {};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.down = true;
        event.key.scancode = SDL_SCANCODE_DOWN;
        check(SDL_PushEvent(&event));
        check(!backend.begin_frame() && !backend.is_key_held(208));
        check(!backend.pop_key_event(key));
        event = {};
        event.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
        check(SDL_PushEvent(&event));
        check(backend.begin_frame());
        backend.poll();
    };
    refocus();
    int count = 0;
    auto** windows = SDL_GetWindows(&count);
    check(windows && count == 1);
    auto* window = windows[0];
    SDL_free(windows);
    auto dialog = [&](std::initializer_list<SDL_Scancode> keys, std::string& address, bool retry) {
        for (auto key : keys) {
            SDL_Event choice{};
            choice.type = SDL_EVENT_KEY_DOWN;
            choice.key.scancode = key;
            choice.key.down = true;
            check(SDL_PushEvent(&choice));
        }
        const auto choice = backend.network_dialog(address, retry);
        auto* renderer = SDL_GetRenderer(window);
        SDL_RendererLogicalPresentation mode;
        check(SDL_GetRenderLogicalPresentation(renderer, nullptr, nullptr, &mode));
        check(mode == SDL_LOGICAL_PRESENTATION_DISABLED);
        float x, y;
        check(SDL_GetRenderScale(renderer, &x, &y) && x == 1 && y == 1);
        return choice;
    };
    using Setup = rd::hal::INetworkTransport::Setup;
    std::string address = "127.0.0.1:31990";
    event = {};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.scancode = SDL_SCANCODE_RETURN;
    event.key.down = true;
    check(SDL_PushEvent(&event));
    event.key.scancode = SDL_SCANCODE_A;
    check(SDL_PushEvent(&event));
    event.type = SDL_EVENT_KEY_UP;
    event.key.down = false;
    check(SDL_PushEvent(&event));
    backend.poll();
    check(backend.pop_key_event(key) && key.pc_scancode == 28 && key.pressed);
    backend.submit_pcm_s16(sound);
    check(dialog({SDL_SCANCODE_ESCAPE}, address, false) == Setup::cancelled);
    check(backend.queued_audio_bytes() == 0);
    check(!backend.is_key_held(28));
    check(backend.pop_key_event(key) && key.pc_scancode == 28 && !key.pressed);
    backend.submit_pcm_s16(sound);
    const auto queued = backend.queued_audio_bytes();
    for (int i = 0; i < 100 && backend.queued_audio_bytes() == queued; ++i) SDL_Delay(5);
    check(backend.queued_audio_bytes() < queued);
    check(dialog({SDL_SCANCODE_RIGHT, SDL_SCANCODE_1, SDL_SCANCODE_0, SDL_SCANCODE_PERIOD,
                  SDL_SCANCODE_0, SDL_SCANCODE_PERIOD, SDL_SCANCODE_0, SDL_SCANCODE_PERIOD,
                  SDL_SCANCODE_2, SDL_SCANCODE_TAB, SDL_SCANCODE_KP_7, SDL_SCANCODE_KP_8,
                  SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_9, SDL_SCANCODE_KP_ENTER},
                 address, false) == Setup::join);
    check(address == "10.0.0.2:79");
    check(dialog({SDL_SCANCODE_LEFT, SDL_SCANCODE_RETURN}, address, true) == Setup::host);
    check(!backend.pop_key_event(key));
    auto enter = [&](SDL_Scancode scan, bool down, bool repeat = false) {
        event = {};
        event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        event.key.scancode = scan;
        event.key.down = down;
        event.key.repeat = repeat;
        event.key.mod = down ? SDL_KMOD_LALT : SDL_KMOD_NONE;
        check(SDL_PushEvent(&event));
        backend.poll();
        check(!backend.pop_key_event(key));
    };
    auto fullscreen = [&] {
        check(SDL_SyncWindow(window));
        backend.poll();
        return (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
    };
    for (auto scan : {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER}) {
        bool previous = fullscreen();
        enter(scan, true);
        enter(scan, true, true);
        check(fullscreen() == previous);
        enter(scan, false);
        check(fullscreen() != previous);
        check(SDL_CursorVisible() == previous);
    }
    enter(SDL_SCANCODE_RETURN, true);
    event = {};
    event.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    check(SDL_PushEvent(&event));
    enter(SDL_SCANCODE_RETURN, false);
    check(!fullscreen());
    refocus();

    for (auto [scan, pc] : {std::pair{SDL_SCANCODE_KP_PLUS, 78}, std::pair{SDL_SCANCODE_KP_MINUS, 74},
                            std::pair{SDL_SCANCODE_EQUALS, 13}, std::pair{SDL_SCANCODE_MINUS, 12},
                            std::pair{SDL_SCANCODE_NUMLOCKCLEAR, 69}}) {
        for (bool down : {true, false}) {
            event = {};
            event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
            event.key.scancode = scan;
            event.key.down = down;
            check(SDL_PushEvent(&event));
            backend.poll();
            check(backend.pop_key_event(key) && key.pc_scancode == pc && key.pressed == down);
        }
    }

    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.naxes = 2;
    desc.nbuttons = 2;
    desc.type = SDL_JOYSTICK_TYPE_FLIGHT_STICK;
    auto id = SDL_AttachVirtualJoystick(&desc);
    check(id != 0);
    // The modal event loop also receives controller arrival and removal.
    check(dialog({SDL_SCANCODE_ESCAPE}, address, false) == Setup::cancelled);
    check(backend.axes(0).present);
    check(SDL_DetachVirtualJoystick(id));
    id = SDL_AttachVirtualJoystick(&desc);
    check(id != 0);
    check(dialog({SDL_SCANCODE_RETURN}, address, true) == Setup::host);
    check(backend.axes(0).present && !backend.axes(1).present);
    auto* stick = SDL_OpenJoystick(id);
    check(stick);
    backend.poll();
    check(SDL_SetJoystickVirtualAxis(stick, 0, -32768));
    check(SDL_SetJoystickVirtualAxis(stick, 1, 32767));
    check(SDL_SetJoystickVirtualButton(stick, 1, true));
    SDL_UpdateJoysticks();
    backend.poll();
    auto a = backend.axes(0);
    check(a.steer == -1 && a.throttle == 0 && a.brake == 1 && a.buttons == 2);
    rd::EngineContext ctx;
    ctx.services.input = &backend;
    rd::Engine engine(ctx);
    check(engine.init());
    auto move = [&](int y, bool confirm) {
        check(SDL_SetJoystickVirtualAxis(stick, 0, 0));
        check(SDL_SetJoystickVirtualAxis(stick, 1, y));
        check(SDL_SetJoystickVirtualButton(stick, 0, confirm));
        check(SDL_SetJoystickVirtualButton(stick, 1, false));
        SDL_UpdateJoysticks();
        check(engine.tick());
    };
    move(0, true);
    check(ctx.menu.active_page == 24);
    ctx.menu.values[12][2] = 1;
    move(0, true);
    move(0, true);
    check(ctx.menu.active_page == 23 && !ctx.input.key(28).held);
    move(32767, false);
    move(32767, false);
    move(-32768, false);
    check(ctx.menu.selected_item == 1);
    move(0, false);
    move(-32768, false);
    check(ctx.menu.selected_item == 0);
    SDL_CloseJoystick(stick);
    check(SDL_DetachVirtualJoystick(id));
    backend.poll();
    check(!backend.axes(0).present && !backend.axes(0).buttons && !backend.axes(0).steer);

    // Modern SDL3 Gamepad default mapping: triggers, D-Pad, axial-filtered Left Stick Y,
    // Start/Back shortcuts, and context-aware confirmation / results advance hints.
    const auto gdesc = virtual_pad();
    auto gid = SDL_AttachVirtualJoystick(&gdesc);
    check(gid != 0 && SDL_IsGamepad(gid));
    auto* vpad = SDL_OpenJoystick(gid);
    check(vpad);
    // Virtual joystick trigger axes map [-32768..32767] -> SDL_Gamepad trigger [0..32767].
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768));
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.has_gamepad(0) && backend.axes(0).present);

    // Stick deadzone, full lock, and axial dominance on Left Stick Y.
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_LEFTX, 3000));
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_LEFTY, 0));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.axes(0).steer == 0.f);
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_LEFTX, 30000));
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_LEFTY, 10000));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.axes(0).steer > 0.8f && backend.axes(0).throttle == 0.f && backend.axes(0).brake == 0.f);
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_LEFTX, 0));
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_LEFTY, -32768));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.axes(0).throttle > 0.99f && backend.axes(0).brake == 0.f);
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_LEFTY, 0));

    // Analog triggers (with 8% deadzone) and D-Pad overrides.
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -31000));
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -31000));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.axes(0).throttle == 0.f && backend.axes(0).brake == 0.f);
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767));
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 32767));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.axes(0).throttle == 1.f && backend.axes(0).brake == 1.f);
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768));
    check(SDL_SetJoystickVirtualAxis(vpad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768));

    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_DPAD_LEFT, true));
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_DPAD_UP, true));
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, true));
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true));
    SDL_UpdateJoysticks();
    backend.poll();
    a = backend.axes(0);
    check(a.steer == -1.f && a.throttle == 1.f && a.brake == 0.f && a.buttons == 3u);
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_DPAD_LEFT, false));
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_DPAD_UP, false));
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, false));
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, false));
    SDL_UpdateJoysticks();
    backend.poll();

    // Drain any stray events before checking Start/Back and UI hints.
    while (backend.pop_key_event(key)) {}

    // Start -> Escape (1), Back -> Tab (15).
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_START, true));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.pop_key_event(key) && key.pc_scancode == 1 && key.pressed && backend.is_key_held(1));
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_START, false));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.pop_key_event(key) && key.pc_scancode == 1 && !key.pressed && !backend.is_key_held(1));

    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_BACK, true));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.pop_key_event(key) && key.pc_scancode == 15 && key.pressed);
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_BACK, false));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.pop_key_event(key) && key.pc_scancode == 15 && !key.pressed);

    // Results advance: A -> Enter (28).
    backend.set_gamepad_ui_hints({true, false, 21});
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_SOUTH, true));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.pop_key_event(key) && key.pc_scancode == 28 && key.pressed);
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_SOUTH, false));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.pop_key_event(key) && key.pc_scancode == 28 && !key.pressed);

    // Confirmation prompt: A -> localized Yes (31 = S), B -> N (49), axes().buttons suppressed,
    // and releasing A after clearing confirm_prompt still releases scancode 31.
    backend.set_gamepad_ui_hints({false, true, 31});
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_SOUTH, true));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.axes(0).buttons == 0u);
    check(backend.pop_key_event(key) && key.pc_scancode == 31 && key.pressed);
    backend.set_gamepad_ui_hints({});
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_SOUTH, false));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.pop_key_event(key) && key.pc_scancode == 31 && !key.pressed && !backend.is_key_held(31));

    backend.set_gamepad_ui_hints({false, true, 21});
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_EAST, true));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.pop_key_event(key) && key.pc_scancode == 49 && key.pressed);
    check(SDL_SetJoystickVirtualButton(vpad, SDL_GAMEPAD_BUTTON_EAST, false));
    SDL_UpdateJoysticks();
    backend.poll();
    check(backend.pop_key_event(key) && key.pc_scancode == 49 && !key.pressed);
    backend.set_gamepad_ui_hints({});

    SDL_CloseJoystick(vpad);
    check(SDL_DetachVirtualJoystick(gid));
    SDL_UpdateJoysticks();
    backend.poll();
    check(!backend.has_gamepad(0) && !backend.axes(0).present);

    rd::hal::Palette256 palette{};
    palette[1] = {235, 73, 64};
    for (auto [w, h] : {std::pair{320u, 200u}, std::pair{640u, 480u}, std::pair{800u, 600u}}) {
        std::vector<rd::u8> pixels((w + 8) * h, 1);
        const rd::hal::FrameView frame{w, h, w + 8, pixels, &palette};
        bool rejected = false;
        try {
            backend.present(frame);
        } catch (const std::runtime_error&) {
            rejected = true;
        }
        check(rejected);
        check(backend.set_mode(w, h));
        backend.present(frame);
        check(!backend.set_mode(0, h));
        check(!backend.set_mode(w, 0));
        check(!backend.set_mode(~0u, h));
        backend.present(frame);
    }
}
} // namespace

int main(int argc, char** argv) {
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (argc == 2 && std::string_view(argv[1]) == "--no-device") {
        check(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD));
        {
            rd::sdl::Backend backend;
            check(backend.open() && !backend.audio_available());
            check(backend.set_mode(320, 200));
            rd::EngineContext ctx;
            ctx.services.video = &backend;
            ctx.services.audio_device_failed = true;
            rd::Engine engine(ctx);
            check(engine.init() && engine.tick() && ctx.mixer.disabled());
            backend.fill_audio(engine);
            backend.discard_queued_audio();
            check(backend.queued_audio_bytes() == 0);
            engine.shutdown();
        }
        SDL_Quit();
        return 0;
    }
    check(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD));
    if (argc == 5 && std::string_view(argv[1]) == "--trial-profile") {
        trial(argv[2], std::stod(argv[3]), std::stoi(argv[4]) != 0);
    } else if ((argc == 6 || argc == 8) && std::string_view(argv[1]) == "--pursue-exit") {
        const std::string_view answer(argv[4]);
        check(answer == "y" || answer == "n");
        pursue_exit(argv[2], argv[3], answer == "y", std::stoul(argv[5]), argc == 8 ? argv[6] : nullptr,
                    argc == 8 ? std::stoul(argv[7]) : 274112);
    } else if (argc >= 6 && argc <= 8 && std::string_view(argv[1]) == "--live-trial") {
        const std::string_view route(argv[5]);
        check(argc == 8 ? route == "retry-saved" : route == "drive" || route == "drive-saved" || route == "reload");
        live_race(argv[2], argv[3], argv[4], route, 0, nullptr, argc >= 7 ? argv[6] : nullptr,
                  argc == 8 ? argv[7] : nullptr);
    } else if (argc == 4 && std::string_view(argv[1]) == "--live-single-race") {
        live_race(argv[2], argv[3], nullptr, "single");
    } else if (argc == 4 && std::string_view(argv[1]) == "--live-single-race-retry") {
        live_single_race_retry(argv[2], argv[3]);
    } else if (argc == 6 && std::string_view(argv[1]) == "--live-time-trial-course") {
        live_time_trial_course(argv[2], argv[3], std::stoi(argv[4]), std::stoi(argv[5]));
    } else if (argc == 6 && std::string_view(argv[1]) == "--check-profile-start") {
        check_profile_start(argv[2], argv[3], std::stoi(argv[4]), std::stoi(argv[5]));
    } else if (argc >= 4 && argc <= 6 && std::string_view(argv[1]) == "--live-championship") {
        live_race(argv[2], argv[3], nullptr, "championship", argc >= 5 ? std::stoi(argv[4]) : 0,
                  argc == 6 ? argv[5] : nullptr);
    } else {
        test_browse_dialog();
        test_startup_gamepads();
        test();
    }
    SDL_Quit();
}
