#include <rd/core/gfx/hud_layout.h>
#include <rd/core/gfx/menu_records.h>
#include <rd/core/gfx/menu_widgets.h>
#include <rd/core/gfx/menu_script.h>
#include "../apps/racing_dynamite/profile.hpp"
#include "../core/src/race/viewport.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include "headless_backend.hpp"
#include <iomanip>
#include <iostream>
#include <rd/core/championship.h>
#include <rd/core/race/race_settings.h>
#include <rd/core/context.hpp>
#include <rd/core/formats/images.hpp>
#include <rd/core/engine.hpp>
#include <rd/core/results_c.h>
#include <rd/core/gfx/transition.hpp>
#include <rd/core/gfx/menu_panel.hpp>
#include <stdexcept>
#include <source_location>

using namespace rd;

namespace rd::gfx {
struct MenuBackdropTrace {
    static double phase(const MenuBackdrop& backdrop) { return backdrop.phase_; }
    static void word(u32 value) {
        std::cout.write(reinterpret_cast<const char*>(&value), 4);
    }
    static void bytes(std::span<const u8> data) {
        std::cout.write(reinterpret_cast<const char*>(data.data()), data.size());
    }
    static void assets(const MenuBackdrop& backdrop) {
        word(u32(backdrop.frames_.size()));
        for (const auto& row : backdrop.frames_) {
            word(u32(row.commands.data() - backdrop.data_.data()));
            word(u32(row.points.data() - backdrop.data_.data()));
            word(u32(row.points.size() / 4));
        }
        word(u32(backdrop.raster_.textures.sheets.size()));
        for (const auto& sheet : backdrop.raster_.textures.sheets) bytes(sheet.mip_level(0));
        bytes(backdrop.shade_);
        bytes(backdrop.transparent_);
    }
    static void frame(const MenuBackdrop& backdrop) {
        word(backdrop.sequence_);
        word(backdrop.offset_);
        word(u32(backdrop.packets_.size()));
        for (const auto& cmd : backdrop.packets_) {
            word(cmd.opcode);
            for (auto v : cmd.vertices) {
                word(v.x);
                word(v.y);
            }
            word(cmd.payload);
            word(cmd.shading_word);
            word(cmd.sheet);
            word(u32(cmd.lookup));
            for (auto value : cmd.uv) word(value);
            word(cmd.half_u);
            word(cmd.half_v);
            word(cmd.width);
            word(cmd.height);
        }
    }
};
} // namespace rd::gfx

