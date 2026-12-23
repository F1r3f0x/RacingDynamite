#include <rd/launcher/launcher_ui.hpp>

#include <rd/launcher/extractor.hpp>
#include <rd/launcher/validator.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace rd::launcher {
namespace {

constexpr int kLogicalW = 640;
constexpr int kLogicalH = 480;

struct DialogState {
    std::mutex mutex;
    bool pending = false;
    bool has_result = false;
    std::string selected_path;
    std::string error;
};

void SDLCALL on_dialog_result(void* userdata, const char* const* filelist, int /*filter*/) {
    auto* state = static_cast<DialogState*>(userdata);
    std::lock_guard<std::mutex> lock(state->mutex);
    state->pending = false;
    state->has_result = true;
    state->selected_path.clear();
    state->error.clear();
    if (!filelist) {
        state->error = SDL_GetError();
    } else if (filelist[0]) {
        state->selected_path = filelist[0];
    }
}

struct AsyncExtraction {
    std::mutex mutex;
    bool running = false;
    bool finished = false;
    ExtractProgress progress{};
    ExtractResult result{};
    std::thread worker;

    void join() {
        if (worker.joinable()) worker.join();
    }
    ~AsyncExtraction() { join(); }
};

std::string fit_text(const std::string& text, std::size_t max_chars) {
    if (text.size() <= max_chars) return text;
    if (max_chars <= 3) return text.substr(0, max_chars);
    return "..." + text.substr(text.size() - (max_chars - 3));
}

struct ButtonRect {
    float x, y, w, h;
    bool contains(float px, float py) const noexcept {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

} // namespace

LauncherUiResult run_launcher_ui(const std::filesystem::path& pref_dir,
                                 const std::filesystem::path& initial_assets_dir,
                                 const LauncherConfig* existing_config) {
    LauncherUiResult out{};
    out.config.schema_version = 1;
    out.config.assets_dir = initial_assets_dir.empty() ? (pref_dir / "assets") : initial_assets_dir;
    if (existing_config) {
        out.config = *existing_config;
        if (out.config.assets_dir.empty()) {
            out.config.assets_dir = initial_assets_dir.empty() ? (pref_dir / "assets") : initial_assets_dir;
        }
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Racing Dynamite — Launcher", 960, 720, SDL_WINDOW_RESIZABLE,
                                     &window, &renderer)) {
        return out;
    }
    SDL_SetRenderLogicalPresentation(window ? renderer : nullptr, kLogicalW, kLogicalH,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);

    std::vector<SDL_Gamepad*> pads;
    auto open_existing_pads = [&] {
        int count = 0;
        SDL_JoystickID* ids = SDL_GetGamepads(&count);
        if (!ids) return;
        for (int i = 0; i < count; ++i) {
            if (auto* gp = SDL_OpenGamepad(ids[i])) pads.push_back(gp);
        }
        SDL_free(ids);
    };
    open_existing_pads();

    auto cleanup = [&] {
        for (auto* gp : pads) SDL_CloseGamepad(gp);
        pads.clear();
        if (renderer) SDL_DestroyRenderer(renderer);
        if (window) SDL_DestroyWindow(window);
    };

    ValidationReport report = validate_assets(out.config.assets_dir);
    if (report.valid) {
        out.config.data_valid = true;
        out.config.music_tracks = report.music_tracks;
        out.config.music_dir = report.music_dir;
        out.config.toc_path = report.toc_path;
        if (out.config.source_kind.empty()) out.config.source_kind = "existing";
    }

    std::string source_path;
    std::string status_line = report.valid
                                  ? "Valid assets detected. Ready to continue."
                                  : "Select retail CD, CUE/BIN, ISO, or GOG media to begin.";
    bool status_is_error = false;
    bool editing_path = false;
    std::string edit_buf;
    int selected = report.valid ? 5 : 0;
    int stick_dir = 0;

    DialogState dialog;
    AsyncExtraction extraction;

    static constexpr std::array<const char*, 7> kItems = {
        "Browse Media File (.cue / .iso / game.gog / .exe)",
        "Browse Folder (GOG / Mounted CD / Assets)",
        "Detect Optical Drive (/dev/sr*)",
        "Type Source Path Manually",
        "Extract / Validate Assets",
        "Continue to Main Menu",
        "Exit",
    };
    static constexpr std::array<ButtonRect, 7> kButtons = {{
        {48.f, 176.f, 544.f, 28.f},
        {48.f, 208.f, 544.f, 28.f},
        {48.f, 240.f, 544.f, 28.f},
        {48.f, 272.f, 544.f, 28.f},
        {48.f, 304.f, 544.f, 28.f},
        {48.f, 344.f, 360.f, 32.f},
        {420.f, 344.f, 172.f, 32.f},
    }};
    static constexpr SDL_DialogFileFilter kMediaFilters[] = {
        {"Game Media (cue/ins/iso/gog/bin/exe)", "cue;ins;iso;gog;bin;exe"},
        {"All Files", "*"},
    };

