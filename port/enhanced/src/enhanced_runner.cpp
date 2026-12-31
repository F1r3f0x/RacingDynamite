#include <rd/enhanced/enhanced_runner.hpp>

#include "enhanced_sdl_input.hpp"
#include "headless_backend.hpp"
#include "profile.hpp"
#include "tcp_transport.hpp"

#include <rd/assets/asset_registry.hpp>
#include <rd/assets/intro_clip_source.hpp>
#include <rd/assets/tfx_patch.hpp>
#include <rd/core/championship.h>
#include <rd/core/engine.hpp>
#include <rd/enhanced/audio_override_vfs.hpp>
#include <rd/enhanced/custom_session.hpp>
#include <rd/enhanced/debug_overlay.hpp>
#include <rd/enhanced/enhanced_clock.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_in_game_menu.hpp>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/enhanced_save.hpp>
#include <rd/enhanced/free_camera.hpp>
#include <rd/enhanced/gl_api.hpp>
#include <rd/enhanced/gl_race_renderer.hpp>
#include <rd/enhanced/gl_ui_renderer.hpp>
#include <rd/enhanced/hd_in_game_menu_renderer.hpp>
#include <rd/enhanced/interpolation.hpp>
#include <rd/enhanced/network_dialog.hpp>
#include <rd/enhanced/pack_reloader.hpp>
#include <rd/enhanced/settings_menu.hpp>
#include <rd/enhanced/track_overlay_vfs.hpp>
#include <rd/ui/gl_horizontal_wipe.hpp>
#include <rd/ui/menu_sfx_player.hpp>
#include <rd/ui/ui_host.hpp>

#include <SDL3/SDL.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace rd::enhanced {
namespace {

void capture_tga(const std::filesystem::path& root, unsigned& sequence,
                 std::span<const rd::u8> bytes) {
    std::filesystem::create_directories(root);
    for (;;) {
        const auto path = root / ("IGN" + std::to_string(sequence++) + ".TGA");
        auto* file = std::fopen(path.c_str(), "wbx");
        if (!file && errno == EEXIST) continue;
        if (!file) throw std::runtime_error("Cannot create " + path.string());
        const auto written = std::fwrite(bytes.data(), 1, bytes.size(), file);
        if (std::fclose(file) || written != bytes.size()) {
            std::remove(path.c_str());
            throw std::runtime_error("Cannot write " + path.string());
        }
        return;
    }
}

class EnhancedSdlAudio final : public hal::IAudioOutput {
  public:
    ~EnhancedSdlAudio() override {
        if (stream_) SDL_DestroyAudioStream(stream_);
    }

    bool open() {
        if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
        const SDL_AudioSpec spec{SDL_AUDIO_S16, 2, int(sample_rate())};
        stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (stream_ && !SDL_ResumeAudioStreamDevice(stream_)) {
            SDL_DestroyAudioStream(stream_);
            stream_ = nullptr;
        }
        return stream_ != nullptr;
    }

    bool available() const noexcept { return stream_ != nullptr; }
    u32 sample_rate() const noexcept override { return 44100; }

    void submit_pcm_s16(std::span<const i16> pcm) override {
        if (stream_) SDL_PutAudioStreamData(stream_, pcm.data(), int(pcm.size_bytes()));
    }

    void discard_queued_audio() override {
        if (stream_) SDL_ClearAudioStream(stream_);
    }

    void fill_audio(Engine& engine) override {
        if (!stream_) return;
        const int queued = SDL_GetAudioStreamQueued(stream_);
        if (queued < 0) return;
        std::array<i16, 4096> samples{};
        const int missing = int(samples.size()) - queued / int(sizeof(i16));
        if (missing < 2) return;
        auto pcm = std::span(samples).first(missing & ~1);
        engine.mix_audio(pcm);
        submit_pcm_s16(pcm);
    }

