#include "tcp_transport.hpp"
#include "headless_backend.hpp"
#include "startup_trace.hpp"

#include <array>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <rd/core/engine.hpp>
#include <rd/core/formats/images.hpp>
#include <sndfile.h>
#include <string>
#include <vector>

namespace {
class AudioOutput final : public rd::hal::IAudioOutput {
  public:
    ~AudioOutput() override { close(); }
    rd::u32 sample_rate() const noexcept override { return 44100; }
    bool open(const std::filesystem::path& path) {
        if (std::filesystem::exists(path)) return false;
        SF_INFO info{};
        info.channels = 2;
        info.samplerate = sample_rate();
        info.format = SF_FORMAT_WAV | SF_FORMAT_PCM_16;
        file_ = sf_open(path.c_str(), SFM_WRITE, &info);
        return file_ != nullptr;
    }
    void submit_pcm_s16(std::span<const rd::i16> pcm) override {
        if (file_ && sf_write_short(file_, pcm.data(), pcm.size()) != sf_count_t(pcm.size()))
            failed_ = true;
    }
    bool close() {
        if (file_ && sf_close(file_) != 0) failed_ = true;
        file_ = nullptr;
        return !failed_;
    }
    bool failed() const { return failed_; }

  private:
    SNDFILE* file_ = nullptr;
    bool failed_ = false;
};
} // namespace