    auto apply_source_selection = [&](const std::string& path) {
        if (path.empty()) return;
        source_path = path;
        const auto probe = probe_source(source_path);
        if (probe.kind == MediaSourceKind::unknown) {
            status_line = probe.error.empty() ? "Unsupported media source." : probe.error;
            status_is_error = true;
            return;
        }
        status_line = "Selected: " + probe.description;
        status_is_error = !probe.error.empty();
        if (!probe.error.empty()) status_line = probe.error;
        selected = 4; // Highlight Extract / Validate
    };

    auto begin_extract_or_validate = [&] {
        {
            std::lock_guard<std::mutex> lock(extraction.mutex);
            if (extraction.running) return;
        }
        extraction.join();

        if (source_path.empty()) {
            report = validate_assets(out.config.assets_dir);
            if (report.valid) {
                out.config.data_valid = true;
                out.config.music_tracks = report.music_tracks;
                out.config.music_dir = report.music_dir;
                out.config.toc_path = report.toc_path;
                out.config.validated_at = utc_timestamp_now();
                status_line = "Assets validated successfully.";
                status_is_error = false;
                selected = 5;
            } else {
                status_line = "Choose a media source first.";
                status_is_error = true;
            }
            return;
        }

        // If user selected an already-extracted canonical assets dir (contains data/LEVELS/...).
        const auto direct_check = validate_assets(source_path);
        if (direct_check.valid) {
            out.config.assets_dir = source_path;
            out.config.music_dir = direct_check.music_dir;
            out.config.toc_path = direct_check.toc_path;
            out.config.music_tracks = direct_check.music_tracks;
            out.config.source_kind = "existing";
            out.config.data_valid = true;
            out.config.validated_at = utc_timestamp_now();
            report = direct_check;
            status_line = "Valid assets directory selected. Ready to continue.";
            status_is_error = false;
            selected = 5;
            return;
        }

        // Otherwise run full media extraction into pref_dir/assets (or configured assets_dir).
        const auto target_dir = out.config.assets_dir.empty() ? (pref_dir / "assets") : out.config.assets_dir;
        const std::filesystem::path src = source_path;
        {
            std::lock_guard<std::mutex> lock(extraction.mutex);
            extraction.running = true;
            extraction.finished = false;
            extraction.progress = {0.0f, "Starting extraction...", src.filename().string()};
            extraction.result = {};
        }
        status_line = "Extracting assets...";
        status_is_error = false;

        extraction.worker = std::thread([&extraction, src, target_dir] {
            auto result = extract_media(src, target_dir, [&extraction](const ExtractProgress& p) {
                std::lock_guard<std::mutex> lock(extraction.mutex);
                extraction.progress = p;
            });
            std::lock_guard<std::mutex> lock(extraction.mutex);
            extraction.result = std::move(result);
            extraction.running = false;
            extraction.finished = true;
        });
    };

    bool running = true;
    auto activate = [&](int index) {
        {
            std::lock_guard<std::mutex> lock(extraction.mutex);
            if (extraction.running && index != 6) return;
        }
        switch (index) {
        case 0: {
            std::lock_guard<std::mutex> lock(dialog.mutex);
            if (!dialog.pending) {
                dialog.pending = true;
                dialog.has_result = false;
                SDL_ShowOpenFileDialog(on_dialog_result, &dialog, window, kMediaFilters, 2,
                                       nullptr, false);
            }
            break;
        }
        case 1: {
            std::lock_guard<std::mutex> lock(dialog.mutex);
            if (!dialog.pending) {
                dialog.pending = true;
                dialog.has_result = false;
                SDL_ShowOpenFolderDialog(on_dialog_result, &dialog, window, nullptr, false);
            }
            break;
        }
        case 2: {
            const auto drives = detect_optical_drives();
            if (drives.empty()) {
                status_line = "No optical drive (/dev/sr*) detected.";
                status_is_error = true;
            } else {
                apply_source_selection(drives[0].string());
            }
            break;
        }
        case 3:
            editing_path = true;
            edit_buf = source_path;
            SDL_StartTextInput(window);
            break;
        case 4:
            begin_extract_or_validate();
            break;
        case 5:
            if (report.valid) {
                out.config.data_valid = true;
                out.config.music_tracks = report.music_tracks;
                out.config.music_dir = report.music_dir;
                out.config.toc_path = report.toc_path;
                if (out.config.validated_at.empty()) out.config.validated_at = utc_timestamp_now();
                std::string save_err;
                if (!pref_dir.empty()) {
                    save_launcher_config(pref_dir / "launcher.json", out.config, &save_err);
                }
                out.ready = true;
                running = false;
            } else {
                status_line = "Assets are not valid yet. Extract or select valid assets first.";
                status_is_error = true;
            }
            break;
        case 6:
            out.ready = false;
            running = false;
            break;
        default:
            break;
        }
    };

