#ifndef RD_MOD_TOOLS_TRACK_EDITOR_SESSION_HPP
#define RD_MOD_TOOLS_TRACK_EDITOR_SESSION_HPP

#include <rd/core/types.hpp>
#include <rd/ui/gl_api.hpp>

#include <SDL3/SDL.h>

#include <filesystem>

namespace rd::mod_tools {

enum class EditorExitAction {
    return_to_main_menu,
    quit_app,
};

struct TrackEditorSessionOptions {
    std::filesystem::path assets_dir;
    std::filesystem::path profile_dir;
    i32 initial_track = 0;
    unsigned tick_limit = 0;
    bool vsync = true;
    bool allow_return_to_menu = true;

    // Optional existing UiHost window/context to attach ImGui to (non-owning).
    SDL_Window* existing_window = nullptr;
    SDL_GLContext existing_gl_ctx = nullptr;
    const rd::ui::GlApi* existing_gl_api = nullptr;
};

EditorExitAction run_track_editor_session(const TrackEditorSessionOptions& opts);

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_TRACK_EDITOR_SESSION_HPP
