#include "../core/src/race/race_display.h"
#include <rd/core/hal/game_time.h>
#include "../core/src/race/race_joystick.h"
#include "headless_backend.hpp"
#include <algorithm>
#include <bit>
#include <iostream>
#include <limits>
#include <rd/core/engine.hpp>
#include <rd/core/gfx/menu_widgets.h>
#include <rd/core/input/menu_reset.h>
#include <stdexcept>

namespace {
using namespace rd;
using namespace rd::headless;
#define CHECK(expr)                                                                                        \
    do {                                                                                                   \
        if (!(expr)) throw std::runtime_error(#expr);                                                      \
    } while (false)

void captures() {
    FixedStepClock clock(16);
    HeadlessInputSource input;
    PosixCaseInsensitiveVfs files("build/port-assets/data");
    EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.input = &input;
    ctx.services.vfs = &files;
    Engine engine(ctx);
    CHECK(engine.init());
    auto tick = [&] {
        CHECK(engine.tick());
        clock.advance();
    };
    for (int i = 0; i < 430; ++i) {
        if (i < 8) input.push_key({28, i % 2 == 0});
        tick();
    }
    CHECK(ctx.game.in_race);
    int captures = 0;
    engine.on_screenshot = [&](std::span<const u8> bytes) {
        ++captures;
        const auto& pixels = ctx.primary_surface.pixels;
        CHECK(bytes.size() == 786 + pixels.size());
        CHECK(std::equal(pixels.begin(), pixels.end(), bytes.begin() + 786));
        std::cout.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    };
    for (int i = 0; i < 3; ++i) {
        if (i == 1) {
            input.push_key({25, true});
            tick();
            input.push_key({25, false});
            tick();
            CHECK(ctx.platform.race_paused);
        }
        ctx.primary_surface.palette = {}; // Screenshots still use the COL.
        input.push_key({88, true});
        if (i < 2) input.push_key({78, true});
        tick();
        input.push_key({88, false});
        input.push_key({78, false});
        tick();
        tick();
        CHECK(captures == i + 1);
    }
}

void live_driving() {
    FixedStepClock clock(16);
    HeadlessInputSource source;
    PosixCaseInsensitiveVfs files("build/port-assets/data");
    EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.vfs = &files;
    ctx.services.input = &source;
    Engine game(ctx);
    CHECK(game.init());
    auto& w = ctx.world;
    for (int tick = 0; tick < 480; ++tick) {
        if (tick < 8) source.push_key({28, tick % 2 == 0});
        source.set_axes(0, {tick >= 447 ? .5f : 0.f, 1, 0, tick >= 460 ? 2u : 0u});
        CHECK(game.tick());
        if (ctx.game.race_load_stage == 2) w.players.at(0).input_device = 1;
        clock.advance();
    }
    CHECK(w.physics.at(0).speed > 10);
    CHECK(w.physics.at(0).smoothed_steering > 0);
    CHECK(w.racers.at(0).rear_view);
    // A centered joystick resets steering on the first physics update.
    // Keyboard release would leave a decaying residual here.
    source.set_axes(0, {0, 1, 0, 2u});
    const auto prior = w.timing.updates;
    for (int tick = 0; tick < 10 && w.timing.updates == prior; ++tick) {
        CHECK(game.tick());
        clock.advance();
    }
    CHECK(w.timing.updates != prior);
    CHECK(w.physics.at(0).smoothed_steering == 0);
    w.players[0].input_device = 2;
    w.players[0].gearbox_or_status = 0;
    w.racers[0].gear = 2;
    for (int tick = 0; tick < 12; ++tick) {
        CHECK(game.tick());
        clock.advance();
    }
    CHECK(w.racers[0].gear == 1);
}

void keyboard_crushed_steering() {
    RaceWorldState w;
    auto& r = w.racers.emplace_back();
    auto& p = w.physics.emplace_back();
    auto& player = w.players.emplace_back();
    w.ai_stats.emplace_back();
    r.gear = 1;
    r.grip = 1.0;
    r.speed_metric = 10.0;
    player.controller_kind = 0;
    player.input_device = 0;
    player.gearbox_or_status = 1;
    player.key_bindings = {203, 205, 200, 208, 30, 44, 57, 29};

    HeadlessInputSource source;
    input::InputState keys;
    u32 now = 1;
    auto set_keys = [&](bool left, bool right, bool up = false, bool down = false) {
        source.push_key({203, left});
        source.push_key({205, right});
        source.push_key({30, up});
        source.push_key({44, down});
        keys.poll(source, now += 16);
    };
    auto step = [&] {
        p.smoothed_steering = 0.0;
        r.wheel_angle = 0.0;
        w.apply_controls(0, {}, keys, nullptr);
    };

    // Normal uncrushed keyboard steering
    r.crushed_ticks = 0;
    set_keys(true, false);
    step();
    CHECK(w.ai_stats[0].controls.steering == -100 && p.smoothed_steering < 0.0);
    set_keys(false, true);
    step();
    CHECK(w.ai_stats[0].controls.steering == 100 && p.smoothed_steering > 0.0);
    set_keys(true, true);
    step();
    CHECK(w.ai_stats[0].controls.steering == 100);
    set_keys(false, false);
    step();
    CHECK(w.ai_stats[0].controls.steering == 0);

    // Flattened (crushed_ticks > 0) keyboard steering must invert left/right
    for (int ticks : {1, 199}) {
        r.crushed_ticks = ticks;
        set_keys(true, false);
        step();
        CHECK(w.ai_stats[0].controls.steering == 100 && p.smoothed_steering > 0.0);
        set_keys(false, true);
        step();
        CHECK(w.ai_stats[0].controls.steering == -100 && p.smoothed_steering < 0.0);
        set_keys(true, true);
        step();
        CHECK(w.ai_stats[0].controls.steering == -100);
        set_keys(false, false);
        step();
        CHECK(w.ai_stats[0].controls.steering == 0);
    }

    // Recovery back to normal
    r.crushed_ticks = 0;
    set_keys(true, false);
    step();
    CHECK(w.ai_stats[0].controls.steering == -100);
    set_keys(false, true);
    step();
    CHECK(w.ai_stats[0].controls.steering == 100);

    // Mirror mode (difficulty_tier == 3 swaps key_bindings[0] and [1] at race start)
    w.settings.difficulty_tier = 3;
    std::swap(player.key_bindings[0], player.key_bindings[1]);
    r.crushed_ticks = 0;
    set_keys(true, false);
    step();
    CHECK(w.ai_stats[0].controls.steering == 100);
    set_keys(false, true);
    step();
    CHECK(w.ai_stats[0].controls.steering == -100);
    r.crushed_ticks = 10;
    set_keys(true, false);
    step();
    CHECK(w.ai_stats[0].controls.steering == -100);
    set_keys(false, true);
    step();
    CHECK(w.ai_stats[0].controls.steering == 100);

    // Joystick device with manual gearbox still honors keyboard gear bindings
    player.input_device = 1;
    player.gearbox_or_status = 0;
    r.gear = 1;
    r.shift_latch = 0;
    r.crushed_ticks = 0;
    set_keys(false, false, true, false);
    w.apply_controls(0, {}, keys, nullptr);
    CHECK(r.gear == 2);
    w.apply_controls(0, {}, keys, nullptr);
    CHECK(r.gear == 2); // Latched while held
    set_keys(false, false, false, false);
    w.apply_controls(0, {}, keys, nullptr);
    CHECK(r.shift_latch == 0);
    set_keys(false, false, false, true);
    w.apply_controls(0, {}, keys, nullptr);
    CHECK(r.gear == 1);
}

void driving() {
    int first, second, i, x, y, buttons, flags;
    while (std::cin >> first >> second >> i >> x >> y >> buttons >> flags) {
        RaceWorldState w;
        w.players.resize(2);
        w.racers.resize(2);
        w.settings.game_splitscreen = first && second ? 1 : i;
        w.settings.difficulty_tier = flags & 1 ? 3 : 0;
        w.players[0].input_device = first;
        w.players[1].input_device = second;
        w.players[i].auto_accelerate = !!(flags & 2);
        auto& r = w.racers[i];
        r.gear = 1;
        r.race_time_snapshot = flags & 4 ? .25 : .125;
        r.crushed_ticks = !!(flags & 8);
        r.previous_action = r.rear_view = flags & 16;
        HeadlessInputSource source;
        input::InputState state;
        for (int j : {0, 1}) {
            const auto axis = j ? -y : y;
            source.set_axes(j, {(j ? -x : x) / 100.f, std::max(0, -axis) / 100.f,
                                std::max(0, axis) / 100.f, u32(buttons ^ (3 * j))});
        }
        state.poll(source, 1);
        auto c = w.joystick_controls(i, state);
        std::cout << c.throttle << ' ' << c.brake << ' ' << c.steering << ' ' << c.action << ' '
                  << r.rear_view << ' ' << r.gear << '\n';
    }
}

void keyboard_calls() {
    RdKeyboard keys{};
    std::fill_n(keys.characters, 64, 255);
    keys.delay = 400;
    keys.interval = 50;
    keys.on_key = [](int down, int scan) { std::cout << down << ' ' << scan << ' '; };
    keys.on_poll = [] { std::cout << -2 << ' '; };
    int op, scan, value;
    while (std::cin >> op >> scan >> value) {
        auto index = u8(scan);
        if (op == 0) {
            keys.held[index] = keys.pressed[index] = keys.repeat[index] = u8(value);
            std::cout << rd_keyboard_held(&keys, scan) << ' ';
            for (int i = 0; i < 2; ++i) {
                std::cout << rd_keyboard_press(&keys, scan) << ' ';
                std::cout << rd_keyboard_repeat(&keys, scan) << ' ';
            }
            keys.pressed[index] = u8(value);
            for (int i = 0; i < 2; ++i)
                std::cout << int(rd_menu_consume_flag(keys.pressed, index)) << ' ';
            keys.held[index] = 0;
        } else if (op == 1) {
            RdKeyRecord record{u32(scan), u32(value)};
            rd_keyboard_tick(&keys, keys.epoch + 16, &record, 1);
            std::cout << int(keys.cursor) << ' ';
        } else if (op == 2) {
            rd_keyboard_reset_callbacks(&keys);
            std::cout << bool(keys.on_key) << ' ' << bool(keys.on_poll) << ' ';
        } else {
            std::string code;
            std::cin >> code;
            std::cout << rd_keyboard_match(&keys, code.data()) << ' ' << code << ' ';
            for (auto ch : keys.characters) std::cout << int(ch) << ' ';
        }
        std::cout << -1 << '\n';
    }
}

void replay() {
    HeadlessInputSource source;
    input::InputState state;
    u32 delay, interval, now, count;
    CHECK(std::cin >> delay >> interval);
    state.set_repeat(delay, interval);
    while (std::cin >> now >> count) {
        for (u32 i = 0; i < count; ++i) {
            u32 scan, pressed;
            CHECK(std::cin >> scan >> pressed);
            source.push_key({static_cast<u8>(scan), pressed != 0});
        }
        state.poll(source, now);
        for (u32 i = 0; i < 256; ++i) {
            auto scan = static_cast<u8>(i);
            const auto& key = state.key(scan);
            std::cout << key.held << ' ' << state.consume_press(scan) << ' ' << state.consume_repeat(scan)
                      << ' ' << key.elapsed << ' ';
        }
        for (u8 ch : state.history())
            std::cout << unsigned(ch) << ' ';
        std::cout << '\n';
    }
}

void menu_codes() {
    HeadlessInputSource source;
    input::InputState state;
    MenuState menu;
    u32 now = 0;
    auto press = [&](u8 scan) {
        for (bool pressed : {true, false}) {
            source.push_key({scan, pressed});
            state.poll(source, ++now);
            menu.process_controls(state);
            if (pressed && scan != 28) {
                int flags = 0;
                for (int i = 0; i < 7; ++i) flags |= int(menu.codes[i]) << i;
                std::cout << flags << ' ' << menu.course_count() << ' ' << menu.available_cars;
                for (int i = 0; i < menu.available_cars; ++i) std::cout << ' ' << menu.car_map[i];
                for (auto sound : menu.sound_events) std::cout << ' ' << int(sound.slot) << ' ' << sound.volume;
                std::cout << '\n';
            }
        }
    };
    press(28);
    int scan;
    while (std::cin >> scan) press(u8(scan));
    CHECK(menu.available_cars == 11 && menu.course_count() == 7);
    menu.values[17][0] = 10;
    CHECK(menu.apply_settings().player_car_ids[0] == 10);
    MenuState fresh;
    CHECK(fresh.load_settings(menu.export_settings()));
    CHECK(fresh.course_count() == 5 && fresh.apply_settings().menu_setting_player_count == 0);
    CHECK(fresh.available_cars == 7);
    // Turning a code off leaves the override until the menu is rebuilt.
    menu.reset_navigation();
    menu.process_controls(state);
    CHECK(menu.available_cars == 7 && menu.course_count() == 5);
    CHECK(menu.values[17][0] == 6);
}

void preview_history() {
    MenuState menu;
    input::InputState state;
    HeadlessInputSource source;
    u32 now = 0;
    auto tap = [&](u8 scan) {
        for (bool pressed : {true, false}) {
            source.push_key({scan, pressed});
            state.poll(source, ++now);
            menu.process_controls(state, 2.25);
        }
        CHECK(menu.preview_state.saved_current_page == u32(menu.active_page));
        CHECK(menu.preview_state.saved_selection == u32(menu.selected_item));
        CHECK(menu.preview_state.saved_depth == u32(menu.depth));
    };
    tap(28);
    tap(208);
    tap(208);
    tap(28);
    CHECK(menu.active_page == 22 && menu.preview_state.saved_previous_page == 23);
    for (int i = 0; i < 3; ++i) tap(208);
    tap(28);
    CHECK(menu.active_page == 12 && menu.preview_state.saved_selection_history[2] == 3);
    tap(28);
    CHECK(menu.preview_state.saved_editor_mode == 1);
    tap(1);
    CHECK(menu.preview_state.saved_editor_mode == 0);
    // Mutate the per-page default while the player is in the child page.
    menu.selections[22] = 0;
    tap(1);
    CHECK(menu.active_page == 22 && menu.selected_item == 3);
    CHECK(menu.preview_state.saved_previous_page == 12);
    CHECK(menu.preview_state.saved_page_history[3] == 12);
    tap(1);
    CHECK(menu.active_page == 23 && menu.selected_item == 2);
    // Enter single race with a stale course selection from a higher tier.
    menu.selections[15] = 6;
    for (auto key : {200, 200, 28, 208, 28, 28}) tap(key);
    CHECK(menu.active_page == 15 && menu.selected_item == 6 && menu.course_count() == 5);
    tap(28);
    CHECK(menu.active_page == 15 && !menu.pending_callback && menu.depth == 4);
    tap(200);
    CHECK(menu.selected_item == 4);
    tap(28);
    CHECK(menu.pending_callback == 2);
}

void keyboard() {
    EngineContext ctx;
    FixedStepClock clock;
    HeadlessInputSource source;
    ctx.services.clock = &clock;
    ctx.services.input = &source;
    Engine engine(ctx);
    clock.set_ms(0xfffffff0);
    CHECK(engine.init());
    // Exercise raw edges without the menu consuming them.
    ctx.game.in_race = 1;
    auto& state = ctx.input;
    state.set_repeat(10, 7);
    for (int i = 0; i < 31; ++i)
        source.push_key({2, true});
    source.push_key({30, true});
    source.push_key({48, true});
    CHECK(engine.tick());
    CHECK(!state.key(48).held && state.consume_press(30) && state.consume_repeat(30));
    CHECK(!state.consume_press(30) && !state.consume_repeat(30));
    clock.advance();
    source.push_key({30, true});
    CHECK(engine.tick());
    CHECK(source.is_key_held(48) && state.key(48).held && state.match_code("ab"));
    CHECK(!state.match_code("AB") && !state.consume_press(30) && !state.consume_repeat(30));
    clock.set_ms(0x100000001);
    CHECK(engine.tick() && state.consume_repeat(30) && state.key(30).elapsed == 10);
    source.push_key({30, false});
    source.push_key({15, true});
    source.push_key({15, false});
    CHECK(engine.tick() && !state.key(30).held && !state.consume_press(15) && !state.consume_repeat(15));
    source.push_key({32, true});
    CHECK(engine.tick() && state.history()[3] == 'D' && state.history()[35] == 'D');
    source.request_quit();
    CHECK(!engine.tick());
    engine.shutdown();
    CHECK(!state.key(48).held);
}

void joystick() {
    HeadlessInputSource source;
    input::InputState state;
    source.set_axes(0, {-.5f, .75f, .25f, 1});
    source.set_axes(1, {2.f, 0, 1, 2});
    state.poll(source, 0);
    auto a = state.controls({1, 3}, 0);
    CHECK(a.steer == -29 && a.throttle == 50 && !a.brake);
    auto b = state.controls({1, 3}, 1, true, true);
    CHECK(b.steer == -100 && !b.throttle && b.brake == 100);
    CHECK(state.controls({0, 3}, 1).throttle == 100);
    CHECK(state.controls({1, 2}, 1, true, true, true).steer == -29);
    CHECK(state.controls({1, 2}, 1, true).throttle == 100);
    CHECK(state.shift_manual(0) == 1 && state.shift_manual(1) == 1);
    source.set_axes(0, {std::numeric_limits<float>::quiet_NaN(), -1, 2, 0});
    state.poll(source, 1);
    CHECK(state.shift_manual(1) == 1 && state.joystick(0).x == 0 && state.joystick(0).y == 100);
    source.set_axes(0, {0, 0, 0, 2});
    state.poll(source, 2);
    CHECK(state.shift_manual(2) == 1 && state.shift_manual(1) == 1);
    CHECK(state.joystick(2).buttons == 0 && state.controls({1, 1}, 2).steer == 0);
}
void locked_menu_rows() {
    HeadlessInputSource source;
    input::InputState state;
    MenuState menu;
    u32 now = 0;
    auto tap = [&](u8 scan) {
        for (bool pressed : {true, false}) {
            source.push_key({scan, pressed});
            state.poll(source, ++now);
            menu.process_controls(state, 0);
        }
    };
    menu.locked_graphics_mask = 0x0Fu;
    menu.locked_rows_mask[20] = 1u << 0; // Splitscreen
    menu.locked_rows_mask[22] = 1u << 4; // Player 2 Options
    CHECK(menu.locked_rows(10) == 0x0Fu);
    CHECK(menu.locked_rows(20) == (1u << 0));
    CHECK(menu.locked_rows(22) == (1u << 4));

    tap(28); // Language (24) -> Main (23)
    CHECK(menu.active_page == 23);

    // Multiplayer (20): Splitscreen (row 0) auto-skips to Network (row 1) and stays locked.
    tap(208); // Down -> Multi Player
    tap(28);  // Enter -> page 20
    CHECK(menu.active_page == 20 && menu.selected_item == 1);
    tap(200); // Up
    CHECK(menu.active_page == 20 && menu.selected_item == 1);
    tap(208); // Down
    CHECK(menu.active_page == 20 && menu.selected_item == 1);
    // Forced selection on locked row 0 must refuse activation.
    menu.selected_item = 0;
    menu.selections[20] = 0;
    tap(28);
    CHECK(menu.active_page == 20);
    tap(1); // Back -> Main (23)
    CHECK(menu.active_page == 23);

    // Options (22): Player 2 Options (row 4) skips cleanly on entry and navigation.
    menu.selections[22] = 4; // Simulate profile saved on Player 2 Options
    tap(208); // Down -> Options
    tap(28);  // Enter -> page 22
    CHECK(menu.active_page == 22 && menu.selected_item == 0);
    tap(208); // 1 (GFX)
    tap(208); // 2 (Sound)
    tap(208); // 3 (Player 1)
    CHECK(menu.selected_item == 3);
    tap(208); // Skip 4 (Player 2) -> 5 (Restore)
    CHECK(menu.selected_item == 5);
    tap(200); // Up skips 4 -> 3 (Player 1)
    CHECK(menu.selected_item == 3);
    menu.selected_item = 4;
    menu.selections[22] = 4;
    tap(28); // Refuses to open page 13
    CHECK(menu.active_page == 22);
    // Entering Graphics (10) still respects locked_graphics_mask.
    menu.selected_item = 1;
    menu.selections[22] = 1;
    tap(28);
    CHECK(menu.active_page == 10 && menu.selected_item == 4);
}
void session_routes() {
    struct SetupTransport final : hal::INetworkTransport {
        Setup result = Setup::cancelled;
        int calls = 0;
        void close_session() override { calls = calls * 10 + 1; }
        Setup setup_session() override { calls = calls * 10 + 2; return result; }
        void poll_players() override { calls = calls * 10 + 3; }
        bool active() const noexcept override { return result != Setup::cancelled; }
        bool send(u32, std::span<const u8>) override { return false; }
        std::size_t receive(u32&, std::span<u8>) override { return 0; }
    };
    using Setup = hal::INetworkTransport::Setup;
    for (auto mode : {Setup::cancelled, Setup::host, Setup::join}) {
        SetupTransport service;
        service.result = mode;
        HeadlessInputSource source;
        input::InputState state;
        MenuState menu;
        u32 now = 0;
        for (u8 scan : {28, 208, 28, 208, 28}) {
            for (bool pressed : {true, false}) {
                source.push_key({scan, pressed});
                const bool setup = now == 8;
                if (setup) source.push_key({30, true});
                state.poll(source, ++now);
                if (setup) CHECK(state.key(30).held);
                menu.process_controls(state, 0, &service);
                if (setup) {
                    CHECK(!state.key(30).held && !state.key(28).held);
                    CHECK(!state.consume_press(30) && !state.consume_repeat(30));
                    for (auto ch : state.history()) CHECK(ch == 255);
                }
            }
        }
        CHECK(menu.session.host == -1 && menu.session.pending == 0);
        if (mode == Setup::cancelled) {
            CHECK(menu.active_page == 20 && menu.selected_item == 1 && service.calls == 12);
        } else {
            CHECK(menu.active_page == (mode == Setup::host ? 18 : 17));
            CHECK(menu.selections[19] == (mode == Setup::host ? 0 : 1));
            CHECK(service.calls == 123);
        }
    }
}

void menu_session() {
    int event, mode, selected, peer;
    struct Service {
        int mode;
        int calls;
    };
    const RdSessionOps ops{
        [](void* p) { static_cast<Service*>(p)->calls = 1; },
        [](void* p) {
            auto& s = *static_cast<Service*>(p);
            s.calls = 10 * s.calls + 2;
            return s.mode;
        },
        [](void* p) {
            auto& s = *static_cast<Service*>(p);
            s.calls = 10 * s.calls + 3;
        },
    };
    while (std::cin >> event >> mode >> selected >> peer) {
        RdMenuSession state{};
        for (int i = 0; i < 23; ++i) state.active[i] = 100 + i;
        state.ticks = 87;
        state.retry = 45;
        state.host = 3;
        state.selected = selected;
        state.stage = 8;
        state.mode = 4;
        Service service{mode, 0};
        std::cout << rd_preview_peer(&state, peer) << ' ';
        int back = rd_menu_session(&state, u8(event), &ops, &service);
        std::cout << back << ' ' << service.calls << ' ' << state.mode << ' ' << state.stage << ' '
                  << state.pending << ' ' << state.ticks << ' ' << state.retry << ' ' << state.host
                  << ' ' << state.selected;
        for (auto slot : state.active) std::cout << ' ' << slot;
        std::cout << '\n';
    }
}

void notices() {
    RdMenuNotices queue{};
    CHECK(!rd_menu_notify(&queue, std::string(256, 'a').c_str(), 1));
    int length;
    double time;
    while (std::cin >> length >> time) {
        if (length >= 0) {
            std::string text;
            if (length) std::cin >> text;
            CHECK(text.size() == std::size_t(length));
            CHECK(rd_menu_notify(&queue, text.c_str(), time));
        } else {
            rd_menu_notices(&queue, time, 17, [](void*, const char* text, int font, int x, int y) {
                std::cout << font << ',' << x << ',' << y << ',' << text << ';';
            }, nullptr);
        }
        std::cout.put('\n');
        std::cout.write(reinterpret_cast<const char*>(queue.timeout), sizeof(queue.timeout));
        std::cout.write(reinterpret_cast<const char*>(queue.text), sizeof(queue.text));
    }
}

void notice_frame() {
    FixedStepClock clock(16);
    PosixCaseInsensitiveVfs files("build/port-assets/data");
    EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.vfs = &files;
    Engine engine(ctx);
    CHECK(engine.init());
    CHECK(engine.tick());
    auto before = ctx.primary_surface.pixels;
    CHECK(rd_menu_notify(&ctx.menu.notices, "READY", .01));
    clock.advance();
    CHECK(engine.tick());
    CHECK(ctx.menu.notices.timeout[0] == 0);
    const auto& after = ctx.primary_surface.pixels;
    CHECK(!std::equal(after.begin(), after.begin() + 16 * 320, before.begin()));
    CHECK(std::equal(after.begin() + 16 * 320, after.end(), before.begin() + 16 * 320));
    clock.advance();
    CHECK(engine.tick());
    CHECK(ctx.primary_surface.pixels == before);
    engine.shutdown();
}
} // namespace
#include "menu_lobby.hpp"
#include "roster.hpp"
#include "race_packets.hpp"
#include <rd/core/hal/remote_motion.h>
int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--remote") {
        RdRemoteMotion m{};
        while (std::cin >> m.x >> m.z >> m.vx >> m.vz >> m.y >> m.ground >> m.airborne >> m.impact >> m.received) {
            rd_remote_motion(&m);
            std::cout.write(reinterpret_cast<const char*>(&m.x), sizeof(m.x));
            std::cout.write(reinterpret_cast<const char*>(&m.z), sizeof(m.z));
            std::cout.write(reinterpret_cast<const char*>(&m.airborne), sizeof(m.airborne));
            std::cout.write(reinterpret_cast<const char*>(&m.impact), sizeof(m.impact));
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--packets") {
        packet_replay();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--roster") {
        transport_tests();
        roster_replay();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--ready") {
        ready_replay();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--lobby") {
        paired_lobby();
        for (bool sockets : {false, true})
            for (bool quit_results : {false, true})
                lobby_engines(sockets, quit_results);
        lobby_replay();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--session") {
        session_routes();
        menu_session();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--notices") {
        notice_frame();
        notices();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--menu-apply") {
        MenuState::SettingsImage image;
        std::array<i32, 25> choices;
        std::array<i32, 11> cars;
        int lobby;
        while (std::cin >> lobby) {
            for (auto& choice : choices) CHECK(std::cin >> choice);
            for (auto& car : cars) CHECK(std::cin >> car);
            CHECK(std::cin.get() == '\n');
            CHECK(std::cin.read(reinterpret_cast<char*>(image.data()), image.size()));
            rd_menu_apply(image.data(), choices.data(), cars.data(), lobby);
            std::cout.write(reinterpret_cast<const char*>(image.data()), image.size());
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--menu-reset") {
        std::array<uint8_t, 1431> image{};
        char event;
        while (std::cin.get(event)) {
            if (!std::cin.read(reinterpret_cast<char*>(image.data()), image.size())) return 1;
            auto defaults = image;
            rd_menu_defaults(defaults.data());
            std::array<uint8_t, 7> order{};
            auto restore = rd_menu_restore(image.data(), static_cast<uint8_t>(event));
            auto reset = rd_menu_reset_ghosts(order.data(), static_cast<uint8_t>(event));
            std::cout.write(reinterpret_cast<const char*>(defaults.data()), defaults.size());
            std::cout.write(reinterpret_cast<const char*>(image.data()), image.size());
            std::cout.put(restore).put(reset);
            if (reset)
                for (auto slot : order) std::cout << "GHOSTS\\" << rd_ghost_filename(slot) << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--captures") {
        captures();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--confirmation") {
        RdConfirmation s{};
        static_assert(sizeof(s) == 16 * sizeof(i32));
        u8 keys[256]{};
        while (std::cin.read(reinterpret_cast<char*>(&s), sizeof s)) {
            if (!std::cin.read(reinterpret_cast<char*>(keys), sizeof keys)) return 1;
            rd_confirmation(&s, keys);
            std::cout.write(reinterpret_cast<const char*>(&s), sizeof s);
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--host-ticks") {
        int quit, restart;
        double delta;
        while (std::cin >> quit >> restart >> delta) {
            const int action = rd_host_ticks(&quit, &restart, delta);
            std::cout << quit << ' ' << restart << ' ' << action << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--display-keys") {
        int mode, size, last, mask;
        double finish;
        while (std::cin >> mode >> size >> last >> mask >> finish) {
            RdDisplayKeys state{mode, size, size, last, 0, 0, 0, 0, 0, 0};
            u8 held[256]{};
            for (int key : {88, 78, 74, 13, 12}) {
                held[key] = mask & 1;
                mask >>= 1;
            }
            rd_display_keys(&state, held, finish);
            std::cout << state.resolution << ' ' << state.size << ' ' << state.shadow << ' '
                      << (state.saw ? state.last : 0) << ' ' << state.capture << ' ' << state.resolution_changes << ' '
                      << state.viewport_changes << ' ' << state.selections << ' ' << state.rebuilds << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--results-keys") {
        int first, second, mask;
        RdResultsKeys state{};
        while (std::cin >> state.page >> state.offer >> state.selection >> state.mode >> state.split >>
               state.credits >> state.retry_ticks >> state.limit >> state.prompt >> state.camera >>
               state.last >> state.count >> first >> second >> mask) {
            state.request = state.cleared = state.revealed = state.width = state.active = state.settle = state.saw = 0;
            u8 keys[256]{};
            for (int key : {28, 156, 200, 208}) {
                keys[key] = mask & 1;
                mask >>= 1;
            }
            if (keys[28] || keys[156]) {
                state.saw = 1;
                if (state.last != 28) {
                    state.last = 28;
                    rd_results_enter(&state, first, second);
                }
            }
            rd_results_choose(&state, keys);
            std::cout << state.page << ' ' << state.selection << ' ' << state.credits << ' '
                      << state.retry_ticks << ' ' << state.limit << ' ' << state.request << ' ' << state.camera << ' '
                      << (state.saw ? state.last : 0) << ' ' << state.revealed << ' ' << state.width << ' '
                      << state.active << ' ' << state.settle << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--race-joystick") {
        RdRaceJoystick state{};
        static_assert(sizeof(state) == 24 * sizeof(i32));
        i32 count;
        while (std::cin.read(reinterpret_cast<char*>(&count), sizeof count)) {
            if (!std::cin.read(reinterpret_cast<char*>(&state), sizeof state)) return 1;
            rd_race_joystick(&state, [](void* p) { return *static_cast<i32*>(p); }, &count);
            std::cout.write(reinterpret_cast<const char*>(&state), sizeof state);
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--menu-joystick") {
        RdMenuJoystickLatches previous{};
        unsigned page;
        while (std::cin >> page) {
            RdMenuJoystick devices[2]{};
            for (auto& d : devices) {
                unsigned buttons;
                if (!(std::cin >> d.present >> d.enabled >> d.axes[0] >> d.axes[1] >> buttons)) return 1;
                d.buttons.bytes[0] = buttons & 1;
                d.buttons.bytes[1] = (buttons >> 1) & 1;
            }
            uint8_t presses[256]{};
            rd_menu_joysticks(devices, &previous, page, presses);
            std::cout.write(reinterpret_cast<const char*>(presses), sizeof presses);
            std::cout.write(reinterpret_cast<const char*>(&previous), sizeof previous);
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--routes") {
        std::array<i32, 16> history{};
        int depth;
        while (std::cin >> depth) {
            for (auto& n : history) CHECK(std::cin >> n);
            std::cout << rd_menu_route(depth, history.data()) << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--menu-motion") {
        i32 page;
        double delta;
        RdMenuMotion state{};
        while (std::cin >> page >> delta >> state.car >> state.track >> state.conflict >> state.single >> state.dual) {
            state.direction = 1;
            state.car_dirty = state.track_dirty = state.redraw = 0;
            rd_menu_motion_step(&state, page, delta);
            std::cout << state.redraw << ' ' << state.car_dirty << ' ' << state.track_dirty << ' '
                      << state.direction << ' ' << state.car << ' ' << state.single << ' ' << state.dual
                      << ' ' << state.track << ' ' << state.conflict << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--menu-actions") {
        i32 page, editing;
        std::array<u8, 8> bindings{};
        std::array<u8, 256> keys{};
        while (std::cin >> page >> editing) {
            for (auto& scan : bindings) {
                unsigned value;
                CHECK(std::cin >> value);
                scan = u8(value);
            }
            rd_menu_actions(keys.data(), page, editing, bindings.data());
            std::cout.write(reinterpret_cast<const char*>(keys.data()), keys.size());
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--navigation") {
        i32 page, selection, action, rows, enabled, value, minimum, maximum, first, second;
        while (std::cin >> page >> selection >> action >> rows >> enabled >> value >> minimum >> maximum
                        >> first >> second) {
            rd_menu_key_options(page, selection, action, &first, &second, &value);
            auto* field = page == 12 ? &first : page == 13 ? &second : &value;
            selection = rd_menu_adjust(action, selection, rows, enabled, field, minimum, maximum);
            std::cout << selection << ' ' << value << ' ' << first << ' ' << second << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--transition") {
        i32 callback, arg, delay;
        u64 a, b;
        while (std::cin >> callback >> arg >> delay >> a >> b) {
            double timers[] = {std::bit_cast<double>(a), std::bit_cast<double>(b)};
            int result = 0;
            if (callback) rd_menu_transition(&delay, timers, callback, static_cast<u8>(arg));
            else result = rd_set_view_distance(&delay, arg);
            std::cout << result << ' ' << delay << ' ' << std::bit_cast<u64>(timers[0]) << ' '
                      << std::bit_cast<u64>(timers[1]) << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--menu-clock") {
        i32 now;
        u64 bits;
        while (std::cin >> now >> bits) {
            double prior = std::bit_cast<double>(bits);
            const auto delta = rd_menu_delta(now, &prior);
            std::cout << std::bit_cast<u64>(delta) << ' ' << std::bit_cast<u64>(prior) << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--preview-save") {
        u32 page, prev, depth, selected, prior, mode;
        while (std::cin >> page >> prev >> depth >> selected >> prior >> mode) {
            i32 pages[16], selections[16];
            for (auto& v : pages) CHECK(std::cin >> v);
            for (auto& v : selections) CHECK(std::cin >> v);
            RdPreviewSnapshot result{};
            rd_preview_save(&result, pages, selections, page, prev, depth, selected, prior, u16(mode));
            for (auto v : result.saved_page_history) std::cout << v << ' ';
            for (auto v : result.saved_selection_history) std::cout << v << ' ';
            std::cout << result.saved_current_page << ' ' << result.saved_previous_page << ' '
                      << result.saved_depth << ' ' << result.saved_selection << ' '
                      << result.saved_previous_selection << ' ' << result.saved_editor_mode << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--bindings") {
        int driver, slot, scan, second;
        while (std::cin >> driver >> slot >> scan >> second) {
            MenuState menu;
            menu.active_page = 7 + driver;
            menu.selected_item = menu.selections[menu.active_page] = slot;
            menu.binding_key = true;
            input::InputState state;
            HeadlessInputSource source;
            source.push_key({u8(scan), true});
            if (second >= 0) source.push_key({u8(second), true});
            state.poll(source, 1);
            menu.process_controls(state);
            for (auto& keys : menu.saved_settings().key_bindings)
                for (auto key : keys) std::cout << int(key) << ' ';
            std::cout << menu.binding_key << ' ' << menu.motion.conflict << ' ' << menu.control_delay << ' '
                      << (second >= 0 && state.consume_menu_flag(u8(second))) << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--preview-clock") {
        i32 now, delay;
        u64 bits;
        while (std::cin >> now >> bits >> delay) {
            double prior = std::bit_cast<double>(bits);
            const auto delta = rd_preview_delta(now, &prior);
            RdPreviewSteps steps{0, 0.375};
            rd_preview_controls(delta, &delay, &steps, [](void* ptr) {
                const auto& current = *static_cast<RdPreviewSteps*>(ptr);
                std::cout << current.step_index << ' ' << std::bit_cast<u64>(current.fraction) << ' ';
            }, &steps);
            std::cout << std::bit_cast<u64>(delta) << ' ' << std::bit_cast<u64>(prior) << ' '
                      << delay << ' ' << steps.step_index << ' ' << std::bit_cast<u64>(steps.fraction) << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--code-limits") {
        for (unsigned mask = 0; mask < 128; ++mask) {
            std::array<u32, 7> flags{};
            for (unsigned i = 0; i < 7; ++i) flags[i] = (mask >> i) & 1;
            i32 cars[11] = {0, 2, 3, 4, 5, 7, 8};
            RdMenuLimits limits{1, 7, {6, 6}, 0, 0};
            rd_menu_codes(&limits, flags.data(), cars, nullptr,
                          [](void*, const char*) { return 0; },
                          [](void*, int, int) { CHECK(false); });
            std::cout << limits.limit << ' ' << limits.maximum[0] << ' ' << limits.maximum[1] << ' '
                      << limits.redraw << ' ' << limits.preview_dirty << ' ' << limits.count;
            for (int i = 0; i < limits.count; ++i) std::cout << ' ' << cars[i];
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--unlock-menu") {
        int tier, bonus, a, b;
        while (std::cin >> tier >> bonus >> a >> b) {
            MenuState menu;
            auto profile = menu.saved_settings();
            profile.menu_setting_player_count = tier;
            profile.menu_setting_player_mode = bonus;
            profile.player_selected_car = {a, b};
            CHECK(menu.load_settings(formats::save_btz_settings(profile)));
            menu.reset_navigation();
            input::InputState input;
            menu.process_controls(input);
            CHECK(menu.active_page == 23);
            std::cout << menu.course_count() << ' ' << menu.values[17][0] << ' ' << menu.values[16][0]
                      << ' ' << menu.available_cars;
            for (int i = 0; i < menu.available_cars; ++i) std::cout << ' ' << menu.car_map[i];
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--codes") {
        menu_codes();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--race") {
        live_driving();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--driving") {
        driving();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--keyboard-calls") {
        keyboard_calls();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--ticks") {
        replay();
        return 0;
    }
    preview_history();
    keyboard();
    joystick();
    keyboard_crushed_steering();
    locked_menu_rows();
    std::cout << "Input tests passed\n";
}
