#include "headless_backend.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <rd/core/engine.hpp>
#include <string>

int main(int argc, char** argv) {
    std::filesystem::path assets_dir = "build/port-assets";
    std::filesystem::path trace_out;
    std::filesystem::path debug_socket;
    rd::u64 max_ticks = 6;
    bool serve_once = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--assets" && i + 1 < argc) {
            assets_dir = argv[++i];
        } else if (arg == "--ticks" && i + 1 < argc) {
            max_ticks = std::strtoull(argv[++i], nullptr, 10);
        } else if (arg == "--trace-out" && i + 1 < argc) {
            trace_out = argv[++i];
        } else if (arg == "--debug-socket" && i + 1 < argc) {
            debug_socket = argv[++i];
        } else if (arg == "--serve-once") {
            serve_once = true;
        } else {
            std::cerr << "Usage: rd_headless [--assets DIR] [--ticks N] [--trace-out FILE] "
                         "[--debug-socket SOCK] [--serve-once]\n";
            return 2;
        }
    }

    rd::headless::DebugSocketServer::allow_ptrace_attach();

    rd::headless::FixedStepClock clock(16);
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

    rd::EngineContext ctx{};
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

    for (rd::u64 t = 0; t < max_ticks; ++t) {
        if (!engine.tick()) break;
        if (trace_file) {
            trace_file << ctx.to_trace_json(t, "Engine_Tick", clock.monotonic_ms()) << '\n';
        }
        clock.advance();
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
            while (server.serve_one(ctx)) {}
        }
    }

    engine.shutdown();
    return 0;
}
