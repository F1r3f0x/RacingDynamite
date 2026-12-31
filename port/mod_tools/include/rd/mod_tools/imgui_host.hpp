#ifndef RD_MOD_TOOLS_IMGUI_HOST_HPP
#define RD_MOD_TOOLS_IMGUI_HOST_HPP

#include <rd/core/types.hpp>
#include <rd/ui/gl_api.hpp>

#include <SDL3/SDL.h>

#include <filesystem>
#include <optional>
#include <string>

namespace rd::mod_tools {

struct ImGuiHostConfig {
    std::string title = "Racing Dynamite — Mod Tools";
    int width = 1440;
    int height = 900;
    bool hidden = false;
    bool vsync = true;
    std::filesystem::path ini_path;
};

class ImGuiHost {
  public:
    ImGuiHost() = default;
    ~ImGuiHost();

    ImGuiHost(const ImGuiHost&) = delete;
    ImGuiHost& operator=(const ImGuiHost&) = delete;

    bool open(const ImGuiHostConfig& cfg, std::string* error = nullptr);
    bool attach(SDL_Window* window, SDL_GLContext gl_ctx, const rd::ui::GlApi& gl,
                const std::filesystem::path& ini_path = {}, std::string* error = nullptr);
    void detach();
    void close();

    bool is_open() const noexcept { return window_ != nullptr && gl_ctx_ != nullptr && imgui_ready_; }
    bool owns_window() const noexcept { return owns_window_; }
    SDL_Window* window() const noexcept { return window_; }
    SDL_GLContext gl_context() const noexcept { return gl_ctx_; }
    const rd::ui::GlApi& gl() const noexcept { return gl_; }

    void framebuffer_size(int& out_w, int& out_h) const noexcept;
    bool process_event(const SDL_Event& e) const noexcept;
    bool want_capture_mouse() const noexcept;
    bool want_capture_keyboard() const noexcept;
    unsigned int dockspace_id() const noexcept { return dockspace_id_; }

    void begin_frame();
    void end_frame();

  private:
    bool init_imgui_context(const std::filesystem::path& ini_path, std::string* error);
    void restore_gl_state() const noexcept;

    SDL_Window* window_ = nullptr;
    SDL_GLContext gl_ctx_ = nullptr;
    rd::ui::GlApi gl_{};
    bool owns_window_ = false;
    bool sdl_video_owned_ = false;
    bool imgui_ready_ = false;
    unsigned int dockspace_id_ = 0;
    std::string ini_path_str_;
    std::optional<std::string> saved_hint_clickthrough_;
    std::optional<std::string> saved_hint_auto_capture_;
    std::optional<std::string> saved_hint_borderless_;
};

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_IMGUI_HOST_HPP
