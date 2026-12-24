#include "headless_backend.hpp"

#include <rd/core/engine.hpp>
#include <rd/mod_tools/track_diagnostics.hpp>

#include <cmath>
#include <filesystem>
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <string>

namespace {

void require(bool cond, const std::string& msg = {},
             std::source_location where = std::source_location::current()) {
    if (!cond) {
        throw std::runtime_error(std::string(where.file_name()) + ":" +
                                 std::to_string(where.line()) + ": " +
                                 (msg.empty() ? "assertion failed" : msg));
    }
}

void test_free_fly_camera() {
    rd::mod_tools::FreeFlyCamera cam;
    rd::gfx::LisaCamera src{};
    src.position = {100.0, 250.0, 300.0};
    src.rotation = {-200.0, 900.0, 0.0}; // pitch=-20 deg, yaw=90 deg
    cam.sync_from_camera(src);
    require(std::abs(cam.position[0] - 100.0) < 1e-6);
    require(std::abs(cam.pitch_deg - (-20.0)) < 1e-6);
    require(std::abs(cam.yaw_deg - 90.0) < 1e-6);

    // Pitch clamping and yaw wrap
    cam.apply_input(0.0f, 0.0f, 0.0f, 300.0f, -200.0f, 0.1f, false);
    require(std::abs(cam.yaw_deg - 30.0) < 1e-6, "yaw must wrap modulo 360");
    require(std::abs(cam.pitch_deg - (-85.0)) < 1e-6, "pitch must clamp to -85");

    // Forward/up movement along yaw=0, pitch=0 -> +Z and +Y
    cam.position = {0.0, 0.0, 0.0};
    cam.yaw_deg = 0.0;
    cam.pitch_deg = 0.0;
    cam.move_speed = 1000.0;
    cam.apply_input(1.0f, 0.5f, 1.0f, 0.0f, 0.0f, 0.1f, true); // boost 3x -> spd=300
    require(std::abs(cam.position[0] - 150.0) < 1e-3, "right movement failed");
    require(std::abs(cam.position[1] - 300.0) < 1e-3, "up movement failed");
    require(std::abs(cam.position[2] - 300.0) < 1e-3, "forward movement failed");

    cam.focus_on(500, 100, 1200);
    require(cam.enabled);
    require(cam.position[0] == 500.0 && cam.position[1] == 550.0 && cam.position[2] == 300.0);
    const auto out = cam.to_lisa_camera();
    require(out.zoom == 1.0 && std::abs(out.rotation[0] - (-250.0)) < 1e-6);
    std::cout << "  [OK] FreeFlyCamera sync, clamp/wrap, movement, focus_on & LisaCamera export\n";
}

void test_synthetic_track_diagnostics() {
    rd::EngineContext ctx;
    auto& trk = ctx.world.track;
    trk.index = 0;
    trk.name = "SYNTHETIC";
    trk.placements.objects.push_back({-4, 1, 0, 0, 0}); // negative .MSH offset (error)
    trk.placements.objects.push_back({999, 2, 10, 0, 10}); // out-of-range .MSH offset (error)
    trk.road_candidates = 5;
    // Empty sequence -> error
    rd::formats::SrfTriangle bad_tri{};
    bad_tri.v_ptr = 42 * 50; // object_index 50 >= 2 -> warning
    trk.surface.triangles.push_back(bad_tri);

    const auto st1 = rd::mod_tools::analyze_track(ctx);
    require(st1.plc_objects == 2);
    require(st1.error_count() == 3, "expected 3 errors (2 bad MSH + empty road sequence)");
    require(st1.warning_count() == 1, "expected 1 warning (bad SRF object index)");

    // Non-empty sequence with invalid forward placement + unchained candidates
    rd::RoadStep step{};
    step.forward.placement = 99;
    step.alternate.placement = 50;
    trk.sequence.push_back(step);
    const auto st2 = rd::mod_tools::analyze_track(ctx);
    require(st2.error_count() == 3, "expected 3 errors (2 bad MSH + invalid forward placement)");
    require(st2.warning_count() == 3,
            "expected 3 warnings (bad alt placement + unchained candidates + bad SRF)");
    std::cout << "  [OK] analyze_track synthetic road-sequence, .MSH, and .SRF validation warnings\n";
}

void test_retail_tracks_diagnostics() {
    std::error_code ec;
    if (!std::filesystem::is_directory("build/port-assets/data", ec)) {
        std::cout << "  [SKIP] build/port-assets/data not present for retail track diagnostics\n";
        return;
    }
    for (int track_idx : {0, 6}) {
        rd::headless::FixedStepClock clock;
        rd::headless::HeadlessVideoOutput video;
        rd::headless::HeadlessInputSource input;
        rd::headless::PosixCaseInsensitiveVfs vfs("build/port-assets/data");

        rd::EngineContext ctx;
        ctx.services.clock = &clock;
        ctx.services.video = &video;
        ctx.services.input = &input;
        ctx.services.vfs = &vfs;

        rd::Engine engine(ctx);
        require(engine.init(), "engine.init failed");
        ctx.intro.requested = false;
        for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
            clock.advance();
            require(engine.tick(), "menu tick failed");
        }
        ctx.menu.selections[23] = 0;
        ctx.menu.selections[18] = 1;
        ctx.menu.selections[15] = track_idx;
        ctx.menu.values[10][0] = 0;
        ctx.menu.values[10][1] = 3;
        ctx.menu.pending_callback = 2;
        ctx.menu.transition_timers[1] = 28.8;
        for (int i = 0; i < 30 && !ctx.game.in_race; ++i) {
            clock.advance();
            require(engine.tick(), "load tick failed");
        }
        require(ctx.game.in_race != 0, "did not enter race");

        const auto st = rd::mod_tools::analyze_track(ctx);
        require(st.track_index == track_idx);
        require(st.plc_objects > 50, "expected >50 PLC objects");
        require(st.unique_submeshes > 10 && st.total_vertices > 100 && st.total_polygons > 100,
                "expected parsed MSH geometry");
        require(st.srf_cells > 0 && st.srf_triangles > 0, "expected SRF surface grid");
        require(st.tri_chunks > 0 && st.road_steps > 0, "expected TRI chunks & road sequence");
        require(st.spatial_objects_linked > 0, "expected linked LISA spatial objects");
        require(st.error_count() == 0, "retail track should have 0 error-level warnings");
        engine.shutdown();
        std::cout << "  [OK] Retail track " << track_idx << " (" << st.name
                  << "): plc=" << st.plc_objects << " submeshes=" << st.unique_submeshes
                  << " srf_tris=" << st.srf_triangles << " road_steps=" << st.road_steps
                  << " errors=0\n";
    }
}

} // namespace

int main() {
    try {
        test_free_fly_camera();
        test_synthetic_track_diagnostics();
        test_retail_tracks_diagnostics();
        std::cout << "rd_mod_tools_tests: ALL PASSED\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "rd_mod_tools_tests FAILED: " << e.what() << '\n';
        return 1;
    }
}
