#include "tcp_transport.hpp"
#include "main_menu.hpp"
#include "profile.hpp"
#include "headless_backend.hpp"
#include "sdl_backend.hpp"
#include <rd/assets/tfx_patch.hpp>
#include <rd/enhanced/enhanced_runner.hpp>
#include <rd/enhanced/enhanced_save.hpp>
#include <rd/launcher/launcher_config.hpp>
#include <rd/launcher/launcher_ui.hpp>
#include <rd/mod_tools/track_editor_session.hpp>
#include <rd/ui/ui_host.hpp>
#include <algorithm>
#include <cerrno>
#include <charconv>
#include <cstdio>
#include <cmath>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace {
std::filesystem::path default_profile() {
    auto* path = SDL_GetPrefPath("RacingDynamite", "RacingDynamite");
    if (!path) throw std::runtime_error(SDL_GetError());
    std::filesystem::path result(path);
    SDL_free(path);
    return result;
}

void capture(const std::filesystem::path& root, unsigned& sequence, std::span<const rd::u8> bytes) {
    std::filesystem::create_directories(root);
    // The original starts at IGN0.TGA each session. Preserve earlier captures.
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

int run(int argc, char** argv) {
    std::filesystem::path explicit_assets, explicit_3dfx_dir, music_dir, ghost, socket, profile_path;
    std::vector<std::filesystem::path> cli_packs;
    std::vector<std::filesystem::path> cli_track_overlays;
    bool intro = true;
    bool perf_overlay = false;
    bool force_launcher = false;
    bool net_configured = false;
    int initial_editor_track = 0;
    std::optional<rd::app::MainMenuChoice> requested_mode;
    unsigned limit = 0;
    rd::headless::TcpTransport net;
    using Setup = rd::hal::INetworkTransport::Setup;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if ((arg == "--host" || arg == "--join") && i + 1 < argc) {
            if (!net.configure(arg == "--host" ? Setup::host : Setup::join, argv[++i])) {
                std::cerr << "Expected one --host IPv4:PORT or --join IPv4:PORT\n";
                return 2;
            }
            net_configured = true;
            continue;
        }
        if (arg == "--no-intro")
            intro = false;
        else if (arg == "--perf-overlay")
            perf_overlay = true;
        else if (arg == "--launcher")
            force_launcher = true;
        else if (arg == "--mode" && i + 1 < argc) {
            const std::string_view mode = argv[++i];
            if (mode == "original")
                requested_mode = rd::app::MainMenuChoice::play_original;
            else if (mode == "3dfx")
                requested_mode = rd::app::MainMenuChoice::play_classic_3dfx;
            else if (mode == "enhanced")
                requested_mode = rd::app::MainMenuChoice::play_enhanced;
            else if (mode == "editor")
                requested_mode = rd::app::MainMenuChoice::track_editor;
            else {
                std::cerr << "Expected --mode original|3dfx|enhanced|editor\n";
                return 2;
            }
        } else if (arg == "--track" && i + 1 < argc) {
            const std::string_view value = argv[++i];
            int t = 0;
            auto result = std::from_chars(value.data(), value.data() + value.size(), t);
            if (result.ec != std::errc{} || result.ptr != value.data() + value.size() || t < 0 || t > 6) {
                std::cerr << "Expected --track 0..6\n";
                return 2;
            }
            initial_editor_track = t;
        } else if (arg == "--track-overlay" && i + 1 < argc && argv[i + 1][0] &&
                   !std::string_view(argv[i + 1]).starts_with("--")) {
            cli_track_overlays.emplace_back(argv[++i]);
        } else if (arg == "--debug-socket" && i + 1 < argc)
            socket = argv[++i];
        else if (arg == "--profile" && i + 1 < argc)
            profile_path = argv[++i];
        else if (arg == "--pack" && i + 1 < argc && argv[i + 1][0] &&
                 !std::string_view(argv[i + 1]).starts_with("--"))
            cli_packs.emplace_back(argv[++i]);
        else if (arg == "--assets" && i + 1 < argc) {
            explicit_assets = argv[++i];
            if (explicit_assets.empty()) {
                std::cerr << "Expected non-empty directory for --assets\n";
                return 2;
            }
        } else if (arg == "--3dfx-dir" && i + 1 < argc) {
            explicit_3dfx_dir = argv[++i];
            if (explicit_3dfx_dir.empty()) {
                std::cerr << "Expected non-empty directory for --3dfx-dir\n";
                return 2;
            }
        } else if (arg == "--music-dir" && i + 1 < argc)
            music_dir = argv[++i];
        else if (arg == "--race-ghost" && i + 1 < argc)
            ghost = argv[++i];
        else if (arg == "--ticks" && i + 1 < argc) {
            const std::string_view value = argv[++i];
            auto end = value.data() + value.size();
            auto result = std::from_chars(value.data(), end, limit);
            if (result.ec != std::errc{} || result.ptr != end || !limit) return 2;
        } else {
            std::cerr << "Usage: racing_dynamite [--launcher] [--mode original|3dfx|enhanced|editor] [--track 0..6] [--track-overlay DIR]... [--perf-overlay] [--host IPv4:PORT | --join IPv4:PORT] [--debug-socket PATH] [--assets DIR] [--3dfx-dir DIR] [--music-dir DIR] [--profile DIR] [--no-intro] "
                         "[--pack DIR]... [--race-ghost FILE] [--ticks N]\n";
            return 2;
        }
    }

    rd::ui::UiHost ui_host;
    auto ensure_ui_host = [&](const char* title, const std::filesystem::path& assets_root) -> bool {
        if (!ui_host.is_open()) {
            rd::ui::UiHostConfig cfg{};
            cfg.title = title;
            cfg.width = 1280;
            cfg.height = 720;
            cfg.resizable = true;
            cfg.vsync = (limit == 0);
            cfg.hidden = (limit > 0);
            std::string host_err;
            if (!ui_host.open(cfg, &host_err)) {
                std::cerr << "Unable to open OpenGL 3.3 UI host: " << host_err << '\n';
                return false;
            }
        } else {
            ui_host.set_title(title);
        }
        if (!ui_host.assets().loaded() && !assets_root.empty()) {
            std::error_code ec;
            const auto data_dir = assets_root / "data";
            if (std::filesystem::is_directory(data_dir, ec)) {
                rd::headless::PosixCaseInsensitiveVfs vfs(data_dir);
                ui_host.load_menu_assets(vfs);
            }
        }
        return true;
    };

    const bool scripted = (limit > 0 || !ghost.empty() || !socket.empty() || net_configured);
    std::filesystem::path pref_dir;
    rd::launcher::LauncherConfig saved_cfg;
    if (explicit_assets.empty()) {
        pref_dir = default_profile();
        std::string error;
        if (!rd::launcher::load_launcher_config(pref_dir / "launcher.json", saved_cfg, &error))
            std::cerr << error << '\n';
    }
    auto config = rd::launcher::resolve_launch_config(pref_dir, explicit_assets, &saved_cfg);
    if (force_launcher || (!scripted && !config.data_valid)) {
        if (pref_dir.empty()) pref_dir = default_profile();
        if (!ensure_ui_host("Racing Dynamite — Launcher",
                            config.data_valid ? config.assets_dir : std::filesystem::path{}))
            return 1;
        const auto result = rd::launcher::run_launcher_ui(ui_host, pref_dir, config);
        if (!result.ready) {
            ui_host.close();
            return 0;
        }
        config = result.config;
    }
    const auto& assets = config.assets_dir;
    const auto& toc_override = config.toc_path;
    const auto& music_override = config.music_dir;
    const auto resolved_tfx =
        rd::assets::discover_tfx_root(explicit_3dfx_dir, assets, config.tfx_dir);
    rd::assets::TfxPatchBundle menu_tfx_bundle;
    if (!resolved_tfx.empty()) {
        (void)menu_tfx_bundle.load_from_dir(resolved_tfx);
    }

    rd::app::MainMenuChoice edition = rd::app::MainMenuChoice::play_original;
    for (;;) {
        if (requested_mode.has_value()) {
            edition = *requested_mode;
        } else if (!scripted) {
            if (!ensure_ui_host("Racing Dynamite", assets)) return 1;
            if (menu_tfx_bundle.loaded && !ui_host.backdrop().has_tfx_textures()) {
                (void)ui_host.backdrop().apply_tfx_patch(menu_tfx_bundle);
            }
            edition = rd::app::run_main_menu(ui_host, menu_tfx_bundle.loaded);
            if (edition == rd::app::MainMenuChoice::exit) {
                ui_host.close();
                return 0;
            }
        }
        if (edition == rd::app::MainMenuChoice::track_editor) {
            if (pref_dir.empty()) pref_dir = default_profile();
            const std::filesystem::path ed_profile = profile_path.empty() ? pref_dir : profile_path;
            rd::mod_tools::TrackEditorSessionOptions ed_opts{};
            ed_opts.assets_dir = assets;
            ed_opts.profile_dir = ed_profile;
            ed_opts.initial_track = initial_editor_track;
            ed_opts.tick_limit = limit;
            ed_opts.vsync = (limit == 0);
            ed_opts.allow_return_to_menu = !requested_mode.has_value();
            if (ensure_ui_host("Racing Dynamite - Track Editor (WIP)", assets)) {
                ed_opts.existing_window = ui_host.window();
                ed_opts.existing_gl_ctx = ui_host.gl_context();
                ed_opts.existing_gl_api = &ui_host.gl();
            }
            const auto action = rd::mod_tools::run_track_editor_session(ed_opts);
            if (ui_host.is_open()) {
                ui_host.resync_after_external_loop();
                ui_host.set_title("Racing Dynamite");
            }
            if (action == rd::mod_tools::EditorExitAction::return_to_main_menu &&
                !requested_mode.has_value()) {
                continue;
            }
            ui_host.close();
            return 0;
        }
        break;
    }
    if (edition == rd::app::MainMenuChoice::play_classic_3dfx) {
        if (!menu_tfx_bundle.loaded) {
            std::cerr << "Classic 3Dfx Edition requires a valid 3Dfx .TFX patch directory (use Launcher or --3dfx-dir DIR).\n";
            ui_host.close();
            return 1;
        }
        rd::enhanced::EnhancedRunOptions opts;
        opts.preset = rd::enhanced::RunPreset::classic_3dfx;
        opts.assets_dir = assets;
        opts.tfx_dir = !explicit_3dfx_dir.empty() ? explicit_3dfx_dir : resolved_tfx;
        opts.music_dir = music_dir;
        opts.toc_override = toc_override;
        opts.music_override = music_override;
        opts.profile_path = profile_path;
        opts.ghost_path = ghost;
        opts.debug_socket = socket;
        opts.intro = intro;
        opts.perf_overlay = perf_overlay;
        opts.tick_limit = limit;
        opts.net = &net;
        opts.ui_host = ui_host.is_open() ? &ui_host : nullptr;
        opts.default_profile_fn = default_profile;
        const int rc = rd::enhanced::run_enhanced_edition(opts);
        ui_host.close();
        return rc;
    }
    const bool enhanced_mode = (edition == rd::app::MainMenuChoice::play_enhanced);
    if (enhanced_mode) {
        rd::enhanced::EnhancedRunOptions opts;
        opts.assets_dir = assets;
        opts.tfx_dir = !explicit_3dfx_dir.empty() ? explicit_3dfx_dir : resolved_tfx;
        opts.music_dir = music_dir;
        opts.toc_override = toc_override;
        opts.music_override = music_override;
        opts.profile_path = profile_path;
        opts.cli_packs = std::move(cli_packs);
        opts.cli_track_overlays = std::move(cli_track_overlays);
        opts.ghost_path = ghost;
        opts.debug_socket = socket;
        opts.intro = intro;
        opts.perf_overlay = perf_overlay;
        opts.tick_limit = limit;
        opts.net = &net;
        opts.ui_host = ui_host.is_open() ? &ui_host : nullptr;
        opts.default_profile_fn = default_profile;
        const int rc = rd::enhanced::run_enhanced_edition(opts);
        ui_host.close();
        return rc;
    }

    // Play Original: cleanly close UiHost before opening unmodified software rd::sdl::Backend.
    ui_host.close();
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");

    std::error_code fs_ec;
    rd::headless::TocCdAudio cd = [&] {
        if (!music_dir.empty()) return rd::headless::TocCdAudio::from_music_dir(music_dir);
        if (!toc_override.empty() && std::filesystem::is_regular_file(toc_override, fs_ec))
            return rd::headless::TocCdAudio(toc_override);
        fs_ec.clear();
        if (!music_override.empty() && std::filesystem::is_directory(music_override, fs_ec))
            return rd::headless::TocCdAudio::from_music_dir(music_override);
        return rd::headless::TocCdAudio(assets / "toc.json");
    }();

    rd::sdl::Backend backend;
    if (!backend.open()) throw std::runtime_error(SDL_GetError());
    rd::headless::PosixCaseInsensitiveVfs files(assets / "data");
    rd::EngineContext ctx;
    ctx.services.clock = &backend;
    ctx.services.video = &backend;
    if (backend.audio_available()) ctx.services.audio = &backend;
    else {
        ctx.services.audio_device_failed = true;
        std::cerr << "Audio output unavailable. Continuing without sound.\n";
    }
    ctx.services.input = &backend;
    ctx.services.vfs = &files;
    ctx.services.cd_audio = &cd;
    ctx.services.automatic_music = backend.audio_available();
    net.prompt = [&](std::string& address, bool retry) { return backend.network_dialog(address, retry); };
    ctx.services.network = &net;
    rd::Engine engine(ctx);
    if (!engine.init()) throw std::runtime_error("Engine initialization failed");
    if (profile_path.empty() && !limit && ghost.empty()) profile_path = default_profile();
    engine.on_screenshot = [profile_path, sequence = 0u](std::span<const rd::u8> bytes) mutable {
        try {
            capture(profile_path.empty() ? default_profile() : profile_path, sequence, bytes);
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
    backend.poll();
    if (fresh_profile) {
        // Default connected modern gamepads to Ignition's analog Joystick mode (Mode 1)
        // so menus, triggers, D-Pad, and driving work out of the box without keyboard setup.
        for (rd::u32 slot = 0; slot < 2; ++slot) {
            if (backend.has_gamepad(slot) && ctx.menu.values[12 + slot][2] == 0)
                ctx.menu.values[12 + slot][2] = 1;
        }
    }
    engine.on_menu_settings_applied = [&] { profile.store(engine); };
    engine.on_best_trial = [&](const auto& best) { profile.save_trial(best); };
    ctx.intro.requested = intro && ghost.empty();
    if (!ghost.empty()) {
        std::ifstream file(ghost, std::ios::binary);
        std::vector<rd::u8> bytes(rd::formats::kGstFileSize);
        if (!file.read(reinterpret_cast<char*>(bytes.data()), bytes.size()) ||
            file.peek() != std::char_traits<char>::eof() || !engine.start_trial(bytes))
            throw std::runtime_error("Cannot start ghost trial " + ctx.world.load_error);
    }
    std::unique_ptr<rd::headless::DebugSocketServer> debug;
    if (!socket.empty()) {
        debug = std::make_unique<rd::headless::DebugSocketServer>(socket);
        if (!debug->listen()) throw std::runtime_error("Cannot open debug socket");
    }
    unsigned ticks = 0;
    int intro_frames = 0;
    double peak_speed = 0;
    constexpr rd::u32 poll_interval_ms = 16;
    while (!limit || ticks < limit) {
        const auto start = SDL_GetTicksNS();
        {
            const auto& w = ctx.world;
            const bool in_race = ctx.game.in_race != 0;
            const bool paused = ctx.platform.race_paused != 0;
            const auto page = w.results.page;
            const bool play_again = in_race && page != 0 && !paused && w.settings.game_mode != 0 &&
                                    w.settings.multiplayer_mode != 4;
            constexpr rd::u8 yes_scans[6] = {21, 36, 31, 31, 36, 24};
            rd::sdl::GamepadUiHints hints;
            hints.confirm_prompt = in_race && (w.pause.prompt != 0 || play_again);
            hints.results_advance =
                in_race && !paused && !hints.confirm_prompt && page > 0 && page < 7 && w.settings.game_mode == 0;
            hints.confirm_yes_scan = yes_scans[std::min<rd::u32>(5u, w.settings.language_id)];
            backend.set_gamepad_ui_hints(hints);
        }
        if (!backend.begin_frame()) {
            if (backend.quit_requested()) break;
            // Keep the debug socket responsive without sampling the game clock,
            // advancing the mixer or using up a frame from --ticks.
            if (debug) debug->poll(ctx);
            SDL_WaitEventTimeout(nullptr, debug ? 16 : 250);
            continue;
        }
        if (!engine.tick()) {
            if (!backend.quit_requested() && !ctx.menu.exit_requested)
                throw std::runtime_error("Frame failed " + ctx.world.load_error);
            break;
        }
        if (ctx.menu.callback == 4 || ctx.menu.callback == 5)
            profile.store(engine, ctx.menu.callback == 5);
        backend.fill_audio(engine);
        if (debug) debug->poll(ctx);
        if (limit) {
            intro_frames = std::max(intro_frames, ctx.intro.frame);
            if (ctx.game.in_race && !ctx.world.physics.empty())
                peak_speed = std::max(peak_speed, std::abs(ctx.world.physics[0].speed));
        }
        ++ticks;
        // Poll input and fill audio at least as often as in the menu. Wake
        // sooner when the race timer can accept its next millisecond sample.
        if (ctx.world.timing.active) {
            const auto& platform = ctx.platform;
            const auto due = rd_race_timer_wait_ms(platform.last_frame_time_ms,
                                                   platform.timer_frame_delta_accumulator);
            if (due && due < poll_interval_ms) {
                // The engine samples the clock after pumping SDL events.
                // Use that clock for the final millisecond of the wait.
                const auto elapsed_since_frame_ms = [&] {
                    const auto now = static_cast<rd::u32>(backend.monotonic_ms());
                    return now - platform.last_frame_time_ms;
                };
                const auto spent = elapsed_since_frame_ms();
                if (spent < due - 1)
                    SDL_DelayPrecise(rd::u64(due - spent - 1) * SDL_NS_PER_MS);
                while (elapsed_since_frame_ms() < due) SDL_DelayPrecise(100000);
                continue;
            }
        }
        const auto elapsed = SDL_GetTicksNS() - start;
        constexpr auto poll_interval_ns = poll_interval_ms * SDL_NS_PER_MS;
        if (elapsed < poll_interval_ns) SDL_DelayNS(poll_interval_ns - elapsed);
    }
    if (limit)
        std::cout << "ticks=" << ticks << " menu=" << ctx.menu.active_page
                  << " intro_frames=" << intro_frames << " peak_speed=" << peak_speed
                  << " renderer=" << backend.renderer_name() << " race=" << ctx.game.in_race
                  << " track=" << ctx.cd.current_track << '\n';
    if (!ctx.menu.exit_requested) profile.store(engine);
    engine.shutdown();
    return 0;
}
} // namespace

int main(int argc, char** argv) {
    int result = 1;
    try {
        // Respect explicit SDL driver choices. Software render hint is scoped strictly
        // to Original Edition's SDL_Renderer so UiHost's OpenGL 3.3 context stays hardware-accelerated.
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "x11,wayland");
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
            throw std::runtime_error(SDL_GetError());
        result = run(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
    }
    SDL_Quit();
    return result;
}