namespace {
struct ModeOutput : hal::IVideoOutput {
    u32 width = 0, height = 0, rejected_width = 0, requests = 0;
    bool set_mode(u32 w, u32 h) override {
        ++requests;
        if (w == rejected_width) return false;
        width = w;
        height = h;
        return true;
    }
    void present(const hal::FrameView& frame) override {
        if (width != frame.width || height != frame.height || width != frame.pitch_bytes ||
            frame.pixels.size() != width * height)
            throw std::runtime_error("frame outside configured video mode");
    }
};

struct TestOutput : hal::IAudioOutput {
    u32 sample_rate() const noexcept override { return 22050; }
    void submit_pcm_s16(std::span<const i16>) override {}
};

void check(bool ok, std::source_location location = std::source_location::current()) {
    if (!ok) throw std::runtime_error("camera check failed at line " + std::to_string(location.line()));
}
void script_bounds() {
    check(rd_script_page_count(-1) == 0 && rd_script_page_count(0) == 0);
    check(rd_script_page_count(65536) == 1 && rd_script_page_count(65537) == 2);
    check(rd_script_page_count(0x100001) == 16);
    const u32 xy[] = {5, 7};
    int emitted = 0;
    auto emit = [](void* ctx, const RdScriptPacket* packet) {
        ++*static_cast<int*>(ctx);
        check(packet->opcode == 11 && packet->xy[0] == 5 && packet->xy[3] == 7);
        return 1;
    };
    u8 line[] = {11, 1, 0, 0, 0, 0, 17, 255};
    for (u32 size = 0; size < sizeof(line); ++size)
        check(!rd_script_build(line, size, xy, 1, &emitted, emit));
    check(emitted == 1); // Complete line, missing end marker.
    check(rd_script_build(line, sizeof(line), xy, 1, &emitted, emit));
    line[4] = 1;
    check(!rd_script_build(line, sizeof(line), xy, 1, &emitted, emit));
    line[4] = line[5] = 255;
    check(!rd_script_build(line, sizeof(line), xy, 1, &emitted, emit));
    line[0] = 13;
    check(!rd_script_build(line, sizeof(line), xy, 1, &emitted, emit));
    line[0] = 2;
    check(!rd_script_build(line, sizeof(line), xy, 1, &emitted, emit));
    check(emitted == 2);
}

void dump_camera(const RaceWorldState& w, const ChaseCameraConfig& c) {
    std::cout << std::setprecision(17) << c.chase_camera_distance << ' ' << w.camera_shake;
    for (auto v : {c.cam_height, c.camera_yaw, c.reverse_yaw, c.roll_offset, c.elevation_smooth_offset,
                   c.converted_yaw, c.converted_reverse, c.cam_pos[0], c.cam_pos[1], c.cam_pos[2],
                   c.reverse_pos[0], c.reverse_pos[1], c.reverse_pos[2], c.camera_yaw_desired,
                   c.target_pitch, c.reverse_desired, c.terrain_offset})
        std::cout << ' ' << v;
    std::cout << '\n';
}
void dump() {
    RaceWorldState w;
    w.track.sequence.assign(2, {{1, 0.25}, {1, 0.75}});
    w.track.attributes.resize(2);
    auto& r = w.racers.emplace_back();
    auto& c = w.cameras.emplace_back();
    while (std::cin >> w.timing.countdown >> r.yaw >> r.roll >> c.chase_camera_distance >>
           c.chase_target_height >> c.cam_height >> r.has_quit_or_finished >> r.road_section_index >>
           r.road_mode >> w.track.attributes[1].byte_16_23 >> r.wrecked >> r.follow_finished >>
           r.spin_ticks >> c.elevation_smooth_offset >> r.submerged >> r.rolling) {
        w.camera_shake = true;
        c.cam_pos[0] = c.cam_pos[1] = c.cam_pos[2] = 0;
        c.reverse_pos = {};
        c.camera_yaw = r.yaw;
        c.reverse_yaw = r.yaw + 1;
        c.roll_offset = 10;
        c.camera_yaw_desired = r.yaw + 0.1;
        c.target_pitch = 0.05;
        c.reverse_desired = 3;
        c.terrain_offset = 20;
        r.pos_x = 100;
        r.pos_y = 50;
        r.pos_z = 200;
        r.speed_metric = 6;
        check(w.update_camera(0));
        dump_camera(w, c);
    }
}
// Inject finishing places after the actual menu and track load. Exercise
// the same hotkeys, score pages, countdown and scene teardown as live races.
void trial_results(bool dump = false) {
    headless::FixedStepClock clock(16);
    headless::HeadlessInputSource input;
    headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
    EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.vfs = &files;
    ctx.services.input = &input;
    Engine game(ctx);
    check(game.init());
    formats::GstGhost original;
    original.centiseconds = 15000;
    original.name = {'A', 'C', 'E', 0};
    original.records.resize(formats::kGstRecordCount);
    check(game.start_trial(formats::save_gst_ghost(original)));
    auto ticks = [&](int count) {
        for (int i = 0; i < count; ++i) {
            check(game.tick());
            clock.advance();
        }
    };
    auto& w = ctx.world;
    auto finish = [&](double seconds, u8 key) {
        ticks(410);
        check(!w.replay.captured.empty());
        auto& car = w.racers.at(0);
        car.has_quit_or_finished = car.finish_position = 1;
        car.completed_laps = 3;
        car.race_time_snapshot = seconds;
        w.timing.origin_ms = ctx.platform.last_frame_time_ms - u32(seconds * 1000);
        w.timing.finish = 119;
        ticks(4);
        check(w.results.page == 1);
        if (seconds == 125.375 || seconds == 129) {
            const bool rival_finished = seconds == 129;
            ticks(76);
            check(w.results.revealed == int(rival_finished));
            // The Windows cursor advances past the ghost, leaving both rows
            // in the completed pass. It stops on row zero without a rival.
            ticks(99);
            check(w.results.revealed == (rival_finished ? 2 : 0));
            const auto& layer = w.raster.result_layer;
            check(std::any_of(layer.begin() + 100 * 320, layer.begin() + 140 * 320,
                              [](u8 pixel) { return pixel != 0; }));
            const auto& ghost = w.replay.opponent;
            if (dump) {
                std::cout.put(char(w.players[0].car_model_id));
                std::cout.write(w.players[0].driver_name.data(), 16);
                std::cout.write(ghost.name.data(), 4);
                std::cout.put(char(w.settings.game_mode));
                std::cout.write(reinterpret_cast<const char*>(layer.data()), layer.size());
            }
            // A constant shade table marks every covered pixel, even transparent
            // ones. At y=78 the second name strip is below the first reveal.
            auto saved = w.raster.panel_lookup;
            std::ranges::fill(w.raster.panel_lookup, 155);
            ticks(2);
            const auto& pixels = ctx.primary_surface.pixels;
            check(std::all_of(pixels.begin()+78*320+50, pixels.begin()+78*320+270,
                              [](u8 pixel) { return pixel == 155; }) == rival_finished);
            w.raster.panel_lookup = std::move(saved);
        }
        input.push_key({key, true});
        ticks(1);
        input.push_key({key, false});
        ticks(120);
    };
    finish(125.375, 21);
    check(w.replay.opponent.centiseconds == 12537);
    auto first = formats::save_gst_ghost(w.replay.opponent);
    check(game.export_trial() == first);
    finish(129, 21);
    check(formats::save_gst_ghost(w.replay.opponent) == first);
    // A return from a long race must advance only one 16 ms menu frame.
    bool clocks_checked = false;
    game.on_entry = [&](std::string_view name, u32) {
        if (name != "Menu_Tick" || clocks_checked) return;
        if (ctx.menu.motion.single <= 0) {
            ctx.menu.motion.single = 1;
            ctx.menu.control_delay = 400;
            return;
        }
        check(ctx.menu.motion.single == 28 && ctx.menu.control_delay == 375);
        ctx.menu.motion.single = ctx.menu.control_delay = 0;
        clocks_checked = true;
    };
    finish(125.37, 49);
    check(clocks_checked);
    check(!ctx.game.in_race && ctx.game.menu_state && game.export_trial() == first);
    game.shutdown();
}

struct ExitVideo : ModeOutput {
    int clears = 0;
    void present(const hal::FrameView& frame) override {
        ModeOutput::present(frame);
        if (!requests) {
            check(frame.palette && std::ranges::all_of(frame.pixels, [](u8 pixel) { return !pixel; }));
            check(std::ranges::all_of(*frame.palette, [](auto color) { return !(color.r || color.g || color.b); }));
            ++clears;
        }
    }
};

void results(int tier = -1, int language = 0, int place = 1, bool split = false, bool layer = false,
             int board = 0, int resolution = 0, bool joystick = false, const char* campaign = nullptr,
             int opening_size = -1, bool seed_next_frame = false) {
    headless::FixedStepClock clock(16);
    headless::HeadlessInputSource input;
    headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
    headless::TocCdAudio cd;
    EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.vfs = &files;
    ctx.services.input = &input;
    if (tier >= 0 || joystick) {
        check(cd.load_toc_json("build/port-assets/toc.json"));
        ctx.services.cd_audio = &cd;
    }
    Engine game(ctx);
    check(game.init());
    if (joystick) ctx.menu.values[12][2] = 1;
    if (campaign) {
        sdl::Profile(campaign).load(game);
        check(ctx.menu.apply_settings().difficulty_tier == tier);
    } else if (tier >= 0) {
        check(tier <= 3 && language >= 0 && language < 6 && place >= 1 && place <= (split ? 6 : 3));
        formats::BtzSettings profile;
        check(formats::load_btz_settings(ctx.menu.export_settings(), profile));
        profile.language_id = language;
        profile.resolution_mode = resolution;
        profile.difficulty_tier = tier;
        profile.menu_setting_player_count = tier;
        check(ctx.menu.load_settings(formats::save_btz_settings(profile)));
    }
    if (opening_size >= 0) {
        check(opening_size <= 3);
        ctx.menu.values[10][1] = 3 - opening_size;
    }
    auto ticks = [&](int count) {
        for (int i = 0; i < count; ++i) {
            check(game.tick());
            clock.advance();
        }
    };
    auto press = [&](u8 key) {
        input.push_key({key, true});
        ticks(1);
        input.push_key({key, false});
        ticks(3);
    };
    if (resolution && tier < 0) {
        for (int key : {28, 208, 208, 28, 208, 28}) press(key);
        for (int i = 0; i < resolution; ++i) press(205);
        if (board == 3) {
            press(208);
            for (int i = 0; i < 3; ++i) press(203);
        }
        for (int key : {1, 1, 200, 200, 28, 28, 28}) press(key);
    } else if (split) {
        for (int key : {28, 208, 28, 28, 28, 205, 28, 205, 205, 28}) {
            press(key);
            if (key == 205) ticks(16);
        }
    } else if (campaign) {
        press(28);
        press(28);
        check(ctx.menu.active_page == 18);
        if (ctx.menu.selected_item == 1) press(200);
        check(ctx.menu.selected_item == 0);
        press(28);
        press(28);
    } else {
        for (int i = 0; i < 4; ++i)
            press(28);
    }
    ticks(430);
    auto& w = ctx.world;
    auto stick = [&](float x, float y, bool confirm = false) {
        input.set_axes(0, {x, std::max(0.f, -y), std::max(0.f, y), u32(confirm)});
        ticks(2);
    };
    if (joystick) {
        check(w.players[0].input_device == 1);
        w.players[0].input_device = 0;
        press(25);
        stick(0, 1);
        check(ctx.platform.race_paused && !w.pause.selection);
        w.players[0].input_device = 1;
        stick(0, 1);
        check(w.pause.selection == 1);
        stick(0, 0, true);
        check(w.pause.prompt == 2);
        stick(0, 0);
        press(49);
        check(!w.pause.prompt);
        stick(0, -1);
        check(!w.pause.selection);
        stick(1, 0);
        check(w.settings.cd_track_mode == 1);
        stick(0, 0);
        stick(-1, 0);
        check(w.settings.cd_track_mode == 0 && ctx.cd.race_track == 2);
        stick(0, 0);
        stick(-1, 0);
        check(w.settings.cd_track_mode == -1 && ctx.cd.race_track >= 1 && ctx.cd.race_track <= 8);
        stick(0, 0, true);
        check(!ctx.platform.race_paused);
        stick(0, 0);
    }
    auto finish = [&](int rank) {
        check(w.timing.active);
        for (int i = 0; i < 6; ++i) {
            auto& car = w.racers[i];
            car.has_quit_or_finished = 1;
            car.finish_position = (i + rank - 1) % 6 + 1;
            if (split && rank > 3) car.finish_position = i == 0 ? rank : i < rank ? i : i + 1;
            car.splits = {40, 40, 41};
            car.race_time_snapshot = 120 + car.finish_position;
        }
        w.timing.finish = 119;
        if (opening_size >= 0) {
            check(w.settings.screen_size == opening_size);
            for (int i = 0; i < 5 && !w.results.page; ++i) ticks(1);
        } else ticks(4);
        check(w.results.page == 1);
    };
    auto output = [&] {
        if (layer) {
            const auto& pixels = (board && board != 7) || split ? w.raster.result_layer : ctx.menu_graphics.panel_layer;
            std::cout.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
            if (board) {
                const auto& frame = ctx.primary_surface.pixels;
                std::cout.write(reinterpret_cast<const char*>(frame.data()), frame.size());
            }
        } else {
            std::cout << "P6\n" << ctx.primary_surface.width << " " << ctx.primary_surface.height << "\n255\n";
            for (auto index : ctx.primary_surface.pixels) {
                auto color = ctx.primary_surface.palette[index];
                std::cout.put(char(color.r)).put(char(color.g)).put(char(color.b));
            }
        }
    };
    auto write_roster = [&] {
        for (const auto& player : w.players) {
            std::cout.put(char(player.car_model_id));
            std::cout.write(player.driver_name.data(), 16);
        }
    };
    if (opening_size >= 0) {
        finish(2);
        check(w.results.reveal_width == 0);
        struct BoardOutput : ModeOutput {
            std::vector<u8> pixels;
            int presents = 0;
            void present(const hal::FrameView& frame) override {
                ModeOutput::present(frame);
                pixels.assign(frame.pixels.begin(), frame.pixels.end());
                ++presents;
            }
        } board_output;
        board_output.width = ctx.primary_surface.width;
        board_output.height = ctx.primary_surface.height;
        ctx.services.video = &board_output;
        write_roster();
        for (int i = 0; i < 2; ++i) {
            check(w.raster.view_count == (split && !i ? 2 : 1));
            check(w.settings.screen_size == opening_size);
            std::cout.put(char(w.results.reveal_width));
            output();
            if (!i) {
                if (seed_next_frame) {
                    auto& pixels = ctx.primary_surface.pixels;
                    check(bool(std::cin.read(reinterpret_cast<char*>(pixels.data()), pixels.size())));
                    check(std::cin.peek() == std::char_traits<char>::eof());
                }
                auto before = w.timing.updates;
                const auto previous_board = ctx.primary_surface.pixels;
                check(std::ranges::any_of(previous_board, [](u8 pixel) { return pixel != 0; }));
                for (int j = 0; j < 4 && w.timing.updates == before; ++j) ticks(1);
                check(w.timing.updates == before + 1);
                check(board_output.presents == 1);
                // The viewport rebuild clears the previous split board just
                // before the dispatcher presents and draws the merged board.
                if (split)
                    check(std::ranges::all_of(board_output.pixels, [](u8 pixel) { return pixel == 0; }));
                else
                    check(board_output.pixels == previous_board);
            }
        }
        game.shutdown();
        return;
    }
    if (board == 11) {
        finish(2);
        write_roster();
        int page, mode, network, lang, count, stage;
        while (std::cin >> page >> mode >> network >> lang >> count >> stage) {
            w.settings.track_index = stage;
            w.settings.language_id = lang;
            w.settings.game_mode = mode;
            w.settings.multiplayer_mode = network;
            w.results.page = page;
            w.results.scores[0] = page == 5 ? 10 : 0;
            for (int i = 0; i < 6; ++i) {
                auto& r = w.racers[i];
                r.race_time_snapshot = 120 + (i + 1) % 6 + 1;
                r.has_quit_or_finished = i < count;
                r.finish_position = i < count ? (i + 1) % count + 1 : 0;
            }
            ticks(2);
            const auto& layer = w.raster.result_layer;
            check(layer.size() == 320*480);
            std::cout.write(reinterpret_cast<const char*>(layer.data()), layer.size());
        }
        game.shutdown();
        return;
    }
    if (board == 9) {
        w.racers[0].finish_position = place;
        w.racers[0].has_quit_or_finished = 1;
        w.finish_hud.age[0] = 0;
        w.begin_finish();
        ticks(4);
        check(w.finish_hud.sounded[0] == 1 && w.finish_hud.frames[0] > 0 && w.finish_hud.frames[0] < 25);
        ticks(60);
        check(w.finish_hud.frames[0] >= 25 && w.timing.finish < 120 && !w.results.page);
        const auto& frame = ctx.primary_surface.pixels;
        std::cout.write(reinterpret_cast<const char*>(frame.data()), frame.size());
        // Isolate the same atlas entry over a known background for the
        // transformed Windows renderer comparison.
        gfx::Renderer2D renderer;
        std::vector<u8> canvas(320 * 200);
        check(renderer.configure(canvas.data(), 320, 320, 200, 8));
        renderer.set_render_lookup(w.raster.panel_lookup.data());
        for (int step = 1; step <= 25; ++step) {
            std::ranges::fill(canvas, 37);
            gfx::SpriteTransform transform{float(step * .04), 0};
            renderer.draw_sprite(*w.raster.result_sprites, w.raster.finish_panels[place - 1],
                                 {160 * 256, 100 * 256}, step < 25 ? &transform : nullptr);
            std::cout.write(reinterpret_cast<const char*>(canvas.data()), canvas.size());
        }
        game.shutdown();
        return;
    }
    if (board == 7) {
        check(language >= 0 && language < 6 && place >= 0 && place <= 3);
        ctx.game.championship_credits = place;
        w.settings.language_id = language;
        finish(4);
        press(28);
        input.push_key({28, true});
        ticks(1);
        input.push_key({28, false});
        check(w.results.page == 7 && !w.qualified());
        if (place) {
            const auto first = ctx.menu_graphics.panel_layer;
            press(208);
            check(w.results.selection == 1 && first != ctx.menu_graphics.panel_layer);
            press(200);
            check(w.results.selection == 0 && first == ctx.menu_graphics.panel_layer);
        } else {
            for (int step = 2; step <= 16; ++step) {
                const double phase = .1 * step;
                for (int frame = 0; frame < 4 && w.results.reject_phase < phase - 1e-9; ++frame) {
                    // Capture each sprite pose even when frames would otherwise
                    // alternate between one and two simulation ticks.
                    w.emitter_accumulator = 0;
                    ticks(1);
                }
                check(std::abs(w.results.reject_phase - phase) < 1e-9);
                if (layer) {
                    const auto& frame = ctx.primary_surface.pixels;
                    std::cout.write(reinterpret_cast<const char*>(frame.data()), frame.size());
                }
            }
            check(w.results.reject_phase > 1.57 && w.results.reject_phase < 1.61);
        }
        if (place || !layer) output();
        const auto before = ctx.menu_graphics.panel_layer;
        press(28);
        check(ctx.game.championship_credits == std::max(0, place - 1));
        if (place == 1) {
            // The last credit vanishes while the retry and quit labels stay.
            const auto& after = ctx.menu_graphics.panel_layer;
            check(before != after && w.results.fade > 0);
            for (int y = 0; y < 200; ++y)
                for (int x = 0; x < 320; ++x)
                    if (before[y * 320 + x] != after[y * 320 + x])
                        check(x >= 90 && y >= 88 && y < 113);
        }
        const bool quit_during_retry = place == 3 && language == 0;
        if (quit_during_retry) {
            check(w.timing.trial_ticks > 0 && !w.timing.trial_limit);
            press(208);
            press(28);
            check(w.results.exit == RaceWorldState::Results::quit && w.timing.trial_limit);
        }
        ticks(120);
        if (place && !quit_during_retry)
            check(ctx.game.in_race && ctx.game.championship_credits == place - 1);
        else
            check(!ctx.game.in_race && ctx.game.menu_state);
        game.shutdown();
        return;
    }
    if (board) {
        w.settings.language_id = language;
        if (board == 6) w.settings.game_mode = 3;
        if (resolution && board == 3)
            check(w.settings.screen_size == 3 && w.raster.viewports[0].left > 0);
        finish(2);
        const auto& view = w.raster.viewports[0];
        check(view.left == 0 && view.top == 0 && view.right + 1 == ctx.primary_surface.width &&
              view.bottom + 1 == ctx.primary_surface.height);
        check(w.results.revealed == 0 && w.results.reveal_width > 0 && w.results.reveal_width <= 40);
        press(41);
        check(!w.results.visible);
        press(41);
        check(w.results.visible);
        if (board != 5) ticks(390);
        if (board == 3 || board == 5) press(28);
        if (board == 5) {
            w.results.scores[0] = 10;
            press(28);
            check(w.championship_place(0) == 1);
        }
        check(w.results.revealed == 5 && w.results.reveal_width == 319);
        check(w.results.page == (board == 6 ? 1 : board));
        if (layer)
            for (auto& player : w.players)
                std::cout.put(char(player.car_model_id));
        output();
        game.shutdown();
        return;
    }
    if (tier >= 0) {
        constexpr int courses[4][7] = {{0, 1, 2, 3, 4}, {3, 2, 0, 4, 1, 5},
                                      {4, 3, 5, 1, 0, 2, 6}, {5, 0, 4, 6, 2, 1, 3}};
        constexpr int points[] = {0, 10, 7, 5, 3, 2, 1};
        const int last = std::min(6, 4 + tier);
        check(ctx.menu.course_count() == last + 1);
        for (int round = 0; round <= last; ++round) {
            check(w.settings.track_index == round && w.settings.difficulty_tier == tier);
            check(w.settings.game_splitscreen == int(split));
            finish(place);
            check(w.track.index == courses[tier][round]);
            for (int driver = 0; driver < 6; ++driver) {
                const int rank = w.racers[driver].finish_position;
                check(rank >= 1 && rank <= 6);
                check(w.results.scores[driver] == round * points[rank]);
                if (round) check(w.settings.driver_order[driver] == 6 - rank);
            }
            press(28);
            press(28);
            press(28);
            if (round < last) {
                ticks(120);
                w.timing.skip = 1;
                ticks(4);
                check(w.timing.countdown == -1);
            }
        }
        if (split) {
            check(w.results.page == 8 && w.results.award_tier < 0);
            check(w.championship_place(0) == place);
            check(w.championship_place(1) == (place > 3 ? 1 : place + 1));
        } else {
            check(cd.is_playing() && cd.current_track() == 8);
            check(w.results.page == 7 && w.results.award_tier == tier);
            const auto lines = w.award_lines(640, 480);
            check(lines.size() >= 5);
            if (w.settings.language_id == 0) check(lines[0].text == "CONGRATULATIONS!");
        }
        output();
        press(28);
        ticks(120);
        check(ctx.game.menu_state && !ctx.game.in_race);
        MenuState loaded;
        check(loaded.load_settings(ctx.menu.export_settings()));
        auto saved = loaded.apply_settings();
        const bool won = !split && place == 1;
        int level = std::min(3, tier + won);
        check(saved.difficulty_tier == level && int(saved.menu_setting_player_count) == level);
        check(saved.menu_setting_player_mode == (tier == 3 && won));
        check(loaded.available_cars == 7 + tier + won);
        check(loaded.course_count() == std::min(7, 5 + level));
        check(ctx.menu.course_count() == loaded.course_count());
        if (campaign) sdl::Profile(campaign).store(game);
        game.shutdown();
        return;
    }
    if (!joystick) {
        press(12);
        check(w.settings.screen_size == 1 && w.raster.viewports[0].left == 32);
    }
    finish(1);
    if (!joystick) {
        press(12);
        check(w.settings.screen_size == 1 && !w.raster.viewports[0].left);
        press(78);
        check(w.raster.width == 640 && w.raster.layout == 2);
        press(74);
        check(w.raster.width == 320 && w.raster.layout == 1);
    }
    check(w.results.cinematic && w.results.angle == 0);
    const auto first = ctx.lisa.camera.position;
    press(15);
    check(w.results.angle == 1 && first != ctx.lisa.camera.position);
    press(15);
    check(w.results.angle == 2);
    press(15);
    check(w.results.angle == 0 && w.results.leader == 0);
    auto verify_records = [&]() {
        formats::BtzSettings saved;
        check(formats::load_btz_settings(ctx.menu.export_settings(), saved));
        auto& records = saved.track_records[0];
        check(records[0].times[0] == 121 && records[1].times[0] == 40);
        check(records[0].names[0] == std::array<char, 4>{'P', 'L', '1', 0});
    };
    verify_records();
    press(28);
    check(w.results.page == 3 && w.results.angle == 1);
    press(28);
    check(w.results.page == 5 && w.results.angle == 2);
    ExitVideo exit_video;
    int saves = 0;
    game.on_menu_settings_applied = [&] {
        formats::BtzSettings saved;
        check(formats::load_btz_settings(ctx.menu.export_settings(), saved));
        check(saved.track_index == 1 && saved.driver_order[0] == 5 && saved.driver_order[5] == 0);
        check(saved.screen_size == w.settings.screen_size && saved.resolution_mode == w.settings.resolution_mode);
        if (!saves) {
            exit_video.width = ctx.primary_surface.width;
            exit_video.height = ctx.primary_surface.height;
            ctx.services.video = &exit_video;
        }
        check(exit_video.clears == int(saves != 0));
        check(w.track.surface.cells.empty() == (saves != 0));
        check(w.track.splines.empty() == (saves != 0));
        check(bool(w.raster.result_sprites) == (saves == 0));
        for (const auto& group : w.instruments)
            for (auto font : group) check((font < 0) == (saves == 2));
        if (saves == 2) check(w.scene.texture_groups.empty());
        ++saves;
    };
    press(28);
    ticks(120);
    ctx.services.video = nullptr;
    check(saves == 3 && exit_video.clears == 2 && !w.track.surface.cells.empty());
    game.on_menu_settings_applied = {};
    check(w.track.index == 1 && w.results.scores[0] == 10 && w.results.scores[5] == 1);
    check(w.settings.driver_order[0] == 5 && w.settings.driver_order[5] == 0);
    if (!joystick) {
        check(w.settings.screen_size == 1 && w.raster.viewports[0].left == 32);
        press(13);
        check(!w.settings.screen_size && !w.raster.viewports[0].left);
    }
    check(ctx.game.championship_credits == 3);
    finish(4);
    press(28);
    press(28);
    check(w.results.page == 7);
    if (joystick) {
        check(w.players[0].input_device == 1);
        stick(0, 0, true);
        stick(0, 0);
    } else press(28);
    check(w.results.fade == 100 && ctx.game.championship_credits == 2);
    check(w.timing.trial_ticks > 0 && w.timing.trial_ticks <= 20 && !w.timing.trial_limit);
    while (w.timing.trial_ticks < 20) {
        ticks(1);
        check(w.results.fade == 100 && ctx.game.championship_credits == 2);
    }
    // The race clock can skip a present tick between countdown updates.
    for (int i = 0; i < 4 && !w.timing.trial_limit; ++i) ticks(1);
    check(w.timing.trial_ticks == 21 && w.timing.trial_limit && w.results.fade == int(100 - w.timing.delta));
    ticks(120);
    check(w.track.index == 1 && w.results.scores[0] == 10 && ctx.game.championship_credits == 2);
    finish(6);
    w.ground.result.material = 7;
    press(28);
    press(28);
    if (joystick) {
        check(w.players[0].input_device == 1);
        stick(0, 1);
        check(w.results.selection == 1);
        stick(0, 0);
        press(25);
        stick(0, -1);
        check(ctx.platform.race_paused && w.pause.selection == 3);
        stick(0, 0, true);
        check(!ctx.platform.race_paused && w.results.exit == RaceWorldState::Results::quit);
        stick(0, 0);
    } else {
        press(208);
        press(28);
    }
    ticks(120);
    check(ctx.game.menu_state && !ctx.game.in_race);
    check(w.ground.result.material == 7);
    check(ctx.menu.active_page == 23 && ctx.menu.depth == 1 && ctx.menu.selected_item == 0);
    check(!ctx.intro.elapsed && !ctx.menu.returning_from_race);
    verify_records();
    game.shutdown();
}
} // namespace

