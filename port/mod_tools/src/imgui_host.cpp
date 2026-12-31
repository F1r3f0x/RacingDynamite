#include <rd/mod_tools/imgui_host.hpp>

#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl3.h>

#include <cstring>
#include <system_error>

namespace rd::mod_tools {
namespace {

void apply_ignition_imgui_theme() {
    ImGui::StyleColorsDark();
    ImGuiStyle& st = ImGui::GetStyle();
    st.WindowRounding = 4.0f;
    st.FrameRounding = 3.0f;
    st.TabRounding = 3.0f;
    st.GrabRounding = 3.0f;
    st.WindowBorderSize = 1.0f;
    st.FrameBorderSize = 1.0f;

    ImVec4* c = st.Colors;
    c[ImGuiCol_WindowBg] = ImVec4(0.08f, 0.10f, 0.14f, 0.98f);
    c[ImGuiCol_ChildBg] = ImVec4(0.06f, 0.08f, 0.12f, 0.95f);
    c[ImGuiCol_PopupBg] = ImVec4(0.09f, 0.11f, 0.16f, 0.98f);
    c[ImGuiCol_Border] = ImVec4(0.24f, 0.30f, 0.42f, 0.65f);
    c[ImGuiCol_FrameBg] = ImVec4(0.13f, 0.17f, 0.24f, 1.00f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.25f, 0.35f, 1.00f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.26f, 0.32f, 0.45f, 1.00f);
    c[ImGuiCol_TitleBg] = ImVec4(0.07f, 0.09f, 0.13f, 1.00f);
    c[ImGuiCol_TitleBgActive] = ImVec4(0.14f, 0.18f, 0.27f, 1.00f);
    c[ImGuiCol_MenuBarBg] = ImVec4(0.10f, 0.13f, 0.19f, 1.00f);
    c[ImGuiCol_Button] = ImVec4(0.18f, 0.24f, 0.36f, 1.00f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.68f, 0.20f, 0.18f, 1.00f);
    c[ImGuiCol_ButtonActive] = ImVec4(0.84f, 0.26f, 0.20f, 1.00f);
    c[ImGuiCol_Header] = ImVec4(0.20f, 0.27f, 0.40f, 0.85f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.70f, 0.24f, 0.18f, 0.90f);
    c[ImGuiCol_HeaderActive] = ImVec4(0.82f, 0.30f, 0.20f, 1.00f);
    c[ImGuiCol_Tab] = ImVec4(0.12f, 0.16f, 0.24f, 1.00f);
    c[ImGuiCol_TabHovered] = ImVec4(0.70f, 0.24f, 0.18f, 0.90f);
    c[ImGuiCol_TabSelected] = ImVec4(0.76f, 0.28f, 0.18f, 1.00f);
    c[ImGuiCol_CheckMark] = ImVec4(0.98f, 0.80f, 0.24f, 1.00f);
    c[ImGuiCol_SliderGrab] = ImVec4(0.94f, 0.72f, 0.20f, 1.00f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(1.00f, 0.82f, 0.32f, 1.00f);
}

} // namespace

ImGuiHost::~ImGuiHost() {
    close();
}

bool ImGuiHost::init_imgui_context(const std::filesystem::path& ini_path, std::string* error) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    if (!ini_path.empty()) {
        std::error_code ec;
        if (ini_path.has_parent_path()) {
            std::filesystem::create_directories(ini_path.parent_path(), ec);
        }
        ini_path_str_ = ini_path.string();
        io.IniFilename = ini_path_str_.c_str();
    } else {
        ini_path_str_.clear();
        io.IniFilename = nullptr;
    }

    apply_ignition_imgui_theme();

    if (!ImGui_ImplSDL3_InitForOpenGL(window_, gl_ctx_)) {
        if (error) *error = "ImGui_ImplSDL3_InitForOpenGL failed";
        ImGui::DestroyContext();
        return false;
    }
    if (!ImGui_ImplOpenGL3_Init("#version 330 core")) {
        if (error) *error = "ImGui_ImplOpenGL3_Init failed";
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
        return false;
    }

