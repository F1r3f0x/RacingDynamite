#include "headless_backend.hpp"

#include <array>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <rd/core/engine.hpp>
#include <rd/core/hal/game_time.h>
#include <rd/core/types.hpp>

namespace {

struct DummyTag {};

int replay_subsystems() {
    static std::array<int, 10> values;
    static unsigned char colors[768];
    static std::string calls;
    static auto record = [](int slot) {
        calls += char('A' + slot);
        return values[slot];
    };
    const RdSubsystems ops{
        nullptr, [](void*) { return record(0); }, [](void*) { return record(1); },
        [](void*) { return record(2); }, [](void*) { return record(3); }, [](void*) { return record(4); },
        [] { return record(5); }, [] { return record(6); },
        [](void*) { return record(7); }, [](void*) { return record(8); },
        [](void*, const unsigned char* data) {
            if (data != colors) throw std::runtime_error("palette pointer changed");
            return record(9);
        }
    };
    int op, backend, initialized;
    while (std::cin >> op >> backend >> initialized) {
        for (int& v : values) if (!(std::cin >> v)) return 1;
        calls.clear();
        int result = 0;
        switch (op) {
        case 0: result = rd_select_backend(&ops, backend); break;
        case 1: result = rd_gfx_open(&ops); break;
        case 2: result = rd_gfx_rebuild(&ops); break;
        case 3: result = rd_gfx_shutdown(&ops); break;
        case 4: result = rd_init_subsystems(&ops, &initialized); break;
        case 5: rd_shutdown_subsystems(&ops); break;
        case 6: result = rd_sprite_open(); break;
        case 7: result = rd_sprite_shutdown(); break;
        case 8: result = rd_gfx_set_palette(&ops, colors); break;
        default: return 1;
        }
        std::cout << result << ' ' << initialized << ' ' << calls << "-\n";
    }
    return 0;
}

void test_types_and_pool_handle() {
    static_assert(std::is_signed_v<char>);
    rd::PoolHandle<DummyTag> invalid{};
    assert(!invalid.valid());
    assert(!static_cast<bool>(invalid));
    rd::PoolHandle<DummyTag> valid{42};
    assert(valid.valid());
    assert(valid.value == 42u);
}

void test_misaligned_binary_reader_writer() {
    // Exercise odd (+1, +3) and 4-byte (+4) unaligned offsets under UBSan.
    std::array<rd::u8, 32> buf{};
    for (std::size_t off : {std::size_t{1}, std::size_t{3}, std::size_t{4}}) {
        rd::BinaryWriter bw(std::span<rd::u8>(buf).subspan(off));
        assert(bw.write_u16_le(0xBEEFu));
        assert(bw.write_i32_le(-123456789));
        assert(bw.write_f64_le(3.141592653589793));

        rd::BinaryReader br(std::span<const rd::u8>(buf).subspan(off));
        rd::u16 u16v = 0;
        rd::i32 i32v = 0;
        rd::f64 f64v = 0.0;
        assert(br.read_u16_le(u16v) && u16v == 0xBEEFu);
        assert(br.read_i32_le(i32v) && i32v == -123456789);
        assert(br.read_f64_le(f64v) && std::abs(f64v - 3.141592653589793) < 1e-12);
    }
}

void test_engine_and_cd_toc() {
    rd::headless::TocCdAudio cd;
    std::vector<rd::hal::CdTrackInfo> synthetic = {
        {1, true, {0, 2, 0}, 150, 25540},
        {2, false, {5, 42, 40}, 25690, 22959},
    };
    cd.set_tracks(synthetic, 48649);

    rd::headless::FixedStepClock clock(16);
    rd::headless::HeadlessVideoOutput video;
    rd::headless::HeadlessInputSource input;
    rd::hal::NullNetworkTransport net;
    rd::EngineContext ctx{};
    ctx.services.cd_audio = &cd;
    ctx.services.clock = &clock;
    ctx.services.video = &video;
    ctx.services.input = &input;
    ctx.services.network = &net;

    rd::Engine engine(ctx);
    assert(engine.init());
    assert(ctx.platform.native_stage == 1);
    assert(ctx.primary_surface.width == 320 && ctx.primary_surface.height == 200);
    assert(ctx.cd.media_present == 1);
    assert(ctx.cd.disc_changed == 1);
    assert(ctx.cd.track_count == 2);
    assert(ctx.cd.track_start_frames[0] == 150);
    assert(ctx.cd.track_start_frames[2] == 25690);
    assert(ctx.cd.track_lengths[1] == 25540);

    assert(engine.tick());
    assert(ctx.game.main_state == 0 && ctx.game.menu_state == 1);
    assert(video.present_count() == 1);

    std::array<rd::i16, 16> pcm{};
    pcm.fill(99);
    engine.mix_audio(pcm);
    for (rd::i16 s : pcm) assert(s == 0);

    const std::string line = ctx.to_trace_json(0, "Engine_Tick", clock.monotonic_ms());
    assert(line.find("\"g_cdTrackCount\":2") != std::string::npos);
    assert(line.find("\"width\":320") != std::string::npos);

    engine.shutdown();
    assert(ctx.platform.shutdown_guard == 1);
}

void test_real_toc_if_present() {
    const std::filesystem::path toc_path = "build/port-assets/toc.json";
    if (!std::filesystem::exists(toc_path)) {
        std::cout << "Skipping real toc.json test (build/port-assets/toc.json absent)\n";
        return;
    }
    rd::headless::TocCdAudio cd;
    assert(cd.load_toc_json(toc_path));
    assert(cd.media_present());
    assert(cd.track_count() == 8);
    rd::hal::CdTrackInfo t1{};
    assert(cd.query_track(1, t1) && t1.is_data && t1.start_frame == 150);
    rd::hal::CdTrackInfo t2{};
    assert(cd.query_track(2, t2) && !t2.is_data && t2.start_frame == 25690);
    if (std::filesystem::exists(toc_path.parent_path() / "music/track02.flac")) {
        assert(cd.play_from_frame(t2.start_frame) && cd.is_playing() && cd.current_track() == 2);
    } else {
        assert(!cd.play_from_frame(t2.start_frame) && !cd.is_playing());
    }
}

void test_menu_settings() {
    rd::MenuState menu;
    auto bytes = menu.export_settings();
    bytes[0x507] = 4;
    bytes[0x1bf] = 'Q';
    bytes[0x587] = 2;
    bytes[0x0c] = 2;
    if (!menu.load_settings(bytes)) throw std::runtime_error("settings import failed");
    assert(menu.selections[23] == 0 && menu.export_settings() == bytes);
    auto bad = bytes;
    bad[0x107] = 4;
    assert(!menu.load_settings(bad));
    bad = bytes;
    bad[0xff] = 11;
    assert(!menu.load_settings(bad));
    assert(menu.export_settings() == bytes);
}

void test_menu_navigation() {
    rd::EngineContext ctx;
    rd::headless::FixedStepClock clock;
    rd::headless::HeadlessInputSource input;
    ctx.services.clock = &clock;
    ctx.services.input = &input;
    rd::Engine engine(ctx);
    int commits = 0;
    engine.on_menu_settings_applied = [&] {
        ++commits;
        rd::formats::BtzSettings saved;
        if (!ctx.world.load_error.empty() || ctx.game.race_load_stage ||
            !rd::formats::load_btz_settings(ctx.menu.export_settings(), saved) ||
            saved.game_mode != 0 || saved.num_racers != 6)
            throw std::runtime_error("menu save must follow apply and precede loading");
    };
    auto key = [&](rd::u8 scan, bool down) {
        input.push_key({scan, down});
        if (!engine.tick()) throw std::runtime_error("menu tick failed");
    };
    auto tap = [&](rd::u8 scan) {
        key(scan, true);
        key(scan, false);
    };
    tap(205);
    assert(ctx.menu.values[24][0] == 2 && ctx.menu.numeric_cache == 1);
    tap(203);
    assert(ctx.menu.values[24][0] == 0);
    // Enter is processed before Down regardless of queue order.
    input.push_key({208, true});
    key(28, true);
    assert(ctx.menu.active_page == 23 && ctx.menu.selected_item == 1);
    clock.set_ms(1000);
    key(28, false);
    assert(ctx.input.key(208).repeat && ctx.menu.selected_item == 1);
    key(208, false);
    tap(1);
    assert(ctx.menu.active_page == 23 && ctx.menu.depth == 1);
    tap(200);
    tap(28);
    tap(28);
    assert(ctx.menu.active_page == 17 && ctx.menu.callback == 0);
    key(28, true);
    assert(ctx.menu.callback == 2 && ctx.game.in_race == 0);
    // A long frame contributes at most 300 ms. Without a VFS, no partial track is published.
    for (auto ms : {2000, 2300, 2499}) {
        clock.set_ms(ms);
        if (!engine.tick()) throw std::runtime_error("premature menu transition");
    }
    if (commits) throw std::runtime_error("saved before transition finished");
    clock.set_ms(2500);
    if (engine.tick()) throw std::runtime_error("missing track accepted");
    if (commits != 1) throw std::runtime_error("expected a single save even if loading fails");
    if (ctx.world.load_error != "LEVELS/CANADA/CANADA.COL")
        throw std::runtime_error("race loading must request the track palette first");
    assert(ctx.world.track.index == -1 && ctx.world.players.empty() && ctx.game.num_racers == 0);
    engine.shutdown();
}

} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--subsystems") return replay_subsystems();
    if (argc == 3 && std::string_view(argv[1]) == "--media-changes") {
        rd::headless::TocCdAudio drive(argv[2]);
        rd::EngineContext ctx;
        ctx.services.cd_audio = &drive;
        rd::Engine engine(ctx);
        if (!engine.init()) return 1;
        std::string command;
        while (std::cin >> command) {
            if (command == "poll") {
                if (engine.check_cd_media_present() && !engine.init_cd_tracks()) return 1;
            } else if (command == "play") {
                if (!engine.play_cd_track(2)) return 1;
                std::array<rd::i16, 8192> pcm{};
                engine.mix_audio(pcm);
            } else if (command == "relaunch") {
                engine.shutdown();
                if (!engine.init()) return 1;
            } else return 2;
            std::cout << ctx.cd.media_present << ' ' << drive.track_count() << ' ' << ctx.cd.is_playing
                      << ' ' << drive.current_frame() << ' ' << ctx.cd.disc_changed << std::endl;
        }
        engine.shutdown();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--startup-media") {
        rd::headless::TocCdAudio drive;
        rd::EngineContext ctx;
        ctx.services.cd_audio = &drive;
        rd::Engine engine(ctx);
        for (int count : {0, 1, 2, 3, 4, 7, 99, 0}) {
            std::vector<rd::hal::CdTrackInfo> tracks;
            int start = 150;
            for (int i = 1; i <= count; ++i) {
                int length = 3000 + i;
                tracks.push_back({i, i == 1, rd::hal::CdMsf::from_frames(start), start, length});
                start += length;
            }
            drive.set_tracks(std::move(tracks), start);
            int probes = 0, tables = 0;
            engine.on_entry = [&](std::string_view name, rd::u32) {
                if (name == "Audio_CheckCDMediaPresent") ++probes;
                if (name == "Audio_InitCDTracks") ++tables;
            };
            if (!engine.init()) return 1;
            std::cout << count << ' ' << probes << ' ' << tables << ' ' << ctx.game.main_state << ' '
                      << ctx.game.state_flag << ' ' << ctx.world.camera_shake << '\n';
            engine.shutdown();
        }
        return 0;
    }
    test_types_and_pool_handle();
    test_misaligned_binary_reader_writer();
    test_engine_and_cd_toc();
    test_menu_settings();
    test_menu_navigation();
    test_real_toc_if_present();
    std::cout << "All rd_core_tests passed.\n";
    return 0;
}
