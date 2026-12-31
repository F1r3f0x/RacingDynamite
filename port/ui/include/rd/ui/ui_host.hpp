#ifndef RD_UI_HOST_HPP
#define RD_UI_HOST_HPP

#include <SDL3/SDL.h>

#include <rd/core/hal/vfs.hpp>
#include <rd/core/types.hpp>
#include <rd/ui/clay_context.hpp>
#include <rd/ui/clay_gl_renderer.hpp>
#include <rd/ui/focus_manager.hpp>
#include <rd/ui/gl_api.hpp>
#include <rd/ui/gl_frame_blitter.hpp>
#include <rd/ui/gl_indexed_pipeline.hpp>
#include <rd/ui/hd_menu_backdrop.hpp>
#include <rd/ui/ignition_menu_renderer.hpp>
#include <rd/ui/menu_assets.hpp>
#include <rd/ui/menu_band_compositor.hpp>
#include <rd/ui/menu_sfx_player.hpp>
#include <rd/ui/ui_font_atlas.hpp>

#include <functional>
#include <string>
#include <vector>

namespace rd::ui {

struct UiHostConfig {
    std::string title = "Racing Dynamite";
    i32 width = 1280;
    i32 height = 720;
    bool resizable = true;
    bool fullscreen = false;
    bool vsync = true;
    bool hidden = false;
};

class UiHost {
  public:
    UiHost() = default;
    ~UiHost();

    UiHost(const UiHost&) = delete;
    UiHost& operator=(const UiHost&) = delete;

    bool open(const UiHostConfig& cfg, std::string* error = nullptr);
    void close();

    bool load_menu_assets(hal::IFileSystem& files, std::string* error = nullptr);
    void unload_menu_assets();

    void set_title(const char* title);
    void set_fullscreen(bool fullscreen);
    bool is_fullscreen() const noexcept;
    void set_vsync(bool enabled);
    void set_text_input_active(bool active);
    bool is_text_input_active() const noexcept { return text_input_active_; }
    void resync_after_external_loop();

    // Poll SDL events into UiInputFrame. If raw_filter returns true, UiHost skips default
    // handling for that SDL_Event.
    void poll_input(UiInputFrame& out, f32 dt_seconds,
                    const std::function<bool(const SDL_Event&)>& raw_filter = nullptr);

    void begin_ui_frame(const UiInputFrame& input);
    void render_menu_frame(Clay_RenderCommandArray cmds,
                           BackdropAspect aspect = BackdropAspect::cover,
                           f32 wave_progress = 0.0f,
                           bool wave_reveal = true);
    void swap_buffers();

    bool is_open() const noexcept { return window_ != nullptr && gl_ctx_ != nullptr; }
    SDL_Window* window() const noexcept { return window_; }
    SDL_GLContext gl_context() const noexcept { return gl_ctx_; }

    i32 window_width() const noexcept { return win_w_; }
    i32 window_height() const noexcept { return win_h_; }
    i32 framebuffer_width() const noexcept { return fb_w_; }
    i32 framebuffer_height() const noexcept { return fb_h_; }
    f32 dpi_scale_x() const noexcept {
        return win_w_ > 0 ? static_cast<f32>(fb_w_) / static_cast<f32>(win_w_) : 1.0f;
    }
    f32 dpi_scale_y() const noexcept {
        return win_h_ > 0 ? static_cast<f32>(fb_h_) / static_cast<f32>(win_h_) : 1.0f;
    }
    bool gamepad_connected() const noexcept { return !pads_.empty(); }

    const GlApi& gl() const noexcept { return gl_; }
    GlIndexedPipeline& pipeline() noexcept { return pipeline_; }
    GlFrameBlitter& blitter() noexcept { return blitter_; }
    MenuAssetBundle& assets() noexcept { return assets_; }
    const MenuAssetBundle& assets() const noexcept { return assets_; }
    HdMenuBackdrop& backdrop() noexcept { return backdrop_; }
    MenuBandCompositor& band_compositor() noexcept { return band_compositor_; }
    UiFontAtlas& font_atlas() noexcept { return font_atlas_; }
    ClayContext& clay() noexcept { return clay_; }
    ClayGlRenderer& clay_renderer() noexcept { return clay_renderer_; }
    IgnitionMenuRenderer& menu_renderer() noexcept { return menu_renderer_; }
    MenuSfxPlayer& menu_sfx() noexcept { return menu_sfx_; }

  private:
    void refresh_sizes();
    void open_initial_gamepads();
    void close_gamepads();
    void update_stick_input(f32 dt_seconds, std::vector<UiNavAction>& out_actions);

    SDL_Window* window_ = nullptr;
    SDL_GLContext gl_ctx_ = nullptr;
    std::vector<SDL_Gamepad*> pads_;
    bool text_input_active_ = false;
    bool mouse_down_ = false;
    f32 mouse_x_ = -1.0f;
    f32 mouse_y_ = -1.0f;
    i32 win_w_ = 0;
    i32 win_h_ = 0;
    i32 fb_w_ = 0;
    i32 fb_h_ = 0;

    GlApi gl_{};
    GlIndexedPipeline pipeline_;
    GlFrameBlitter blitter_;
    MenuAssetBundle assets_;
    HdMenuBackdrop backdrop_;
    MenuBandCompositor band_compositor_;
    UiFontAtlas font_atlas_;
    ClayContext clay_;
    ClayGlRenderer clay_renderer_;
    IgnitionMenuRenderer menu_renderer_;
    MenuSfxPlayer menu_sfx_;
    StickRepeater stick_;
};

} // namespace rd::ui

#endif // RD_UI_HOST_HPP
