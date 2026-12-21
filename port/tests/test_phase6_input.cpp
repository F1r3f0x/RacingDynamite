#include "headless_backend.hpp"
#include <iostream>
#include <limits>
#include <rd/core/engine.hpp>
#include <stdexcept>

namespace {
using namespace rd;
using namespace rd::headless;
#define CHECK(expr)                                                                                        \
    do {                                                                                                   \
        if (!(expr)) throw std::runtime_error(#expr);                                                      \
    } while (false)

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
} // namespace
int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--ticks") {
        replay();
        return 0;
    }
    keyboard();
    joystick();
    std::cout << "Input tests passed\n";
}