    imgui_ready_ = true;
    return true;
}

void ImGuiHost::restore_gl_state() const noexcept {
    if (!gl_.Disable || !gl_.BindVertexArray || !gl_.BindTexture || !gl_.ActiveTexture ||
        !gl_.BindFramebuffer) {
        return;
    }
    gl_.Disable(GL_SCISSOR_TEST);
    gl_.Disable(GL_DEPTH_TEST);
    gl_.Disable(GL_BLEND);
    gl_.ActiveTexture(GL_TEXTURE0);
    gl_.BindTexture(GL_TEXTURE_2D, 0);
    if (gl_.UseProgram) gl_.UseProgram(0);
    if (gl_.BindBuffer) gl_.BindBuffer(GL_ARRAY_BUFFER, 0);
    if (gl_.PixelStorei) gl_.PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl_.BindVertexArray(0);
    gl_.BindFramebuffer(GL_FRAMEBUFFER, 0);
}

bool ImGuiHost::open(const ImGuiHostConfig& cfg, std::string* error) {
    close();

    if (!SDL_WasInit(SDL_INIT_VIDEO)) {
        if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
            if (error) *error = std::string("SDL_InitSubSystem(VIDEO) failed: ") + SDL_GetError();
            return false;
        }
        sdl_video_owned_ = true;
    }

    const char* driver = SDL_GetCurrentVideoDriver();
    if (driver && std::strcmp(driver, "dummy") == 0) {
        if (error) *error = "SDL_VIDEO_DRIVER=dummy has no OpenGL 3.3 context";
        close();
        return false;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (cfg.hidden) flags |= SDL_WINDOW_HIDDEN;

    window_ = SDL_CreateWindow(cfg.title.c_str(), cfg.width, cfg.height, flags);
    if (!window_) {
        if (error) *error = std::string("SDL_CreateWindow failed: ") + SDL_GetError();
        close();
        return false;
    }
    owns_window_ = true;

    gl_ctx_ = SDL_GL_CreateContext(window_);
    if (!gl_ctx_) {
        if (error) *error = std::string("SDL_GL_CreateContext failed: ") + SDL_GetError();
        close();
        return false;
    }

    SDL_GL_MakeCurrent(window_, gl_ctx_);
    SDL_GL_SetSwapInterval(cfg.vsync ? 1 : 0);

    if (!rd::ui::load_gl_api(gl_, error)) {
        close();
        return false;
    }

    if (!init_imgui_context(cfg.ini_path, error)) {
        close();
        return false;
    }
    return true;
}

bool ImGuiHost::attach(SDL_Window* window, SDL_GLContext gl_ctx, const rd::ui::GlApi& gl,
                       const std::filesystem::path& ini_path, std::string* error) {
    close();
    if (!window || !gl_ctx) {
        if (error) *error = "ImGuiHost::attach requires a valid SDL window and GL context";
        return false;
    }
    window_ = window;
    gl_ctx_ = gl_ctx;
    gl_ = gl;
    owns_window_ = false;
    sdl_video_owned_ = false;

    if (!SDL_GL_MakeCurrent(window_, gl_ctx_)) {
        if (error) *error = std::string("SDL_GL_MakeCurrent failed: ") + SDL_GetError();
        window_ = nullptr;
        gl_ctx_ = nullptr;
        return false;
    }

    auto save_hint = [](const char* name, std::optional<std::string>& dst) {
        if (const char* v = SDL_GetHint(name)) dst = std::string(v);
        else dst.reset();
    };
    save_hint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, saved_hint_clickthrough_);
    save_hint(SDL_HINT_MOUSE_AUTO_CAPTURE, saved_hint_auto_capture_);
    save_hint("SDL_BORDERLESS_WINDOWED_STYLE", saved_hint_borderless_);