int main(int argc, char** argv) {
    if (argc >= 2 && std::string_view(argv[1]) == "--opening-clock") {
        // Start the race through the normal menus with the profile's saved cursors.
        headless::FixedStepClock clock(16);
        headless::HeadlessInputSource keys;
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        headless::TocCdAudio cd("build/port-assets/toc.json");
        EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.input = &keys;
        ctx.services.vfs = &files;
        ctx.services.cd_audio = &cd;
        Engine game(ctx);
        check(game.init());
        int output = 2;
        if (argc >= 4 && std::string_view(argv[2]) == "--settings-in") {
            MenuState::SettingsImage bytes{};
            std::ifstream profile(argv[3], std::ios::binary);
            check(bool(profile.read(reinterpret_cast<char*>(bytes.data()), bytes.size())));
            check(profile.peek() == std::char_traits<char>::eof() && ctx.menu.load_settings(bytes));
            output = 4;
        }
        const auto choices = ctx.menu.saved_settings().menu_setting_choice;
        const bool split = choices[0] == 1 && choices[2] == 0;
        const bool ghost = argc >= output + 2 && std::string_view(argv[output]) == "--ghost-in";
        if (ghost) {
            check(choices[3] == 2 && !split);
            std::vector<u8> bytes(formats::kGstFileSize);
            std::ifstream recording(argv[output + 1], std::ios::binary);
            check(bool(recording.read(reinterpret_cast<char*>(bytes.data()), bytes.size())));
            check(recording.peek() == std::char_traits<char>::eof() && game.import_best(choices[6], bytes));
            output += 2;
        }
        const bool computer_driver = argc > output && std::string_view(argv[output]) == "--computer-driver";
        if (computer_driver) ++output;
        const bool split_computer_drivers = argc > output && std::string_view(argv[output]) == "--computer-drivers";
        if (split_computer_drivers) {
            check(split && !computer_driver);
            ++output;
        }
        const bool keyboard_mask = argc > output && std::string_view(argv[output]) == "--keyboard-mask";
        if (keyboard_mask) {
            check(split && !split_computer_drivers);
            ++output;
        }
        check(argc <= output + 2);
        const unsigned menu_ticks = 8 + (choices[3] != 0 ? 2 : 0) + (split ? 6 : 0);
        u8 menu_key = 28;
        for (unsigned tick = 0; tick < 120 && ctx.game.race_load_stage != 3; ++tick) {
            if (tick < menu_ticks) {
                const bool down = tick % 2 == 0;
                if (down) menu_key = split && ctx.menu.active_page == 23 && ctx.menu.selected_item == 0 ? 208 : 28;
                keys.push_key({menu_key, down});
            }
            clock.set_ms(tick * 16);
            check(game.tick());
            if (split_computer_drivers && ctx.game.race_load_stage == 2) {
                // Both drivers enter the normal race setup with computer control.
                ctx.world.players.at(0).controller_kind = 1;
                ctx.world.players.at(1).controller_kind = 1;
            }
        }
        check(ctx.game.race_load_stage == 3);
        u32 origin;
        check(bool(std::cin >> origin));
        check(origin >= clock.monotonic_ms());
        clock.set_ms(origin);
        check(game.tick() && ctx.world.timing.active && !ctx.world.timing.updates);
        check(bool(ctx.world.settings.game_splitscreen) == split);
        if (ghost) check(!ctx.world.replay.opponent.records.empty());
        std::ofstream pixels, vertices;
        if (argc > output) {
            pixels.open(argv[output], std::ios::binary);
            check(bool(pixels));
        }
        if (argc == output + 2) {
            vertices.open(argv[output + 1], std::ios::binary);
            check(bool(vertices));
            game.on_viewport = [&](std::size_t) {
                std::vector<u8> data(4 + 12 * ctx.lisa.vertices.size());
                BinaryWriter writer(data);
                check(writer.write_u32_le(u32(ctx.lisa.vertices.size())));
                for (auto point : ctx.lisa.vertices) {
                    check(writer.write_i32_le(point.x));
                    check(writer.write_i32_le(point.y));
                    check(writer.write_i32_le(point.depth));
                }
                vertices.write(reinterpret_cast<const char*>(data.data()), data.size());
                check(bool(vertices));
            };
        }
        u32 time;
        unsigned controls, previous_mask = 0;
        bool held = false;
        bool second, second_held = false;
        while (std::cin >> time >> controls) {
            check(time > clock.monotonic_ms());
            if (keyboard_mask) {
                check(controls <= 255);
                for (unsigned player = 0; player < 2; ++player) {
                    const auto& driver = ctx.world.players.at(player);
                    check(driver.controller_kind == 0 && driver.input_device == 0);
                    for (unsigned binding = 0; binding < 4; ++binding) {
                        const unsigned bit = 1u << (4 * player + binding);
                        if ((controls ^ previous_mask) & bit)
                            keys.push_key({driver.key_bindings[binding], (controls & bit) != 0});
                    }
                }
                previous_mask = controls;
            } else {
                check(controls <= 1);
                const bool accelerate = controls != 0;
                if (accelerate != held) keys.push_key({200, accelerate});
                held = accelerate;
                if (split) {
                    check(bool(std::cin >> second));
                    if (second != second_held) keys.push_key({33, second});
                    second_held = second;
                }
            }
            clock.set_ms(time);
            const auto before = ctx.world.timing.updates;
            if (computer_driver && before) {
                // The capture switches player one after the first race frame
                // so vehicle setup still uses the profile's driver type.
                ctx.world.players.front().controller_kind = ctx.world.results.page ? 0 : 1;
            }
            check(game.tick() && ctx.world.timing.updates == before + 1);
            std::cout << ctx.to_trace_json(before, "Race_RenderViewportFrame", time) << '\n';
            if (pixels.is_open()) {
                const auto& surface = ctx.primary_surface;
                pixels.write(reinterpret_cast<const char*>(surface.pixels.data()), surface.pixels.size());
                check(bool(pixels));
            }
        }
        game.shutdown();
        return std::cin.eof() ? 0 : 2;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--panel-init") {
        struct Files final : hal::IFileSystem {
            headless::PosixCaseInsensitiveVfs assets{"build/port-assets/data"};
            std::vector<u8> tiles;
            bool exists(std::string_view path) const override { return assets.exists(path); }
            bool read_file(std::string_view path, std::vector<u8>& out) const override {
                if (path != "MENUBKG.DAT") return assets.read_file(path, out);
                out = tiles;
                return true;
            }
            bool write_user_file(std::string_view, std::span<const u8>) override { return false; }
            std::vector<std::string> list_dir(std::string_view dir) const override { return assets.list_dir(dir); }
        } files;
        headless::FixedStepClock clock(16);
        EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.vfs = &files;
        Engine game(ctx);
        u32 size;
        while (std::cin.read(reinterpret_cast<char*>(&size), sizeof(size))) {
            check(size <= 65536);
            files.tiles.resize(size);
            check(bool(std::cin.read(reinterpret_cast<char*>(files.tiles.data()), size)));
            check(game.init());
            ctx.menu.active_page = 24;
            clock.advance();
            check(game.tick());
            const auto& loaded = ctx.menu_graphics.panel_tiles;
            check(loaded.size() == 37720);
            std::cout.write(reinterpret_cast<const char*>(loaded.data()), loaded.size());
            game.shutdown();
            check(loaded.empty() && !loaded.capacity());
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--menu-scene") {
        headless::FixedStepClock clock(16);
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.vfs = &files;
        Engine game(ctx);
        auto& g = ctx.menu_graphics;
        auto tick = [&](int page) {
            ctx.menu.active_page = page;
            clock.advance();
            check(game.tick() && ctx.menu.active_page == page);
        };
        for (int cycle = 0; cycle < 3; ++cycle) {
            clock.set_ms(0);
            check(game.init());
            tick(24);
            check(!g.models && !g.backdrop && g.panel_tiles.size() == 37720);
            check(ctx.primary_surface.pixels.front() == 0);
            tick(23);
            check(g.models && g.backdrop);
            const auto& m = *g.models;
            const auto& c = m.scene.camera;
            check(m.scene.textures.touch_iteration == 1);
            for (auto v : c.position) std::cout << v << ' ';
            for (auto v : c.target_position) std::cout << v << ' ';
            std::cout << c.target_roll << ' ' << c.screen_center_x << ' ' << c.zoom << '\n';
            for (auto& d : m.cars) {
                const auto& b = m.scene.spatial_objects.at(d.object.value).binding;
                std::cout << d.object.value << ' ' << (b.mesh.data() - m.meshes.data()) << ' ' << b.radius;
                for (auto v : d.position) std::cout << ' ' << v;
                for (auto v : d.parameter) std::cout << ' ' << v;
                std::cout << ' ' << d.runtime_state << '\n';
            }
            for (int i = -1; i <= 11; ++i) std::cout << m.car(i).object.value << ' ';
            std::cout << '\n';
            ctx.menu.sync_unlocks(ctx.menu.saved_settings());
            tick(16);
            check(g.preview && m.scene.textures.touch_iteration > 1);
            if (cycle == 1) {
                formats::GstGhost ghost;
                ghost.records.resize(formats::kGstRecordCount);
                check(game.start_trial(formats::save_gst_ghost(ghost)));
                check(!g.models && !g.backdrop && !g.preview && g.preview_image == -1);
                check(g.ready && !g.panel_tiles.empty());
            }
            game.shutdown();
            check(!g.ready && !g.models && !g.backdrop && g.panel_tiles.empty());
            check(!ctx.sprites.page_count() && !ctx.fonts.initialized);
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--teardown") {
        check(rd_teardown(nullptr, [](void*, RdTeardownOp op, int slot) {
            std::cout << int(op) << ' ' << slot << '\n';
            return 1;
        }));
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--finish-frame") {
        results(-1, 0, std::stoi(argv[2]), false, false, 9);
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--finish-motion") {
        double timer, delta;
        int done;
        while (std::cin >> timer >> delta >> done) {
            RdFinishHud state{};
            rd_finish_reset(&state);
            rd_finish_tick(&state);
            check(state.age[0] == 0xffffffffu && state.age[1] == 0xffffffffu);
            for (auto t : state.timers) check(t == 101);
            state.age[0] = 5;
            state.age[1] = 120;
            state.frames[0] = state.frames[1] = 3;
            rd_finish_advance(&state, timer, delta, done, done);
            std::cout << state.age[0] << ' ' << state.age[1] << ' ' << state.frames[0] << ' '
                      << state.frames[1] << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--finish-hud") {
        int player, mode, count, place, done, timer, age, frame, t, sounded;
        u32 seed;
        while (std::cin >> player >> mode >> count >> place >> done >> timer >> age >> frame >> t >> sounded >> seed) {
            RdFinishHud state{};
            state.age[player] = age;
            state.frames[player] = frame;
            state.sounded[player] = sounded;
            std::ranges::fill(state.timers, t);
            auto draw = rd_finish_draw(&state, player, mode, count, place, done, timer,
                                       player * 160, player * 160 + 160, 0, 120, &seed);
            std::cout << draw.place << ' ' << draw.x << ' ' << draw.y << ' ' << std::lround(draw.scale * 10000)
                      << ' ' << draw.sound << ' ' << state.sounded[player] << ' ' << seed;
            for (int i = player * 10; i < player * 10 + 6; ++i)
                std::cout << ' ' << state.timers[i] << ' ' << state.x[i] << ' ' << state.y[i];
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && (std::string_view(argv[1]) == "--exit-live" ||
                      std::string_view(argv[1]) == "--hud-pixels" || std::string_view(argv[1]) == "--arrows" ||
                      std::string_view(argv[1]) == "--rain-keys" ||
                      std::string_view(argv[1]) == "--chase-live")) {
        headless::FixedStepClock clock(16);
        headless::HeadlessInputSource input;
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.input = &input;
        ctx.services.vfs = &files;
        ModeOutput video;
        ctx.services.video = &video;
        Engine game(ctx);
        check(game.init());
        check(video.requests == 2 && video.width == 320 && video.height == 200);
        int mode, size, split;
        check(bool(std::cin >> mode >> size >> split));
        auto tick = [&] { check(game.tick()); clock.advance(); };
        auto press = [&](int key) {
            input.push_key({u8(key), true});
            tick();
            input.push_key({u8(key), false});
            tick();
        };
        for (int key : {28, 208, 208, 28, 208, 28}) press(key);
        for (int i = 0; i < mode; ++i) press(205);
        press(208);
        for (int i = 0; i < size; ++i) press(203);
        for (int key : {1, 1, 200, 200}) press(key);
        if (split) press(208);
        for (int i = 0; i < (split ? 5 : 3); ++i) press(28);
        for (int i = 0; i < 230; ++i) tick();
        auto& w = ctx.world;
        auto& t = w.raster;
        check(w.timing.active && w.track.name == "CANADA" && t.view_count == 1 + split);
        check(w.settings.resolution_mode == mode && w.settings.screen_size == size);
        if (std::string_view(argv[1]) == "--exit-live") {
            for (int key : {25, 208, 208, 28}) press(key);
            check(w.pause.prompt && ctx.platform.race_paused);
            ExitVideo output;
            output.width = video.width;
            output.height = video.height;
            ctx.services.video = &output;
            struct Queue : TestOutput {
                int discarded = 0;
                void discard_queued_audio() override { ++discarded; }
            } queue;
            ctx.services.audio = &queue;
            int writes = 0;
            check(!ctx.lisa.sine.empty() && !w.track.splines.empty());
            game.on_menu_settings_applied = [&] {
                check(output.clears == 1 && queue.discarded == 1);
                check(ctx.lisa.sine.empty() && w.track.splines.empty() && !t.result_sprites);
                if (++writes == 2) check(w.scene.texture_groups.empty());
            };
            press(21);
            check(writes == 2 && output.clears == 2 && output.requests);
            check(!ctx.game.in_race && w.track.meshes.empty() && w.racers.empty());
            game.shutdown();
            return 0;
        }
        if (std::string_view(argv[1]) == "--rain-keys") {
            press(25);
            check(ctx.platform.race_paused);
            auto& weather = w.scene.weather;
            auto& palette = ctx.primary_surface.palette;
            weather.active[0] = true;
            auto* colors = reinterpret_cast<u8*>(weather.clear_palette.data());
            for (int i = 0; i < 768; ++i) colors[i] = u8(137 * i + 23);
            for (int i = 0; i < 25; ++i)
                weather.advance(std::span(w.racers).first(1 + split), weather.tick + 3, -1,
                                w.ai_random, palette, 320, 200);
            palette.fill({255, 255, 255});
            const auto requests = video.requests;
            press(12);
            check(video.requests == requests);
            check(w.settings.screen_size == 1);
            check(std::ranges::all_of(palette, [](auto c) { return c.r == 255 && c.g == 255 && c.b == 255; }));
            press(78);
            check(ctx.primary_surface.width == 640);
            check(ctx.surfaces.primary.width == 640 && ctx.surfaces.type1[0].height == 480);
            check(ctx.surfaces.palette_created && !ctx.surfaces.type1[1].active);
            std::cout.write(reinterpret_cast<const char*>(palette.data()), sizeof(palette));
            weather.active[0] = false;
            press(74);
            check(ctx.primary_surface.width == 320 && ctx.platform.race_paused);
            check(video.requests == requests + 2);
            std::cout.write(reinterpret_cast<const char*>(palette.data()), sizeof(palette));
            video.rejected_width = 640;
            input.push_key({78, true});
            check(!game.tick());
            check(w.load_error == "Cannot use this graphics mode.\n");
            check(video.width == 320 && ctx.primary_surface.width == 320);
            check(!ctx.primary_surface.active && !ctx.surfaces.primary.active &&
                  !ctx.surfaces.type1[0].active && !ctx.surfaces.palette_created);
            return 0;
        }
        if (std::string_view(argv[1]) == "--chase-live") {
            // Start the Windows chase update from this same checkpoint.
            // Only racer inputs and road data are shared after this point.
            for (int i = 0; i < t.view_count; ++i) {
                std::cout << w.cameras[i].chase_target_height << ' ';
                dump_camera(w, w.cameras[i]);
            }
            input.push_key({200, true});
            if (split) input.push_key({33, true});
            for (int step = 0; step < 500; ++step) {
                if (step == 200 || step == 260) input.push_key({203, step == 200});
                if (step == 300 || step == 380) input.push_key({205, step == 300});
                const auto previous = w.timing.updates;
                for (int i = 0; i < 4 && w.timing.updates == previous; ++i) tick();
                check(w.timing.updates == previous + 1);
                check(w.timing.active && !ctx.platform.race_paused && t.view_count == 1 + split);
                for (int i = 0; i < t.view_count; ++i) {
                    const auto& r = w.racers[i];
                    const auto& road = w.track.sequence.at(std::abs(r.road_section_index));
                    const auto& link = r.road_section_index < 0 ? road.alternate : road.forward;
                    std::cout << w.timing.countdown << ' ' << r.pos_x << ' ' << r.pos_y << ' ' << r.pos_z
                              << ' ' << r.yaw << ' ' << r.roll << ' ' << r.speed_metric << ' ' << r.wrecked
                              << ' ' << r.submerged << ' ' << r.rolling << ' ' << r.road_section_index
                              << ' ' << r.road_mode << ' ' << r.has_quit_or_finished << ' ' << r.spin_ticks
                              << ' ' << r.follow_finished << ' ' << road.forward.angle << ' ' << road.alternate.angle
                              << ' ' << w.track.attributes.at(link.placement).byte_16_23 << ' ';
                    dump_camera(w, w.cameras[i]);
                }
            }
            return 0;
        }
        if (std::string_view(argv[1]) == "--arrows") {
            auto& pixels = ctx.primary_surface.pixels;
            auto& lisa = ctx.lisa;
            check(w.scene.arrows.size() == std::size_t(t.view_count));
            for (int i = 0; i < t.view_count; ++i) {
                auto& arrow = w.scene.arrows[i];
                check(!arrow.runtime_state);
                w.set_race_view(lisa.camera, i);
                w.configure_viewport(lisa, i);
                gfx::LisaRasterContext frame{pixels, t.viewports[i], t.table, t.shade, t.panel_lookup, t.transparency};
                auto draw = [&](double timer) {
                    std::fill(pixels.begin(), pixels.end(), 0);
                    w.timing.countdown = timer;
                    auto seed = w.ai_random;
                    const int iteration = lisa.textures.touch_iteration;
                    const int draws = !iteration ? 0 : iteration < 10 ? 160 : 8;
                    for (int j = 0; j < draws; ++j) seed = 214013u * seed + 2531011u;
                    check(w.render_viewport(lisa, i, frame));
                    check(w.ai_random == seed);
                    for (const auto& d : w.scene.arrows) check(!d.runtime_state);
                    return pixels;
                };
                const auto off = draw(-1);
                const auto on = draw(64);
                check(off != on && off == draw(72) && on == draw(80));
                for (int y = 0; y < t.height; ++y)
                    for (int x = 0; x < t.width; ++x)
                        if (off[y*t.width+x] != on[y*t.width+x])
                            check(x >= frame.clip.left && x <= frame.clip.right &&
                                  y >= frame.clip.top && y <= frame.clip.bottom);
                check(lisa.move_dynamic_object(arrow));
                check(on == draw(-1));
            }
            double timer;
            while (std::cin >> timer) std::cout << rd_viewport_arrow(timer) << '\n';
            check(std::cin.eof());
            return 0;
        }
        // Render loaded meshes before the HUD. Keep the scene identical
        // on both sides so every differing pixel belongs to the overlay.
        const auto initial = w.scene.vehicles[0].body.position;
        input.push_key({200, true});
        if (split) input.push_key({33, true});
        for (int i = 0; i < 240; ++i) tick();
        check(w.scene.vehicles[0].body.position != initial);
        auto& pixels = ctx.primary_surface.pixels;
        std::fill(pixels.begin(), pixels.end(), 0);
        for (int i = 0; i < t.view_count; ++i) {
            w.set_race_view(ctx.lisa.camera, i);
            w.configure_viewport(ctx.lisa, i);
            gfx::LisaRasterContext frame{pixels, t.viewports[i], t.table, t.shade, t.panel_lookup, t.transparency};
            check(ctx.lisa.render_scene(frame.clip) && !ctx.lisa.draw_commands.empty());
            check(ctx.lisa.execute_raster_commands(frame));
        }
        const auto scene = pixels;
        std::cout.write(reinterpret_cast<const char*>(scene.data()), scene.size());
        w.notifications = {};
        check(w.notify("AB", 80, 8, -1) == 0);
        check(w.notify("BA", 80, 8, t.view_count == 2 ? 0 : -1) == 1);
        check(w.notify("A", 80, 8, t.view_count == 2 ? 1 : -1) == 2);
        w.timing.delta = 1.;
        w.timing.elapsed = 300.;
        w.settings.game_mode = 1;
        w.settings.difficulty_tier = 0;
        int player, laps, gear, flash, sign;
        double rpm, angle, speed, charge;
        while (std::cin >> player >> laps >> gear >> flash >> rpm >> angle >> speed >> charge >> w.timing.countdown >> sign) {
            check(player >= 0 && player < t.view_count);
            auto& r = w.racers[player];
            r.current_standing_rank = 2;
            r.completed_laps = laps;
            r.race_time_snapshot = 51.25;
            r.lap_elapsed = 11.5;
            r.splits = {13.25, 14.5, 12.};
            r.gear = gear;
            check(bool(std::cin >> w.cameras[player].height_offset >> ctx.platform.race_paused
                                >> w.settings.multiplayer_mode >> w.ai_random >> r.gear_frame >> r.turbo_active));
            r.turbo_flash = flash;
            r.turbo_charge = charge;
            r.rpm = rpm;
            r.needle_angle = angle;
            w.physics[player].speed = speed;
            r.road_section_index = r.previous_section = 1;
            r.sign_flash = r.wrong_way_timer = 0;
            const auto segment = w.track.sequence.at(1).forward.placement;
            w.track.attributes.at(segment).byte_24_31 = sign;
            if (sign) {
                std::ranges::copy(scene, pixels.begin());
            } else {
                for (u32 i = 0; i < pixels.size(); ++i) pixels[i] = u8(i * 17 + i / t.width);
            }
            gfx::LisaRasterContext frame{pixels, t.viewports[player], t.table, t.shade, t.panel_lookup, t.transparency};
            check(game.draw_hud(player, frame));
            gfx::MenuBackdropTrace::word(w.ai_random);
            gfx::MenuBackdropTrace::word(r.turbo_flash);
            std::cout.write(reinterpret_cast<const char*>(&r.gear_frame), sizeof(r.gear_frame));
            std::cout.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
        }
        check(std::cin.eof() && std::cout.good());
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--hud-readouts") {
        for (int res = 0; res < 3; ++res)
            for (int size = 0; size < 4; ++size)
                for (int split = 0; split < 2; ++split)
                    std::cout << rd_select_hud_layout(res, size, split) << ' ';
        std::cout << '\n';
        for (const auto& h : rd_hud_layouts) {
            for (int i = 0; i < 144; ++i) std::cout << h.rectangles[i] << ' ';
            for (int i = 0; i < 28; ++i) std::cout << h.coordinates[i] << ' ';
            for (int i = 0; i < 8; ++i) std::cout << h.text[i] << ' ';
            std::cout << '\n';
        }
        int layout, player, mode, racers, ordering;
        double countdown;
        RdHudTimes times{0, 2, 0, 1, 10., 20., {30., 40., 50.}};
        while (std::cin >> layout >> player >> mode >> racers >> ordering >> times.laps >>
               times.finished >> countdown) {
            check(layout >= 0 && layout < 3);
            RdHudReadout out[8];
            const int count = rd_hud_readouts(out, &times, layout, player * 160, 0, 120, mode,
                                               racers, ordering, 3, countdown);
            for (int i = 0; i < count; ++i)
                std::cout << out[i].handle << ' ' << out[i].x << ' ' << out[i].y << ' '
                          << out[i].label << ' ';
            std::cout << '\n';
        }
        check(std::cin.eof());
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--hud-motion") {
        int x, y, right, bottom, paused;
        u32 seed;
        double shake;
        while (std::cin >> x >> y >> right >> bottom >> shake >> paused >> seed) {
            auto b = rd_hud_bounds(x, y, right, bottom, shake, paused, &seed);
            std::cout << b.left << ' ' << b.top << ' ' << b.right << ' ' << b.bottom << ' '
                      << b.dial_right << ' ' << b.dial_bottom << ' ' << seed << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--reveal") {
        int pos, width, mode, finished;
        while (std::cin >> pos >> width >> mode >> finished) {
            rd_results_step(&pos, &width, mode, finished, 500, 10.);
            std::cout << pos << ' ' << width << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--board-shade") {
        std::vector<u8> layer(320 * 480), shades(65536);
        for (int i = 0; i < 320 * 480; ++i) layer[i] = u8(i * 13 + i / 320);
        for (int i = 0; i < 65536; ++i) shades[i] = u8((i >> 8) + i * 3);
        int width, height, page, mode, pos, reveal;
        while (std::cin >> width >> height >> page >> mode >> pos >> reveal) {
            std::vector<u8> frame(width * height, 37);
            rd_results_blit(layer.data(), frame.data(), shades.data(), width, height, page, mode, 63, pos, reveal);
            std::cout.write(reinterpret_cast<const char*>(frame.data()), frame.size());
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--pause-pixels") {
        headless::FixedStepClock clock(16);
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.vfs = &files;
        Engine game(ctx);
        formats::GstGhost ghost;
        ghost.records.resize(formats::kGstRecordCount);
        check(game.init() && game.start_trial(formats::save_gst_ghost(ghost)));
        auto& w = ctx.world;
        int mode;
        check(bool(std::cin >> mode) && mode >= 0 && mode < 3);
        w.settings.resolution_mode = mode;
        for (int i = 0; i < 2; ++i) {
            clock.advance();
            check(game.tick());
        }
        check(ctx.game.in_race);
        for (int i = 0; i < 17; ++i) {
            const auto& slot = ctx.fonts.fonts[i];
            check(slot.in_use);
            check((i < 8 ? ctx.fonts.system_fonts[i] : w.instruments[(i-8)/3][(i-8)%3]) == i);
            std::cout.put(char(slot.is_proportional)).put(char(slot.extra_spacing));
        }
        auto& frame = ctx.primary_surface;
        w.settings.game_mode = 0;
        w.settings.multiplayer_mode = 2;
        ctx.platform.race_paused = 1;
        ctx.lisa.textures.touch_iteration = 10;
        while (std::cin >> w.settings.language_id >> w.pause.selection >> w.pause.prompt >>
               w.settings.cd_track_mode >> ctx.game.championship_credits) {
            ctx.cd.race_track = 7;
            const auto passes = ctx.lisa.textures.touch_iteration;
            const auto steps = w.timing.physics_steps;
            clock.advance();
            check(game.tick() && ctx.platform.race_paused);
            check(w.timing.physics_steps == steps);
            check(ctx.lisa.textures.touch_iteration == passes + 1);
            std::cout.write(reinterpret_cast<const char*>(w.pause.backdrop.data()), w.pause.backdrop.size());
            std::cout.write(reinterpret_cast<const char*>(w.pause.scratch.data() + 0x25800), 32000);
            std::cout.write(reinterpret_cast<const char*>(frame.pixels.data()), frame.pixels.size());
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--menu-sprites") {
        int transformed, x, y;
        u32 handle;
        float scale, angle;
        while (std::cin >> transformed >> handle >> x >> y >> scale >> angle) {
            auto sprite = transformed ? rd_menu_transform(handle, x, y, scale, angle)
                                      : rd_menu_sprite(handle, x, y);
            static_assert(sizeof(sprite) == 24);
            std::cout.write(reinterpret_cast<const char*>(&sprite), sizeof(sprite));
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--page-cache") {
        struct Output : TestOutput {
            u32 fills = 0;
            void fill_audio(Engine&) override { ++fills; }
        } output;
        headless::FixedStepClock clock(16);
        headless::HeadlessInputSource keys;
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.vfs = &files;
        ctx.services.input = &keys;
        ctx.services.audio = &output;
        Engine game(ctx);
        check(game.init());
        int scan;
        while (std::cin >> scan) {
            for (bool down : {true, false}) {
                if (scan) keys.push_key({u8(scan), down});
                output.fills = 0;
                check(game.tick());
                const auto& menu = ctx.menu;
                const auto& graphics = ctx.menu_graphics;
                gfx::MenuBackdropTrace::word(menu.active_page);
                gfx::MenuBackdropTrace::word(menu.selected_item);
                gfx::MenuBackdropTrace::word(output.fills);
                gfx::MenuBackdropTrace::bytes(menu.export_settings());
                gfx::MenuBackdropTrace::bytes(graphics.backdrop->pixels());
                gfx::MenuBackdropTrace::bytes(ctx.primary_surface.pixels);
                clock.advance();
            }
        }
        return 0;
    }
    const bool fade_pages = argc == 2 && std::string_view(argv[1]) == "--fade-pages";
    if (fade_pages || (argc == 2 && std::string_view(argv[1]) == "--menu-frames")) {
        headless::FixedStepClock clock(16);
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.vfs = &files;
        Engine game(ctx);
        check(game.init());
        int lang, page, selected, variant;
        double idle;
        while (std::cin >> lang >> page >> selected >> variant >> idle) {
            auto& menu = ctx.menu;
            if (page == 14) {
                auto roster = MenuState{}.saved_settings();
                int humans = (variant - 10) % 6 + 1;
                roster.num_racers = 6;
                roster.track_index = (lang + variant) % 7;
                for (int i = 0; i < 6; ++i) {
                    roster.driver_types[i] = i < humans ? (i ? 2 : 0) : 1;
                    roster.player_car_ids[i] = (i + variant) % 11;
                    auto& name = i ? roster.driver_names[i-1] : roster.player1_custom_name;
                    name = {'C', 'A', 'R', char('1' + i)};
                }
                check(menu.load_settings(formats::save_btz_settings(roster)));
                menu.session.mode = variant < 16 ? 3 : 4;
                menu.session.stage = variant >= 22;
                menu.session.peers = humans - 1;
            }
            menu.active_page = page;
            menu.selected_item = menu.selections.at(page) = selected;
            menu.values[24][0] = lang;
            // Variants cover editing, duplicate bindings, locked entries and
            // the preview timer immediately before the current tick.
            if (page == 15) {
                auto profile = menu.saved_settings();
                profile.menu_setting_player_count = variant == 5 ? 1 : variant == 6 ? 2 : 0;
                menu.sync_unlocks(profile);
            }
            if (page == 16 || page == 17) {
                menu.available_cars = 11;
                for (int i = 0; i < 11; ++i) menu.car_map[i] = i;
                menu.values[page][0] = selected;
                menu.selected_item = menu.selections[page] = 0;
                menu.selections[23] = 1;
                menu.selections[20] = 0;
            }
            menu.editing_name = variant == 1;
            menu.motion = {};
            // Independent snapshots bypass the key that requests this draw.
            menu.motion.redraw = page != 14;
            menu.motion.conflict = variant == 2;
            menu.motion.track = variant >= 100 ? variant - 100 : 0;
            menu.preview_slot = menu.motion.track >= 200 ? selected : 0;
            if (page == 16 || page == 17) {
                menu.motion.direction = variant >= 600 ? -1 : 1;
                menu.motion.car = variant ? variant % 500 - 100 : 0;
                menu.preview_slot = menu.motion.car >= 160 ? selected :
                    (selected - menu.motion.direction + 11) % 11;
            }
            menu.binding_key = variant == 3;
            menu.championship_enabled = variant != 4;
            if (menu.editing_name) std::copy_n("ABZ", 4, menu.draft_name.data());
            menu.idle_time = fade_pages ? 0 : idle;
            if (fade_pages) {
                ctx.intro.elapsed = idle;
                ctx.intro.started = true;
            }
            clock.advance();
            check(game.tick() && menu.active_page == page);
            auto image = menu.export_settings();
            std::cout.write(reinterpret_cast<const char*>(image.data()), image.size());
            const auto timer = fade_pages ? ctx.intro.elapsed : menu.idle_time;
            std::cout.write(reinterpret_cast<const char*>(&timer), sizeof(timer));
            std::cout.write(reinterpret_cast<const char*>(ctx.primary_surface.pixels.data()), 64000);
            if (page != 24) {
                auto background = ctx.menu_graphics.backdrop->pixels();
                std::cout.write(reinterpret_cast<const char*>(background.data()), 64000);
            }
            if (page == 16 || page == 17) {
                // Reproject at the fixed Windows center. The reference moves
                // the raster target independently for each car.
                auto& g = *ctx.menu_graphics.models;
                auto& scene = g.scene;
                for (int i = 0; i < g.pass_count; ++i) {
                    const auto& pass = g.passes[i];
                    const auto d = pass.distance;
                    scene.camera.position = {1000., double(int(240 / d + 1000)), double(int(-460 / d + 1000))};
                    scene.camera.screen_center_x = 160;
                    scene.camera.screen_center_y = 100;
                    scene.visible_objects.assign(1, g.car(pass.model).object);
                    scene.camera.visible_object_count = 1;
                    check(scene.render_scene({0, 0, 319, 199}));
                    std::cout << pass.model << ' ' << pass.x << ' ' << pass.y << ' '
                              << g.car(pass.model).parameter[1] << ' ' << int(scene.camera.position[1])
                              << ' ' << int(scene.camera.position[2]) << ' ' << scene.draw_commands.size() << '\n';
                    for (auto index : scene.draw_commands) {
                        const auto& packet = scene.raster_packet_storage.at(index);
                        check(!packet.sheet && !packet.mip && packet.expanded_slot == -1);
                        std::cout << packet.opcode << ' ' << packet.page_offset << ' ' << int(packet.lookup);
                        for (auto v : packet.vertices)
                            std::cout << ' ' << v.x << ' ' << v.y << ' ' << v.depth;
                        for (auto coord : packet.uv) std::cout << ' ' << coord;
                        std::cout << '\n';
                    }
                }
            }
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--menu-bounds") {
        int page, now;
        double timer;
        double intro;
        while (std::cin >> page >> timer >> now >> intro) {
            auto [l, t, r, b] = rd_menu_bounds(page, 0, timer, now, intro);
            std::cout << l << ' ' << t << ' ' << r << ' ' << b << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--opening-wave") {
        for (int lang = 0; lang < 6; ++lang) {
            headless::FixedStepClock clock(16);
            headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
            EngineContext ctx;
            ctx.services.clock = &clock;
            ctx.services.vfs = &files;
            Engine game(ctx);
            check(game.init());
            auto& m = ctx.menu;
            m.values[24][0] = lang;
            m.active_page = 15;
            m.depth = 5;
            m.selections[23] = 3;
            m.selected_item = m.selections[15] = 2;
            m.idle_time = 1100;
            m.reset_navigation();
            check(game.tick());
            check(m.active_page == 23 && m.selected_item == 0 && m.depth == 1);
            check(m.values[24][0] == lang && m.selections[15] == 2 && !ctx.intro.elapsed);
            check(!m.returning_from_race && m.opening_timer == .01);
            const auto& pixels = ctx.primary_surface.pixels;
            check(std::all_of(pixels.begin(), pixels.end(), [](u8 c) { return c == 0; }));
            for (int frame = 1; frame <= 50; ++frame) {
                clock.advance();
                check(game.tick());
                check((m.opening_timer != 0) == (frame < 50));
            }
            check(std::any_of(pixels.begin(), pixels.end(), [](u8 c) { return c != 0; }));
            game.shutdown();
        }
        double timer, dt;
        while (std::cin >> timer >> dt) {
            timer = rd_menu_opening_step(timer, dt);
            std::cout << std::setprecision(17) << timer << ' '
                      << (timer ? rd_menu_opening_progress(timer) : -1.) << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--menu-clock") {
        double intro, frame, idle, delta;
        int page;
        while (std::cin >> intro >> frame >> idle >> delta >> page) {
            int decodes = 0, redraw = 0, releases = 0;
            for (int i = 0; i <= int(delta); ++i) {
                int flags = rd_menu_step(&intro, &frame, &idle, i == int(delta) ? delta-i : 1., page);
                decodes += !!(flags & RD_MENU_DECODE);
                redraw |= !!(flags & RD_MENU_REDRAW);
                releases += !!(flags & RD_MENU_RELEASE_CONTROLS);
            }
            std::cout << std::setprecision(17) << intro << ' ' << frame << ' ' << idle << ' '
                      << decodes << ' ' << redraw << ' ' << releases;
            const auto fade = rd_menu_fade(intro, 1);
            std::cout << ' ' << fade.from << ' ' << fade.to << ' ' << fade.factor
                      << ' ' << fade.start << ' ' << fade.sample << ' ' << fade.volume << ' ' << fade.rate << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--credits") {
        headless::FixedStepClock clock(16);
        headless::HeadlessInputSource source;
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.vfs = &files;
        ctx.services.input = &source;
        Engine game(ctx);
        check(game.init());
        auto& m = ctx.menu;
        check(rd_menu_idle(0, 1100, 24, &m.motion.redraw) == 0 && rd_menu_idle(0, 1100, 14, &m.motion.redraw) == 0);
        check(rd_menu_idle(3779.5, 1.25, 23, &m.motion.redraw) == 1080.25);
        source.push_key({28, true});
        check(game.tick() && m.active_page == 23);
        source.push_key({28, false});
        clock.advance();
        check(game.tick());
        for (int lang = 0; lang < 6; ++lang) {
            m.values[24][0] = lang;
            for (int card = 0; card < 16; ++card) {
                m.idle_time = 1080 + 168*card;
                clock.advance();
                check(game.tick());
                auto& g = ctx.menu_graphics;
                auto background = g.backdrop->pixels();
                for (auto data : {g.panel_layer.data(), ctx.primary_surface.pixels.data()})
                    std::cout.write(reinterpret_cast<const char*>(data), 64000);
                std::cout.write(reinterpret_cast<const char*>(background.data()), 64000);
            }
        }
        source.push_key({208, true});
        clock.advance();
        check(game.tick() && !m.idle_time && m.active_page == 23 && !m.selected_item);
        source.push_key({208, false});
        clock.advance();
        check(game.tick());
        source.push_key({208, true});
        clock.advance();
        check(game.tick() && m.selected_item == 1);
        source.push_key({208, false});
        const auto start = clock.monotonic_ms();
        for (int step = 1; step <= 101; ++step) {
            clock.set_ms(start + step*300);
            check(game.tick());
            if (step == 99) check(m.idle_time < 1080);
        }
        check(m.idle_time > 1080 && m.idle_time < 1091);
        check(rd_menu_bounds(23, 0, m.idle_time, 499, 0).bottom == 199);
        check(rd_menu_bounds(23, 0, m.idle_time, 500, 0).bottom == 191);
        return 0;
    }
    const bool navigation = argc == 3 && std::string_view(argv[1]) == "--intro-route";
    if (argc == 3 && (navigation || std::string_view(argv[1]) == "--intro-return" ||
                      std::string_view(argv[1]) == "--intro-skip" ||
                      std::string_view(argv[1]) == "--intro-step" ||
                      std::string_view(argv[1]) == "--intro-palettes")) {
        headless::FixedStepClock clock(std::stoi(argv[2]));
        headless::HeadlessInputSource source;
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.vfs = &files;
        ctx.services.input = &source;
        const bool palettes = std::string_view(argv[1]) == "--intro-palettes";
        TestOutput output;
        if (palettes) ctx.services.audio = &output;
        Engine game(ctx);
        check(game.init());
        ctx.intro.requested = true;
        source.push_key({28, true});
        check(game.tick() && ctx.intro.elapsed > 0);
        source.push_key({28, false});
        const bool skip = navigation || std::string_view(argv[1]) == "--intro-skip";
        std::array<u8, 128> events{};
        if (navigation) {
            int at, scan;
            while (std::cin >> at >> scan) events.at(at) = u8(scan);
        }
        const bool frames = skip || std::string_view(argv[1]) == "--intro-return";
        int tick = 0;
        while (ctx.intro.elapsed) {
            ++tick;
            if (skip && tick == 7) source.push_key({30, true});
            if (skip && tick == 8) source.push_key({30, false});
            if (navigation) {
                if (events.at(tick-1)) source.push_key({events[tick-1], false});
                if (events.at(tick)) source.push_key({events[tick], true});
            }
            const bool was_started = ctx.intro.started;
            clock.advance();
            check(game.tick());
            if (frames) {
                if (!ctx.intro.elapsed) break;
                const auto& g = ctx.menu_graphics;
                if (ctx.intro.elapsed < 1278.) {
                    check(!g.backdrop);
                    continue;
                }
                check(g.backdrop && (navigation || ctx.menu.active_page == 23));
                gfx::MenuBackdropTrace::word(tick);
                gfx::MenuBackdropTrace::word(ctx.menu.active_page);
                gfx::MenuBackdropTrace::word(ctx.menu.selected_item);
                const double info[] = {ctx.intro.elapsed, gfx::MenuBackdropTrace::phase(*g.backdrop)};
                std::cout.write(reinterpret_cast<const char*>(info), sizeof(info));
                gfx::MenuBackdropTrace::bytes(ctx.menu.export_settings());
                gfx::MenuBackdropTrace::bytes(g.backdrop->pixels());
                gfx::MenuBackdropTrace::bytes(ctx.primary_surface.pixels);
            } else if (palettes) {
                if (!was_started && ctx.intro.started)
                    check(std::ranges::all_of(ctx.primary_surface.pixels, [](u8 pixel) { return pixel == 0; }));
                if (ctx.intro.started) {
                    check(ctx.intro.voices[0] != ctx.intro.voices[1]);
                    for (auto handle : ctx.intro.voices) {
                        const auto* voice = ctx.mixer.resolve(handle);
                        check(voice && voice->sample == ctx.menu_samples.get(0, 0, 3));
                        check(voice->volume == 65000 && voice->frequency == 22050);
                    }
                }
                std::cout.write(reinterpret_cast<const char*>(ctx.primary_surface.palette.data()), 768);
                std::cout.put(char(ctx.intro.started));
            } else {
                std::cout << ctx.intro.frame << '\n';
            }
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--record-layer") {
        auto image = MenuState{}.export_settings();
        std::cout.write(reinterpret_cast<const char*>(image.data()+0x1bf), 840);
        int track, mode;
        while (std::cin >> track >> mode) {
            auto settings = MenuState{}.saved_settings();
            auto& row = settings.track_records.at(track).at(mode);
            for (auto& time : row.times) if (!(std::cin >> time)) return 1;
            RdRecordLayer layer{};
            rd_record_layer(&layer, reinterpret_cast<const char*>(&row.names), row.times.data());
            for (auto p : layer.panels)
                std::cout << p.x << ' ' << p.cell << ' ' << p.width << ' ' << p.offset << ' ' << p.alternate << '\n';
            for (auto& line : layer.captions)
                std::cout << line.x << ' ' << line.y << ' ' << line.text << '\n';
            for (auto time : row.times) std::cout << RacerState::clock_text(time) << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--widget-element") {
        struct Case {
            int mode;
            u8 tables[6]{};
            MenuWidgetVisual visual{};
            RdWidgetDraw draw{};
        } test;
        auto& draw = test.draw;
        auto& visual = test.visual;
        const i32 fonts[] = {17, 11, 19};
        draw.font_table = fonts + 1;
        draw.context = &test;
        draw.sprite = [](void* context, RdMenuSprite sprite) {
            auto& c = *static_cast<Case*>(context);
            std::cout << "S " << sprite.handle << ' ' << sprite.x << ' ' << sprite.y << ' '
                      << sprite.transformed << ' ' << (c.draw.lookup - c.tables) << ' ';
            if (c.mode == 5) {
                c.visual.text = "B";
                c.draw.scale_mode = !c.draw.scale_mode;
                c.draw.lookup = c.tables + 3;
                c.draw.game_lookup = c.tables + 4;
            }
            if (c.mode == 6) c.visual.text = nullptr;
        };
        draw.text = [](void* context, const char* text, i32 font, i32 x, i32 y) {
            auto& c = *static_cast<Case*>(context);
            std::cout << text << ' ' << font << ' ' << x << ' ' << y << ' '
                      << (c.draw.lookup - c.tables) << ' ';
            c.draw.lookup = c.tables + 5;
        };
        u32 handle;
        while (std::cin >> test.mode >> draw.screen_width >> draw.screen_height >> draw.scale_mode
                        >> draw.center_flag >> visual.x >> visual.y >> visual.text_x >> visual.text_y
                        >> visual.font >> handle) {
            draw.lookup = test.tables + 1;
            draw.game_lookup = test.tables + 2;
            visual.picture = test.mode >= 3 ? test.tables : nullptr;
            visual.text = test.mode == 2 || test.mode >= 4 ? "A" : nullptr;
            rd_widget_draw(&draw, test.mode ? &visual : nullptr, handle);
            std::cout << (draw.lookup - test.tables) << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--widgets") {
        RdWidgetPage input{};
        const i32 fonts[] = {0, 1, 2, 3, 4, 5, 6, 7};
        input.fonts = fonts;
        while (std::cin >> input.language >> input.page >> input.selected >> input.courses
                        >> input.championship >> input.editing >> input.width >> input.height
                        >> input.scale >> input.center) {
            for (auto& value : input.values) std::cin >> value;
            for (auto& key : input.keys) {
                int n;
                std::cin >> n;
                key = u8(n);
            }
            std::copy_n("ABZ", 4, input.name);
            input.draft[0] = input.editing == 1 ? 'Q' : 0;
            RdWidgetLayer layer;
            check(rd_menu_widgets(&input, &layer));
            std::cout << layer.rows << ' ' << layer.first_y << ' ' << layer.count << '\n';
            for (int i = 0; i < layer.count; ++i) {
                const auto& c = layer.captions[i];
                std::cout << c.x << ' ' << c.y << ' ' << c.font << ' ' << c.panel_font << ' '
                          << c.secondary << '\t' << c.text << '\t' << c.panel_text << '\n';
            }
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--script-tables") {
        u8 record[17];
        while (std::cin.read(reinterpret_cast<char*>(record), sizeof(record))) {
            u32 words[8];
            if (record[0] == 2) rd_script_triangles(record + 1, 1, words);
            else rd_script_quads(record + 1, 1, words);
            std::cout.write(reinterpret_cast<const char*>(words), record[0] == 2 ? 28 : 32);
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--script-sizes") {
        i32 a = 0, b = 0;
        u32 tag, length;
        while (std::cin >> tag >> length) {
            if (tag == 0) rd_script_size_a(&a, length);
            else rd_script_size_b(&b, length);
            std::cout << a << ' ' << b << '\n';
        }
        return 0;
    }
    const bool trace = argc == 2 && std::string_view(argv[1]) == "--backdrop-trace";
    if (trace || (argc == 2 && std::string_view(argv[1]) == "--backdrop")) {
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        gfx::MenuBackdrop backdrop;
        std::vector<u8> table;
        check(files.read_file("BALTAZAR/DATA/MENU.TAB", table));
        check(backdrop.load(files));
        if (trace) gfx::MenuBackdropTrace::assets(backdrop);
        u32 elapsed, now = 0;
        double last = 0;
        while (std::cin >> elapsed) {
            now += elapsed;
            check(backdrop.advance(rd_menu_delta(i32(now), &last), table));
            if (trace) gfx::MenuBackdropTrace::frame(backdrop);
            auto pixels = backdrop.pixels();
            std::cout.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--trial-art") {
        trial_results(true);
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--board-art") {
        results(-1, 0, 1, false, true, 11);
        return 0;
    }
    if ((argc == 5 || argc == 6) && std::string_view(argv[1]) == "--opening-board") {
        const bool seed_next_frame = argc == 6 && std::string_view(argv[5]) == "--seed-next-frame";
        check(argc == 5 || seed_next_frame);
        results(0, 0, 1, std::stoi(argv[4]), true, 1, std::stoi(argv[2]), false, nullptr,
                std::stoi(argv[3]), seed_next_frame);
        return 0;
    }
    if ((argc == 4 || argc == 5) && (std::string_view(argv[1]) == "--retry" ||
                      std::string_view(argv[1]) == "--retry-layer")) {
        results(-1, std::stoi(argv[3]), std::stoi(argv[2]), false,
                std::string_view(argv[1]) == "--retry-layer", 7, argc == 5 ? std::stoi(argv[4]) : 0);
        return 0;
    }
    if ((argc == 4 || argc == 5) &&
        (std::string_view(argv[1]) == "--board" || std::string_view(argv[1]) == "--board-layer")) {
        results(-1, std::stoi(argv[3]), 1, false, std::string_view(argv[1]) == "--board-layer",
                std::stoi(argv[2]), argc == 5 ? std::stoi(argv[4]) : 0);
        return 0;
    }
    if ((argc == 5 || argc == 6) && std::string_view(argv[1]) == "--split-layer") {
        results(std::stoi(argv[2]), std::stoi(argv[3]), std::stoi(argv[4]), true, true, 0, argc == 6 ? std::stoi(argv[5]) : 0);
        return 0;
    }
    if (argc == 5 && std::string_view(argv[1]) == "--campaign") {
        const int tier = std::stoi(argv[3]), place = std::stoi(argv[4]);
        check(tier >= 0 && tier <= 3 && place >= 1 && place <= 3);
        results(tier, 0, place, false, false, 0, 0, false, argv[2]);
        return 0;
    }
    if (argc == 5 && std::string_view(argv[1]) == "--split-award") {
        results(std::stoi(argv[2]), std::stoi(argv[3]), std::stoi(argv[4]), true);
        return 0;
    }
    if ((argc == 5 || argc == 6) && std::string_view(argv[1]) == "--award") {
        results(std::stoi(argv[2]), std::stoi(argv[3]), std::stoi(argv[4]), false, false, 0,
                argc == 6 ? std::stoi(argv[5]) : 0);
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--advance") {
        int stage;
        while (std::cin >> stage) {
            i32 ranks[6], scores[6], order[6]{};
            for (auto& rank : ranks) check(bool(std::cin >> rank));
            for (auto& score : scores) check(bool(std::cin >> score));
            std::cout << rd_advance_round(stage, 6, ranks, scores, order);
            for (auto score : scores) std::cout << ' ' << score;
            for (auto slot : order) std::cout << ' ' << slot;
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--unlock") {
        int tier, split, a, b, first, second;
        while (std::cin >> tier >> split >> a >> b >> first >> second) {
            RaceWorldState w;
            w.settings.game_mode = 0;
            w.settings.game_splitscreen = split;
            w.settings.difficulty_tier = tier;
            w.settings.track_index = std::min(6, 4 + tier);
            w.settings.menu_setting_player_count = 0;
            w.results.page = 5;
            w.results.scores = {first, second};
            w.finish_hud.frames[0] = 12;
            std::ranges::fill(w.finish_hud.timers, 17);
            w.racers.resize(2);
            w.racers[0].finish_position = a;
            w.racers[1].finish_position = b;
            i32 credits = 3;
            w.accept_results(credits);
            std::cout << w.settings.difficulty_tier << ' ' << w.settings.menu_setting_player_count << ' '
                      << w.settings.menu_setting_player_mode << ' ' << w.championship_place(0);
            for (int i = 0; i < 2; ++i)
                std::cout << ' ' << w.racers[i].follow_finished << ' ' << w.finish_hud.frames[i];
            for (int i = 10; i < 20; ++i) std::cout << ' ' << w.finish_hud.timers[i];
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--leader-state") {
        int mode, leader, timer, count, prior, steps, viewport;
        while (std::cin >> mode >> leader >> timer >> count >> prior >> steps >> viewport) {
            std::array<RdLeaderEntry, 8> entries{};
            for (int i = 0; i < count; ++i)
                std::cin >> entries.at(i).rank >> entries.at(i).finished;
            while (steps--) {
                int rank = rd_update_leader(entries.data(), count, mode, prior, &leader, &timer);
                if (viewport && rank == count + 1) leader = 0;
                std::cout << u32(rank) << ' ' << u32(leader) << ' ' << u32(timer) << '\n';
            }
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--leaders") {
        int mode, leader, timer, steps;
        while (std::cin >> mode >> leader >> timer >> steps) {
            RaceWorldState w;
            w.settings.game_mode = mode;
            w.results.angle = 3;
            w.results.leader = leader;
            w.results.debounce = timer;
            w.racers.resize(4);
            for (auto& car : w.racers)
                std::cin >> car.current_standing_rank >> car.has_quit_or_finished;
            while (steps--) {
                if (w.results.angle == 3) w.update_finish_leader();
                std::cout << w.results.angle << ' ' << w.results.leader << ' ' << w.results.debounce << '\n';
            }
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--flyby") {
        RaceWorldState w;
        w.racers.resize(2);
        w.cameras.resize(2);
        w.results.cinematic = true;
        w.timing.elapsed = 12;
        gfx::LisaCamera camera;
        std::cout << std::setprecision(16);
        for (w.track.index = 0; w.track.index < 7; ++w.track.index)
            for (w.results.angle = 0; w.results.angle < 3; ++w.results.angle)
                for (int view : {0, 1}) {
                    w.set_race_view(camera, view);
                    for (double v : camera.position) std::cout << v << ' ';
                    std::cout << camera.rotation[0] << ' ' << camera.rotation[1] << '\n';
                }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--projection") {
        RaceRasterTables tables;
        tables.set_viewports(0, false);
        std::vector<u8> pixels(tables.width * tables.height);
        int track, section;
        while (std::cin >> track >> section)
            std::cout << tables.draw_background(pixels, track, section, false, 0) << '\n';
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--background") {
        RaceRasterTables tables;
        int track, size, split, orbit;
        while (std::cin >> tables.width >> tables.height >> size >> split >> track >> orbit) {
            check(tables.width >= 320 && tables.width <= 800 && tables.height >= 200 && tables.height <= 600);
            check(unsigned(size) < 4 && unsigned(track) < 7);
            tables.set_viewports(size, split);
            std::vector<u8> pixels(tables.width * tables.height, 0x55);
            int mode = tables.draw_background(pixels, track, 10, orbit, 37);
            if (split) rd_viewport_divider(pixels.data(), tables.width, tables.height);
            std::cout.put(char(mode));
            std::cout.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--orbit") {
        RaceWorldState w;
        w.orbit_view = w.wave_view = true;
        gfx::LisaCamera camera;
        auto& r = w.racers.emplace_back();
        r.pos_x = 10;
        r.pos_y = 20;
        r.pos_z = 30;
        while (std::cin >> r.yaw) {
            w.wave_phase = .5f;
            w.update_view_zoom(camera);
            w.set_race_view(camera, 0);
            std::cout << std::setprecision(17);
            for (double v : camera.position) std::cout << v << ' ';
            std::cout << camera.rotation[0] << ' ' << camera.rotation[1] << ' ' << camera.zoom << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--camera-init") {
        int count, active;
        double clock;
        while (std::cin >> count >> active >> clock) {
            if (count > 8 || active < 0 || active >= count) return 2;
            RdCameraSource drivers[8]{};
            RdVehicleCamera configs[8]{};
            double free_view[6]{};
            int32_t debug = 1;
            for (int i = 0; i < count; ++i) {
                auto& r = drivers[i];
                if (!(std::cin >> r.x >> r.y >> r.z >> r.heading >> r.angle)) return 2;
            }
            rd_camera_init(configs, drivers, count, free_view, &debug);
            std::cout.write(reinterpret_cast<char*>(configs), count * sizeof(*configs));
            std::cout.write(reinterpret_cast<char*>(free_view), sizeof(free_view));
            std::cout.write(reinterpret_cast<char*>(&debug), sizeof(debug));
            drivers[active].heading += 0.75;
            rd_camera_intro(&configs[active], &drivers[active], clock);
            std::cout.write(reinterpret_cast<char*>(configs), count * sizeof(*configs));
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--chase-views") {
        RaceWorldState world;
        world.racers.resize(2);
        world.cameras.resize(2);
        for (int i = 0; i < 2; ++i) {
            auto& c = world.cameras[i];
            c.cam_height = 1 + i;
            c.height_offset = 3;
            c.pitch_base = 1e20;
            c.elevation_smooth_offset = -1e20;
            c.roll_offset = 2;
            c.cam_pos[0] = 30 + i;
            c.cam_pos[2] = 50 + i;
            c.reverse_pos = {60. + i, 70., 80. + i};
            c.converted_yaw = 10 + i;
            c.converted_reverse = 20 + i;
        }
        int split, rear0, rear1;
        while (std::cin >> split >> world.results.leader >> rear0 >> rear1) {
            world.racers[0].rear_view = rear0;
            world.racers[1].rear_view = rear1;
            for (int i = 0; i <= split; ++i) {
                gfx::LisaCamera camera{};
                world.set_race_view(camera, i);
                for (double v : camera.position) std::cout << v << ' ';
                std::cout << camera.rotation[0] << ' ' << camera.rotation[1] << '\n';
            }
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--views") {
        ChaseCameraConfig c;
        c.cam_height = 1;
        c.height_offset = 3;
        c.pitch_base = 4;
        c.elevation_smooth_offset = 5;
        c.roll_offset = 2;
        c.cam_pos[0] = 30;
        c.cam_pos[2] = 50;
        c.reverse_pos = {60, 70, 80};
        c.converted_yaw = 10;
        c.converted_reverse = 20;
        gfx::LisaCamera camera;
        for (bool rear : {false, true}) {
            c.set_view(camera, rear);
            for (double v : camera.position) std::cout << v << ' ';
            std::cout << camera.rotation[0] << ' ' << camera.rotation[1] << '\n';
        }
        return 0;
    }
    if ((argc == 3 || argc == 4) && std::string_view(argv[1]) == "--smoke-live") {
        headless::FixedStepClock clock(16);
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.vfs = &files;
        Engine game(ctx);
        check(game.init());
        formats::GstGhost ghost;
        ghost.records.resize(formats::kGstRecordCount);
        check(game.start_trial(formats::save_gst_ghost(ghost)));
        auto& w = ctx.world;
        for (int tick = 0; tick < 500; ++tick) {
            check(game.tick());
            clock.advance();
        }
        check(w.timing.active && w.timing.countdown < 0);
        if (argc == 4) {
            w.settings.resolution_mode = std::stoi(argv[3]);
            w.raster.display_dirty = true;
            check(game.tick());
            clock.advance();
        }
        if (std::stoi(argv[2])) {
            const auto& r = w.racers[0];
            RaceParticle puff;
            puff.position = {i32(r.pos_x * 1024), i32((r.pos_y + 40) * 1024), i32(r.pos_z * 1024)};
            puff.size = 200 * 1024;
            puff.lifetime = 30;
            puff.frame_step = 271;
            check(w.publish_particle(puff));
        }
        for (int tick = 0; tick < 16; ++tick) {
            check(game.tick());
            clock.advance();
        }
        const auto& frame = ctx.primary_surface;
        std::cout << "P6\n" << frame.width << ' ' << frame.height << "\n255\n";
        for (auto index : ctx.primary_surface.pixels) {
            auto color = ctx.primary_surface.palette[index];
            std::cout.put(char(color.r)).put(char(color.g)).put(char(color.b));
        }
        game.shutdown();
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--weather-live") {
        TestOutput output;
        headless::FixedStepClock clock(16);
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.vfs = &files;
        ctx.services.audio = &output;
        Engine game(ctx);
        check(game.init());
        formats::GstGhost ghost;
        ghost.track = std::stoi(argv[2]);
        ghost.records.resize(formats::kGstRecordCount);
        check(game.start_trial(formats::save_gst_ghost(ghost)));
        auto& w = ctx.world;
        w.players.at(0).controller_kind = 1;
        auto& weather = w.scene.weather;
        bool reached = false;
        std::array<i16, 706> pcm{};
        for (int tick = 0; tick < 14000; ++tick) {
            check(game.tick());
            clock.advance();
            game.mix_audio(pcm);
            if (!w.timing.active) continue;
            const auto& v = weather.views[0];
            if (weather.type != 2) {
                auto* voice = ctx.mixer.resolve(w.sounds.weather[0]);
                check(voice && voice->volume == std::min(v.volume, 65536));
            }
            const int count = weather.type == 3 ? v.volume :
                detail::read_le_raw<i32>(weather.meshes[0].data() + 4);
            const int limit = weather.type == 3 ? 30000 : 100;
            check(count >= 0 && count <= limit);
            if (count == limit && !reached) {
                reached = true;
                std::cout << "P6\n320 200\n255\n";
                for (auto index : ctx.primary_surface.pixels) {
                    auto color = ctx.primary_surface.palette[index];
                    std::cout.put(char(color.r)).put(char(color.g)).put(char(color.b));
                }
            }
            if (count == 0 && reached) {
                std::cerr << w.track.name << " reached peak weather and cleared at tick " << tick << '\n';
                return 0;
            }
        }
        return 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--menu-loading") {
        struct Frames : hal::IVideoOutput {
            bool set_mode(u32, u32) override { return true; }
            void present(const hal::FrameView& view) override {
                check(view.width == 320 && view.height == 200 && view.pitch_bytes == 320 && view.palette);
                std::cout.write(reinterpret_cast<const char*>(view.palette->data()), 768);
                std::cout.write(reinterpret_cast<const char*>(view.pixels.data()), 64000);
            }
        } video;
        for (int language = 0; language < 6; ++language) {
            headless::FixedStepClock clock(16);
            headless::HeadlessInputSource keys;
            headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
            EngineContext ctx;
            ctx.services.video = &video;
            ctx.services.clock = &clock;
            ctx.services.input = &keys;
            ctx.services.vfs = &files;
            Engine game(ctx);
            check(game.init());
            ctx.menu.values[24][0] = language;
            ctx.intro.requested = true;
            check(game.tick());
            check(ctx.primary_surface.pixels == ctx.surfaces.primary.storage);
            check(ctx.primary_surface.pixels == ctx.surfaces.type1[0].storage);
            check(!std::memcmp(ctx.primary_surface.palette.data(), ctx.surfaces.palette.data(), 768));
            ctx.menu.values[24][0] = (language + 1) % 6;
            keys.push_key({28, true});
            clock.advance();
            check(game.tick() && ctx.intro.elapsed > 0);
            game.shutdown();
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--loading") {
        struct Frames : hal::IVideoOutput {
            const RaceWorldState* race = nullptr;
            int flip = 0;
            bool set_mode(u32, u32) override { return true; }
            void present(const hal::FrameView& view) override {
                check(view.width == 320 && view.height == 200 && view.pixels.size() == 64000);
                check(view.palette && view.pitch_bytes == 320);
                constexpr int progress[] = {0, 0, 5, 12, 18, 25, 30, 34, 40, 46, 52, 60, 70,
                                            75, 78, 81, 84, 90, 95, 100};
                if (race && flip < int(std::size(progress))) {
                    const int step = progress[flip];
                    check(race->track.sequence.empty() == (step < 34));
                    check(race->raster.transparency.empty() == (step < 40));
                    check(race->racers.empty() == (step < 46));
                    check(race->track.splines.empty() == (step < 75));
                    check(race->track.surface.cells.empty() == (step < 100));
                    check(!race->timing.active);
                }
                ++flip;
                std::cout.write(reinterpret_cast<const char*>(view.palette->data()), 768);
                std::cout.write(reinterpret_cast<const char*>(view.pixels.data()), view.pixels.size());
            }
        } video;
        int track, language;
        if (!(std::cin >> track >> language)) return 1;
        headless::FixedStepClock clock(16);
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        EngineContext ctx;
        ctx.services.video = &video;
        ctx.services.clock = &clock;
        ctx.services.vfs = &files;
        Engine game(ctx);
        check(game.init());
        ctx.menu.values[24][0] = language;
        formats::GstGhost ghost;
        ghost.track = track;
        ghost.records.resize(formats::kGstRecordCount);
        check(game.start_trial(formats::save_gst_ghost(ghost)));
        check(ctx.world.settings.language_id == unsigned(language));
        auto width = ctx.world.loading.label_width;
        check(video.flip == 7);
        video.race = &ctx.world;
        for (int i = 0; i < 2; ++i) {
            clock.advance();
            check(game.tick());
        }
        check(ctx.game.in_race && ctx.world.loading.top.empty() && ctx.world.timing.updates == 0 && video.flip == 20);
        for (int i = 0; i < 4 && video.flip == 20; ++i) {
            clock.advance();
            check(game.tick());
        }
        check(video.flip == 21 && ctx.world.timing.updates == 1);
        auto& layer = ctx.menu_graphics.panel_layer;
        std::cout.write(reinterpret_cast<const char*>(layer.data()), layer.size());
        std::cout << width;
        game.shutdown();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--menu-panels") {
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        std::vector<u8> tiles;
        check(files.read_file("MENUBKG.DAT", tiles));
        int count, pitch, height, seed;
        while (std::cin >> pitch >> height >> seed >> count) {
            if (count < 0 || count > 100 || pitch < 1 || pitch > 800 || height < 1 || height > 600 ||
                seed < 0 || seed > 255) return 1;
            std::vector<gfx::MenuPanel> panels(count);
            for (auto& p : panels)
                if (!(std::cin >> p.x >> p.cell >> p.width >> p.offset >> p.alternate)) return 1;
            std::vector<u8> frame(pitch * height, u8(seed));
            check(gfx::draw_menu_panels(frame, pitch, tiles, panels));
            std::cout.write(reinterpret_cast<const char*>(frame.data()), frame.size());
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--gradient") {
        const auto table = gfx::wave_gradient();
        std::cout.write(reinterpret_cast<const char*>(table.data()), table.size());
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--wave") {
        int width, height, menu;
        double progress;
        while (std::cin >> width >> height >> menu >> progress) {
            if (width < 320 || width > 800 || height <= 0 || height > 600 || std::cin.get() != '\n') return 1;
            std::vector<u8> image(width * height), shade(65536);
            for (auto* bytes : {&image, &shade})
                if (!std::cin.read(reinterpret_cast<char*>(bytes->data()), bytes->size())) return 1;
            check(gfx::draw_wave(image, width, height, shade, menu ? gfx::Wave::menu : gfx::Wave::race,
                                 progress));
            std::cout.write(reinterpret_cast<const char*>(image.data()), image.size());
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--race-joystick") {
        results(-1, 0, 1, false, false, 0, 0, true);
        return 0;
    }
    if (argc == 1) {
        script_bounds();
        for (u32 rejected : {640u, 320u}) {
            EngineContext ctx;
            ModeOutput video;
            ctx.services.video = &video;
            Engine game(ctx);
            video.rejected_width = rejected;
            check(!game.init());
            check(video.requests == (rejected == 640 ? 1u : 2u));
            check(ctx.platform.native_initialized == (rejected == 320));
            check(!ctx.primary_surface.active && !ctx.surfaces.primary.active &&
                  !ctx.surfaces.type1[0].active && !ctx.surfaces.palette_created);
            if (rejected == 320) check(ctx.world.load_error == "Cannot use this graphics mode.\n");
            video.rejected_width = 0;
            check(game.init() && video.width == 320 && video.height == 200);
            check(ctx.platform.native_initialized && ctx.primary_surface.active && !ctx.primary_surface.pitch_bytes);
            check(ctx.surfaces.primary.active && ctx.surfaces.primary.width == 320);
            check(ctx.surfaces.type1[0].active && ctx.surfaces.type1[0].height == 200);
            check(!ctx.surfaces.type1[1].active && ctx.surfaces.palette_created);
            game.shutdown();
            check(!ctx.primary_surface.active && !ctx.surfaces.primary.active &&
                  !ctx.surfaces.type1[0].active && !ctx.surfaces.palette_created);
        }
        {
            EngineContext ctx;
            ModeOutput video;
            ctx.services.video = &video;
            Engine game(ctx);
            check(game.init());
            video.rejected_width = 320;
            check(!game.tick() && video.requests == 3);
            check(!ctx.primary_surface.active && !ctx.surfaces.palette_created);
            check(!ctx.game.menu_state && ctx.world.load_error == "Cannot use this graphics mode.\n");
            game.shutdown();
        }
        results();
        trial_results();
    }
    if ((argc == 2 || argc == 3) && std::string_view(argv[1]) == "--finish-race") {
        const bool single = argc == 3;
        const int track = single ? std::stoi(argv[2]) : 0;
        check(track >= 0 && track < 7);
        std::vector<u8> taps{28, 28, 28, 28};
        if (single) {
            taps = {28, 28, 208, 28, 205};
            taps.insert(taps.end(), 8, 0); // Wait through the control delay.
            taps.push_back(28);
            taps.insert(taps.end(), track, 208);
            taps.push_back(28);
        }
        headless::FixedStepClock clock(16);
        headless::HeadlessInputSource input;
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.vfs = &files;
        ctx.services.input = &input;
        Engine game(ctx);
        check(game.init());
        // Use the same AI as the opponents to drive the local car. Leave
        // the normal three-lap gates, timing, collisions and results active.
        bool saw_dust = false, saw_dirt = false, saw_burst = false;
        for (int tick = 0; tick < (single ? 25000 : 19000); ++tick) {
            if (tick < int(taps.size()) * 2 && taps[tick / 2]) input.push_key({taps[tick / 2], tick % 2 == 0});
            check(game.tick());
            if (ctx.game.race_load_stage == 2) ctx.world.players.at(0).controller_kind = 1;
            if (!single && (!saw_dust || !saw_dirt || !saw_burst)) {
                const auto& scene = ctx.world.scene;
                for (std::size_t i = 0; i < scene.particle_pool.size(); ++i) {
                    const auto& puff = scene.particle_pool[i];
                    if (!puff.age || !puff.lifetime || !scene.scenery_particles.at(i).runtime_state) continue;
                    if (puff.kind == RaceParticle::Kind::dirt) saw_dirt = true;
                    if (puff.lifetime == 40 && puff.frame_step == 204) saw_dust = true;
                    if (puff.lifetime == 50 && puff.frame_step == 153) saw_burst = true;
                }
            }
            if (ctx.world.results.page) {
                if (!single) check(saw_dust && saw_dirt && saw_burst);
                check(ctx.world.track.index == track && ctx.world.settings.game_mode == int(single));
                auto& player = ctx.world.racers[0];
                check(player.completed_laps == 3 && player.finish_position > 0);
                check(ctx.world.timing.finish >= 120 && ctx.world.results.page == 1);
                std::cout << ctx.world.track.name << " after " << player.recoveries << " resets. "
                          << "Local AI completed three laps at rank " << player.finish_position
                          << " and reached results at tick " << tick << '\n';
                return 0;
            }
            clock.advance();
        }
        return 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--frame") {
        headless::FixedStepClock clock(16);
        headless::HeadlessInputSource input;
        headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.vfs = &files;
        ctx.services.input = &input;
        Engine game(ctx);
        check(game.init());
        for (int tick = 0; tick < 466; ++tick) {
            if (tick < 8) input.push_key({28, tick % 2 == 0});
            if (tick == 380) input.push_key({200, true});
            check(game.tick());
            clock.advance();
        }
        check(ctx.world.timing.active);
        const auto& screen = ctx.primary_surface;
        std::cout << "P6\n320 200\n255\n";
        for (auto index : screen.pixels) {
            auto color = screen.palette[index];
            std::cout.put(char(color.r)).put(char(color.g)).put(char(color.b));
        }
        game.shutdown();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--progress") {
        headless::PosixCaseInsensitiveVfs fs("build/port-assets/data");
        RaceRasterTables raster;
        raster.result_sprites = std::make_unique<gfx::SpriteAtlas>();
        auto load = [&](const char* path, std::vector<u8>& sheet) {
            formats::PicImage image;
            std::vector<u8> bytes;
            check(fs.read_file(path, bytes) && formats::load_pic_image(bytes, image));
            sheet = std::move(image.pixels);
        };
        load("N_PANGFX.PIC", raster.normal_panel);
        load("H_PAN2.PIC", raster.wide_gears);
        check(raster.load_progress_sprites());
        check(fs.read_file("LEVELS/CANADA/CANADA.PAN", raster.panel_lookup));
        gfx::Renderer2D renderer;
        std::vector<u8> canvas(320 * 360);
        int player, mode, clip_height;
        double elapsed;
        while (std::cin >> player >> mode >> clip_height >> elapsed) {
            RdProgressCar cars[2];
            for (auto& car : cars)
                check(bool(std::cin >> car.model >> car.section >> car.rank >> car.done >> car.place >> car.animation));
            RdProgressDraw draws[18];
            const int n = rd_progress_draw(&raster.progress, cars, 2, player, player * 160, 0,
                                           mode, 16, elapsed, draws);
            check(n > 0);
            std::ranges::fill(canvas, 37);
            check(renderer.configure(canvas.data(), 320, 320, 360, 8));
            check(renderer.set_clip(player * 160, 0, player * 160 + 160, clip_height));
            renderer.set_render_lookup(raster.panel_lookup.data());
            for (int i = 0; i < n; ++i)
                renderer.draw_sprite(*raster.result_sprites, draws[i].sprite, {draws[i].x, draws[i].y});
            for (int y = 0; y < 360; ++y)
                std::cout.write(reinterpret_cast<const char*>(canvas.data() + y * 320 + player * 160), 40);
            auto next = rd_progress_step(cars[0].animation);
            std::cout.write(reinterpret_cast<const char*>(&next), sizeof(next));
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--dial") {
        RacerState car;
        double speed, seconds;
        while (std::cin >> car.rpm >> car.needle_angle >> speed >> seconds) {
            const auto needle = car.update_needle(320);
            std::cout << std::setprecision(17) << car.needle_angle;
            for (auto v : needle)
                std::cout << ' ' << v.x << ' ' << v.y;
            std::cout << ' ' << car.speed_text(speed) << ' ' << car.clock_text(seconds) << '\n';
        }
        return 0;
    }
    check(RacerState::clock_text(65.75) == "01:05:75");
    check(RacerState::speed_text(-25) == "090");
    if (argc == 2 && std::string_view(argv[1]) == "--panels") {
        RacerState car;
        double delta, countdown, elapsed;
        int paused, network;
        while (std::cin >> car.gear >> car.gear_frame >> car.turbo_active >> car.turbo_charge >>
               car.turbo_flash >> delta >> countdown >> elapsed >> paused >> network) {
            car.update_panels(delta, countdown, elapsed, paused, network);
            std::cout << std::setprecision(17) << car.gear_frame << ' ' << car.turbo_flash << ' '
                      << car.turbo_icon << ' ' << car.start_panel << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--signs") {
        RaceWorldState world;
        auto& car = world.racers.emplace_back();
        world.track.sequence.assign(2, {{0, 1.5707963267949}, {1, 3.5707963267949}});
        world.track.attributes.resize(2);
        int icon;
        while (std::cin >> car.road_section_index >> car.previous_section >> car.yaw >>
               car.wrong_way_timer >> world.timing.delta >> world.timing.countdown >>
               car.has_quit_or_finished >> icon >> car.sign_flash >> world.settings.difficulty_tier) {
            world.track.attributes[car.road_section_index < 0].byte_24_31 = icon;
            world.update_sign(0);
            std::cout << car.wrong_way_timer << ' ' << car.sign_flash << ' ' << car.sign_tile << '\n';
        }
        return 0;
    }
    RaceRasterTables raster;
    raster.panel_lookup.resize(65536);
    for (u32 i = 0; i < 65536; ++i) raster.panel_lookup[i] = u8(i < 256 ? i : i >> 8);
    raster.signs[0].resize(56 * 56);
    raster.signs[0][42 * 56 + 42] = 12;
    raster.signs[0].back() = 13;
    std::vector<u8> frame(320 * 200, 7);
    for (auto x : {80, 160, 240}) {
        raster.draw_sign(frame, {x - 80, 0, x + 79, 199}, 15);
        check(frame[320 + x - 7] == 12 && frame[320 + x - 6] == 7 && frame[14 * 320 + x + 6] == 13);
    }
    if (argc == 2 && std::string_view(argv[1]) == "--dump") dump();
    raster.small_panel.assign(123 * 139, 0);
    raster.normal_panel.assign(227 * 271, 0);
    raster.small_panel[57 * 123 + 52] = 5;
    raster.small_panel[79 * 123 + 31] = 6;
    raster.normal_panel[238 * 227 + 123] = 8;
    RacerState car;
    car.gear = 1;
    car.turbo_charge = 100;
    car.update_panels(10, -1, 210);
    for (int left : {0, 160}) {
        gfx::LisaViewport clip{left, 0, left + 159, 199};
        RdHudBounds bounds{left, 0, left + 160, 200, left + 160, 200};
        raster.draw_gear(frame, clip, bounds, car);
        raster.draw_panels(frame, clip, bounds, car);
        raster.draw_start(frame, clip, 0, car);
        check(frame[163 * 320 + left + 147] == 5 && frame[122 * 320 + left + 148] == 6);
        check(frame[30 * 320 + left + 32] == 8);
        check(frame[131 * 320 + left + 150] == 7 && frame[156 * 320 + left + 150] == 7);
    }
    // A displaced glyph must be cropped to each edge of the original
    // viewport. Its visible pixels still come from the displaced source.
    for (int i = 0; i < 13 * 22; ++i)
        raster.small_panel[(57 + i / 13) * 123 + 52 + i % 13] = u8(1 + i % 251);
    for (int x : {73, 153}) {
        for (int y : {29, 130}) {
            std::ranges::fill(frame, 0);
            RdHudBounds bounds{80, 40, x + 13, y + 37, 0, 0};
            raster.draw_gear(frame, {80, 40, 159, 139}, bounds, car);
            for (int j = 0; j < 200; ++j)
                for (int i = 0; i < 320; ++i) {
                    bool inside = i >= 80 && i < 160 && j >= 40 && j < 140 &&
                                  i >= x && i < x + 13 && j >= y && j < y + 22;
                    check(frame[j * 320 + i] == (inside ? 1 + ((j - y) * 13 + i - x) % 251 : 0));
                }
        }
    }
    RaceWorldState w;
    auto& r = w.racers.emplace_back();
    auto& c = w.cameras.emplace_back();
    check(!w.update_camera(0));
    w.track.sequence.push_back({{0, 0}, {}});
    w.track.attributes.resize(1);
    c.chase_camera_distance = 400;
    check(w.update_camera(0));
    check(c.cam_pos[0] == -200 && c.reverse_pos[0] == 200 && c.cam_height == 200);
    r.road_section_index = -1;
    check(!w.update_camera(0));
}