    auto move_sel = [&](int delta) {
        selected = (selected + delta + static_cast<int>(kItems.size())) % static_cast<int>(kItems.size());
    };

    while (running) {
        // Consume async dialog result.
        {
            std::string picked, err;
            bool got = false;
            {
                std::lock_guard<std::mutex> lock(dialog.mutex);
                if (dialog.has_result) {
                    dialog.has_result = false;
                    picked = std::move(dialog.selected_path);
                    err = std::move(dialog.error);
                    got = true;
                }
            }
            if (got) {
                if (!err.empty()) {
                    status_line = "File dialog unavailable: " + err + " (use manual path entry)";
                    status_is_error = true;
                } else if (!picked.empty()) {
                    apply_source_selection(picked);
                }
            }
        }

        // Consume completed extraction.
        {
            bool done = false;
            ExtractResult res;
            {
                std::lock_guard<std::mutex> lock(extraction.mutex);
                if (extraction.finished) {
                    extraction.finished = false;
                    res = std::move(extraction.result);
                    done = true;
                }
            }
            if (done) {
                extraction.join();
                if (!res.ok) {
                    status_line = res.error.empty() ? "Extraction failed." : res.error;
                    status_is_error = true;
                } else {
                    const auto target_dir =
                        out.config.assets_dir.empty() ? (pref_dir / "assets") : out.config.assets_dir;
                    report = validate_assets(target_dir);
                    out.config.assets_dir = target_dir;
                    out.config.music_dir = res.music_dir.empty() ? report.music_dir : res.music_dir;
                    out.config.toc_path = res.toc_path.empty() ? report.toc_path : res.toc_path;
                    out.config.source_kind = media_source_kind_id(res.kind);
                    out.config.validated_at = utc_timestamp_now();
                    out.config.data_valid = report.valid;
                    out.config.music_tracks = report.music_tracks;
                    if (report.valid) {
                        status_line = "Ready! Extracted " + std::to_string(res.extracted_files) +
                                      " files, " + std::to_string(report.music_tracks) + " audio tracks.";
                        status_is_error = false;
                        selected = 5;
                    } else {
                        status_line = "Extraction finished, but missing required files.";
                        status_is_error = true;
                    }
                }
            }
        }

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                out.ready = false;
                running = false;
                break;
            }
            if (e.type == SDL_EVENT_GAMEPAD_ADDED) {
                if (auto* gp = SDL_OpenGamepad(e.gdevice.which)) pads.push_back(gp);
                continue;
            }
            if (e.type == SDL_EVENT_GAMEPAD_REMOVED) {
                for (auto it = pads.begin(); it != pads.end(); ++it) {
                    if (SDL_GetGamepadID(*it) == e.gdevice.which) {
                        SDL_CloseGamepad(*it);
                        pads.erase(it);
                        break;
                    }
                }
                continue;
            }
            if (editing_path) {
                if (e.type == SDL_EVENT_TEXT_INPUT) {
                    edit_buf += e.text.text;
                } else if (e.type == SDL_EVENT_KEY_DOWN) {
                    const auto sc = e.key.scancode;
                    if (sc == SDL_SCANCODE_ESCAPE) {
                        editing_path = false;
                        SDL_StopTextInput(window);
                    } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER) {
                        editing_path = false;
                        SDL_StopTextInput(window);
                        apply_source_selection(edit_buf);
                    } else if (sc == SDL_SCANCODE_BACKSPACE && !edit_buf.empty()) {
                        edit_buf.pop_back();
                    }
                }
                continue;
            }
            if (e.type == SDL_EVENT_KEY_DOWN) {
                const auto sc = e.key.scancode;
                if (sc == SDL_SCANCODE_F4 && (e.key.mod & SDL_KMOD_ALT)) {
                    out.ready = false;
                    running = false;
                } else if (sc == SDL_SCANCODE_ESCAPE) {
                    out.ready = false;
                    running = false;
                } else if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_W) {
                    move_sel(-1);
                } else if (sc == SDL_SCANCODE_DOWN || sc == SDL_SCANCODE_S) {
                    move_sel(1);
                } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER ||
                           sc == SDL_SCANCODE_SPACE) {
                    activate(selected);
                }
            } else if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                const auto btn = e.gbutton.button;
                if (btn == SDL_GAMEPAD_BUTTON_DPAD_UP) move_sel(-1);
                else if (btn == SDL_GAMEPAD_BUTTON_DPAD_DOWN) move_sel(1);
                else if (btn == SDL_GAMEPAD_BUTTON_SOUTH || btn == SDL_GAMEPAD_BUTTON_START) {
                    activate(selected);
                } else if (btn == SDL_GAMEPAD_BUTTON_EAST) {
                    out.ready = false;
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
                        activate(selected);
                        break;
                    }
                }
            }
        }

        // Snapshot extraction progress for rendering.
        bool is_extracting = false;
        ExtractProgress prog{};
        {
            std::lock_guard<std::mutex> lock(extraction.mutex);
            is_extracting = extraction.running;
            prog = extraction.progress;
        }

        auto set_color = [&](Uint8 r, Uint8 g, Uint8 b) {
            SDL_SetRenderDrawColor(renderer, r, g, b, 255);
        };
        auto fill = [&](float x, float y, float w, float h) {
            SDL_FRect r{x, y, w, h};
            SDL_RenderFillRect(renderer, &r);
        };
        auto draw_text = [&](float x, float y, const std::string& s) {
            SDL_RenderDebugText(renderer, x, y, s.c_str());
        };

        set_color(12, 14, 21);
        SDL_RenderClear(renderer);

        // Main card
        set_color(30, 34, 44);
        fill(24, 20, 592, 440);
        set_color(190, 38, 38);
        fill(24, 20, 592, 5);

        // Header
        set_color(255, 208, 42);
        draw_text(48, 38, "RACING DYNAMITE  //  MEDIA LAUNCHER");
        set_color(210, 216, 226);
        draw_text(48, 56, "Locate original Retail CD or GOG Ignition files to prepare assets.");

        // Current status panel
        set_color(20, 23, 31);
        fill(48, 78, 544, 86);
        set_color(235, 238, 244);
        draw_text(60, 88, "Assets Dir: " + fit_text(out.config.assets_dir.string(), 52));
        draw_text(60, 104,
                  "Source:     " + fit_text(source_path.empty() ? "(none selected)" : source_path, 52));
        if (report.valid) set_color(110, 226, 132);
        else set_color(255, 168, 92);
        draw_text(60, 122,
                  std::string("Validation: ") + (report.valid ? "VALID" : "MISSING DATA") +
                      "  |  Tracks: " + std::to_string(report.tracks_found) + "/7" +
                      "  |  Music: " + std::to_string(report.music_tracks) +
                      (report.toc_valid ? " (toc.json)" : ""));
        if (status_is_error) set_color(255, 120, 110);
        else set_color(180, 210, 255);
        draw_text(60, 140, fit_text(status_line, 64));

        // Action buttons
        for (std::size_t i = 0; i < kItems.size(); ++i) {
            const auto& r = kButtons[i];
            const bool is_sel = (static_cast<int>(i) == selected);
            const bool disabled = (i == 5 && !report.valid) || (is_extracting && i != 6);
            if (is_sel && !disabled) set_color(168, 34, 34);
            else if (i == 5 && report.valid) set_color(38, 102, 58);
            else set_color(48, 54, 68);
            fill(r.x, r.y, r.w, r.h);

            if (is_sel) {
                set_color(255, 208, 42);
                fill(r.x, r.y, 4, r.h);
            }
            if (disabled) set_color(120, 126, 138);
            else set_color(246, 248, 250);
            draw_text(r.x + 14.f, r.y + (r.h - 8.f) * 0.5f, kItems[i]);
        }

        // Inline manual path input box
        if (editing_path) {
            set_color(18, 20, 28);
            fill(48, 390, 544, 42);
            set_color(255, 208, 42);
            draw_text(60, 398, "Enter path (Enter = Apply, Esc = Cancel):");
            set_color(245, 245, 245);
            draw_text(60, 414, fit_text(edit_buf + "_", 63));
        } else if (is_extracting) {
            set_color(18, 20, 28);
            fill(48, 392, 544, 24);
            set_color(255, 208, 42);
            fill(50, 394, 540.f * std::clamp(prog.fraction, 0.0f, 1.0f), 20);
            set_color(230, 234, 242);
            draw_text(48, 422, fit_text(prog.stage + " — " + prog.detail, 66));
        } else if (!report.missing_items.empty()) {
            set_color(255, 160, 100);
            std::string miss = "Missing: ";
            for (std::size_t i = 0; i < report.missing_items.size() && i < 3; ++i) {
                if (i) miss += ", ";
                miss += report.missing_items[i];
            }
            if (report.missing_items.size() > 3) {
                miss += " (+" + std::to_string(report.missing_items.size() - 3) + " more)";
            }
            draw_text(48, 398, fit_text(miss, 66));
        }

        // Footer hints
        set_color(160, 168, 184);
        draw_text(48, 440, "Up/Down: Navigate   Enter/A: Select   Esc/B: Exit   Mouse supported");

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    extraction.join();
    cleanup();
    return out;
}

} // namespace rd::launcher