int main(int argc, char** argv) {
    if (argc == 3 && std::string_view(argv[1]) == "--startup-trace")
        return rd::headless::trace_startup(argv[2], std::cin, std::cout);
    std::filesystem::path assets_dir = "build/port-assets", music_dir;
    std::filesystem::path trace_out, frame_out, wav_out, settings_in, settings_out;
    std::filesystem::path ghost_in, ghost_out, race_ghost;
    bool render = false, intro = false;
    int cd_track = 0;
    bool automatic_music = true;
    std::filesystem::path debug_socket;
    rd::u64 max_ticks = 6;
    bool serve_once = false;
    bool explicit_ticks = false;
    bool auto_drive = false, drive_both = false, until_results = false;
    std::vector<rd::u8> taps;
    struct Hold {
        rd::u8 scan;
        rd::u64 begin, end;
    };
    std::vector<Hold> holds;

    rd::headless::TcpTransport net;
    using Setup = rd::hal::INetworkTransport::Setup;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if ((arg == "--host" || arg == "--join") && i + 1 < argc) {
            if (!net.configure(arg == "--host" ? Setup::host : Setup::join, argv[++i])) {
                std::cerr << "Expected one --host IPv4:PORT or --join IPv4:PORT\n";
                return 2;
            }
            continue;
        }
        if (arg == "--ghost-in" && i+1 < argc) {
            ghost_in = argv[++i];
        } else if (arg == "--race-ghost" && i+1 < argc) {
            race_ghost = argv[++i];
        } else if (arg == "--ghost-out" && i+1 < argc) {
            ghost_out = argv[++i];
        } else if (arg == "--frame-out" && i + 1 < argc) {
            frame_out = argv[++i];
        } else if (arg == "--no-music") {
            automatic_music = false;
        } else if (arg == "--auto-drive" || arg == "--auto-drive-both") {
            drive_both = arg == "--auto-drive-both";
            auto_drive = true;
        } else if (arg == "--until-results") {
            until_results = true;
        } else if (arg == "--intro") {
            intro = true;
        } else if (arg == "--render-ghost") {
            render = true;
        } else if (arg == "--assets" && i + 1 < argc) {
            assets_dir = argv[++i];
        } else if (arg == "--ticks" && i + 1 < argc) {
            explicit_ticks = true;
            max_ticks = std::strtoull(argv[++i], nullptr, 10);
        } else if (arg == "--tap" && i + 1 < argc) {
            const std::string_view value = argv[++i];
            const auto end = value.data() + value.size();
            rd::u8 scan = 0;
            const auto result = std::from_chars(value.data(), end, scan);
            if (result.ec != std::errc{} || result.ptr != end) {
                std::cerr << "Invalid decimal scan code\n";
                return 2;
            }
            taps.push_back(scan);
        } else if (arg == "--hold" && i + 3 < argc) {
            Hold h{};
            auto parse = [&](auto& out) {
                const std::string_view value = argv[++i];
                const auto end = value.data() + value.size();
                const auto result = std::from_chars(value.data(), end, out);
                return result.ec == std::errc{} && result.ptr == end;
            };
            if (!parse(h.scan) || !parse(h.begin) || !parse(h.end) || h.end <= h.begin) {
                std::cerr << "Expected --hold SCAN BEGIN END with BEGIN < END\n";
                return 2;
            }
            holds.push_back(h);
        } else if (arg == "--cd-track" && i + 1 < argc) {
            const std::string_view value = argv[++i];
            const auto end = value.data() + value.size();
            const auto result = std::from_chars(value.data(), end, cd_track);
            if (result.ec != std::errc{} || result.ptr != end || cd_track < 1 || cd_track > 99) {
                std::cerr << "Invalid CD track number\n";
                return 2;
            }
        } else if (arg == "--settings-in" && i + 1 < argc) {
            settings_in = argv[++i];
        } else if (arg == "--music-dir" && i + 1 < argc) {
            music_dir = argv[++i];
        } else if (arg == "--settings-out" && i + 1 < argc) {
            settings_out = argv[++i];
        } else if (arg == "--wav-out" && i + 1 < argc) {
            wav_out = argv[++i];
        } else if (arg == "--trace-out" && i + 1 < argc) {
            trace_out = argv[++i];
        } else if (arg == "--debug-socket" && i + 1 < argc) {
            debug_socket = argv[++i];
        } else if (arg == "--serve-once") {
            serve_once = true;
        } else {
            std::cerr << "Usage: rd_headless --startup-trace DIR < inputs.json\n       rd_headless [--assets DIR] [--music-dir DIR] [--ticks N] [--auto-drive|--auto-drive-both] [--until-results] [--tap SCAN]... [--hold SCAN BEGIN END]... [--trace-out FILE] [--frame-out TGA] "
                         "[--ghost-in FILE | --race-ghost FILE] [--ghost-out FILE] [--render-ghost] [--intro] [--settings-in FILE] [--settings-out FILE] "
                         "[--cd-track N] [--no-music] [--wav-out FILE] [--host IPv4:PORT | --join IPv4:PORT] [--debug-socket SOCK] [--serve-once]\n";
            return 2;
        }
    }

    if ((auto_drive || until_results) && (!ghost_in.empty() || !race_ghost.empty())) {
        std::cerr << "Auto driving and results stops require a race launched from the menu\n";
        return 2;
    }
    if (intro && (!ghost_in.empty() || !race_ghost.empty())) {
        std::cerr << "Intro playback requires the menu path\n";
        return 1;
    }
    if (intro && taps.empty()) taps.push_back(28);
    if (until_results && !explicit_ticks) max_ticks = 25000;
    else if (intro && !explicit_ticks) max_ticks = 2350;
    else if (!explicit_ticks && !taps.empty()) max_ticks = 2 * taps.size();
    for (const auto& h : holds) {
        if (!explicit_ticks && h.end > max_ticks) max_ticks = h.end;
    }
    rd::headless::DebugSocketServer::allow_ptrace_attach();

    constexpr rd::u32 step_ms = 16;
    rd::headless::FixedStepClock clock(step_ms);
    rd::headless::HeadlessVideoOutput video;
    rd::headless::HeadlessInputSource input;
    rd::headless::PosixCaseInsensitiveVfs vfs(assets_dir / "data");
    rd::headless::TocCdAudio cd = music_dir.empty()
                                      ? rd::headless::TocCdAudio(assets_dir / "toc.json")
                                      : rd::headless::TocCdAudio::from_music_dir(music_dir);

    AudioOutput audio;
    rd::EngineContext ctx{};
    if (cd_track || !wav_out.empty()) ctx.services.audio = &audio;
    ctx.services.vfs = &vfs;
    ctx.services.video = &video;
    ctx.services.cd_audio = &cd;
    ctx.services.automatic_music = automatic_music && !cd_track;
    ctx.services.input = &input;
    ctx.services.clock = &clock;
    ctx.services.network = &net;

    rd::Engine engine(ctx);
    if (!engine.init()) {
        std::cerr << "Engine init failed\n";
        return 1;
    }

    ctx.intro.requested = intro;
    if (!settings_in.empty()) {
        rd::MenuState::SettingsImage bytes{};
        std::ifstream file(settings_in, std::ios::binary);
        if (!file.read(reinterpret_cast<char*>(bytes.data()), bytes.size()) ||
            file.peek() != std::char_traits<char>::eof() || !ctx.menu.load_settings(bytes)) {
            std::cerr << "Invalid or unreadable version 30 settings file\n";
            return 1;
        }
    }
    if (!race_ghost.empty()) {
        if (!ghost_in.empty() || render || !taps.empty()) {
            std::cerr << "A live trial cannot use playback options or menu taps\n";
            return 2;
        }
        for (const auto& output : {trace_out, settings_out, ghost_out, wav_out}) {
            std::error_code ec;
            if (!output.empty() && std::filesystem::equivalent(race_ghost, output, ec)) {
                std::cerr << "Trial ghost and outputs must be distinct\n";
                return 2;
            }
        }
        std::ifstream file(race_ghost, std::ios::binary);
        std::vector<rd::u8> bytes(rd::formats::kGstFileSize);
        if (!file.read(reinterpret_cast<char*>(bytes.data()), bytes.size()) ||
            file.peek() != std::char_traits<char>::eof() || !engine.start_trial(bytes)) {
            std::cerr << "Invalid trial ghost or missing track " << ctx.world.load_error << "\n";
            return 1;
        }
        if (!explicit_ticks && holds.empty()) max_ticks = 1000;
    }
    if (!ghost_in.empty()) {
        std::error_code ec;
        std::ifstream file(ghost_in, std::ios::binary);
        std::vector<rd::u8> bytes(rd::formats::kGstFileSize);
        if (!settings_in.empty() || !taps.empty() || !holds.empty() ||
            (!trace_out.empty() && std::filesystem::equivalent(ghost_in, trace_out, ec)) ||
            !file.read(reinterpret_cast<char*>(bytes.data()), bytes.size()) ||
            file.peek() != std::char_traits<char>::eof() || !engine.start_replay(bytes, render)) {
            std::cerr << "Invalid ghost, conflicting inputs or unavailable track " << ctx.world.load_error << "\n";
            return 1;
        }
        if (!explicit_ticks) max_ticks = rd::formats::kGstRecordCount;
    } else if (render) {
        std::cerr << "Ghost rendering requires --ghost-in\n";
        return 2;
    }
    if (!ghost_out.empty() && (ghost_out == trace_out || ghost_out == settings_out || ghost_out == wav_out)) {
        std::cerr << "Ghost and other outputs must be distinct\n";
        return 2;
    }
    if (!frame_out.empty()) {
        for (const auto& other : {trace_out, settings_out, ghost_out, wav_out}) {
            if (frame_out.lexically_normal() == other.lexically_normal()) {
                std::cerr << "Frame and other outputs must be distinct\n";
                return 2;
            }
        }
    }
    std::ofstream trace_file;
    if (!trace_out.empty()) {
        std::error_code ec;
        if ((!settings_in.empty() && std::filesystem::equivalent(settings_in, trace_out, ec)) ||
            (!settings_out.empty() && (trace_out == settings_out ||
                                       std::filesystem::equivalent(settings_out, trace_out, ec)))) {
            std::cerr << "Trace and settings files must be distinct\n";
            return 2;
        }
        if (!trace_out.parent_path().empty()) {
            std::filesystem::create_directories(trace_out.parent_path());
        }
        trace_file.open(trace_out, std::ios::trunc);
        if (!trace_file) {
            std::cerr << "Failed to open trace output: " << trace_out << "\n";
            return 1;
        }
    }

    if (cd_track && !engine.play_cd_track(cd_track)) {
        std::cerr << "Cannot play CD track " << cd_track << "\n";
        return 1;
    }
    if (!wav_out.empty() && !audio.open(wav_out)) {
        std::cerr << "Cannot create WAV file (choose a new path) " << wav_out << "\n";
        return 1;
    }
    // Carry fractional frames across the fixed 16 ms steps.
    rd::u32 remainder = 0;
    std::array<rd::i16, 2 * ((44100 * step_ms + 999) / 1000)> samples{};
    std::array<unsigned, 256> pressed{};
    auto change = [&](rd::u8 scan, bool down) {
        auto& count = pressed[scan];
        if (down ? ++count == 1 : --count == 0) input.push_key({scan, down});
    };
    for (rd::u64 t = 0; t < max_ticks; ++t) {
        for (const auto& h : holds)
            if (h.begin == t) change(h.scan, true);
        if (t / 2 < taps.size()) change(taps[t / 2], t % 2 == 0);
        for (const auto& h : holds)
            if (h.end == t) change(h.scan, false);
        if (!engine.tick()) break;
        // Use the normal computer driver from roster publication through grid setup.
        if (auto_drive && ctx.game.race_load_stage == 2) {
            ctx.world.players.at(0).controller_kind = 1;
            if (drive_both && ctx.world.settings.game_splitscreen)
                ctx.world.players.at(1).controller_kind = 1;
        }
        if (trace_file.is_open()) {
            trace_file << ctx.to_trace_json(t, "Engine_Tick", clock.monotonic_ms()) << '\n';
        }
        if (ctx.services.audio || cd.is_playing()) {
            remainder += ctx.mixer.sample_rate() * step_ms;
            auto pcm = std::span(samples).first(2 * (remainder / 1000));
            remainder %= 1000;
            engine.mix_audio(pcm);
            if (ctx.services.audio) audio.submit_pcm_s16(pcm);
            if (audio.failed()) break;
        }
        if (until_results && ctx.world.results.page) break;
        clock.advance();
    }

    if (!ctx.world.load_error.empty()) {
        std::cerr << "Asset load failed for " << ctx.world.load_error << '\n';
        return 1;
    }
    if (!audio.close()) {
        std::cerr << "Failed to write WAV output\n";
        return 1;
    }
    if (until_results && !ctx.world.results.page) {
        std::cerr << "Race results not reached before the run ended\n";
        return 1;
    }
    if (!ghost_out.empty()) {
        const auto bytes = ghost_in.empty() ? engine.export_trial()
                                            : rd::formats::save_gst_ghost(ctx.world.replay.ghost);
        if (bytes.empty()) {
            std::cerr << "No time-trial samples captured for ghost export\n";
            return 1;
        }
        auto* file = std::fopen(ghost_out.c_str(), "wbx");
        if (!file) {
            std::cerr << "Cannot create ghost file (choose a new path)\n";
            return 1;
        }
        const auto written = std::fwrite(bytes.data(), 1, bytes.size(), file);
        if (std::fclose(file) || written != bytes.size()) return 1;
    }
    if (!settings_out.empty()) {
        const auto bytes = ctx.menu.export_settings();
        auto* file = std::fopen(settings_out.c_str(), "wbx");
        if (!file) {
            std::cerr << "Cannot create settings file (choose a new path)\n";
            return 1;
        }
        const auto written = std::fwrite(bytes.data(), 1, bytes.size(), file);
        if (std::fclose(file) != 0 || written != bytes.size()) {
            std::cerr << "Failed to write settings file\n";
            return 1;
        }
    }
    if (!frame_out.empty()) {
        const auto& surface = ctx.primary_surface;
        const auto bytes = rd::formats::encode_tga_screenshot(surface.width, surface.height,
                                                               surface.palette, surface.pixels);
        auto* file = std::fopen(frame_out.c_str(), "wbx");
        if (!file) {
            std::cerr << "Cannot create screenshot (choose a new path)\n";
            return 1;
        }
        const auto written = std::fwrite(bytes.data(), 1, bytes.size(), file);
        if (std::fclose(file) || written != bytes.size() || bytes.empty()) return 1;
    }
    if (!debug_socket.empty()) {
        rd::headless::DebugSocketServer server(debug_socket);
        if (!server.listen()) {
            std::cerr << "Failed to bind debug socket: " << debug_socket << "\n";
            return 1;
        }
        std::cout << "Debug socket ready: " << debug_socket << std::endl;
        if (serve_once) {
            server.serve_one(ctx);
        } else {
            while (server.serve_one(ctx)) {
            }
        }
    }

    engine.shutdown();
    return 0;
}
