#include <rd/launcher/launcher_ui.hpp>

#include "browse_dialog.hpp"
#include "headless_backend.hpp"

#include <rd/launcher/extractor.hpp>
#include <rd/launcher/validator.hpp>
#include <rd/ui/focus_manager.hpp>
#include <rd/ui/ui_host.hpp>
#include <rd/ui/widgets.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace rd::launcher {
namespace {

struct AsyncExtraction {
    std::mutex mutex;
    bool running = false;
    bool finished = false;
    ExtractProgress progress{};
    ExtractResult result{};
    std::unique_ptr<PendingImport> candidate;
    std::atomic<bool> cancel{false};
    std::thread worker;

    void join() {
        cancel.store(true, std::memory_order_relaxed);
        if (worker.joinable()) worker.join();
    }
    ~AsyncExtraction() { join(); }
};

std::string fit_text(const std::string& text, std::size_t max_chars) {
    if (text.size() <= max_chars) return text;
    if (max_chars <= 3) return text.substr(0, max_chars);
    return "..." + text.substr(text.size() - (max_chars - 3));
}

} // namespace

LauncherUiResult run_launcher_ui(rd::ui::UiHost& host,
                                 const std::filesystem::path& pref_dir,
                                 LauncherConfig selected) {
    LauncherUiResult out{false, std::move(selected)};
    std::unique_ptr<PendingImport> selected_import;

    if (!host.is_open()) return out;
    host.set_title("Racing Dynamite — Launcher");
    host.set_text_input_active(false);

    ValidationReport report = validate_assets(out.config.assets_dir);
    auto loaded_root = host.assets().loaded() ? out.config.assets_dir : std::filesystem::path{};
    rd::f32 wave_progress = 0.0f;
    bool wave_active = false;
    constexpr rd::f32 kWaveDuration = 0.45f;

    auto try_hot_load_assets = [&](bool with_wave) {
        if (!report.valid || loaded_root == out.config.assets_dir) return;
        if (!loaded_root.empty()) {
            host.unload_menu_assets();
            loaded_root.clear();
        }
        std::error_code ec;
        const auto data_dir = out.config.assets_dir / "data";
        if (!std::filesystem::is_directory(data_dir, ec)) return;
        rd::headless::PosixCaseInsensitiveVfs vfs(data_dir);
        std::string err;
        if (host.load_menu_assets(vfs, &err)) {
            loaded_root = out.config.assets_dir;
            if (with_wave && host.backdrop().assets_loaded()) {
                wave_active = true;
                wave_progress = 0.01f;
            }
        }
    };

    if (report.valid) {
        out.config.data_valid = true;
        out.config.music_tracks = report.music_tracks;
        if (out.config.music_dir.empty() && out.config.toc_path.empty()) {
            out.config.music_dir = report.music_dir;
            out.config.toc_path = report.toc_path;
        }
        if (out.config.source_kind.empty()) out.config.source_kind = "existing";
        try_hot_load_assets(false);
    }

    std::string source_path;
    std::string status_line = report.valid
                                  ? "Valid assets detected. Ready to continue."
                                  : "Select retail CD, CUE/BIN, ISO, or GOG media to begin.";
    bool status_is_error = false;
    bool editing_path = false;
    bool browsing_tfx = false;
    std::string edit_buf;

    BrowseDialog dialog;
    AsyncExtraction extraction;

    static constexpr std::array<const char*, 8> kItems = {
        "Browse Media File (.cue / .iso / game.gog / .exe)",
        "Browse Folder (GOG / Mounted CD / Assets)",
        "Detect Optical Drive (/dev/sr*)",
        "Type Source Path Manually",
        "Extract / Validate Assets",
        "Import 3Dfx Patch Folder (Optional)",
        "Continue to Main Menu",
        "Exit",
    };
    static constexpr std::array<const char*, 8> kItemIds = {
        "ln_browse_file", "ln_browse_dir", "ln_detect_cd", "ln_manual_path",
        "ln_extract",     "ln_import_tfx", "ln_continue",  "ln_exit",
    };
    static constexpr SDL_DialogFileFilter kMediaFilters[] = {
        {"Game Media (cue/ins/iso/gog/bin/exe)", "cue;ins;iso;gog;bin;exe"},
        {"All Files", "*"},
    };

    auto& clay = host.clay();
    std::array<rd::u32, 8> item_ids{};
    for (std::size_t i = 0; i < kItemIds.size(); ++i) {
        item_ids[i] = clay.hash_id(kItemIds[i]).id;
    }

    rd::ui::FocusManager focus;
    auto sync_focus_items = [&](bool is_extracting) {
        std::array<rd::ui::FocusItem, 8> fi{};
        for (std::size_t i = 0; i < 8; ++i) {
            const bool disabled = (i == 6 && !report.valid) || (is_extracting && i != 7);
            fi[i] = rd::ui::FocusItem{item_ids[i], !disabled, false, false};
        }
        focus.set_items(fi);
    };
    sync_focus_items(false);
    focus.set_focused_index(report.valid ? 6 : 0);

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
        focus.set_focused_index(4);
    };

    auto begin_extract_or_validate = [&] {
        {
            std::lock_guard<std::mutex> lock(extraction.mutex);
            if (extraction.running || extraction.finished) return;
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
                try_hot_load_assets(true);
                sync_focus_items(false);
                focus.set_focused_index(6);
            } else {
                status_line = "Choose a media source first.";
                status_is_error = true;
            }
            return;
        }

        const auto direct_check = validate_assets(source_path);
        if (direct_check.valid) {
            if (selected_import) {
                std::error_code ec;
                if (!std::filesystem::equivalent(selected_import->root(), source_path, ec) && !ec)
                    selected_import.reset();
            }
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
            try_hot_load_assets(true);
            sync_focus_items(false);
            focus.set_focused_index(6);
            return;
        }

        const std::filesystem::path src = source_path;
        extraction.candidate = std::make_unique<PendingImport>();
        {
            std::lock_guard<std::mutex> lock(extraction.mutex);
            extraction.running = true;
            extraction.finished = false;
            extraction.progress = {0.0f, "Starting extraction...", src.filename().string()};
            extraction.result = {};
        }
        status_line = "Extracting assets...";
        status_is_error = false;

        extraction.cancel.store(false, std::memory_order_relaxed);
        extraction.worker = std::thread([&extraction, src, pref_dir] {
            auto result = extraction.candidate->extract(
                src, pref_dir, [&extraction](const ExtractProgress& p) {
                    std::lock_guard<std::mutex> lock(extraction.mutex);
                    extraction.progress = p;
                },
                &extraction.cancel);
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
            if ((extraction.running || extraction.finished) && index != 7) return;
        }
        switch (index) {
        case 0:
            browsing_tfx = false;
            dialog.open([&](SDL_DialogFileCallback done, void* data) {
                SDL_ShowOpenFileDialog(done, data, host.window(), kMediaFilters, 2, nullptr, false);
            });
            break;
        case 1:
            browsing_tfx = false;
            dialog.open([&](SDL_DialogFileCallback done, void* data) {
                SDL_ShowOpenFolderDialog(done, data, host.window(), nullptr, false);
            });
            break;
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
            host.set_text_input_active(true);
            break;
        case 4:
            begin_extract_or_validate();
            break;
        case 5:
            browsing_tfx = true;
            dialog.open([&](SDL_DialogFileCallback done, void* data) {
                SDL_ShowOpenFolderDialog(done, data, host.window(), nullptr, false);
            });
            break;
        case 6:
            report = validate_assets(out.config.assets_dir);
            if (report.valid) {
                out.config.data_valid = true;
                out.config.music_tracks = report.music_tracks;
                if (!out.config.tfx_valid && report.tfx_patch_valid) {
                    out.config.tfx_dir = report.tfx_dir;
                    out.config.tfx_valid = true;
                }
                out.config.validated_at = utc_timestamp_now();
                std::string save_err;
                if (!save_launcher_config(pref_dir / "launcher.json", out.config, &save_err)) {
                    status_line = save_err;
                    status_is_error = true;
                    break;
                }
                if (selected_import) selected_import->keep();
                out.ready = true;
                running = false;
            } else {
                status_line = "Assets are not valid yet. Extract or select valid assets first.";
                status_is_error = true;
            }
            break;
        case 7:
            out.ready = false;
            running = false;
            break;
        default:
            break;
        }
    };

    rd::ui::UiInputFrame input{};
    rd::u64 last_ns = SDL_GetTicksNS();

    while (running) {
        const rd::u64 now_ns = SDL_GetTicksNS();
        const rd::f32 dt = std::clamp(
            static_cast<rd::f32>(now_ns >= last_ns ? (now_ns - last_ns) : 0ull) * 1e-9f,
            0.001f, 0.1f);
        last_ns = now_ns;

        // Consume async dialog result.
        if (auto result = dialog.poll()) {
            const bool for_tfx = browsing_tfx;
            browsing_tfx = false;
            if (!result->error.empty()) {
                status_line = "File dialog unavailable: " + result->error + " (use manual path entry)";
                status_is_error = true;
            } else if (!result->selected_path.empty()) {
                if (for_tfx) {
                    const auto imp = import_tfx_patch(result->selected_path, pref_dir / "3dfx");
                    if (imp.ok) {
                        out.config.tfx_dir = imp.tfx_dir;
                        out.config.tfx_valid = true;
                        status_line = "Imported 3Dfx patch (" + std::to_string(imp.copied_files) +
                                      " .TFX files).";
                        status_is_error = false;
                    } else {
                        status_line = imp.error.empty() ? "3Dfx patch import failed." : imp.error;
                        status_is_error = true;
                    }
                } else {
                    apply_source_selection(result->selected_path);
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
                    extraction.candidate.reset();
                    status_line = res.error.empty() ? "Extraction failed." : res.error;
                    status_is_error = true;
                } else {
                    auto checked = validate_assets(extraction.candidate->root());
                    if (checked.valid) {
                        selected_import = std::move(extraction.candidate);
                        report = std::move(checked);
                        out.config.assets_dir = selected_import->root();
                        out.config.music_dir = report.music_dir;
                        out.config.toc_path = report.toc_path;
                        out.config.source_kind = media_source_kind_id(res.kind);
                        out.config.validated_at = utc_timestamp_now();
                        out.config.data_valid = true;
                        out.config.music_tracks = report.music_tracks;
                        status_line = "Ready! Extracted " + std::to_string(res.extracted_files) +
                                      " files, " + std::to_string(report.music_tracks) +
                                      " audio tracks.";
                        status_is_error = false;
                        try_hot_load_assets(true);
                        sync_focus_items(false);
                        focus.set_focused_index(6);
                    } else {
                        extraction.candidate.reset();
                        status_line = "Extraction finished, but missing required files.";
                        status_is_error = true;
                    }
                }
            }
        }

        // Snapshot extraction progress.
        bool is_extracting = false;
        ExtractProgress prog{};
        {
            std::lock_guard<std::mutex> lock(extraction.mutex);
            is_extracting = extraction.running || extraction.finished;
            prog = extraction.progress;
        }
        sync_focus_items(is_extracting);

        host.poll_input(input, dt);
        if (input.quit_requested || input.alt_f4) {
            out.ready = false;
            running = false;
            break;
        }

        host.backdrop().advance(static_cast<rd::f64>(dt));
        if (wave_active) {
            wave_progress += dt / kWaveDuration;
            if (wave_progress >= 1.0f) {
                wave_active = false;
                wave_progress = 0.0f;
            }
        }

        host.begin_ui_frame(input);

        if (editing_path) {
            if (!input.text_input.empty()) {
                edit_buf += input.text_input;
            }
            for (const auto act : input.actions) {
                if (act == rd::ui::UiNavAction::back) {
                    editing_path = false;
                    host.set_text_input_active(false);
                } else if (act == rd::ui::UiNavAction::confirm) {
                    editing_path = false;
                    host.set_text_input_active(false);
                    apply_source_selection(edit_buf);
                } else if (act == rd::ui::UiNavAction::backspace && !edit_buf.empty()) {
                    while (!edit_buf.empty() &&
                           (static_cast<unsigned char>(edit_buf.back()) & 0xC0u) == 0x80u) {
                        edit_buf.pop_back();
                    }
                    if (!edit_buf.empty()) edit_buf.pop_back();
                }
            }
        } else {
            const auto res = focus.process(
                input, [&](rd::u32 id) { return clay.pointer_over(id); });
            if (res.back_pressed) {
                out.ready = false;
                running = false;
                break;
            }
            if (res.activated_id != 0) {
                for (int i = 0; i < 8; ++i) {
                    if (item_ids[static_cast<std::size_t>(i)] == res.activated_id) {
                        activate(i);
                        break;
                    }
                }
            }
        }

        const rd::f32 lw = static_cast<rd::f32>(host.window_width());
        const rd::f32 lh = static_cast<rd::f32>(host.window_height());
        const rd::f32 ui_scale = std::clamp(std::min(lw / 760.0f, lh / 640.0f), 0.85f, 2.0f);
        const rd::f32 panel_w = std::min(lw - 40.0f, 680.0f * ui_scale);
        const rd::f32 row_h = std::lround(32.0f * ui_scale);
        const rd::u16 body_px = static_cast<rd::u16>(
            std::clamp<rd::i32>(static_cast<rd::i32>(std::lround(14.0f * ui_scale)), 12, 24));
        const rd::u16 btn_px = static_cast<rd::u16>(
            std::clamp<rd::i32>(static_cast<rd::i32>(std::lround(15.0f * ui_scale)), 13, 26));

        clay.begin_layout();
        {
            Clay_ElementDeclaration root{};
            root.id = clay.hash_id("LauncherRoot");
            root.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_grow()};
            root.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
            root.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER};
            root.layout.padding = rd::ui::padding_all(
                static_cast<rd::u16>(std::lround(16.0f * ui_scale)));
            root.layout.childGap = static_cast<rd::u16>(std::lround(10.0f * ui_scale));
            rd::ui::ClayElementScope root_scope(root);

            rd::ui::IgnitionHeaderDesc hdr{};
            hdr.title = "RACING DYNAMITE  //  MEDIA LAUNCHER";
            hdr.subtitle = "Locate original Retail CD, CUE/BIN, ISO, or GOG Ignition media.";
            hdr.show_logo = true;
            hdr.assets_loaded = host.assets().loaded();
            hdr.scale = ui_scale * 0.9f;
            rd::ui::ignition_header(clay, hdr);

            rd::ui::IgnitionCardDesc main_card{};
            main_card.id = clay.hash_id("LauncherCard");
            main_card.sizing = {rd::ui::sizing_fixed(panel_w), rd::ui::sizing_fit()};
            main_card.padding = rd::ui::padding_xy(
                static_cast<rd::u16>(std::lround(16.0f * ui_scale)),
                static_cast<rd::u16>(std::lround(12.0f * ui_scale)));
            main_card.child_gap = static_cast<rd::u16>(std::lround(8.0f * ui_scale));
            main_card.accent_left_bar = true;
            main_card.accent_color = rd::ui::theme::kCrimson;
            rd::ui::ignition_card(clay, main_card, [&] {
                // Status summary box
                Clay_ElementDeclaration status_box{};
                status_box.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_fit()};
                status_box.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
                status_box.layout.padding = rd::ui::padding_xy(12, 8);
                status_box.layout.childGap = 4;
                status_box.backgroundColor = rd::ui::theme::kInsetBg;
                status_box.cornerRadius = rd::ui::corner_radius_all(4.0f);
                status_box.border.color = rd::ui::theme::kBorderIdle;
                status_box.border.width = Clay_BorderWidth{1, 1, 1, 1, 0};
                {
                    rd::ui::ClayElementScope sb(status_box);
                    auto emit_line = [&](const std::string& line, Clay_Color col,
                                         rd::ui::UiFontId fid) {
                        Clay_TextElementConfig tc{};
                        tc.textColor = col;
                        tc.fontId = static_cast<rd::u16>(fid);
                        tc.fontSize = body_px;
                        rd::ui::emit_text(clay.intern_string(line), tc);
                    };
                    emit_line("Assets Dir: " + fit_text(out.config.assets_dir.string(), 62),
                              rd::ui::theme::kTextBright, rd::ui::UiFontId::ui_mono);
                    emit_line("Source:     " +
                                  fit_text(source_path.empty() ? "(none selected)" : source_path, 62),
                              rd::ui::theme::kTextMuted, rd::ui::UiFontId::ui_mono);
                    const std::string val_line =
                        std::string("Validation: ") + (report.valid ? "VALID" : "MISSING DATA") +
                        "  |  Tracks: " + std::to_string(report.tracks_found) + "/7" +
                        "  |  Music: " + std::to_string(report.music_tracks) +
                        (report.toc_valid ? " (toc.json)" : "");
                    emit_line(val_line,
                              report.valid ? rd::ui::theme::kSuccess
                                           : Clay_Color{255.0f, 176.0f, 92.0f, 255.0f},
                              rd::ui::UiFontId::ui_sans);
                    const bool tfx_ready = out.config.tfx_valid || report.tfx_patch_valid;
                    emit_line(tfx_ready ? "3Dfx Patch: INSTALLED (13/13 .TFX)"
                                        : "3Dfx Patch: NOT INSTALLED (optional)",
                              tfx_ready ? rd::ui::theme::kSuccess : rd::ui::theme::kTextMuted,
                              rd::ui::UiFontId::ui_sans);
                    emit_line(fit_text(status_line, 76),
                              status_is_error ? rd::ui::theme::kError
                                              : Clay_Color{180.0f, 212.0f, 255.0f, 255.0f},
                              rd::ui::UiFontId::ui_sans);
                }

                // 6 source / extraction / 3Dfx action buttons
                for (int i = 0; i < 6; ++i) {
                    const bool disabled = is_extracting;
                    const bool is_sel = !editing_path && focus.is_focused(item_ids[static_cast<std::size_t>(i)]);
                    Clay_ElementDeclaration row{};
                    row.id = clay.hash_id(kItemIds[static_cast<std::size_t>(i)]);
                    row.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_fixed(row_h)};
                    row.layout.layoutDirection = CLAY_LEFT_TO_RIGHT;
                    row.layout.childAlignment = {CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_CENTER};
                    row.layout.padding = rd::ui::padding_xy(12, 2);
                    row.backgroundColor =
                        (is_sel && !disabled)
                            ? Clay_Color{172.0f, 34.0f, 34.0f, 232.0f}
                            : Clay_Color{40.0f, 46.0f, 60.0f, 210.0f};
                    row.cornerRadius = rd::ui::corner_radius_all(3.0f);
                    row.border.color = is_sel ? rd::ui::theme::kGold : rd::ui::theme::kBorderIdle;
                    row.border.width = is_sel ? Clay_BorderWidth{4, 1, 1, 1, 0}
                                              : Clay_BorderWidth{1, 1, 1, 1, 0};
                    rd::ui::ClayElementScope rs(row);
                    Clay_TextElementConfig tc{};
                    tc.textColor = disabled ? rd::ui::theme::kTextDisabled
                                            : (is_sel ? rd::ui::theme::kGold
                                                      : rd::ui::theme::kTextBright);
                    tc.fontId = static_cast<rd::u16>(rd::ui::UiFontId::ui_sans);
                    tc.fontSize = btn_px;
                    rd::ui::emit_text(clay.intern_string(kItems[static_cast<std::size_t>(i)]), tc);
                }

                // Continue + Exit bottom row
                {
                    Clay_ElementDeclaration bottom_row{};
                    bottom_row.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_fit()};
                    bottom_row.layout.layoutDirection = CLAY_LEFT_TO_RIGHT;
                    bottom_row.layout.childGap = 10;
                    rd::ui::ClayElementScope br(bottom_row);

                    auto emit_bottom_btn = [&](int idx, rd::f32 weight_pct) {
                        const bool disabled =
                            (idx == 6 && !report.valid) || (is_extracting && idx != 7);
                        const bool is_sel =
                            !editing_path && focus.is_focused(item_ids[static_cast<std::size_t>(idx)]);
                        Clay_ElementDeclaration b{};
                        b.id = clay.hash_id(kItemIds[static_cast<std::size_t>(idx)]);
                        b.layout.sizing = {rd::ui::sizing_percent(weight_pct),
                                           rd::ui::sizing_fixed(row_h + 4.0f)};
                        b.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER};
                        b.cornerRadius = rd::ui::corner_radius_all(3.0f);
                        if (is_sel && !disabled) {
                            b.backgroundColor = Clay_Color{184.0f, 36.0f, 36.0f, 240.0f};
                        } else if (idx == 6 && report.valid && !disabled) {
                            b.backgroundColor = Clay_Color{36.0f, 108.0f, 60.0f, 224.0f};
                        } else {
                            b.backgroundColor = Clay_Color{40.0f, 46.0f, 60.0f, 210.0f};
                        }
                        b.border.color = is_sel ? rd::ui::theme::kGold : rd::ui::theme::kBorderIdle;
                        b.border.width = is_sel ? Clay_BorderWidth{3, 1, 1, 1, 0}
                                                : Clay_BorderWidth{1, 1, 1, 1, 0};
                        rd::ui::ClayElementScope bs(b);
                        Clay_TextElementConfig tc{};
                        tc.textColor = disabled ? rd::ui::theme::kTextDisabled
                                                : (is_sel ? rd::ui::theme::kGold
                                                          : rd::ui::theme::kTextBright);
                        tc.fontId = static_cast<rd::u16>(rd::ui::UiFontId::ui_sans);
                        tc.fontSize = btn_px;
                        tc.textAlignment = CLAY_TEXT_ALIGN_CENTER;
                        rd::ui::emit_text(clay.intern_string(kItems[static_cast<std::size_t>(idx)]),
                                          tc);
                    };
                    emit_bottom_btn(6, 0.68f);
                    emit_bottom_btn(7, 0.30f);
                }

                // Dynamic bottom area: manual path input / extraction progress / missing files list
                if (editing_path) {
                    rd::ui::IgnitionTextInputDesc ti{};
                    ti.id = clay.hash_id("ln_path_input");
                    ti.label = "Enter Source Path (Enter = Apply, Esc = Cancel):";
                    ti.value = edit_buf;
                    ti.placeholder = "/path/to/ignition.cue or GOG folder";
                    ti.focused = true;
                    ti.editing = true;
                    ti.enabled = true;
                    ti.height = std::lround(34.0f * ui_scale);
                    ti.font_size = body_px;
                    rd::ui::ignition_text_input(clay, ti);
                } else if (is_extracting) {
                    const std::string prog_status = prog.detail.empty()
                                                        ? prog.stage
                                                        : (prog.stage + " — " + prog.detail);
                    rd::ui::IgnitionProgressBarDesc pb{};
                    pb.id = clay.hash_id("ln_extract_prog");
                    pb.fraction = prog.fraction;
                    pb.indeterminate = false;
                    pb.status_label = prog_status;
                    pb.show_percent = true;
                    pb.bar_height = std::lround(22.0f * ui_scale);
                    pb.font_size = body_px;
                    rd::ui::ignition_progress_bar(clay, pb);
                } else if (!report.missing_items.empty()) {
                    rd::ui::IgnitionScrollListDesc sl{};
                    sl.id = clay.hash_id("ln_missing_scroll");
                    sl.height = std::lround(84.0f * ui_scale);
                    sl.padding = 6;
                    sl.child_gap = 2;
                    rd::ui::ignition_scroll_list(clay, sl, [&] {
                        Clay_TextElementConfig hdr_tc{};
                        hdr_tc.textColor = Clay_Color{255.0f, 176.0f, 92.0f, 255.0f};
                        hdr_tc.fontId = static_cast<rd::u16>(rd::ui::UiFontId::ui_sans);
                        hdr_tc.fontSize = body_px;
                        rd::ui::emit_text(
                            clay.intern_string("Missing required files (" +
                                               std::to_string(report.missing_items.size()) + "):"),
                            hdr_tc);

                        Clay_TextElementConfig item_tc{};
                        item_tc.textColor = rd::ui::theme::kTextMuted;
                        item_tc.fontId = static_cast<rd::u16>(rd::ui::UiFontId::ui_mono);
                        item_tc.fontSize = static_cast<rd::u16>(std::max<int>(11, body_px - 1));
                        for (const auto& m : report.missing_items) {
                            rd::ui::emit_text(clay.intern_string("  - " + m), item_tc);
                        }
                    });
                }
            });

            const std::array<rd::ui::IgnitionFooterHint, 4> footer = {{
                {"[UP/DN]", "Navigate"},
                {"[ENTER/A]", "Select"},
                {"[ESC/B]", "Exit"},
                {"[MOUSE/WHEEL]", "Click & Scroll"},
            }};
            rd::ui::ignition_footer_hints(
                clay, footer, static_cast<rd::u16>(std::max<int>(11, body_px - 1)));

            if (host.assets().loaded()) {
                rd::ui::ignition_corners(clay, {0, 3});
            }
        }
        Clay_RenderCommandArray cmds = clay.end_layout();

        host.render_menu_frame(cmds, rd::ui::BackdropAspect::cover,
                               wave_active ? wave_progress : 0.0f, true);
        host.swap_buffers();

        const rd::u64 elapsed_ns = SDL_GetTicksNS() - now_ns;
        constexpr rd::u64 kMinFrameNs = 8'000'000ull;
        if (elapsed_ns < kMinFrameNs) {
            SDL_DelayNS(kMinFrameNs - elapsed_ns);
        }
    }

    host.set_text_input_active(false);
    extraction.join();
    return out;
}

} // namespace rd::launcher