    if (!init_imgui_context(ini_path, error)) {
        window_ = nullptr;
        gl_ctx_ = nullptr;
        saved_hint_clickthrough_.reset();
        saved_hint_auto_capture_.reset();
        saved_hint_borderless_.reset();
        return false;
    }
    return true;
}

void ImGuiHost::detach() {
    if (imgui_ready_) {
        if (window_ && gl_ctx_) SDL_GL_MakeCurrent(window_, gl_ctx_);
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
        imgui_ready_ = false;
    }
    if (window_) {
        SDL_StopTextInput(window_);
        SDL_SetWindowRelativeMouseMode(window_, false);
        SDL_CaptureMouse(false);
        if (SDL_Cursor* def = SDL_GetDefaultCursor()) {
            SDL_SetCursor(def);
        }
        SDL_ShowCursor();
    }
    auto restore_hint = [](const char* name, std::optional<std::string>& saved) {
        if (saved.has_value()) SDL_SetHint(name, saved->c_str());
        else SDL_ResetHint(name);
        saved.reset();
    };
    restore_hint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, saved_hint_clickthrough_);
    restore_hint(SDL_HINT_MOUSE_AUTO_CAPTURE, saved_hint_auto_capture_);
    restore_hint("SDL_BORDERLESS_WINDOWED_STYLE", saved_hint_borderless_);
    if (window_ && gl_ctx_) {
        SDL_GL_MakeCurrent(window_, gl_ctx_);
        restore_gl_state();
    }
    window_ = nullptr;
    gl_ctx_ = nullptr;
    owns_window_ = false;
    sdl_video_owned_ = false;
    ini_path_str_.clear();
}

void ImGuiHost::close() {
    if (!owns_window_) {
        detach();
        return;
    }
    if (imgui_ready_) {
        if (window_ && gl_ctx_) SDL_GL_MakeCurrent(window_, gl_ctx_);
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
        imgui_ready_ = false;
    }
    if (window_ && gl_ctx_) {
        SDL_GL_MakeCurrent(window_, gl_ctx_);
        restore_gl_state();
    }
    if (gl_ctx_) {
        SDL_GL_DestroyContext(gl_ctx_);
        gl_ctx_ = nullptr;
    }
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
    if (sdl_video_owned_) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        sdl_video_owned_ = false;
    }
    owns_window_ = false;
    ini_path_str_.clear();
}

void ImGuiHost::framebuffer_size(int& out_w, int& out_h) const noexcept {
    out_w = 0;
    out_h = 0;
    if (window_) SDL_GetWindowSizeInPixels(window_, &out_w, &out_h);
}

bool ImGuiHost::process_event(const SDL_Event& e) const noexcept {
    if (!imgui_ready_) return false;
    return ImGui_ImplSDL3_ProcessEvent(&e);
}

bool ImGuiHost::want_capture_mouse() const noexcept {
    if (!imgui_ready_) return false;
    return ImGui::GetIO().WantCaptureMouse;
}

bool ImGuiHost::want_capture_keyboard() const noexcept {
    if (!imgui_ready_) return false;
    return ImGui::GetIO().WantCaptureKeyboard;
}

void ImGuiHost::begin_frame() {
    if (!is_open()) return;
    SDL_GL_MakeCurrent(window_, gl_ctx_);
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    dockspace_id_ = ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());
}

void ImGuiHost::end_frame() {
    if (!is_open()) return;
    ImGui::Render();

    int fb_w = 0, fb_h = 0;
    framebuffer_size(fb_w, fb_h);
    gl_.BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl_.Disable(GL_SCISSOR_TEST);
    gl_.Disable(GL_DEPTH_TEST);
    gl_.Viewport(0, 0, fb_w, fb_h);
    gl_.ClearColor(0.06f, 0.08f, 0.11f, 1.0f);
    gl_.Clear(GL_COLOR_BUFFER_BIT);

    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    // Restore strict GL state hygiene after ImGui pass
    restore_gl_state();

    SDL_GL_SwapWindow(window_);
}

} // namespace rd::mod_tools
