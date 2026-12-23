#include "main_menu.hpp"

#include <SDL3/SDL.h>

#include <array>
#include <cstring>
#include <vector>

namespace rd::app {
namespace {

constexpr int kLogicalW = 640;
constexpr int kLogicalH = 480;

struct ButtonRect {
    float x, y, w, h;
    bool contains(float px, float py) const noexcept {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

} // namespace

MainMenuChoice run_main_menu() {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Racing Dynamite", 960, 720, SDL_WINDOW_RESIZABLE,
                                     &window, &renderer)) {
        return MainMenuChoice::exit;
    }
    SDL_SetRenderLogicalPresentation(renderer, kLogicalW, kLogicalH,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);

    std::vector<SDL_Gamepad*> pads;
    {
        int count = 0;
        SDL_JoystickID* ids = SDL_GetGamepads(&count);
        if (ids) {
            for (int i = 0; i < count; ++i) {
                if (auto* gp = SDL_OpenGamepad(ids[i])) pads.push_back(gp);
            }
            SDL_free(ids);
        }
    }

    static constexpr std::array<const char*, 3> kLabels = {
        "Play Original",
        "Play Enhanced",
        "Exit",
    };
    static constexpr std::array<ButtonRect, 3> kButtons = {{
        {170.f, 200.f, 300.f, 46.f},
        {170.f, 260.f, 300.f, 46.f},
        {170.f, 320.f, 300.f, 46.f},
    }};

    int selected = 0;
    int stick_dir = 0;
    MainMenuChoice choice = MainMenuChoice::exit;
    bool running = true;

    auto move_sel = [&](int delta) {
        selected = (selected + delta + 3) % 3;
    };
    auto confirm = [&] {
        if (selected == 0) choice = MainMenuChoice::play_original;
        else if (selected == 1) choice = MainMenuChoice::play_enhanced;
        else choice = MainMenuChoice::exit;
        running = false;
    };

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                choice = MainMenuChoice::exit;
                running = false;
                break;
            }
            if (e.type == SDL_EVENT_GAMEPAD_ADDED) {
                if (auto* gp = SDL_OpenGamepad(e.gdevice.which)) pads.push_back(gp);
            } else if (e.type == SDL_EVENT_GAMEPAD_REMOVED) {
                for (auto it = pads.begin(); it != pads.end(); ++it) {
                    if (SDL_GetGamepadID(*it) == e.gdevice.which) {
                        SDL_CloseGamepad(*it);
                        pads.erase(it);
                        break;
                    }
                }
            } else if (e.type == SDL_EVENT_KEY_DOWN) {
                const auto sc = e.key.scancode;
                if (sc == SDL_SCANCODE_F4 && (e.key.mod & SDL_KMOD_ALT)) {
                    choice = MainMenuChoice::exit;
                    running = false;
                } else if (sc == SDL_SCANCODE_ESCAPE) {
                    choice = MainMenuChoice::exit;
                    running = false;
                } else if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_W) {
                    move_sel(-1);
                } else if (sc == SDL_SCANCODE_DOWN || sc == SDL_SCANCODE_S) {
                    move_sel(1);
                } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER ||
                           sc == SDL_SCANCODE_SPACE) {
                    confirm();
                }
            } else if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                const auto btn = e.gbutton.button;
                if (btn == SDL_GAMEPAD_BUTTON_DPAD_UP) move_sel(-1);
                else if (btn == SDL_GAMEPAD_BUTTON_DPAD_DOWN) move_sel(1);
                else if (btn == SDL_GAMEPAD_BUTTON_SOUTH || btn == SDL_GAMEPAD_BUTTON_START) confirm();
                else if (btn == SDL_GAMEPAD_BUTTON_EAST) {
                    choice = MainMenuChoice::exit;
                    running = false;
                }
            } else if (e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION &&
                       e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) {
                const int dir = e.gaxis.value < -16000 ? -1 : (e.gaxis.value > 16000 ? 1 : 0);
                if (dir != 0 && dir != stick_dir) move_sel(dir);
                stick_dir = dir;
            } else if (e.type == SDL_EVENT_MOUSE_MOTION) {
                SDL_ConvertEventToRenderCoordinates(renderer, &e);
                for (std::size_t i = 0; i < kButtons.size(); ++i) {
                    if (kButtons[i].contains(e.motion.x, e.motion.y)) {
                        selected = static_cast<int>(i);
                        break;
                    }
                }
            } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                       e.button.button == SDL_BUTTON_LEFT) {
                SDL_ConvertEventToRenderCoordinates(renderer, &e);
                for (std::size_t i = 0; i < kButtons.size(); ++i) {
                    if (kButtons[i].contains(e.button.x, e.button.y)) {
                        selected = static_cast<int>(i);
                        confirm();
                        break;
                    }
                }
            }
        }

        auto set_color = [&](Uint8 r, Uint8 g, Uint8 b) {
            SDL_SetRenderDrawColor(renderer, r, g, b, 255);
        };
        auto fill = [&](float x, float y, float w, float h) {
            SDL_FRect r{x, y, w, h};
            SDL_RenderFillRect(renderer, &r);
        };

        set_color(12, 14, 21);
        SDL_RenderClear(renderer);

        set_color(28, 32, 42);
        fill(110, 80, 420, 326);
        set_color(190, 38, 38);
        fill(110, 80, 420, 6);

        set_color(255, 208, 42);
        SDL_RenderDebugText(renderer, 224, 126, "RACING DYNAMITE");
        set_color(170, 178, 194);
        SDL_RenderDebugText(renderer, 236, 152, "Select Edition");

        for (std::size_t i = 0; i < kButtons.size(); ++i) {
            const auto& b = kButtons[i];
            const bool is_sel = (static_cast<int>(i) == selected);
            if (is_sel) set_color(168, 34, 34);
            else set_color(48, 54, 68);
            fill(b.x, b.y, b.w, b.h);
            if (is_sel) {
                set_color(255, 208, 42);
                fill(b.x, b.y, 5, b.h);
            }
            set_color(246, 248, 250);
            const std::size_t len = std::strlen(kLabels[i]);
            const float tx = b.x + (b.w - static_cast<float>(len) * 8.f) * 0.5f;
            SDL_RenderDebugText(renderer, tx, b.y + (b.h - 8.f) * 0.5f, kLabels[i]);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    for (auto* gp : pads) SDL_CloseGamepad(gp);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    return choice;
}

} // namespace rd::app
