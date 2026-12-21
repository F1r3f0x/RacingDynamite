#include "headless_backend.hpp"

#include <array>
#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <rd/core/engine.hpp>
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
    std::filesystem::path assets_dir = "build/port-assets";
    std::filesystem::path trace_out, wav_out;
    int cd_track = 0;
    std::filesystem::path debug_socket;
    rd::u64 max_ticks = 6;
    bool serve_once = false;
    bool explicit_ticks = false;
    std::vector<rd::u8> taps;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--assets" && i + 1 < argc) {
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
        } else if (arg == "--cd-track" && i + 1 < argc) {
            const std::string_view value = argv[++i];
            const auto end = value.data() + value.size();
            const auto result = std::from_chars(value.data(), end, cd_track);
            if (result.ec != std::errc{} || result.ptr != end || cd_track < 1 || cd_track > 99) {
                std::cerr << "Invalid CD track number\n";
                return 2;
            }
        } else if (arg == "--wav-out" && i + 1 < argc) {
            wav_out = argv[++i];
        } else if (arg == "--trace-out" && i + 1 < argc) {
            trace_out = argv[++i];
        } else if (arg == "--debug-socket" && i + 1 < argc) {
            debug_socket = argv[++i];
        } else if (arg == "--serve-once") {
            serve_once = true;
        } else {
            std::cerr << "Usage: rd_headless [--assets DIR] [--ticks N] [--tap SCAN]... [--trace-out FILE] "
                         "[--cd-track N] [--wav-out FILE] [--debug-socket SOCK] [--serve-once]\n";
            return 2;
        }
    }

    if (!explicit_ticks && !taps.empty()) max_ticks = 2 * taps.size();
    rd::headless::DebugSocketServer::allow_ptrace_attach();

    constexpr rd::u32 step_ms = 16;
    rd::headless::FixedStepClock clock(step_ms);
    rd::headless::HeadlessVideoOutput video;
    rd::headless::HeadlessInputSource input;
    rd::hal::NullNetworkTransport net;
    rd::headless::PosixCaseInsensitiveVfs vfs(assets_dir / "data");
    rd::headless::TocCdAudio cd;
    if (std::filesystem::exists(assets_dir / "toc.json")) {
        if (!cd.load_toc_json(assets_dir / "toc.json")) {
            std::cerr << "Warning: failed to load " << (assets_dir / "toc.json") << "\n";
        }
    }

    AudioOutput audio;
    rd::EngineContext ctx{};
    if (cd_track || !wav_out.empty()) ctx.services.audio = &audio;
    ctx.services.vfs = &vfs;
    ctx.services.video = &video;
    ctx.services.cd_audio = &cd;
    ctx.services.input = &input;
    ctx.services.clock = &clock;
    ctx.services.network = &net;

    rd::Engine engine(ctx);
    std::ofstream trace_file;
    if (!trace_out.empty()) {
        if (!trace_out.parent_path().empty()) {
            std::filesystem::create_directories(trace_out.parent_path());
        }
        trace_file.open(trace_out, std::ios::trunc);
        if (!trace_file) {
            std::cerr << "Failed to open trace output: " << trace_out << "\n";
            return 1;
        }
    }

    if (!engine.init()) {
        std::cerr << "Engine init failed\n";
        return 1;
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
    for (rd::u64 t = 0; t < max_ticks; ++t) {
        if (t / 2 < taps.size()) input.push_key({taps[t / 2], t % 2 == 0});
        if (!engine.tick()) break;
        if (trace_file.is_open()) {
            trace_file << ctx.to_trace_json(t, "Engine_Tick", clock.monotonic_ms()) << '\n';
        }
        if (ctx.services.audio) {
            remainder += audio.sample_rate() * step_ms;
            auto pcm = std::span(samples).first(2 * (remainder / 1000));
            remainder %= 1000;
            engine.mix_audio(pcm);
            audio.submit_pcm_s16(pcm);
            if (audio.failed()) break;
        }
        clock.advance();
    }

    if (!audio.close()) {
        std::cerr << "Failed to write WAV output\n";
        return 1;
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
