#include "sdl_backend.hpp"
#include <source_location>
#include <stdexcept>

namespace {
void check(bool ok, std::source_location where = std::source_location::current()) {
    if (!ok) throw std::runtime_error(std::to_string(where.line()) + " " + SDL_GetError());
}

void test() {
    rd::sdl::Backend backend;
    check(backend.open());
    // Ignore any physical controllers already present on this machine.
    SDL_FlushEvent(SDL_EVENT_JOYSTICK_ADDED);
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

    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.naxes = 2;
    desc.nbuttons = 2;
    desc.type = SDL_JOYSTICK_TYPE_FLIGHT_STICK;
    auto id = SDL_AttachVirtualJoystick(&desc);
    check(id != 0);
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
    SDL_CloseJoystick(stick);
    check(SDL_DetachVirtualJoystick(id));
    backend.poll();
    check(!backend.axes(0).buttons && !backend.axes(0).steer);

    rd::hal::Palette256 palette{};
    palette[1] = {235, 73, 64};
    for (auto [w, h] : {std::pair{320u, 200u}, std::pair{640u, 480u}}) {
        std::vector<rd::u8> pixels((w + 8) * h, 1);
        backend.present({w, h, w + 8, pixels, &palette});
    }
}
} // namespace

int main() {
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    check(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD));
    test();
    SDL_Quit();
}