  private:
    SDL_AudioStream* stream_ = nullptr;
};

u64 target_frame_ns(SDL_Window* window, const EnhancedConfig& cfg) noexcept {
    auto hz_to_ns = [](double hz) -> u64 {
        if (hz <= 1.0) return 0;
        return static_cast<u64>(1'000'000'000.0 / hz);
    };
    switch (cfg.fps_limit) {
    case FpsLimit::fps_36: return hz_to_ns(36.0);
    case FpsLimit::fps_60: return hz_to_ns(60.0);
    case FpsLimit::fps_90: return hz_to_ns(90.0);
    case FpsLimit::fps_120: return hz_to_ns(120.0);
    case FpsLimit::fps_144: return hz_to_ns(144.0);
    case FpsLimit::fps_165: return hz_to_ns(165.0);
    case FpsLimit::fps_240: return hz_to_ns(240.0);
    case FpsLimit::match_display: {
        if (window) {
            const SDL_DisplayID did = SDL_GetDisplayForWindow(window);
            if (const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(did)) {
                if (mode->refresh_rate > 1.0f) return hz_to_ns(mode->refresh_rate);
            }
        }
        return hz_to_ns(60.0);
    }
    case FpsLimit::unlimited:
        return 0;
    }
    return hz_to_ns(60.0);
}

void apply_display_mode(SDL_Window* window, DisplayMode mode) {
    if (!window) return;
    if (mode == DisplayMode::windowed) {
        SDL_SetWindowFullscreen(window, false);
    } else if (mode == DisplayMode::borderless) {
        SDL_SetWindowFullscreenMode(window, nullptr);
        SDL_SetWindowFullscreen(window, true);
    } else {
        const SDL_DisplayID did = SDL_GetDisplayForWindow(window);
        const SDL_DisplayMode* desktop = SDL_GetDesktopDisplayMode(did);
        SDL_SetWindowFullscreenMode(window, desktop);
        SDL_SetWindowFullscreen(window, true);
    }
}

void apply_vsync(VsyncMode mode) {
    if (mode == VsyncMode::off) {
        SDL_GL_SetSwapInterval(0);
    } else if (mode == VsyncMode::adaptive) {
        if (!SDL_GL_SetSwapInterval(-1)) {
            SDL_GL_SetSwapInterval(1);
        }
    } else {
        SDL_GL_SetSwapInterval(1);
    }
}

std::string build_flavor_string() {
    std::string out;
#if defined(__SANITIZE_ADDRESS__)
    out = "Sanitizer(ASan/UBSan)";
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
    out = "Sanitizer(ASan/UBSan)";
#elif defined(__OPTIMIZE__)
    out = "Release(-O2)";
#else
    out = "Debug(-O0)";
#endif
#elif defined(__OPTIMIZE__)
    out = "Release(-O2)";
#else
    out = "Debug(-O0)";
#endif

#if defined(__clang__)
    out += " | Clang " + std::to_string(__clang_major__) + "." + std::to_string(__clang_minor__);
#elif defined(__GNUC__)
    out += " | GCC " + std::to_string(__GNUC__) + "." + std::to_string(__GNUC_MINOR__);
#endif

#if defined(RD_USE_SOFT_EXT80)
    out += " | SoftExt80";
#else
    out += " | x87";
#endif
    return out;
}

const char* fps_limit_short(FpsLimit f) noexcept {
    switch (f) {
    case FpsLimit::fps_36: return "36";
    case FpsLimit::fps_60: return "60";
    case FpsLimit::fps_90: return "90";
    case FpsLimit::fps_120: return "120";
    case FpsLimit::fps_144: return "144";
    case FpsLimit::fps_165: return "165";
    case FpsLimit::fps_240: return "240";
    case FpsLimit::match_display: return "Match";
    case FpsLimit::unlimited: return "Unlim";
    }
    return "Match";
}

const char* vsync_short(VsyncMode v) noexcept {
    switch (v) {
    case VsyncMode::off: return "Off";
    case VsyncMode::on: return "On";
    case VsyncMode::adaptive: return "Adap";
    }
    return "On";
}

const char* display_mode_short(DisplayMode m) noexcept {
    switch (m) {
    case DisplayMode::windowed: return "Win";
    case DisplayMode::borderless: return "Bdlss";
    case DisplayMode::fullscreen: return "Full";
    }
    return "Win";
}

} // namespace

int run_enhanced_edition(const EnhancedRunOptions& opts) {
    const bool is_classic_3dfx = (opts.preset == RunPreset::classic_3dfx);
    const char* window_title =
        is_classic_3dfx ? "Racing Dynamite - Classic 3Dfx" : "Racing Dynamite";
    const char* video_driver = SDL_GetCurrentVideoDriver();
    const bool is_dummy = video_driver && std::strcmp(video_driver, "dummy") == 0;

    SDL_Window* window = nullptr;
    SDL_GLContext gl_ctx = nullptr;
    GlApi gl_api{};
    GlUiRenderer ui_renderer;
    GlRaceRenderer race_renderer;
    HdInGameMenuRenderer hd_menu_renderer;
    GlArtworkStore artwork_store;
    GlTexturePageStore texture_store;
    rd::ui::GlHorizontalWipe menu_wipe;
    struct WipeTargets {
        const GlApi* gl = nullptr;
        GLuint fbo[2]{0, 0};
        GLuint tex[2]{0, 0};
        int w = 0;
        int h = 0;
        bool ensure(const GlApi& api, int req_w, int req_h) {
            if (req_w <= 0 || req_h <= 0) return false;
            gl = &api;
            if (fbo[0] && fbo[1] && w == req_w && h == req_h) return true;
            if (!fbo[0]) api.GenFramebuffers(2, fbo);
            if (!tex[0]) api.GenTextures(2, tex);
            api.ActiveTexture(GL_TEXTURE0);
            for (int i = 0; i < 2; ++i) {
                api.BindTexture(GL_TEXTURE_2D, tex[i]);
                api.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, req_w, req_h, 0, GL_RGBA,
                               GL_UNSIGNED_BYTE, nullptr);
                api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                api.BindFramebuffer(GL_FRAMEBUFFER, fbo[i]);
                api.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                         tex[i], 0);
                if (api.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                    api.BindFramebuffer(GL_FRAMEBUFFER, 0);
                    api.BindTexture(GL_TEXTURE_2D, 0);
                    return false;
                }
            }
            api.BindFramebuffer(GL_FRAMEBUFFER, 0);
            api.BindTexture(GL_TEXTURE_2D, 0);
            w = req_w;
            h = req_h;
            return true;
        }
        void shutdown() {
            if (gl) {
                if (fbo[0] || fbo[1]) gl->DeleteFramebuffers(2, fbo);
                if (tex[0] || tex[1]) gl->DeleteTextures(2, tex);
                gl = nullptr;
            }
            fbo[0] = fbo[1] = tex[0] = tex[1] = 0;
            w = h = 0;
        }
    } wipe_targets;
    bool gl_active = false;
    bool owns_window = false;

    if (opts.ui_host && opts.ui_host->is_open()) {
        window = opts.ui_host->window();
        gl_ctx = opts.ui_host->gl_context();
        gl_api = opts.ui_host->gl();
        SDL_GL_MakeCurrent(window, gl_ctx);
        opts.ui_host->set_title(window_title);
        std::string gl_err;
        if (!ui_renderer.init(gl_api, &gl_err) ||
            !race_renderer.init(gl_api, &gl_err, &ui_renderer.menu_renderer()) ||
            !hd_menu_renderer.init(gl_api, &gl_err) || !menu_wipe.init(gl_api, &gl_err)) {
            if (!opts.tick_limit) throw std::runtime_error(gl_err);
            menu_wipe.shutdown();
            hd_menu_renderer.shutdown();
            race_renderer.shutdown();
            ui_renderer.shutdown();
            window = nullptr;
            gl_ctx = nullptr;
        } else {
            artwork_store.init(gl_api);
            texture_store.init(gl_api);
            gl_active = true;
            owns_window = false;
        }
    } else if (!is_dummy) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        window = SDL_CreateWindow(window_title, 960, 720,
                                  SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
        if (!window) {
            if (!opts.tick_limit) throw std::runtime_error(SDL_GetError());
        } else {
            gl_ctx = SDL_GL_CreateContext(window);
            if (!gl_ctx) {
                if (!opts.tick_limit) throw std::runtime_error(SDL_GetError());
                SDL_DestroyWindow(window);
                window = nullptr;
            } else {
                std::string gl_err;
                if (!load_gl_api(gl_api, &gl_err) || !ui_renderer.init(gl_api, &gl_err) ||
                    !race_renderer.init(gl_api, &gl_err, &ui_renderer.menu_renderer()) ||
                    !hd_menu_renderer.init(gl_api, &gl_err) ||
                    !menu_wipe.init(gl_api, &gl_err)) {
                    if (!opts.tick_limit) throw std::runtime_error(gl_err);
                    menu_wipe.shutdown();
                    hd_menu_renderer.shutdown();
                    race_renderer.shutdown();
                    ui_renderer.shutdown();
                    SDL_GL_DestroyContext(gl_ctx);
                    gl_ctx = nullptr;
                    SDL_DestroyWindow(window);
                    window = nullptr;
                } else {
                    artwork_store.init(gl_api);
                    texture_store.init(gl_api);
                    gl_active = true;
                    owns_window = true;
                }
            }
        }
    }

    struct Cleanup {
        WipeTargets& wipe_targets;
        rd::ui::GlHorizontalWipe& menu_wipe;
        HdInGameMenuRenderer& hd_menu;
        GlRaceRenderer& race;
        GlUiRenderer& ui;
        GlArtworkStore& artwork;
        GlTexturePageStore& textures;
        SDL_GLContext& gl_ctx;
        SDL_Window*& window;
        bool& owns_window;
        ~Cleanup() {
            hd_menu.set_artwork_store(nullptr);
            hd_menu.set_texture_store(nullptr);
            race.set_artwork_store(nullptr);
            race.set_texture_store(nullptr);
            race.set_tfx_patch(nullptr);
            artwork.shutdown();
            textures.shutdown();
            wipe_targets.shutdown();
            menu_wipe.shutdown();
            race.shutdown();
            ui.shutdown();
            hd_menu.shutdown();
            if (owns_window) {
                if (gl_ctx) {
                    SDL_GL_DestroyContext(gl_ctx);
                    gl_ctx = nullptr;
                }
                if (window) {
                    SDL_DestroyWindow(window);
                    window = nullptr;
                }
            }
        }
    } cleanup{wipe_targets, menu_wipe, hd_menu_renderer, race_renderer, ui_renderer,
              artwork_store, texture_store, gl_ctx, window, owns_window};

    EnhancedSdlInput sdl_input;
    sdl_input.window = window;
    sdl_input.open_initial_devices();

    EnhancedSdlAudio sdl_audio;
    const bool audio_ok = sdl_audio.open();
    if (!audio_ok) {
        std::cerr << "Audio output unavailable. Continuing without sound.\n";
    }

    EnhancedClock clock;
    EnhancedVideoProxy video_proxy;
    video_proxy.set_suppress_race_present(gl_active);
    EnhancedInputProxy input_proxy(sdl_input);

    rd::headless::PosixCaseInsensitiveVfs files(opts.assets_dir / "data");
    TrackOverlayVfs track_vfs(files);
    AudioOverrideVfs audio_vfs(track_vfs);
    rd::assets::PngSequenceIntroSource intro_source;
    rd::assets::TfxPatchBundle tfx_bundle;
    {
        const auto resolved_tfx = opts.tfx_dir.empty()
                                      ? rd::assets::discover_tfx_root({}, opts.assets_dir)
                                      : rd::assets::discover_tfx_root(opts.tfx_dir, opts.assets_dir);
        if (!resolved_tfx.empty()) {
            std::string tfx_err;
            if (!tfx_bundle.load_from_dir(resolved_tfx, &tfx_err) && !tfx_err.empty()) {
                std::cerr << "3Dfx patch: " << tfx_err << '\n';
            }
        } else if (!opts.tfx_dir.empty() && !is_classic_3dfx) {
            std::cerr << "3Dfx patch: explicit --3dfx-dir is missing required .TFX files; continuing without 3Dfx effects\n";
        }
    }
    if (is_classic_3dfx && !tfx_bundle.loaded) {
        throw std::runtime_error(
            "Classic 3Dfx Edition requires a valid 3Dfx .TFX patch directory (use Launcher or --3dfx-dir).");
    }
    if (gl_active && tfx_bundle.loaded) {
        race_renderer.set_tfx_patch(&tfx_bundle);
    }
    if (gl_active && hd_menu_renderer.load_assets(files)) {
        if (tfx_bundle.loaded) {
            (void)hd_menu_renderer.backdrop().apply_tfx_patch(tfx_bundle);
        }
        ui_renderer.set_menu_assets(&hd_menu_renderer.menu_assets());
    }
    const bool explicit_music_source =
        !opts.music_dir.empty() || !opts.toc_override.empty() || !opts.music_override.empty();
    std::error_code fs_ec;
    rd::headless::TocCdAudio cd = [&] {
        if (!opts.music_dir.empty()) return rd::headless::TocCdAudio::from_music_dir(opts.music_dir);
        if (!opts.toc_override.empty() && std::filesystem::is_regular_file(opts.toc_override, fs_ec))
            return rd::headless::TocCdAudio(opts.toc_override);
        fs_ec.clear();
        if (!opts.music_override.empty() && std::filesystem::is_directory(opts.music_override, fs_ec))
            return rd::headless::TocCdAudio::from_music_dir(opts.music_override);
        return rd::headless::TocCdAudio(opts.assets_dir / "toc.json");
    }();

    std::filesystem::path profile_path = opts.profile_path;
    if (profile_path.empty() && !opts.tick_limit && opts.ghost_path.empty() && opts.default_profile_fn) {
        profile_path = opts.default_profile_fn();
    }

    rd::EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.video = &video_proxy;
    if (audio_ok) ctx.services.audio = &sdl_audio;
    else ctx.services.audio_device_failed = true;
    ctx.services.input = &input_proxy;
    ctx.services.vfs = &audio_vfs;
    ctx.services.cd_audio = &cd;
    ctx.services.automatic_music = audio_ok;
    ctx.services.network = opts.net;

    rd::ui::MenuSfxPlayer menu_sfx;
    EnhancedProfileExtension enh_profile(profile_path);
    if (is_classic_3dfx) {
        enh_profile.config() = make_classic_3dfx_config();
    } else {
        std::string enh_err;
        if (!enh_profile.load(&enh_err)) {
            throw std::runtime_error("Enhanced profile load failed: " + enh_err);
        }
        enh_profile.ensure_ghosts_dir();
    }
    rd::assets::PackOptions base_pack_options;
    if (const auto* base = SDL_GetBasePath()) {
        base_pack_options.app_packs = std::filesystem::path(base) / "packs";
    }
    if (!profile_path.empty()) base_pack_options.profile_packs = profile_path / "packs";
    base_pack_options.cli_packs = opts.cli_packs;

    auto current_pack_options = [&]() -> rd::assets::PackOptions {
        auto packs = base_pack_options;
        packs.enabled_packs = enh_profile.config().enabled_packs;
        return packs;
    };

    PackMediaTargets media_targets{&cd, !explicit_music_source, &audio_vfs,
                                   audio_ok ? &menu_sfx : nullptr, &intro_source};
    PackCustomContentStore pack_custom_content;

    // Load asset packs BEFORE engine.init() so TocCdAudio soundtrack overrides,
    // AudioOverrideVfs SFX replacements, and custom track/car bundles are ready from frame 0.
    if (!is_classic_3dfx && (!enh_profile.config().enabled_packs.empty() || !opts.cli_packs.empty())) {
        if (gl_active) {
            const auto initial_reload = reload_enhanced_packs(
                gl_api, current_pack_options(), artwork_store, hd_menu_renderer, race_renderer,
                ui_renderer, false, &media_targets, &texture_store, &pack_custom_content);
            for (const auto& message : initial_reload.diagnostics) {
                std::cerr << "Asset pack: " << message << '\n';
            }
        } else {
            rd::assets::AssetRegistry media_reg;
            media_reg.load(current_pack_options());
            const auto media_res =
                apply_pack_media_overrides(media_reg, media_targets, &pack_custom_content);
            for (const auto& message : media_res.diagnostics) {
                std::cerr << "Asset pack: " << message << '\n';
            }
        }
    }
    if (audio_ok && !menu_sfx.loaded()) (void)menu_sfx.load(audio_vfs);

    // Wire Enhanced Clay Network Game Dialog when running interactively with OpenGL.
    const EnhancedConfig* active_cfg_ptr = nullptr;
    bool classic_graphics = false;
    auto enhanced_glide_options = [&]() noexcept -> rd::ui::GlideRenderOptions {
        if (is_classic_3dfx) return {true, true};
        const EnhancedConfig& c = active_cfg_ptr ? *active_cfg_ptr : enh_profile.config();
        return {c.use_3dfx_effects(tfx_bundle.loaded), c.use_3d_bilinear(tfx_bundle.loaded)};
    };
    auto current_glide_options = [&]() noexcept -> rd::ui::GlideRenderOptions {
        if (is_classic_3dfx) return {true, true};
        if (classic_graphics) return {false, false};
        return enhanced_glide_options();
    };
    bool installed_net_prompt = false;
    bool net_default_join = false;
    struct NetPromptGuard {
        rd::headless::TcpTransport* net = nullptr;
        bool& installed;
        ~NetPromptGuard() {
            if (installed && net) net->prompt = nullptr;
        }
    } net_prompt_guard{opts.net, installed_net_prompt};

    if (opts.net && !opts.net->prompt && gl_active && window) {
        installed_net_prompt = true;
        opts.net->prompt = [&](std::string& endpoint, bool retry) -> hal::INetworkTransport::Setup {
            using Setup = hal::INetworkTransport::Setup;
            clock.set_frozen(true);
            sdl_audio.discard_queued_audio();
            sdl_input.release_all_keys();
            (void)input_proxy.consume_graphics_toggle();
            (void)input_proxy.consume_settings_toggle();
            (void)input_proxy.consume_perf_toggle();
            (void)input_proxy.consume_free_cam_toggle();
            (void)input_proxy.consume_debug_toggle();
            (void)input_proxy.consume_screenshot_request();

            NetworkDialogState dlg;
            dlg.open(endpoint, retry, net_default_join);
            if (retry && ctx.game.in_race == 0) {
                menu_sfx.play(rd::ui::MenuSoundEvent::error);
            }
            SDL_StartTextInput(window);

            f64 net_time_s = 0.0;
            auto net_sfx = [&](rd::ui::MenuSoundEvent ev) {
                if (ctx.game.in_race == 0) menu_sfx.play(ev);
            };
            Setup result = Setup::cancelled;
            bool modal_open = true;
            while (modal_open) {
                net_time_s += 0.016;
                int fb_w = 0, fb_h = 0, ww = 1, wh = 1;
                SDL_GetWindowSize(window, &ww, &wh);
                SDL_GetWindowSizeInPixels(window, &fb_w, &fb_h);
                const float sx = ww > 0 ? static_cast<float>(fb_w) / static_cast<float>(ww) : 1.0f;
                const float sy = wh > 0 ? static_cast<float>(fb_h) / static_cast<float>(wh) : 1.0f;

                SDL_Event e;
                while (SDL_PollEvent(&e)) {
                    if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                        sdl_input.quit = true;
                        result = Setup::cancelled;
                        modal_open = false;
                        break;
                    }
                    if (e.type == SDL_EVENT_TEXT_INPUT && e.text.text) {
                        for (const char* p = e.text.text; *p; ++p) dlg.handle_char(*p);
                    } else if (e.type == SDL_EVENT_KEY_DOWN) {
                        const auto sc = e.key.scancode;
                        if (sc == SDL_SCANCODE_F4 && (e.key.mod & SDL_KMOD_ALT)) {
                            sdl_input.quit = true;
                            result = Setup::cancelled;
                            modal_open = false;
                            break;
                        }
                        NetworkDialogOutcome out = NetworkDialogOutcome::pending;
                        if (sc == SDL_SCANCODE_ESCAPE) {
                            net_sfx(rd::ui::MenuSoundEvent::confirm);
                            out = dlg.handle_input(NetworkDialogInput::cancel);
                        } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER) {
                            net_sfx(rd::ui::MenuSoundEvent::confirm);
                            out = dlg.handle_input(NetworkDialogInput::confirm);
                        } else if (sc == SDL_SCANCODE_UP) {
                            net_sfx(rd::ui::MenuSoundEvent::move);
                            out = dlg.handle_input(NetworkDialogInput::up);
                        } else if (sc == SDL_SCANCODE_DOWN) {
                            net_sfx(rd::ui::MenuSoundEvent::move);
                            out = dlg.handle_input(NetworkDialogInput::down);
                        } else if (sc == SDL_SCANCODE_LEFT) {
                            net_sfx(rd::ui::MenuSoundEvent::move);
                            out = dlg.handle_input(NetworkDialogInput::left);
                        } else if (sc == SDL_SCANCODE_RIGHT) {
                            net_sfx(rd::ui::MenuSoundEvent::move);
                            out = dlg.handle_input(NetworkDialogInput::right);
                        } else if (sc == SDL_SCANCODE_TAB) {
                            net_sfx(rd::ui::MenuSoundEvent::move);
                            out = dlg.handle_input((e.key.mod & SDL_KMOD_SHIFT)
                                                       ? NetworkDialogInput::tab_prev
                                                       : NetworkDialogInput::tab_next);
                        } else if (sc == SDL_SCANCODE_BACKSPACE) {
                            out = dlg.handle_input(NetworkDialogInput::backspace);
                        }
                        if (out != NetworkDialogOutcome::pending) {
                            if (out == NetworkDialogOutcome::host) {
                                endpoint = dlg.endpoint();
                                net_default_join = false;
                                result = Setup::host;
                            } else if (out == NetworkDialogOutcome::join) {
                                endpoint = dlg.endpoint();
                                net_default_join = true;
                                result = Setup::join;
                            } else {
                                result = Setup::cancelled;
                            }
                            modal_open = false;
                            break;
                        }
                    } else if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                        const auto btn = e.gbutton.button;
                        NetworkDialogOutcome out = NetworkDialogOutcome::pending;
                        if (btn == SDL_GAMEPAD_BUTTON_DPAD_UP) out = dlg.handle_input(NetworkDialogInput::up);
                        else if (btn == SDL_GAMEPAD_BUTTON_DPAD_DOWN) out = dlg.handle_input(NetworkDialogInput::down);
                        else if (btn == SDL_GAMEPAD_BUTTON_DPAD_LEFT) out = dlg.handle_input(NetworkDialogInput::left);
                        else if (btn == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) out = dlg.handle_input(NetworkDialogInput::right);
                        else if (btn == SDL_GAMEPAD_BUTTON_SOUTH || btn == SDL_GAMEPAD_BUTTON_START)
                            out = dlg.handle_input(NetworkDialogInput::confirm);
                        else if (btn == SDL_GAMEPAD_BUTTON_EAST)
                            out = dlg.handle_input(NetworkDialogInput::cancel);
                        if (out != NetworkDialogOutcome::pending) {
                            if (out == NetworkDialogOutcome::host) {
                                endpoint = dlg.endpoint();
                                net_default_join = false;
                                result = Setup::host;
                            } else if (out == NetworkDialogOutcome::join) {
                                endpoint = dlg.endpoint();
                                net_default_join = true;
                                result = Setup::join;
                            } else {
                                result = Setup::cancelled;
                            }
                            modal_open = false;
                            break;
                        }
                    } else if (e.type == SDL_EVENT_MOUSE_MOTION) {
                        const int hit = ui_renderer.hit_test_network_row(
                            fb_w, fb_h, e.motion.x * sx, e.motion.y * sy, dlg);
                        if (hit >= 0) dlg.select_row(hit);
                    } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                               e.button.button == SDL_BUTTON_LEFT) {
                        const auto hit = ui_renderer.hit_test_network(
                            fb_w, fb_h, e.button.x * sx, e.button.y * sy, dlg);
                        if (hit.item_index >= 0) {
                            dlg.select_row(hit.item_index);
                            if (hit.item_index == static_cast<int>(NetworkDialogRow::role)) {
                                net_sfx(rd::ui::MenuSoundEvent::move);
                                (void)dlg.handle_input(
                                    hit.zone == rd::ui::MenuHitZone::value_left
                                        ? NetworkDialogInput::left
                                        : (hit.zone == rd::ui::MenuHitZone::value_right
                                               ? NetworkDialogInput::right
                                               : NetworkDialogInput::confirm));
                            } else if (hit.item_index ==
                                           static_cast<int>(NetworkDialogRow::connect) ||
                                       hit.item_index ==
                                           static_cast<int>(NetworkDialogRow::cancel)) {
                                net_sfx(rd::ui::MenuSoundEvent::confirm);
                                const auto out = dlg.handle_input(NetworkDialogInput::confirm);
                                if (out != NetworkDialogOutcome::pending) {
                                    if (out == NetworkDialogOutcome::host) {
                                        endpoint = dlg.endpoint();
                                        net_default_join = false;
                                        result = Setup::host;
                                    } else if (out == NetworkDialogOutcome::join) {
                                        endpoint = dlg.endpoint();
                                        net_default_join = true;
                                        result = Setup::join;
                                    } else {
                                        result = Setup::cancelled;
                                    }
                                    modal_open = false;
                                    break;
                                }
                            }
                        }
                    }
                }

                if (!modal_open) break;
                bool drew_net_screen = false;
                if (active_cfg_ptr && !classic_graphics && hd_menu_renderer.assets_loaded()) {
                    hd_menu_renderer.backdrop().advance(0.016);
                    const auto b_aspect =
                        (active_cfg_ptr->menu_backdrop_aspect == MenuBackdropAspect::aspect_4_3)
                            ? rd::ui::BackdropAspect::aspect_4_3
                            : rd::ui::BackdropAspect::cover;
                    const rd::ui::GlideRenderOptions net_glide = current_glide_options();
                    drew_net_screen = ui_renderer.draw_network_screen(
                        hd_menu_renderer.pipeline(), hd_menu_renderer.backdrop(),
                        hd_menu_renderer.band_compositor(), fb_w, fb_h, dlg, b_aspect, 0.0f,
                        net_time_s, net_glide);
                }
                if (!drew_net_screen) {
                    ui_renderer.draw_frame_4_3(
                        fb_w, fb_h, video_proxy.last_frame(),
                        active_cfg_ptr ? active_cfg_ptr->menu_filter : MenuFilter::nearest);
                    ui_renderer.draw_network_dialog(fb_w, fb_h, dlg, net_time_s);
                }
                SDL_GL_SwapWindow(window);
                SDL_Delay(16);
            }

            SDL_StopTextInput(window);
            sdl_input.release_all_keys();
            (void)input_proxy.consume_graphics_toggle();
            (void)input_proxy.consume_settings_toggle();
            (void)input_proxy.consume_perf_toggle();
            (void)input_proxy.consume_free_cam_toggle();
            (void)input_proxy.consume_debug_toggle();
            (void)input_proxy.consume_screenshot_request();
            clock.set_frozen(!sdl_input.active);
            return result;
        };
    }

    rd::Engine engine(ctx);
    if (!engine.init()) throw std::runtime_error("Engine initialization failed");

    engine.on_screenshot = [profile_path, default_fn = opts.default_profile_fn,
                              sequence = 0u](std::span<const rd::u8> bytes) mutable {
        try {
            const auto target = !profile_path.empty() ? profile_path
                                                      : (default_fn ? default_fn() : std::filesystem::path("."));
            capture_tga(target, sequence, bytes);
        } catch (const std::exception& error) {
            std::cerr << "Screenshot failed: " << error.what() << '\n';
        }
    };

    rd::headless::PosixCaseInsensitiveVfs texture_cache(profile_path);
    if (!profile_path.empty()) ctx.services.texture_cache = &texture_cache;

    const bool fresh_profile =
        profile_path.empty() || !std::filesystem::exists(profile_path / "IGN_WIN.BTZ");
    rd::sdl::Profile profile(profile_path);
    profile.load(engine);
    profile.preserve_original_display(ctx.menu);
    if (is_classic_3dfx) {
        ctx.menu.values[10][0] = 1; // 640x480
        ctx.menu.values[10][1] = 3; // full screen (screen_size = 0)
        ctx.menu.locked_graphics_mask = 0x0Fu;
    }

    auto build_pack_menu_entries = [&]() -> std::vector<PackMenuEntry> {
        std::vector<std::string> diag;
        const auto found = rd::assets::discover_packs(current_pack_options(), &diag);
        for (const auto& message : diag) {
            std::cerr << "Asset pack discovery: " << message << '\n';
        }
        std::vector<PackMenuEntry> entries;
        entries.reserve(found.size());
        for (const auto& p : found) {
            entries.push_back({p.id, p.name, p.source == rd::assets::PackSource::profile,
                               p.source == rd::assets::PackSource::cli, p.override_count});
        }
        return entries;
    };

    active_cfg_ptr = &enh_profile.config();
    // Settings, the network dialog and the HD side of a wipe can still draw in Classic.
    EnhancedConfig classic_cfg;
    const auto sync_menu_style = [&] {
        if (classic_graphics) {
            classic_cfg = enh_profile.config();
            classic_cfg.procedural_chrome = false;
            classic_cfg.hd_fonts = HdFonts::lft;
        }
        const auto& cfg = classic_graphics ? classic_cfg : enh_profile.config();
        if (gl_active) {
            const bool allow_art = !classic_graphics && !is_classic_3dfx;
            hd_menu_renderer.set_artwork_enabled(allow_art);
            race_renderer.set_artwork_enabled(allow_art);
            ui_renderer.set_font_overrides_enabled(allow_art);
        }
        ui_renderer.set_procedural_chrome(is_classic_3dfx ? false : cfg.procedural_chrome);
        ui_renderer.set_hd_fonts(is_classic_3dfx ? false : cfg.use_hd_fonts());
    };
    sync_menu_style();

    sdl_input.pump();
    if (fresh_profile) {
        for (rd::u32 slot = 0; slot < 2; ++slot) {
            if (sdl_input.has_gamepad(slot) && ctx.menu.values[12 + slot][2] == 0) {
                ctx.menu.values[12 + slot][2] = 1;
            }
        }
    }

    CustomSessionManager custom_session;
    custom_session.set_retail_baseline(ctx.menu.export_settings());
    bool pending_custom_session_sync = false;
    bool last_lan_active = false;
    auto compute_lan_active = [&]() noexcept -> bool {
        return (opts.net && opts.net->active()) || ctx.world.settings.multiplayer_mode >= 3 ||
               ctx.menu.saved_settings().multiplayer_mode >= 3 || ctx.menu.active_page == 14 ||
               ctx.menu.session.mode >= 3;
    };

    auto read_track_manifest = [](const std::filesystem::path& dir,
                                  TrackOverrideMenuEntry& out) -> bool {
        const auto path = dir / "track.json";
        const int fd = ::open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK | O_NOCTTY);
        if (fd < 0) return false;
        struct stat st{};
        constexpr std::uintmax_t kMaxManifestBytes = 64u * 1024u;
        if (::fstat(fd, &st) < 0 || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
            static_cast<std::uintmax_t>(st.st_size) > kMaxManifestBytes) {
            ::close(fd);
            return false;
        }
        std::string text(static_cast<std::size_t>(st.st_size), '\0');
        std::size_t pos = 0;
        while (pos < text.size()) {
            const auto n = ::read(fd, text.data() + pos, text.size() - pos);
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0) {
                ::close(fd);
                return false;
            }
            pos += static_cast<std::size_t>(n);
        }
        ::close(fd);
        try {
            const auto j = nlohmann::json::parse(text);
            if (!j.is_object()) return false;
            out.id = j.value("id", "");
            out.display_name = j.value("display_name", out.id);
            out.base_track = j.value("base_track", -1);
            out.is_fixed = (j.value("source", "") == "standard_fixed");
            out.auto_mounted = false;
            return is_valid_track_override_id(out.id) && out.base_track >= 0 && out.base_track < 7;
        } catch (...) {
            return false;
        }
    };

    auto build_track_override_entries = [&]() -> std::vector<TrackOverrideMenuEntry> {
        std::vector<TrackOverrideMenuEntry> out;
        if (!profile_path.empty()) {
            const auto root = profile_path / "tracks";
            std::error_code ec;
            const auto root_st = std::filesystem::symlink_status(root, ec);
            if (!ec && !std::filesystem::is_symlink(root_st) &&
                std::filesystem::is_directory(root_st)) {
                for (const auto& entry : std::filesystem::directory_iterator(root, ec)) {
                    if (ec) break;
                    const auto st = entry.symlink_status(ec);
                    if (ec || std::filesystem::is_symlink(st) ||
                        !std::filesystem::is_directory(st)) {
                        ec.clear();
                        continue;
                    }
                    TrackOverrideMenuEntry e{};
                    if (read_track_manifest(entry.path(), e) &&
                        e.id == entry.path().filename().string()) {
                        out.push_back(std::move(e));
                    }
                }
            }
        }
        std::sort(out.begin(), out.end(),
                  [](const TrackOverrideMenuEntry& a, const TrackOverrideMenuEntry& b) {
                      return a.id < b.id;
                  });
        for (const auto& trk : pack_custom_content.tracks) {
            TrackOverrideMenuEntry e{};
            e.id = trk.selector();
            e.display_name = trk.name;
            e.base_track = trk.base_theme;
            e.is_fixed = false;
            e.auto_mounted = (trk.mount_slot.has_value() && *trk.mount_slot == trk.base_theme);
            out.push_back(std::move(e));
        }
        return out;
    };

    auto build_car_override_entries = [&]() -> std::vector<CarOverrideMenuEntry> {
        std::vector<CarOverrideMenuEntry> out;
        out.reserve(pack_custom_content.cars.size());
        for (const auto& car : pack_custom_content.cars) {
            CarOverrideMenuEntry e{};
            e.selector = car.selector();
            e.display_name = car.name;
            e.base_slot = car.base_slot;
            e.auto_mounted = (car.mount_slot.has_value() && *car.mount_slot == car.base_slot);
            out.push_back(std::move(e));
        }
        return out;
    };

    auto sync_custom_session = [&]() {
        if (is_classic_3dfx) return;
        if (ctx.game.in_race != 0 || ctx.game.race_load_stage != 0) return;

        std::array<MountedTrackInput, 7> track_inputs{};
        std::array<MountedCarInput, 11> car_inputs{};
        CustomSessionRequest req{};

        const auto& cfg_tracks = enh_profile.config().track_overrides;
        for (int slot = 0; slot < 7; ++slot) {
            const auto& sel = cfg_tracks[static_cast<std::size_t>(slot)];
            if (sel == "@retail") continue;
            if (!sel.empty()) {
                if (sel.find(':') != std::string::npos) {
                    for (const auto& trk : pack_custom_content.tracks) {
                        if (trk.base_theme == slot && trk.selector() == sel) {
                            auto& dst = track_inputs[static_cast<std::size_t>(slot)];
                            dst.pack_id = trk.pack_id;
                            dst.content_id = trk.id;
                            dst.version = trk.version;
                            dst.slot = slot;
                            dst.plc_bytes = trk.plc_bytes;
                            dst.msh_bytes = trk.msh_bytes;
                            dst.srf_bytes = trk.srf_bytes;
                            dst.tri_bytes = trk.tri_bytes;
                            dst.pos_bytes = trk.pos_bytes;
                            req.tracks[static_cast<std::size_t>(slot)] = &dst;
                        }
                    }
                } else if (!profile_path.empty() && is_valid_track_override_id(sel)) {
                    const auto dir = profile_path / "tracks" / sel;
                    TrackOverrideMenuEntry m{};
                    if (read_track_manifest(dir, m) && m.id == sel && m.base_track == slot) {
                        auto& dst = track_inputs[static_cast<std::size_t>(slot)];
                        dst.pack_id = "profile";
                        dst.content_id = sel;
                        dst.version = "1";
                        dst.slot = slot;
                        dst.overlay_dir = dir;
                        req.tracks[static_cast<std::size_t>(slot)] = &dst;
                    }
                }
            } else {
                for (const auto& trk : pack_custom_content.tracks) {
                    if (trk.mount_slot.has_value() && *trk.mount_slot == slot &&
                        trk.base_theme == slot) {
                        auto& dst = track_inputs[static_cast<std::size_t>(slot)];
                        dst.pack_id = trk.pack_id;
                        dst.content_id = trk.id;
                        dst.version = trk.version;
                        dst.slot = slot;
                        dst.plc_bytes = trk.plc_bytes;
                        dst.msh_bytes = trk.msh_bytes;
                        dst.srf_bytes = trk.srf_bytes;
                        dst.tri_bytes = trk.tri_bytes;
                        dst.pos_bytes = trk.pos_bytes;
                        req.tracks[static_cast<std::size_t>(slot)] = &dst;
                    }
                }
            }
        }
        for (const auto& cli_dir : opts.cli_track_overlays) {
            TrackOverrideMenuEntry e{};
            if (read_track_manifest(cli_dir, e) && e.base_track >= 0 && e.base_track < 7) {
                auto& dst = track_inputs[static_cast<std::size_t>(e.base_track)];
                dst = MountedTrackInput{};
                dst.pack_id = "cli";
                dst.content_id = e.id;
                dst.version = "1";
                dst.slot = e.base_track;
                dst.overlay_dir = cli_dir;
                req.tracks[static_cast<std::size_t>(e.base_track)] = &dst;
            }
        }

        const auto& cfg_cars = enh_profile.config().car_overrides;
        for (int slot = 0; slot < 11; ++slot) {
            const auto& sel = cfg_cars[static_cast<std::size_t>(slot)];
            if (sel == "@retail") continue;
            const rd::assets::CustomCarBundle* chosen = nullptr;
            if (!sel.empty()) {
                for (const auto& car : pack_custom_content.cars) {
                    if (car.base_slot == slot && car.selector() == sel) chosen = &car;
                }
            } else {
                for (const auto& car : pack_custom_content.cars) {
                    if (car.mount_slot.has_value() && *car.mount_slot == slot &&
                        car.base_slot == slot) {
                        chosen = &car;
                    }
                }
            }
            if (chosen) {
                auto& dst = car_inputs[static_cast<std::size_t>(slot)];
                dst.pack_id = chosen->pack_id;
                dst.content_id = chosen->id;
                dst.version = chosen->version;
                dst.slot = slot;
                dst.plc_bytes = chosen->plc_bytes;
                dst.msh_bytes = chosen->msh_bytes;
                if (!chosen->menucar_msh_bytes.empty()) {
                    dst.menucar_plc_bytes = chosen->menucar_plc_bytes;
                    dst.menucar_msh_bytes = chosen->menucar_msh_bytes;
                }
                req.cars[static_cast<std::size_t>(slot)] = &dst;
            }
        }

        const auto& pending = ctx.menu.saved_settings();
        const bool lan_active = (opts.net && opts.net->active()) ||
                                ctx.world.settings.multiplayer_mode >= 3 ||
                                pending.multiplayer_mode >= 3 ||
                                ctx.menu.active_page == 14 ||
                                ctx.menu.session.mode >= 3;
        const bool cli_ghost = !opts.ghost_path.empty();
        req.allow_custom = !lan_active && !cli_ghost;

        std::string cs_err;
        auto retail_load_fn = [&](Engine& eng) {
            profile.load(eng);
            profile.preserve_original_display(ctx.menu);
            custom_session.set_retail_baseline(ctx.menu.export_settings());
        };
        if (!custom_session.transition_session(engine, files, track_vfs, enh_profile, req,
                                               retail_load_fn,
                                               profile_path.empty() ? nullptr : &texture_cache,
                                               &cs_err)) {
            std::cerr << "Custom session error: " << cs_err << '\n';
        }
    };

    engine.on_menu_settings_applied = [&] {
        // Never invoke sync_custom_session() (engine.shutdown/init) re-entrantly inside
        // Engine::tick(): doing so wipes ctx.menu.pending_callback (breaking Exit) and can
        // drop an active LAN session. Defer session transitions to the outer frame boundary.
        if (ctx.game.in_race == 0 && ctx.game.race_load_stage == 0) {
            if (custom_session.active()) {
                custom_session.prepare_for_race_start(engine, ctx.menu.saved_settings(), enh_profile);
                std::string err;
                if (!custom_session.save_session_state(ctx.menu, enh_profile, -1, -1, &err)) {
                    std::cerr << "Failed saving custom session state: " << err << '\n';
                }
            } else {
                custom_session.set_retail_baseline(ctx.menu.export_settings());
                profile.store(engine);
            }
        } else {
            if (custom_session.active()) {
                const i32 car_id = ctx.world.settings.player_car_ids[0];
                std::string err;
                if (!custom_session.save_session_state(ctx.menu, enh_profile, ctx.world.track.index,
                                                       car_id, &err)) {
                    std::cerr << "Failed saving custom session state: " << err << '\n';
                }
            } else {
                profile.store(engine);
            }
        }
    };
    engine.on_best_trial = [&](const auto& best) {
        if (custom_session.active()) {
            std::string err;
            if (!custom_session.save_custom_trial(best, enh_profile, &err)) {
                std::cerr << "Failed saving custom trial ghost: " << err << '\n';
            }
        } else {
            profile.save_trial(best);
        }
    };
    ctx.intro.requested = opts.intro && opts.ghost_path.empty();

    auto classic_resolution_dims = [](ClassicResolution res) noexcept -> std::pair<i32, i32> {
        switch (res) {
        case ClassicResolution::res_640x480: return {640, 480};
        case ClassicResolution::res_800x600: return {800, 600};
        case ClassicResolution::res_320x200:
        default: return {320, 200};
        }
    };
    DisplayMode active_display = enh_profile.config().display_mode;
    VsyncMode active_vsync = enh_profile.config().vsync;
    bool perf_overlay_open = opts.perf_overlay || enh_profile.config().perf_overlay;
    if (opts.perf_overlay) {
        enh_profile.config().perf_overlay = true;
    }
    bool debug_overlay_open = false;
    FreeCameraController free_cam{};
    EnhancedSettingsMenu settings_menu;
    EnhancedInGameMenu enhanced_in_game_menu;
    InterpolationState interp;
    bool settings_open = false;
    const auto current_tick_mode = [&] {
        return tick_mode(opts.net && opts.net->active(),
                         ctx.game.in_race && ctx.world.timing.active,
                         ctx.platform.race_paused, settings_open, sdl_input.active || opts.tick_limit);
    };
    bool opened_from_page_10 = false;
    bool pending_exit_page_10 = false;
    int exit_page_10_guard = 0;
    i32 last_mouse_menu_page = -1;
    i32 last_mouse_hover_row = -1;
    PendingMenuAction pending_mouse;
    std::string status_msg;
    u64 status_until_ns = 0;
    f64 settings_time_s = 0.0;
    u64 race_surface_generation = 1;
    i32 last_classic_w = 0;
    i32 last_classic_h = 0;
    std::string mode_toast_msg;
    bool mode_toast_classic = false;
    u64 mode_toast_until_ns = 0;
    constexpr u64 kModeToastDurationNs = 1'800'000'000ull;
    constexpr u64 kModeToastFadeNs = 500'000'000ull;

    constexpr f32 kMenuLoadWipeDuration = 0.95f;
    constexpr f32 kModeToggleWipeDuration = 0.72f;
    MenuWipe menu_wipe_state = is_classic_3dfx ? MenuWipe::none : MenuWipe::pending_startup;
    f32 menu_wipe_t = 0.0f;
    bool race_wipe_active = false;
    bool race_wipe_to_hd = true;
    bool race_wipe_pixelated = false;
    f32 race_wipe_t = 0.0f;

    auto clamp_core_race_display = [&]() {
        if (!gl_active || classic_graphics || race_wipe_active) return;
        if (ctx.game.race_load_stage == 2 || ctx.game.in_race != 0) {
            if (is_classic_3dfx && ctx.world.settings.resolution_mode != 1) {
                ctx.world.settings.resolution_mode = 1;
                if (ctx.game.in_race != 0) ctx.world.raster.display_dirty = true;
            }
            if (ctx.world.settings.screen_size != 0) {
                ctx.world.settings.screen_size = 0;
                if (ctx.game.in_race != 0) ctx.world.raster.display_dirty = true;
            }
        }
    };

    auto sync_core_classic_resolution = [&](ClassicResolution res, bool allow_paused_refresh) {
        if (!gl_active) return;
        if (is_classic_3dfx) {
            if (ctx.game.race_load_stage == 2 || ctx.game.in_race != 0) {
                if (ctx.world.settings.resolution_mode != 1) {
                    ctx.world.settings.resolution_mode = 1;
                    ctx.world.scene.weather.restore_resolution_palette(
                        ctx.primary_surface.palette, ctx.world.settings.game_splitscreen);
                }
                ctx.world.settings.screen_size = 0;
            }
            return;
        }
        if (ctx.game.race_load_stage == 2 || ctx.game.in_race != 0) {
            const i32 mode = to_core_resolution_mode(res);
            if (ctx.world.settings.resolution_mode != mode) {
                ctx.world.settings.resolution_mode = mode;
                ctx.world.scene.weather.restore_resolution_palette(
                    ctx.primary_surface.palette, ctx.world.settings.game_splitscreen);
                if (ctx.game.in_race != 0) ctx.world.raster.display_dirty = true;
            }
            if (allow_paused_refresh && ctx.game.in_race != 0 && ctx.world.raster.display_dirty &&
                ctx.platform.race_paused != 0 && ctx.world.settings.multiplayer_mode != 3 &&
                ctx.world.settings.multiplayer_mode != 4) {
                clock.set_frozen(true);
                ctx.services.skip_software_race_render = false;
                const auto saved_ai_rng = ctx.world.ai_random;
                const auto saved_finish_hud = ctx.world.finish_hud;
                std::vector<std::pair<f64, i32>> saved_gauges;
                saved_gauges.reserve(ctx.world.racers.size());
                for (const auto& r : ctx.world.racers) {
                    saved_gauges.emplace_back(r.needle_angle, r.gear_frame);
                }
                if (engine.tick()) {
                    if (++race_surface_generation == 0) race_surface_generation = 1;
                }
                ctx.world.ai_random = saved_ai_rng;
                ctx.world.finish_hud = saved_finish_hud;
                for (std::size_t i = 0; i < saved_gauges.size() && i < ctx.world.racers.size(); ++i) {
                    ctx.world.racers[i].needle_angle = saved_gauges[i].first;
                    ctx.world.racers[i].gear_frame = saved_gauges[i].second;
                }
                clock.set_frozen(current_tick_mode() == TickMode::frozen);
            }
        }
    };

    sync_custom_session();
    last_lan_active = compute_lan_active();

    if (!opts.ghost_path.empty()) {
        track_vfs.set_enabled(false);
        std::ifstream file(opts.ghost_path, std::ios::binary);
        std::vector<rd::u8> bytes(rd::formats::kGstFileSize);
        if (!file.read(reinterpret_cast<char*>(bytes.data()), bytes.size()) ||
            file.peek() != std::char_traits<char>::eof() || !engine.start_trial(bytes)) {
            throw std::runtime_error("Cannot start ghost trial " + ctx.world.load_error);
        }
        sync_core_classic_resolution(enh_profile.config().classic_resolution, false);
        clamp_core_race_display();
    }

    std::unique_ptr<rd::headless::DebugSocketServer> debug;
    if (!opts.debug_socket.empty()) {
        debug = std::make_unique<rd::headless::DebugSocketServer>(opts.debug_socket);
        if (!debug->listen()) throw std::runtime_error("Cannot open debug socket");
    }

    auto is_gpu_race_active = [&]() {
        return gl_active && ctx.game.in_race != 0 && ctx.world.timing.active &&
               !ctx.world.racers.empty() && !ctx.world.cameras.empty();
    };

    auto apply_config = [&](const EnhancedConfig& cfg, bool save) {
        if (window && cfg.display_mode != active_display) {
            apply_display_mode(window, cfg.display_mode);
            active_display = cfg.display_mode;
        }
        if (gl_active && cfg.vsync != active_vsync) {
            apply_vsync(cfg.vsync);
            active_vsync = cfg.vsync;
        }
        perf_overlay_open = cfg.perf_overlay;
        enh_profile.config() = cfg;
        sync_menu_style();
        sync_core_classic_resolution(cfg.classic_resolution, true);
        if (!is_classic_3dfx && save && !profile_path.empty()) {
            std::string err;
            if (!enh_profile.save_config(&err)) {
                std::cerr << "Failed saving enhanced.json: " << err << '\n';
            }
        }
    };
    if (window && active_display != DisplayMode::windowed) {
        apply_display_mode(window, active_display);
    }
    if (gl_active) {
        apply_vsync(active_vsync);
    }
    auto show_mode_toast = [&](u64 now_ns, bool include_res = true) {
        const std::string_view hint = sdl_input.any_gamepad() ? "(F1/R3)" : "(F1)";
        mode_toast_classic = classic_graphics;
        if (classic_graphics) {
            if (include_res) {
                i32 sw = ctx.primary_surface.width > 0 ? ctx.primary_surface.width : 320;
                i32 sh = ctx.primary_surface.height > 0 ? ctx.primary_surface.height : 200;
                if (ctx.world.raster.display_dirty) {
                    const auto [tw, th] = classic_resolution_dims(
                        classic_resolution_from_core_mode(ctx.world.settings.resolution_mode));
                    sw = tw;
                    sh = th;
                }
                mode_toast_msg = "ORIGINAL GRAPHICS (" + std::to_string(sw) + "X" +
                                 std::to_string(sh) + ") " + std::string(hint);
            } else {
                mode_toast_msg = "ORIGINAL GRAPHICS " + std::string(hint);
            }
        } else {
            mode_toast_msg = "ENHANCED GRAPHICS " + std::string(hint);
        }
        mode_toast_until_ns = now_ns + kModeToastDurationNs;
    };

    auto show_toast = [&](u64 now_ns, std::string msg, bool classic_accent = false) {
        mode_toast_msg = std::move(msg);
        mode_toast_classic = classic_accent;
        mode_toast_until_ns = now_ns + kModeToastDurationNs;
    };

    auto current_view0_camera = [&]() -> gfx::LisaCamera {
        gfx::LisaCamera cam = ctx.lisa.camera;
        if (!classic_graphics && interp.ready()) {
            cam = interp.interpolated_camera(0, 1.0);
        } else {
            ctx.world.set_race_view(cam, 0);
        }
        return cam;
    };

    auto set_free_cam = [&](bool open, u64 now_ns, bool notify = true) {
        free_cam.active = open;
        sdl_input.free_cam_open = open;
        input_proxy.set_free_cam_active(open);
        sdl_input.fc_keys = {};
        sdl_input.mouse_rel_x = 0.0f;
        sdl_input.mouse_rel_y = 0.0f;
        sdl_input.mouse_wheel_y = 0.0f;
        sdl_input.free_cam_reset_requested = false;
        if (open) {
            free_cam.sync_from_camera(current_view0_camera());
            if (window && sdl_input.active) {
                SDL_SetWindowRelativeMouseMode(window, true);
            }
            if (notify) {
                show_toast(now_ns,
                           "FREE CAM ON - WASD MOVE / EQ UP-DN / MOUSE / F10 EXIT",
                           false);
            }
        } else {
            if (window) {
                SDL_SetWindowRelativeMouseMode(window, false);
            }
            if (notify) {
                show_toast(now_ns, "FREE CAM OFF - CAMERA TO CAR", false);
            }
        }
    };

    auto set_settings_open = [&](bool open, bool from_page_10 = false, bool play_sfx = true) {
        if (open && free_cam.active) {
            set_free_cam(false, SDL_GetTicksNS(), false);
        }
        settings_open = open;
        sdl_input.settings_open = open;
        input_proxy.set_settings_open(open);
        clock.set_frozen(current_tick_mode() == TickMode::frozen);
        sdl_input.menu_inputs.clear();
        sdl_input.menu_digits.clear();
        sdl_input.mouse_events.clear();
        sdl_input.f2_toggle_requested = false;
        sdl_input.gamepad_toggle_requested = false;
        if (open) {
            if (menu_wipe_state != MenuWipe::pending_startup) menu_wipe_state = MenuWipe::none;
            opened_from_page_10 = from_page_10;
            settings_menu.open(enh_profile.config(), classic_graphics, debug_overlay_open,
                               build_pack_menu_entries(), build_track_override_entries(),
                               build_car_override_entries(), tfx_bundle.loaded);
            status_msg.clear();
            if (play_sfx && !from_page_10 && !ctx.game.in_race) {
                menu_sfx.play(rd::ui::MenuSoundEvent::confirm);
            }
        } else {
            if (play_sfx && !opened_from_page_10 && !ctx.game.in_race) {
                menu_sfx.play(rd::ui::MenuSoundEvent::confirm);
            }
            if (opened_from_page_10) {
                pending_exit_page_10 = true;
                exit_page_10_guard = 30;
            }
            opened_from_page_10 = false;
        }
    };

    unsigned ticks = 0;
    int intro_frames = 0;
    double peak_speed = 0.0;
    bool was_racing_timed = false;
    u64 last_ns = SDL_GetTicksNS();
    u64 menu_accum_ns = 0;
    constexpr u64 kMenuTickNs = 16'000'000ull;
    bool running = true;

    // Runtime & performance overlay state
    PerfOverlayData perf_data{};
    perf_data.build_info = build_flavor_string();
    perf_data.video_driver = video_driver ? std::string(video_driver) : "unknown";
    if (gl_active && gl_api.GetString) {
        if (const auto* s = reinterpret_cast<const char*>(gl_api.GetString(GL_RENDERER))) {
            perf_data.gl_renderer = s;
        }
        if (const auto* s = reinterpret_cast<const char*>(gl_api.GetString(GL_VERSION))) {
            perf_data.gl_version = s;
        }
    }
    bool perf_ema_init = false;
    u64 sim_hz_window_start_ns = last_ns;
    u32 sim_hz_window_ticks = 0;
    f64 prev_ui_ms = 0.0;
    f64 prev_swap_ms = 0.0;
    f64 prev_pace_ms = 0.0;

    while (running && (!opts.tick_limit || ticks < opts.tick_limit)) {
        const u64 frame_start_ns = SDL_GetTicksNS();
        const u64 dt_ns = frame_start_ns >= last_ns ? (frame_start_ns - last_ns) : 0;
        last_ns = frame_start_ns;

        {
            const auto& w = ctx.world;
            const bool in_race = ctx.game.in_race != 0;
            if (ctx.game.menu_state == 1 && !in_race && !ctx.game.race_load_stage) {
                last_classic_w = 0;
                last_classic_h = 0;
            }
            const bool gpu_race_active = is_gpu_race_active();
            const bool paused = ctx.platform.race_paused != 0;
            const auto page = w.results.page;
            const bool play_again = in_race && page != 0 && !paused && w.settings.game_mode != 0 &&
                                    w.settings.multiplayer_mode != 4;
            constexpr rd::u8 yes_scans[6] = {21, 36, 31, 31, 36, 24};
            UiHints hints;
            hints.confirm_prompt = in_race && (w.pause.prompt != 0 || play_again);
            hints.results_advance =
                in_race && !paused && !hints.confirm_prompt && page > 0 && page < 7 && w.settings.game_mode == 0;
            hints.confirm_yes_scan = yes_scans[std::min<rd::u32>(5u, w.settings.language_id)];
            sdl_input.ui_hints = hints;
            sdl_input.back_toggles_settings = !is_classic_3dfx && (!in_race || paused);
            sdl_input.in_game_menu_mouse_active =
                !is_classic_3dfx && !settings_open && !free_cam.active && !in_race && gl_active &&
                !classic_graphics && EnhancedInGameMenu::supports_page(ctx) &&
                hd_menu_renderer.assets_loaded();
            video_proxy.set_in_race(gpu_race_active);
            input_proxy.set_in_race(in_race);
            input_proxy.set_block_legacy_display_keys(is_classic_3dfx || !classic_graphics);
        }

        sdl_input.pump();
        if (sdl_input.quit) break;
        input_proxy.set_window_active(sdl_input.active);
        // Drain releases even when Settings consumes presses and no core tick runs.
        input_proxy.poll();

        if (sdl_input.fullscreen_toggle_requested) {
            sdl_input.fullscreen_toggle_requested = false;
            auto cfg = enh_profile.config();
            cfg.display_mode = (cfg.display_mode == DisplayMode::windowed)
                                   ? DisplayMode::borderless
                                   : DisplayMode::windowed;
            apply_config(cfg, !is_classic_3dfx);
        }

        if (!sdl_input.active && current_tick_mode() == TickMode::frozen) {
            clock.set_frozen(true);
            if (debug) debug->poll(ctx);
            SDL_WaitEventTimeout(nullptr, debug ? 16 : 100);
            last_ns = SDL_GetTicksNS();
            continue;
        }

        bool screenshot_requested = false;
        if (settings_open) {
            pending_mouse = {};
            last_mouse_hover_row = -1;
            bool close = sdl_input.f2_toggle_requested || sdl_input.gamepad_toggle_requested;
            sdl_input.f2_toggle_requested = false;
            if (sdl_input.f3_toggle_requested) {
                sdl_input.f3_toggle_requested = false;
                perf_overlay_open = !perf_overlay_open;
                enh_profile.config().perf_overlay = perf_overlay_open;
            }
            if (sdl_input.f11_toggle_requested) {
                sdl_input.f11_toggle_requested = false;
                debug_overlay_open = !debug_overlay_open;
            }
            if (sdl_input.f12_screenshot_requested) {
                sdl_input.f12_screenshot_requested = false;
                screenshot_requested = true;
            }
            sdl_input.f10_toggle_requested = false;
            sdl_input.gamepad_toggle_requested = false;
            sdl_input.gamepad_graphics_toggle_requested = false;
            (void)input_proxy.consume_graphics_toggle();
            (void)input_proxy.consume_perf_toggle();
            (void)input_proxy.consume_free_cam_toggle();
            (void)input_proxy.consume_debug_toggle();
            (void)input_proxy.consume_screenshot_request();

            settings_time_s += static_cast<f64>(dt_ns) * 1e-9;

            bool played_close_sfx = false;
            bool pending_pack_reload = false;
            bool pending_reload_keep_on_error = false;
            bool pending_rescan_packs = false;
            auto process_settings_result = [&](const MenuStepResult& res) {
                if (res.sound != rd::ui::MenuSoundEvent::none && !ctx.game.in_race &&
                    !(res.close_requested && opened_from_page_10)) {
                    menu_sfx.play(res.sound);
                    if (res.close_requested) played_close_sfx = true;
                }
                if (res.live_apply || res.save_requested) {
                    apply_config(settings_menu.working_config(), res.save_requested);
                }
                if (res.packs_changed) {
                    pending_pack_reload = true;
                }
                if (res.track_overrides_changed || res.car_overrides_changed) {
                    pending_custom_session_sync = true;
                    if (ctx.game.in_race == 0 && ctx.game.race_load_stage == 0) {
                        pending_custom_session_sync = false;
                        last_lan_active = compute_lan_active();
                        sync_custom_session();
                    } else if (!res.packs_changed && !res.reload_packs_requested) {
                        status_msg = "SAVED - APPLIES ON MENU RETURN";
                        status_until_ns = frame_start_ns + 2'500'000'000ull;
                    }
                }
                if (res.reload_packs_requested) {
                    pending_pack_reload = true;
                    pending_reload_keep_on_error = true;
                    pending_rescan_packs = true;
                }
                if (res.classic_graphics_changed) {
                    classic_graphics = settings_menu.classic_graphics();
                    sync_menu_style();
                    input_proxy.set_block_legacy_display_keys(!classic_graphics);
                    show_mode_toast(frame_start_ns);
                }
                if (res.debug_overlay_changed) {
                    debug_overlay_open = settings_menu.debug_overlay();
                }
                if (!res.notice_text.empty()) {
                    status_msg = res.notice_text;
                    status_until_ns = frame_start_ns + 2'000'000'000ull;
                } else if (res.save_requested && !res.packs_changed &&
                           !(ctx.game.in_race != 0 &&
                             (res.track_overrides_changed || res.car_overrides_changed))) {
                    status_msg = "SETTINGS SAVED";
                    status_until_ns = frame_start_ns + 2'000'000'000ull;
                }
                if (res.save_requested) {
                    settings_menu.mark_saved();
                }
                if (res.close_requested) {
                    close = true;
                }
            };

            if (!close && gl_active && window) {
                int fb_w = 0, fb_h = 0;
                SDL_GetWindowSizeInPixels(window, &fb_w, &fb_h);
                const bool paused_race_settings = is_gpu_race_active();
                for (const auto& me : sdl_input.mouse_events) {
                    const auto hit = ui_renderer.hit_test_settings(
                        fb_w, fb_h, me.x, me.y, settings_menu, paused_race_settings);
                    if (hit.item_index >= 0) {
                        settings_menu.select_row(hit.item_index);
                        if (me.clicked) {
                            process_settings_result(settings_menu.handle_mouse_click(hit));
                            if (close) break;
                        }
                    }
                }
            }
            sdl_input.mouse_events.clear();

            for (char digit : sdl_input.menu_digits) {
                if (close) break;
                process_settings_result(settings_menu.handle_digit(digit));
            }
            sdl_input.menu_digits.clear();

            for (MenuInput mi : sdl_input.menu_inputs) {
                if (close) break;
                process_settings_result(settings_menu.handle_input(mi));
            }
            sdl_input.menu_inputs.clear();
            if (pending_pack_reload && gl_active) {
                if (pending_rescan_packs) {
                    settings_menu.set_available_packs(build_pack_menu_entries());
                }
                const auto rr = reload_enhanced_packs(
                    gl_api, current_pack_options(), artwork_store, hd_menu_renderer, race_renderer,
                    ui_renderer, pending_reload_keep_on_error, &media_targets, &texture_store,
                    &pack_custom_content);
                for (const auto& message : rr.diagnostics) {
                    std::cerr << "Asset pack reload: " << message << '\n';
                }
                if (rr.applied) {
                    settings_menu.set_available_tracks(build_track_override_entries());
                    settings_menu.set_available_cars(build_car_override_entries());
                    if (ctx.game.menu_state == 1 && ctx.game.in_race == 0 && ctx.services.vfs) {
                        (void)ctx.menu_samples.load_bank(*ctx.services.vfs, "BALTAZAR/DATA/SOUND",
                                                         0);
                    }
                    if (ctx.game.in_race == 0 && ctx.game.race_load_stage == 0) {
                        pending_custom_session_sync = false;
                        last_lan_active = compute_lan_active();
                        sync_custom_session();
                    } else {
                        pending_custom_session_sync = true;
                    }
                }
                if (rr.applied && !explicit_music_source && !ctx.game.in_race) {
                    (void)engine.check_cd_media_present();
                    (void)engine.init_cd_tracks();
                }
                hd_menu_renderer.set_artwork_enabled(!classic_graphics);
                race_renderer.set_artwork_enabled(!classic_graphics);
                ui_renderer.set_font_overrides_enabled(!classic_graphics);
                if (!rr.applied) {
                    status_msg = "RELOAD FAILED - KEPT PREVIOUS PACKS";
                    if (!ctx.game.in_race) menu_sfx.play(rd::ui::MenuSoundEvent::error);
                } else if (pending_rescan_packs) {
                    status_msg = rr.had_warnings ? "PACKS RELOADED (WARNINGS)" : "PACKS RELOADED";
                } else {
                    status_msg = rr.had_warnings ? "PACKS UPDATED (WARNINGS)" : "PACKS UPDATED";
                }
                status_until_ns = frame_start_ns + 2'000'000'000ull;
            }
            if (close) set_settings_open(false, false, !played_close_sfx);
        } else {
            // Check F1 / R3 instant graphics toggle and F2 / Gamepad Back settings toggle
            const bool gfx_toggle = input_proxy.consume_graphics_toggle() ||
                                    sdl_input.gamepad_graphics_toggle_requested;
            sdl_input.gamepad_graphics_toggle_requested = false;
            if (gfx_toggle && !is_classic_3dfx) {
                if (is_gpu_race_active()) {
                    classic_graphics = !classic_graphics;
                    if (classic_graphics && free_cam.active) {
                        set_free_cam(false, frame_start_ns, false);
                    }
                    input_proxy.set_block_legacy_display_keys(!classic_graphics);
                    if (opts.tick_limit == 0) {
                        race_wipe_active = true;
                        race_wipe_to_hd = !classic_graphics;
                        race_wipe_pixelated = classic_graphics;
                        race_wipe_t = 0.0f;
                    }
                    if (!classic_graphics) {
                        enh_profile.config().classic_resolution =
                            classic_resolution_from_core_mode(ctx.world.settings.resolution_mode);
                        clamp_core_race_display();
                        last_classic_w = 0;
                        last_classic_h = 0;
                    } else {
                        sync_core_classic_resolution(enh_profile.config().classic_resolution, true);
                        if (ctx.world.raster.display_dirty) {
                            const auto [tw, th] = classic_resolution_dims(
                                classic_resolution_from_core_mode(ctx.world.settings.resolution_mode));
                            last_classic_w = tw;
                            last_classic_h = th;
                        } else {
                            last_classic_w = ctx.primary_surface.width;
                            last_classic_h = ctx.primary_surface.height;
                        }
                    }
                    show_mode_toast(frame_start_ns, true);
                } else if (gl_active && HdInGameMenuRenderer::can_toggle_graphics(ctx)) {
                    classic_graphics = !classic_graphics;
                    if (opts.tick_limit == 0 && !video_proxy.last_frame().pixels.empty()) {
                        menu_wipe_state = MenuWipe::toggle;
                        menu_wipe_t = 0.0f;
                    }
                    show_mode_toast(frame_start_ns, false);
                }
                sync_menu_style();
            }
            const bool toggle = input_proxy.consume_settings_toggle() || sdl_input.gamepad_toggle_requested;
            sdl_input.gamepad_toggle_requested = false;
            if (toggle && !is_classic_3dfx) {
                set_settings_open(true, false);
            }
            const bool perf_toggle =
                input_proxy.consume_perf_toggle() || sdl_input.f3_toggle_requested;
            sdl_input.f3_toggle_requested = false;
            if (perf_toggle) {
                perf_overlay_open = !perf_overlay_open;
                enh_profile.config().perf_overlay = perf_overlay_open;
            }
            const bool dbg_toggle =
                input_proxy.consume_debug_toggle() || sdl_input.f11_toggle_requested;
            sdl_input.f11_toggle_requested = false;
            if (dbg_toggle) {
                debug_overlay_open = !debug_overlay_open;
            }
            const bool fc_toggle =
                input_proxy.consume_free_cam_toggle() || sdl_input.f10_toggle_requested;
            sdl_input.f10_toggle_requested = false;
            if (fc_toggle && !is_classic_3dfx) {
                if (free_cam.active) {
                    set_free_cam(false, frame_start_ns, true);
                } else if (is_gpu_race_active() && !classic_graphics) {
                    set_free_cam(true, frame_start_ns, true);
                } else if (is_gpu_race_active() && classic_graphics) {
                    show_toast(frame_start_ns, "FREE CAM REQUIRES ENHANCED GRAPHICS (F1)", true);
                }
            }
            if (input_proxy.consume_screenshot_request() || sdl_input.f12_screenshot_requested) {
                sdl_input.f12_screenshot_requested = false;
                screenshot_requested = true;
            }
            if (sdl_input.core_key_or_pad_activity ||
                ctx.menu.active_page != last_mouse_menu_page || !sdl_input.in_game_menu_mouse_active) {
                sdl_input.core_key_or_pad_activity = false;
                pending_mouse = {};
                if (ctx.menu.active_page != last_mouse_menu_page) {
                    last_mouse_menu_page = ctx.menu.active_page;
                    last_mouse_hover_row = -1;
                }
            }
            if (!settings_open && sdl_input.in_game_menu_mouse_active &&
                !sdl_input.mouse_events.empty() && window) {
                const bool busy_menu = ctx.menu.editing_name || ctx.menu.binding_key ||
                                       ctx.menu.pending_callback != 0 ||
                                       ctx.menu.opening_timer > 0.0 || ctx.menu.motion.conflict != 0;
                if (!busy_menu && enhanced_in_game_menu.sync(ctx)) {
                    int fb_w = 0, fb_h = 0;
                    SDL_GetWindowSizeInPixels(window, &fb_w, &fb_h);
                    for (const auto& me : sdl_input.mouse_events) {
                        if (enhanced_in_game_menu.is_info_page()) {
                            if (me.clicked) {
                                pending_mouse = {ctx.menu.active_page, -1, EnhancedInputProxy::kScanEnter};
                            }
                            continue;
                        }
                        if (enhanced_in_game_menu.is_car_select_page()) {
                            if (me.clicked) {
                                rd::ui::PixelRect c = ui_renderer.in_game_menu_canvas();
                                if (c.w <= 0 || c.h <= 0) {
                                    const i32 unit = std::max<i32>(1, std::min(fb_w / 4, fb_h / 3));
                                    c = {(fb_w - unit * 4) / 2, (fb_h - unit * 3) / 2, unit * 4,
                                         unit * 3};
                                }
                                const u8 scan = EnhancedInGameMenu::hit_test_car_select_click(
                                    c.x, c.y, c.w, c.h, me.x, me.y);
                                if (scan != 0) pending_mouse = {ctx.menu.active_page, -1, scan};
                            }
                            continue;
                        }
                        const auto hit = ui_renderer.hit_test_in_game_menu(
                            fb_w, fb_h, me.x, me.y, enhanced_in_game_menu);
                        if (hit.item_index < 0 ||
                            !enhanced_in_game_menu.item_enabled(hit.item_index)) {
                            continue;
                        }
                        if (me.clicked) {
                            const u8 scan = enhanced_in_game_menu.click_action_scancode(
                                hit.item_index, hit.zone == rd::ui::MenuHitZone::value_left);
                            if (scan != 0) {
                                last_mouse_hover_row = hit.item_index;
                                pending_mouse = {ctx.menu.active_page, hit.item_index, scan};
                            }
                        } else if (hit.item_index != last_mouse_hover_row) {
                            last_mouse_hover_row = hit.item_index;
                            if (hit.item_index != ctx.menu.selected_item) {
                                pending_mouse = {ctx.menu.active_page, hit.item_index, 0};
                            }
                        }
                    }
                }
            }
            sdl_input.mouse_events.clear();
        }

        if (free_cam.active && (!is_gpu_race_active() || classic_graphics)) {
            set_free_cam(false, frame_start_ns, false);
        }
        if (free_cam.active && !settings_open && sdl_input.active) {
            if (sdl_input.free_cam_reset_requested) {
                sdl_input.free_cam_reset_requested = false;
                free_cam.sync_from_camera(current_view0_camera());
            }
            if (sdl_input.mouse_wheel_y != 0.0f) {
                free_cam.adjust_speed(sdl_input.mouse_wheel_y);
                sdl_input.mouse_wheel_y = 0.0f;
            }
            if (sdl_input.mouse_rel_x != 0.0f || sdl_input.mouse_rel_y != 0.0f) {
                free_cam.apply_mouse_look(sdl_input.mouse_rel_x, sdl_input.mouse_rel_y);
                sdl_input.mouse_rel_x = 0.0f;
                sdl_input.mouse_rel_y = 0.0f;
            }
            const auto& k = sdl_input.fc_keys;
            const f64 fwd = ((k.w || k.up) ? 1.0 : 0.0) - ((k.s || k.down) ? 1.0 : 0.0);
            const f64 rgt = ((k.d || k.right) ? 1.0 : 0.0) - ((k.a || k.left) ? 1.0 : 0.0);
            const f64 vert = ((k.e || k.space) ? 1.0 : 0.0) - ((k.q || k.c) ? 1.0 : 0.0);
            const bool boost = k.lshift || k.rshift;
            const bool slow = k.lctrl || k.rctrl;
            free_cam.step_movement(fwd, rgt, vert, static_cast<f64>(dt_ns) * 1e-9, boost, slow);
        }

        const auto mode = current_tick_mode();
        clock.set_frozen(mode == TickMode::frozen);

        const u64 t_sim_start = SDL_GetTicksNS();
        i32 sim_steps_this_frame = 0;
        if (mode != TickMode::frozen) {
            const bool race_timed = mode == TickMode::race;
            if (race_timed && !was_racing_timed) {
                clock.enter_race_mode();
            }
            was_racing_timed = race_timed;

            auto run_one_tick = [&]() -> bool {
                if (ctx.game.in_race == 0 && ctx.game.race_load_stage == 0 &&
                    ctx.menu.pending_callback == 0) {
                    const bool lan_now = compute_lan_active();
                    if (pending_custom_session_sync || lan_now != last_lan_active) {
                        pending_custom_session_sync = false;
                        last_lan_active = lan_now;
                        sync_custom_session();
                    }
                }
                if (pending_exit_page_10) {
                    if (ctx.menu.active_page != 10 || --exit_page_10_guard <= 0) {
                        pending_exit_page_10 = false;
                    } else if (ctx.menu.control_delay == 0 && !input_proxy.has_injected_events()) {
                        input_proxy.inject_key_tap(EnhancedInputProxy::kScanEsc);
                    }
                } else if (const u8 scan = pending_mouse.next_scan(
                               ctx.menu, input_proxy.has_injected_events())) {
                    input_proxy.inject_key_tap(scan);
                }
                if (ctx.game.race_load_stage == 2) {
                    sync_core_classic_resolution(enh_profile.config().classic_resolution, false);
                }
                clamp_core_race_display();
                // Keep the software side live during wipes. The initial Lisa
                // texture passes consume RNG even when their pixels are hidden.
                const bool hd = gl_active && !classic_graphics;
                ctx.services.skip_software_race_render =
                    hd && !race_wipe_active && is_gpu_race_active() &&
                    EnhancedVideoProxy::can_skip_race_raster(ctx);
                const auto* models = ctx.menu_graphics.models.get();
                ctx.services.skip_software_menu_3d =
                    hd && menu_wipe_state == MenuWipe::none &&
                    hd_menu_renderer.assets_loaded() && HdInGameMenuRenderer::can_render_hd(ctx) &&
                    models && models->scene.textures.touch_iteration == 0;
                if (current_tick_mode() == TickMode::race) interp.capture_before_tick(ctx);
                if (!engine.tick()) {
                    if (!sdl_input.quit && !ctx.menu.exit_requested) {
                        throw std::runtime_error("Frame failed " + ctx.world.load_error);
                    }
                    running = false;
                    return false;
                }
                if (ctx.game.in_race != 0) {
                    if (++race_surface_generation == 0) race_surface_generation = 1;
                }
                if (ctx.game.in_race != 0 && ctx.world.timing.active) {
                    interp.capture_after_tick(ctx);
                } else {
                    interp.reset();
                }
                if (ctx.menu.callback == 4 || ctx.menu.callback == 5) {
                    if (custom_session.active()) {
                        std::string err;
                        if (!custom_session.handle_menu_reset(ctx.menu.callback == 5, ctx.menu,
                                                              enh_profile, &err)) {
                            std::cerr << "Failed resetting custom session records: " << err << '\n';
                        }
                    } else {
                        profile.store(engine, ctx.menu.callback == 5);
                    }
                }
                if (opts.tick_limit) {
                    intro_frames = std::max(intro_frames, ctx.intro.frame);
                    if (ctx.game.in_race && !ctx.world.physics.empty()) {
                        peak_speed = std::max(peak_speed, std::abs(ctx.world.physics[0].speed));
                    }
                }
                ++ticks;
                ++sim_steps_this_frame;
                ++sim_hz_window_ticks;
                if (!is_classic_3dfx && ctx.game.menu_state == 1 && !ctx.game.in_race &&
                    ctx.menu.active_page == 10 && !settings_open && !pending_exit_page_10) {
                    set_settings_open(true, true);
                    return false;
                }
                return true;
            };

            if (opts.tick_limit) {
                if (race_timed) clock.advance_one_race_step();
                else if (mode == TickMode::realtime) clock.advance_realtime_ns(kMenuTickNs);
                run_one_tick();
            } else if (race_timed) {
                const int steps = clock.accumulate_race_ns(dt_ns);
                for (int s = 0; s < steps && running && current_tick_mode() == TickMode::race; ++s) {
                    clock.advance_one_race_step();
                    if (!run_one_tick()) break;
                }
            } else {
                if (mode == TickMode::realtime) clock.advance_realtime_ns(dt_ns);
                menu_accum_ns += std::min(dt_ns, kMenuTickNs * 4);
                if (menu_accum_ns >= kMenuTickNs) {
                    menu_accum_ns %= kMenuTickNs;
                    run_one_tick();
                }
            }
            if (classic_graphics && is_gpu_race_active() && ctx.primary_surface.width > 0 &&
                ctx.primary_surface.height > 0 &&
                (ctx.primary_surface.width != last_classic_w ||
                 ctx.primary_surface.height != last_classic_h)) {
                enh_profile.config().classic_resolution =
                    classic_resolution_from_core_mode(ctx.world.settings.resolution_mode);
                if (last_classic_w != 0) show_mode_toast(frame_start_ns);
                last_classic_w = ctx.primary_surface.width;
                last_classic_h = ctx.primary_surface.height;
            }
        }

        const f64 sim_ms = static_cast<f64>(SDL_GetTicksNS() - t_sim_start) * 1e-6;

        const u64 t_aud_start = SDL_GetTicksNS();
        sdl_audio.fill_audio(engine);
        const f64 audio_ms = static_cast<f64>(SDL_GetTicksNS() - t_aud_start) * 1e-6;
        if (debug) debug->poll(ctx);

        // An occluded Wayland window can wait indefinitely for a frame callback.
        // Keep the LAN simulation and audio running without a blocking swap.
        if (!sdl_input.active && !opts.tick_limit) {
            SDL_WaitEventTimeout(nullptr, 12);
            continue;
        }

        // Update rolling performance metrics (EMA + 120-frame ring buffer)
        const f64 dt_ms = static_cast<f64>(dt_ns) * 1e-6;
        if (dt_ns > 0 && dt_ms < 2000.0) {
            perf_data.frame_history_ms[perf_data.history_head] = static_cast<f32>(dt_ms);
            perf_data.history_head = (perf_data.history_head + 1) % PerfOverlayData::kHistorySize;
            if (perf_data.history_count < PerfOverlayData::kHistorySize) {
                ++perf_data.history_count;
            }
            if (!perf_ema_init) {
                perf_data.frame_ms = dt_ms;
                perf_data.sim_ms = sim_ms;
                perf_data.audio_ms = audio_ms;
                perf_data.ui_ms = prev_ui_ms;
                perf_data.swap_ms = prev_swap_ms;
                perf_data.pace_ms = prev_pace_ms;
                perf_ema_init = true;
            } else {
                constexpr f64 kEma = 0.1;
                perf_data.frame_ms += (dt_ms - perf_data.frame_ms) * kEma;
                perf_data.sim_ms += (sim_ms - perf_data.sim_ms) * kEma;
                perf_data.audio_ms += (audio_ms - perf_data.audio_ms) * kEma;
                perf_data.ui_ms += (prev_ui_ms - perf_data.ui_ms) * kEma;
                perf_data.swap_ms += (prev_swap_ms - perf_data.swap_ms) * kEma;
                perf_data.pace_ms += (prev_pace_ms - perf_data.pace_ms) * kEma;
            }
            perf_data.fps = perf_data.frame_ms > 0.001 ? (1000.0 / perf_data.frame_ms) : 0.0;
        }
        perf_data.sim_steps_last = sim_steps_this_frame;
        if (frame_start_ns > sim_hz_window_start_ns + 500'000'000ull) {
            const f64 win_s = static_cast<f64>(frame_start_ns - sim_hz_window_start_ns) * 1e-9;
            perf_data.sim_hz = win_s > 0.0 ? (static_cast<f64>(sim_hz_window_ticks) / win_s) : 0.0;
            sim_hz_window_start_ns = frame_start_ns;
            sim_hz_window_ticks = 0;
        }

        if (gl_active && window) {
            int fb_w = 0, fb_h = 0;
            SDL_GetWindowSizeInPixels(window, &fb_w, &fb_h);
            const bool gpu_race_active = is_gpu_race_active();
            bool drew_menu_settings_screen = false;
            f64 alpha_used = 1.0;
            const u64 t_ren_start = SDL_GetTicksNS();
            const auto& cfg = classic_graphics ? classic_cfg : enh_profile.config();
            if (gpu_race_active) {
                menu_wipe_state = MenuWipe::none;
                const f64 dt_s = static_cast<f64>(dt_ns) * 1e-9;
                const u32 sw =
                    ctx.primary_surface.width > 0 ? static_cast<u32>(ctx.primary_surface.width) : 0u;
                const u32 sh =
                    ctx.primary_surface.height > 0 ? static_cast<u32>(ctx.primary_surface.height) : 0u;
                const u64 classic_key =
                    (1ull << 62) | (race_surface_generation & ((1ull << 62) - 1ull));
                const bool freeze_interp = current_tick_mode() != TickMode::race ||
                                           !enh_profile.config().interpolation ||
                                           opts.tick_limit != 0;
                alpha_used = freeze_interp ? 1.0 : clock.interpolation_alpha(true);

                // A toggle can arrive between simulation ticks. Continue to
                // display HD until a tick has populated the Classic buffer.
                const bool classic_ready = !ctx.services.skip_software_race_render;
                bool drew_race_wipe = false;
                if (race_wipe_active && classic_ready) {
                    race_wipe_t +=
                        static_cast<f32>(std::clamp(dt_s, 0.0, 0.05)) / kModeToggleWipeDuration;
                    if (race_wipe_t >= 1.0f) {
                        race_wipe_active = false;
                    } else if (wipe_targets.ensure(gl_api, fb_w, fb_h)) {
                        ui_renderer.draw_indexed_4_3(fb_w, fb_h, sw, sh,
                                                     ctx.primary_surface.pixels,
                                                     ctx.primary_surface.palette, classic_key,
                                                     MenuFilter::nearest, wipe_targets.fbo[0]);
                        race_renderer.set_artwork_enabled(true);
                        ui_renderer.set_font_overrides_enabled(true);
                        RaceRenderTarget wipe_hd_target{wipe_targets.fbo[1], true, nullptr};
                        wipe_hd_target.glide = enhanced_glide_options();
                        race_renderer.render_race(
                            ctx, fb_w, fb_h, cfg, &interp, alpha_used, wipe_hd_target);
                        race_renderer.set_artwork_enabled(!classic_graphics);
                        ui_renderer.set_font_overrides_enabled(!classic_graphics);
                        const GLuint from_tex =
                            race_wipe_to_hd ? wipe_targets.tex[0] : wipe_targets.tex[1];
                        const GLuint to_tex =
                            race_wipe_to_hd ? wipe_targets.tex[1] : wipe_targets.tex[0];
                        menu_wipe.draw_cross_wipe(fb_w, fb_h, from_tex, to_tex, race_wipe_t, 0,
                                                  race_wipe_pixelated);
                        drew_race_wipe = true;
                    }
                }

                if (!drew_race_wipe) {
                    if (classic_graphics && classic_ready) {
                        ui_renderer.draw_indexed_4_3(fb_w, fb_h, sw, sh, ctx.primary_surface.pixels,
                                                     ctx.primary_surface.palette, classic_key,
                                                     MenuFilter::nearest);
                    } else {
                        gfx::LisaCamera free_cam_lisa{};
                        RaceRenderTarget race_target{};
                        if (is_classic_3dfx) {
                            race_target.glide = {true, true};
                            race_renderer.render_race(ctx, fb_w, fb_h, cfg, nullptr, 1.0,
                                                      race_target);
                        } else {
                            race_target.glide = current_glide_options();
                            if (free_cam.active) {
                                free_cam_lisa = free_cam.to_lisa_camera();
                                race_target.draw_hud = false;
                                race_target.camera_override = &free_cam_lisa;
                            }
                            race_renderer.render_race(ctx, fb_w, fb_h, cfg, &interp,
                                                      alpha_used, race_target);
                        }
                    }
                }
            } else {
                interp.reset();
                race_wipe_active = false;
                const f64 dt_s = static_cast<f64>(dt_ns) * 1e-9;
                if (!settings_open) {
                    settings_time_s += dt_s;
                }
                if (is_classic_3dfx) {
                    const bool drew_3dfx_menu =
                        HdInGameMenuRenderer::can_render_hd(ctx) &&
                        hd_menu_renderer.render_classic_3dfx(ctx, fb_w, fb_h, dt_s, 0);
                    if (!drew_3dfx_menu) {
                        ui_renderer.draw_frame_4_3(fb_w, fb_h, video_proxy.last_frame(),
                                                   MenuFilter::nearest);
                    }
                } else {
                const bool classic_ready = !ctx.menu_graphics.gpu_menu_active;
                const bool can_render_hd = HdInGameMenuRenderer::can_render_hd(ctx);
                const bool want_hd = (!classic_graphics || !classic_ready) && can_render_hd;
                const auto b_aspect =
                    (cfg.menu_backdrop_aspect == MenuBackdropAspect::aspect_4_3)
                        ? rd::ui::BackdropAspect::aspect_4_3
                        : rd::ui::BackdropAspect::cover;
                auto render_hd_menu = [&](GLuint target_fbo) {
                    return hd_menu_renderer.render(ui_renderer, enhanced_in_game_menu, ctx, fb_w,
                                                   fb_h, cfg, dt_s, target_fbo, settings_time_s,
                                                   enhanced_glide_options());
                };

                menu_wipe_state = menu_wipe_for_frame(
                    menu_wipe_state, ctx, opts.tick_limit == 0 && !classic_graphics &&
                    !settings_open && can_render_hd && !video_proxy.last_frame().pixels.empty());

                bool drew_cross_wipe = false;
                if (classic_ready && (menu_wipe_state == MenuWipe::startup ||
                                      menu_wipe_state == MenuWipe::toggle)) {
                    const f32 duration = menu_wipe_state == MenuWipe::startup
                                             ? kMenuLoadWipeDuration : kModeToggleWipeDuration;
                    menu_wipe_t += static_cast<f32>(std::clamp(dt_s, 0.0, 0.05)) / duration;
                    if (menu_wipe_t >= 1.0f || !can_render_hd) {
                        menu_wipe_state = MenuWipe::none;
                    } else if (wipe_targets.ensure(gl_api, fb_w, fb_h)) {
                        ui_renderer.draw_frame_4_3(fb_w, fb_h, video_proxy.last_frame(),
                                                   cfg.menu_filter, wipe_targets.fbo[0]);
                        // The HD side of a switch to Classic still uses the pack artwork.
                        hd_menu_renderer.set_artwork_enabled(true);
                        const bool drew_hd = render_hd_menu(wipe_targets.fbo[1]);
                        hd_menu_renderer.set_artwork_enabled(!classic_graphics);
                        if (drew_hd) {
                            const GLuint from_tex =
                                classic_graphics ? wipe_targets.tex[1] : wipe_targets.tex[0];
                            const GLuint to_tex =
                                classic_graphics ? wipe_targets.tex[0] : wipe_targets.tex[1];
                            menu_wipe.draw_cross_wipe(fb_w, fb_h, from_tex, to_tex, menu_wipe_t, 0,
                                                      classic_graphics);
                            drew_cross_wipe = true;
                        } else {
                            menu_wipe_state = MenuWipe::none;
                        }
                    }
                }

                if (!drew_cross_wipe) {
                    bool drew_hd_menu = false;
                    if (settings_open && can_render_hd && hd_menu_renderer.assets_loaded()) {
                        const std::string_view msg =
                            (frame_start_ns < status_until_ns) ? std::string_view(status_msg)
                                                               : std::string_view{};
                        hd_menu_renderer.backdrop().advance(dt_s);
                        drew_hd_menu = ui_renderer.draw_settings_screen(
                            hd_menu_renderer.pipeline(), hd_menu_renderer.backdrop(),
                            hd_menu_renderer.band_compositor(), fb_w, fb_h, settings_menu, b_aspect,
                            0.0f, msg, settings_time_s, current_glide_options());
                        drew_menu_settings_screen = drew_hd_menu;
                    } else if (want_hd) {
                        drew_hd_menu = render_hd_menu(0);
                    }
                    if (!drew_hd_menu) {
                        bool drew_hd_intro = false;
                        if (!classic_graphics && ctx.intro.elapsed > 0.0) {
                            const auto fade = rd::assets::evaluate_intro_fade(ctx.intro.elapsed,
                                                                              ctx.intro.frame);
                            if (fade.draw_movie) {
                                const auto coord = rd::assets::map_intro_frame(ctx.intro.frame);
                                u64 cache_key = 0;
                                if (const auto* frame_img = intro_source.get_frame(
                                        coord.clip_index, coord.clip_frame, &cache_key)) {
                                    ui_renderer.draw_rgba_4_3(
                                        fb_w, fb_h, static_cast<u32>(frame_img->width),
                                        static_cast<u32>(frame_img->height), frame_img->pixels,
                                        cache_key, cfg.menu_filter, fade.r, fade.g, fade.b,
                                        fade.mix_t, 0);
                                    drew_hd_intro = true;
                                }
                            }
                        }
                        if (!drew_hd_intro) {
                            if (classic_graphics ||
                                !hd_menu_renderer.render_loading(ui_renderer, ctx,
                                                                 video_proxy.last_frame(), fb_w,
                                                                 fb_h, cfg, 0)) {
                                ui_renderer.draw_frame_4_3(fb_w, fb_h, video_proxy.last_frame(),
                                                           cfg.menu_filter);
                            }
                        }
                    }
                }
                }
            }
            const f64 render_ms = static_cast<f64>(SDL_GetTicksNS() - t_ren_start) * 1e-6;
            if (!perf_ema_init) {
                perf_data.render_ms = render_ms;
            } else {
                perf_data.render_ms += (render_ms - perf_data.render_ms) * 0.1;
            }

            const u64 t_ui_start = SDL_GetTicksNS();
            const bool can_toggle_menu =
                !gpu_race_active && HdInGameMenuRenderer::can_toggle_graphics(ctx);
            if (!is_classic_3dfx && !settings_open &&
                ((!ctx.game.in_race && ctx.game.menu_state == 1 && ctx.intro.elapsed == 0.0) ||
                 (ctx.game.in_race && ctx.platform.race_paused != 0))) {
                const bool show_race_hint = gpu_race_active && ctx.platform.race_paused != 0;
                const bool show_menu_hint = can_toggle_menu;
                ui_renderer.draw_settings_badge(fb_w, fb_h, sdl_input.any_gamepad(),
                                                show_race_hint || show_menu_hint,
                                                classic_graphics);
            }
            if (!settings_open && frame_start_ns < mode_toast_until_ns && !mode_toast_msg.empty()) {
                const u64 rem_ns = mode_toast_until_ns - frame_start_ns;
                const float toast_alpha =
                    (rem_ns < kModeToastFadeNs)
                        ? static_cast<float>(rem_ns) / static_cast<float>(kModeToastFadeNs)
                        : 1.0f;
                ui_renderer.draw_mode_toast(fb_w, fb_h, mode_toast_msg, mode_toast_classic,
                                            toast_alpha);
            }
            if (settings_open && !drew_menu_settings_screen) {
                const std::string_view msg =
                    (frame_start_ns < status_until_ns) ? std::string_view(status_msg)
                                                       : std::string_view{};
                ui_renderer.draw_settings_overlay(fb_w, fb_h, settings_menu, msg,
                                                  gpu_race_active, settings_time_s);
            }
            if (perf_overlay_open) {
                // Compute rolling min/max/1%-low FPS from frame history
                const std::size_t n = perf_data.history_count;
                if (n > 0) {
                    std::array<f32, PerfOverlayData::kHistorySize> sorted{};
                    for (std::size_t i = 0; i < n; ++i) sorted[i] = perf_data.frame_history_ms[i];
                    std::sort(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(n));
                    perf_data.frame_min_ms = sorted[0];
                    perf_data.frame_max_ms = sorted[n - 1];
                    const std::size_t p99_idx = std::min(n - 1, (n * 99) / 100);
                    perf_data.fps_1pct_low =
                        sorted[p99_idx] > 0.001f ? (1000.0 / static_cast<f64>(sorted[p99_idx])) : 0.0;
                }
                perf_data.interp_alpha = alpha_used;
                perf_data.has_race_stats = gpu_race_active && !classic_graphics;
                if (perf_data.has_race_stats) {
                    perf_data.race = race_renderer.last_stats();
                }

                const auto& cfg = enh_profile.config();
                const u64 tgt_ns = target_frame_ns(window, cfg);
                perf_data.target_frame_ms =
                    tgt_ns > 0 ? static_cast<f32>(static_cast<f64>(tgt_ns) * 1e-6) : 16.67f;
                float refresh_hz = 60.0f;
                if (const SDL_DisplayMode* dm =
                        SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window))) {
                    if (dm->refresh_rate > 1.0f) refresh_hz = dm->refresh_rate;
                }
                int actual_swap = 0;
                SDL_GL_GetSwapInterval(&actual_swap);

                char info_buf[192];
                const i32 rw = perf_data.has_race_stats ? perf_data.race.render_w : fb_w;
                const i32 rh = perf_data.has_race_stats ? perf_data.race.render_h : fb_h;
                std::snprintf(info_buf, sizeof(info_buf), "Win %dx%d -> FBO %dx%d @ %.0fHz (%s)",
                              fb_w, fb_h, rw, rh, refresh_hz, display_mode_short(cfg.display_mode));
                perf_data.display_info = info_buf;

                std::snprintf(info_buf, sizeof(info_buf),
                              "%s | Lim:%s | VSync:%s(%d) | Int:%s(%.2f) | HUD:%dx",
                              cfg.aspect_mode == AspectMode::hor_plus ? "Hor+" : "4:3",
                              fps_limit_short(cfg.fps_limit), vsync_short(cfg.vsync), actual_swap,
                              cfg.interpolation ? "On" : "Off", alpha_used,
                              perf_data.has_race_stats ? perf_data.race.hud_scale : 1);
                perf_data.settings_info = info_buf;

                if (gpu_race_active) {
                    const std::string_view tname =
                        ctx.world.track.name.empty() ? std::string_view("RACE") : ctx.world.track.name;
                    if (classic_graphics) {
                        std::snprintf(info_buf, sizeof(info_buf),
                                      "Race: %.*s [Classic %dx%d] %s%s",
                                      static_cast<int>(tname.size()), tname.data(),
                                      ctx.primary_surface.width, ctx.primary_surface.height,
                                      ctx.world.settings.game_splitscreen ? "Split" : "Solo",
                                      ctx.platform.race_paused ? " (PAUSED)" : "");
                    } else if (is_classic_3dfx) {
                        std::snprintf(info_buf, sizeof(info_buf),
                                      "Race: %.*s [Classic 3Dfx 640x480] %s%s",
                                      static_cast<int>(tname.size()), tname.data(),
                                      (perf_data.race.view_count == 2) ? "Split" : "Solo",
                                      ctx.platform.race_paused ? " (PAUSED)" : "");
                    } else {
                        const char* mode_tag =
                            race_renderer.last_frame_3dfx()
                                ? "Enhanced 3Dfx"
                                : (current_glide_options().bilinear_filter ? "Enhanced Bilinear"
                                                                           : "Enhanced RG8UI");
                        std::snprintf(info_buf, sizeof(info_buf),
                                      "Race: %.*s [%s] %s%s",
                                      static_cast<int>(tname.size()), tname.data(), mode_tag,
                                      (perf_data.race.view_count == 2) ? "Split" : "Solo",
                                      ctx.platform.race_paused ? " (PAUSED)" : "");
                    }
                    perf_data.scene_info = info_buf;
                } else if (ctx.game.in_race) {
                    perf_data.scene_info = "Race Loading";
                } else if (ctx.intro.elapsed > 0.0 || ctx.intro.requested) {
                    perf_data.scene_info = "Intro";
                } else {
                    const bool hd_menu_active =
                        !classic_graphics && HdInGameMenuRenderer::can_render_hd(ctx);
                    std::snprintf(info_buf, sizeof(info_buf), "Menu (page %d, %s)",
                                  ctx.menu.active_page, hd_menu_active ? "HD" : "Classic");
                    perf_data.scene_info = info_buf;
                }
                ui_renderer.draw_perf_overlay(fb_w, fb_h, perf_data);
            }
            if (debug_overlay_open) {
                constexpr f64 kRadToDeg = 180.0 / 3.14159265358979323846;
                const auto& cfg = enh_profile.config();
                const auto& w = ctx.world;

                DebugOverlayData dbg{};
                dbg.in_race = gpu_race_active;
                dbg.classic_graphics = classic_graphics;
                dbg.paused = ctx.platform.race_paused != 0;
                dbg.split_screen = (w.settings.game_splitscreen != 0) && !w.timing.merged_view &&
                                   w.racers.size() >= 2 && w.cameras.size() >= 2;
                dbg.interp_enabled = cfg.interpolation;
                dbg.interp_alpha = alpha_used;
                dbg.free_cam_active = free_cam.active;
                dbg.free_cam_speed = free_cam.move_speed;
                dbg.track_index = w.track.index;
                dbg.track_name = std::string(w.track.name);
                dbg.menu_page = ctx.menu.active_page;
                dbg.menu_selection = ctx.menu.selected_item;
                dbg.win_w = fb_w;
                dbg.win_h = fb_h;
                dbg.classic_w = ctx.primary_surface.width;
                dbg.classic_h = ctx.primary_surface.height;
                dbg.aspect_label = (cfg.aspect_mode == AspectMode::hor_plus) ? "Hor+" : "4:3";
                dbg.app_ticks = ticks;
                dbg.race_ticks = w.timing.updates;
                dbg.physics_steps = w.timing.physics_steps;
                dbg.race_seconds = w.timing.seconds;
                dbg.race_elapsed = w.timing.elapsed;
                dbg.countdown = w.timing.countdown;
                dbg.ai_random = w.ai_random;

                dbg.has_race_stats = gpu_race_active && !classic_graphics;
                if (dbg.has_race_stats) {
                    dbg.race = race_renderer.last_stats();
                    dbg.render_w = dbg.race.render_w;
                    dbg.render_h = dbg.race.render_h;
                } else {
                    dbg.render_w = fb_w;
                    dbg.render_h = fb_h;
                }

                if (gpu_race_active) {
                    const auto& objs = ctx.lisa.spatial_objects;
                    dbg.spatial_slots = static_cast<u32>(objs.size());
                    u32 linked_cnt = 0;
                    for (const auto& o : objs) {
                        if (o.linked && !o.released && !o.binding.mesh.empty()) ++linked_cnt;
                    }
                    dbg.linked_spatial = linked_cnt;
                    dbg.lisa_visible_objects = ctx.lisa.camera.visible_object_count;
                    dbg.lisa_candidates = ctx.lisa.camera.candidate_count;
                    dbg.lisa_draw_commands = static_cast<i32>(ctx.lisa.draw_commands.size());

                    const int vc = dbg.split_screen ? 2 : 1;
                    dbg.view_count = vc;
                    for (int v = 0; v < vc; ++v) {
                        const std::size_t vi = static_cast<std::size_t>(v);
                        auto& vt = dbg.views[vi];
                        if (vi < w.racers.size()) {
                            const auto& r = w.racers[vi];
                            vt.car_x = r.pos_x;
                            vt.car_y = r.pos_y;
                            vt.car_z = r.pos_z;
                            vt.ground_y = r.ground_y;
                            vt.car_yaw_deg = r.yaw * kRadToDeg;
                            vt.car_pitch_deg = r.pitch * kRadToDeg;
                            vt.car_roll_deg = r.roll * kRadToDeg;
                            vt.gear = r.gear;
                            vt.lap = r.completed_laps;
                            vt.road_section = r.road_section_index;
                            vt.wheel_section = r.last_wheel_section;
                            vt.tracking_gate = r.tracking_gate;
                            vt.chassis_material = r.chassis_material;
                            vt.airborne = r.airborne != 0;
                            vt.offroad = r.offroad_ticks > 0;
                            vt.wrecked = r.in_wreck();
                            vt.rear_view = r.rear_view;
                        }
                        if (vi < w.physics.size()) {
                            vt.car_speed = w.physics[vi].speed;
                            vt.drift = w.physics[vi].drift_mode;
                        }
                        if (vi < w.wheel_surfaces.size()) {
                            for (const auto& ws : w.wheel_surfaces[vi]) {
                                if (ws.hit.object.value != 0) {
                                    vt.has_ground_hit = true;
                                    vt.ground_obj = ws.hit.object.value;
                                    vt.ground_section = ws.hit.section;
                                    vt.ground_kind = ws.hit.kind;
                                    vt.ground_material = ws.hit.material;
                                    break;
                                }
                            }
                        }
                        if (!vt.has_ground_hit && v == 0 && w.ground.result.object.value != 0) {
                            vt.has_ground_hit = true;
                            vt.ground_obj = w.ground.result.object.value;
                            vt.ground_section = w.ground.result.section;
                            vt.ground_kind = w.ground.result.kind;
                            vt.ground_material = w.ground.result.material;
                        }

                        gfx::LisaCamera cam = ctx.lisa.camera;
                        if (v == 0 && free_cam.active) {
                            cam = free_cam.to_lisa_camera();
                        } else if (!classic_graphics && interp.ready()) {
                            cam = interp.interpolated_camera(vi, alpha_used);
                        } else {
                            w.set_race_view(cam, vi);
                        }
                        vt.cam_x = cam.position[0];
                        vt.cam_y = cam.position[1];
                        vt.cam_z = cam.position[2];
                        vt.cam_rot_x = cam.rotation[0];
                        vt.cam_rot_y = cam.rotation[1];
                        vt.cam_rot_z = cam.rotation[2];
                        vt.cam_zoom = cam.zoom;
                        vt.lisa_vis_region = ctx.lisa.visibility_region;
                        vt.orbit_view = w.orbit_view;
                        vt.wave_view = w.wave_view;
                        vt.debug_camera = w.debug_camera != 0;
                        vt.cinematic = w.results.cinematic;
                        if (vi < w.cameras.size()) {
                            const auto& cc = w.cameras[vi];
                            vt.target_x = cc.target_pos[0];
                            vt.target_y = cc.target_pos[1];
                            vt.target_z = cc.target_pos[2];
                            vt.cam_region = cc.region;
                            vt.fov_preset = cc.camera_fov_preset;
                        }

                        // Find 3 closest linked track placements to car v
                        struct Cand {
                            f64 d2;
                            DebugNearPlacement info;
                        };
                        std::array<Cand, 3> best{};
                        int best_n = 0;
                        const auto& plcs = w.scene.placements;
                        const auto& plc_objs = w.track.placements.objects;
                        const f64 ref_x = (v == 0 && free_cam.active) ? free_cam.position[0] : vt.car_x;
                        const f64 ref_y = (v == 0 && free_cam.active) ? free_cam.position[1] : vt.car_y;
                        const f64 ref_z = (v == 0 && free_cam.active) ? free_cam.position[2] : vt.car_z;
                        for (std::size_t pi = 0; pi < plcs.size(); ++pi) {
                            const u32 h = plcs[pi].object.value;
                            if (h >= objs.size()) continue;
                            const auto& so = objs[h];
                            if (!so.linked || so.released || so.binding.mesh.empty()) continue;
                            const f64 dx = static_cast<f64>(so.position[0]) - ref_x;
                            const f64 dy = static_cast<f64>(so.position[1]) - ref_y;
                            const f64 dz = static_cast<f64>(so.position[2]) - ref_z;
                            const f64 d2 = dx * dx + dy * dy + dz * dz;
                            if (best_n < 3 || d2 < best[2].d2) {
                                DebugNearPlacement np{};
                                np.plc_index = static_cast<i32>(pi);
                                np.lisa_handle = h;
                                np.model_type = (pi < plc_objs.size()) ? plc_objs[pi].model_type : -1;
                                np.dist = static_cast<i32>(std::lround(std::sqrt(d2)));
                                int pos = best_n < 3 ? best_n++ : 2;
                                best[static_cast<std::size_t>(pos)] = {d2, np};
                                while (pos > 0 && best[static_cast<std::size_t>(pos)].d2 <
                                                      best[static_cast<std::size_t>(pos - 1)].d2) {
                                    std::swap(best[static_cast<std::size_t>(pos)],
                                              best[static_cast<std::size_t>(pos - 1)]);
                                    --pos;
                                }
                            }
                        }
                        vt.near_placement_count = best_n;
                        for (int i = 0; i < best_n; ++i) {
                            vt.near_placements[static_cast<std::size_t>(i)] =
                                best[static_cast<std::size_t>(i)].info;
                        }
                    }
                }
                ui_renderer.draw_debug_overlay(fb_w, fb_h, dbg);
            }
            if (screenshot_requested) {
                const auto shots_root =
                    (!profile_path.empty()
                         ? profile_path
                         : (opts.default_profile_fn ? opts.default_profile_fn()
                                                    : std::filesystem::path("."))) /
                    "screenshots";
                const std::string_view tag =
                    (gpu_race_active && !ctx.world.track.name.empty())
                        ? ctx.world.track.name
                        : std::string_view("MENU");
                std::filesystem::path saved_path;
                std::string shot_err;
                if (capture_gl_screenshot(gl_api, fb_w, fb_h, shots_root, tag, &saved_path,
                                          &shot_err)) {
                    std::cout << "Screenshot saved: " << saved_path.string() << '\n';
                    show_toast(frame_start_ns, "SAVED: " + saved_path.filename().string(), false);
                } else {
                    std::cerr << "Screenshot failed: " << shot_err << '\n';
                    show_toast(frame_start_ns, "SCREENSHOT FAILED", true);
                }
            }
            prev_ui_ms = static_cast<f64>(SDL_GetTicksNS() - t_ui_start) * 1e-6;

            const u64 t_swap_start = SDL_GetTicksNS();
            SDL_GL_SwapWindow(window);
            prev_swap_ms = static_cast<f64>(SDL_GetTicksNS() - t_swap_start) * 1e-6;
        }

        const u64 t_pace_start = SDL_GetTicksNS();
        if (!opts.tick_limit && running) {
            const auto& cfg = enh_profile.config();
            const u64 tgt_ns = target_frame_ns(window, cfg);
            const bool manual_pace =
                tgt_ns > 0 && (!gl_active || cfg.vsync == VsyncMode::off ||
                               (cfg.fps_limit != FpsLimit::match_display &&
                                cfg.fps_limit != FpsLimit::unlimited));
            if (manual_pace) {
                const u64 spent = SDL_GetTicksNS() - frame_start_ns;
                if (spent < tgt_ns) {
                    const u64 rem = tgt_ns - spent;
                    if (rem > 500'000ull) SDL_DelayPrecise(rem - 500'000ull);
                    while (true) {
                        const u64 now_ns = SDL_GetTicksNS();
                        if (now_ns - frame_start_ns >= tgt_ns) break;
                        if (tgt_ns - (now_ns - frame_start_ns) > 120'000ull) {
                            SDL_DelayPrecise(50'000ull);
                        }
                    }
                }
            }
        }
        prev_pace_ms = static_cast<f64>(SDL_GetTicksNS() - t_pace_start) * 1e-6;
    }

    if (opts.tick_limit) {
        std::cout << "ticks=" << ticks << " menu=" << ctx.menu.active_page
                  << " intro_frames=" << intro_frames << " peak_speed=" << peak_speed
                  << " renderer=" << (gl_active ? (is_classic_3dfx ? "opengl33_3dfx" : "opengl33") : "dummy")
                  << " race=" << ctx.game.in_race << " track=" << ctx.cd.current_track << '\n';
    }
    if (window) {
        SDL_SetWindowRelativeMouseMode(window, false);
    }
    if (!ctx.menu.exit_requested) {
        if (custom_session.active()) {
            std::string err;
            if (!custom_session.save_session_state(ctx.menu, enh_profile, -1, -1, &err)) {
                std::cerr << "Failed saving custom session state on exit: " << err << '\n';
            }
        } else {
            profile.store(engine);
        }
    }
    menu_sfx.shutdown();
    engine.shutdown();
    return 0;
}

} // namespace rd::enhanced
