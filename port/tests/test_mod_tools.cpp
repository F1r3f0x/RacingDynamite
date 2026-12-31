#include "headless_backend.hpp"

#include <rd/core/engine.hpp>
#include <rd/mod_tools/editable_track.hpp>
#include <rd/mod_tools/editor_commands.hpp>
#include <rd/mod_tools/geometry_builder.hpp>
#include <rd/mod_tools/spline_track_compiler.hpp>
#include <rd/mod_tools/spline_track_model.hpp>
#include <rd/mod_tools/srf_builder.hpp>
#include <rd/mod_tools/track_compiler.hpp>
#include <rd/mod_tools/track_diagnostics.hpp>
#include <rd/mod_tools/track_overlay_store.hpp>
#include <rd/mod_tools/track_serializers.hpp>

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <string>
#include <unordered_map>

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

class TestMemOverlayVfs final : public rd::hal::IFileSystem {
  public:
    explicit TestMemOverlayVfs(const rd::hal::IFileSystem& base) : base_(base) {}
    void set(std::string_view rel, std::vector<rd::u8> bytes) {
        files_[norm(rel)] = std::move(bytes);
    }
    bool exists(std::string_view p) const override {
        return files_.contains(norm(p)) || base_.exists(p);
    }
    bool read_file(std::string_view p, std::vector<rd::u8>& out) const override {
        if (auto it = files_.find(norm(p)); it != files_.end()) {
            out = it->second;
            return true;
        }
        return base_.read_file(p, out);
    }
    bool write_user_file(std::string_view, std::span<const rd::u8>) override { return false; }
    std::vector<std::string> list_dir(std::string_view d) const override {
        return base_.list_dir(d);
    }

  private:
    static std::string norm(std::string_view s) {
        std::string r;
        for (char c : s) r.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c == '\\' ? '/' : c))));
        return r;
    }
    const rd::hal::IFileSystem& base_;
    std::unordered_map<std::string, std::vector<rd::u8>> files_;
};

void test_editable_commands_and_seam_lock() {
    rd::mod_tools::EditableTrackDocument doc;
    doc.manifest.base_track = 0;
    rd::formats::MshSubmesh sm0{};
    sm0.vertices = {{0, 0, 0}, {100, 0, 0}, {100, 0, 100}};
    sm0.polygons.push_back({(0u << 16) | 0x11u, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0});
    doc.submeshes.push_back(sm0);
    doc.submeshes.push_back(sm0);
    // Two adjacent road chunks sharing vertex at world (100, 0, 0)
    doc.placements.push_back({0, 0, 0, 0, 0, 0, 0, 0});
    doc.placements.push_back({1, 1, 0, 0, 0, 100, 0, 0});
    doc.tri_chunks.resize(2);

    rd::mod_tools::EditorCommandStack stack;
    // Move placement undo/redo (including attached .POS keyframes)
    rd::formats::PosTrack pos_tr{};
    pos_tr.object_index = 0;
    pos_tr.frame_count = 2;
    pos_tr.frames = {{10, 20, 30, 0, 0, 0}, {110, 20, 130, 0, 0, 0}};
    doc.pos_tracks.push_back(pos_tr);
    stack.execute(std::make_unique<rd::mod_tools::MovePlacementCmd>(0, 0, 0, 0, 50, 10, -20), doc);
    require(doc.placements[0].pos_x == 50 && doc.placements[0].pos_y == 10 && stack.dirty());
    require(doc.pos_tracks[0].frames[0].pos_x == 60 && doc.pos_tracks[0].frames[1].pos_z == 110,
            "MovePlacementCmd must shift attached .POS keyframes on redo");
    require(stack.undo(doc));
    require(doc.placements[0].pos_x == 0 && !stack.dirty());
    require(doc.pos_tracks[0].frames[0].pos_x == 10 && doc.pos_tracks[0].frames[1].pos_z == 130,
            "MovePlacementCmd must restore attached .POS keyframes on undo");
    require(stack.redo(doc));
    require(doc.placements[0].pos_x == 50);
    require(stack.undo(doc));
    doc.pos_tracks.clear();

    // Seam-lock vertex edits move both co-located vertices across chunk 0 and chunk 1
    auto edits = rd::mod_tools::build_seam_locked_vertex_edits(doc, 0, 1, 0, -25, 0, true);
    require(edits.size() == 2, "seam-lock must capture both adjacent chunk boundary vertices");
    stack.execute(std::make_unique<rd::mod_tools::MoveVerticesCmd>(edits), doc);
    require(doc.submeshes[0].vertices[1].y == -25 && doc.submeshes[1].vertices[0].y == -25);
    require(stack.undo(doc));
    require(doc.submeshes[0].vertices[1].y == 0 && doc.submeshes[1].vertices[0].y == 0);

    // Paint polygon (header, page_offset, and 8.8 fixed-point UVs) + add/delete placement undo/redo
    rd::mod_tools::PolygonEdit uv_edit{0, 0, 0x11u, (5u << 16) | 0x11u, 0, 65536u};
    uv_edit.edit_uvs = true;
    uv_edit.old_uvs = {0, 0, 0, 0, 0, 0};
    uv_edit.new_uvs = {1 * 256, 1 * 256, 63 * 256, 1 * 256, 63 * 256, 63 * 256};
    stack.execute(std::make_unique<rd::mod_tools::PaintPolygonsCmd>(
                      std::vector<rd::mod_tools::PolygonEdit>{uv_edit}),
                  doc);
    require((doc.submeshes[0].polygons[0].header >> 16) == 5u);
    require(doc.submeshes[0].polygons[0].tu1 == 63 * 256 &&
                doc.submeshes[0].polygons[0].tv2 == 63 * 256,
            "PaintPolygonsCmd must apply 8.8 fixed-point UV remapping on redo");
    require(stack.undo(doc));
    require((doc.submeshes[0].polygons[0].header >> 16) == 0u);
    require(doc.submeshes[0].polygons[0].tu1 == 0 && doc.submeshes[0].polygons[0].tv2 == 0,
            "PaintPolygonsCmd must restore UVs on undo");

    auto add_cmd = std::make_unique<rd::mod_tools::AddPlacementCmd>(doc.placements[1]);
    auto* add_ptr = add_cmd.get();
    stack.execute(std::move(add_cmd), doc);
    require(doc.placements.size() == 3 && add_ptr->inserted_index() == 2);
    stack.execute(std::make_unique<rd::mod_tools::DeletePlacementCmd>(2), doc);
    require(doc.placements.size() == 2);
    require(stack.undo(doc) && doc.placements.size() == 3);
    require(stack.undo(doc) && doc.placements.size() == 2);
    std::cout << "  [OK] EditableTrackDocument undo/redo & Seam-Lock vertex editing\n";
}

void test_mod_tools_regressions() {
    // 1. Coincident spline control points & fork tag 8 (never unpaired tag 7)
    {
        auto proj = rd::mod_tools::make_forked_circuit_template(0);
        // Insert a duplicate coincident node on mainline
        auto dup = proj.mainline[0];
        proj.mainline.insert(proj.mainline.begin() + 1, dup);
        rd::mod_tools::EditableTrackDocument doc;
        std::string err;
        require(rd::mod_tools::build_document_from_spline(proj, doc, nullptr, &err),
                "build_document_from_spline must handle coincident control points: " + err);
        bool saw_fork_tag8 = false;
        for (const auto& p : doc.placements) {
            require(p.archetype_id != 7, "spline shortcuts must emit tag 8, never unpaired tag 7");
            if (p.archetype_id == 8) saw_fork_tag8 = true;
        }
        require(saw_fork_tag8, "forked spline template must emit tag 8 shortcut placements");
    }

    // 2. build_srf_grid handles negative coordinates safely via i64 / floor_div
    {
        rd::formats::PlcFile plc{};
        plc.object_count = 1;
        plc.objects.push_back({0, 1, -25000, 0, -25000});
        std::vector<rd::u8> msh(8 + 3 * 12 + 44, 0);
        rd::BinaryWriter bw(msh);
        bw.write_u32_le(3);
        bw.write_u32_le(1);
        bw.write_i32_le(-500); bw.write_i32_le(0); bw.write_i32_le(-500);
        bw.write_i32_le(500);  bw.write_i32_le(0); bw.write_i32_le(-500);
        bw.write_i32_le(0);    bw.write_i32_le(0); bw.write_i32_le(500);
        bw.write_u32_le(17);
        bw.write_u32_le(0); bw.write_u32_le(1); bw.write_u32_le(2);
        rd::formats::SrfFile srf{};
        require(rd::mod_tools::build_srf_grid(plc, msh, srf));
    }

    // 3. compile_editable_track compacts unreferenced submeshes without mutating doc.submeshes
    {
        auto proj = rd::mod_tools::make_oval_template(0);
        rd::mod_tools::EditableTrackDocument doc;
        std::string err;
        require(rd::mod_tools::build_document_from_spline(proj, doc, nullptr, &err),
                "build_document_from_spline(oval) failed: " + err);
        rd::mod_tools::CompiledTrackBundle base_bundle;
        rd::mod_tools::TrackStats base_stats;
        require(rd::mod_tools::compile_editable_track(doc, base_bundle, base_stats, &err),
                "baseline compile_editable_track failed: " + err);

        rd::formats::MshSubmesh unused_sm{};
        unused_sm.vertices = {{0, 0, 0}, {100, 0, 0}, {100, 0, 100}};
        unused_sm.polygons.push_back({0x11u, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0});
        const std::size_t before_count = doc.submeshes.size();
        doc.submeshes.push_back(unused_sm); // unreferenced

        rd::mod_tools::CompiledTrackBundle bundle;
        rd::mod_tools::TrackStats cstats;
        require(rd::mod_tools::compile_editable_track(doc, bundle, cstats, &err),
                "compile_editable_track failed: " + err);
        require(doc.submeshes.size() == before_count + 1,
                "compile_editable_track must not mutate doc.submeshes");
        require(bundle.msh_bytes.size() == base_bundle.msh_bytes.size(),
                "compile_editable_track must compact unreferenced submeshes");
    }

    // 4. analyze_track flags invalid obstacle tags (151, 155) as WarningSeverity::error
    //    and checks .SRF object_index < road_pass0_count
    {
        rd::EngineContext ctx;
        ctx.world.track.index = 0;
        ctx.world.track.placements.objects.push_back({0, 151, 0, 0, 0});
        ctx.world.track.placements.objects.push_back({0, 155, 0, 0, 0});
        rd::formats::SrfTriangle bad_tri{};
        bad_tri.v_ptr = 42u * 5u; // object_index 5 >= road_pass0_count (0)
        ctx.world.track.surface.triangles.push_back(bad_tri);
        const auto st = rd::mod_tools::analyze_track(ctx);
        require(st.error_count() >= 3,
                "analyze_track must flag tags 151, 155, and OOB SRF object_index as errors");
    }

    // 5. load_track_overlay_document rejects mismatched manifest.id
    {
        const char* scratch = std::getenv("RACING_BUILD_SCRATCH");
        const auto base =
            (scratch && scratch[0]) ? std::filesystem::path(scratch) : std::filesystem::temp_directory_path();
        const auto dir = base / "rd_mod_tools_bad_id";
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
        std::filesystem::create_directories(dir);
        {
            std::ofstream f(dir / "track.json");
            f << R"({"schema_version":1,"id":"../evil","name":"Bad","base_track":0})";
        }
        rd::mod_tools::EditableTrackDocument doc;
        std::string err;
        require(!rd::mod_tools::load_track_overlay_document(dir, doc, nullptr, &err),
                "load_track_overlay_document must reject mismatched/unsafe manifest.id");
        std::filesystem::remove_all(dir, ec);
    }

    std::cout << "  [OK] Mod tools regressions (spline tag 8, srf i64, compaction, diagnostics, manifest)\n";
}

void test_retail_roundtrip_srf_diff_and_overlay_store() {
    std::error_code ec;
    if (!std::filesystem::is_directory("build/port-assets/data", ec)) {
        std::cout << "  [SKIP] build/port-assets/data not present for round-trip/SRF diff tests\n";
        return;
    }
    rd::headless::PosixCaseInsensitiveVfs retail_vfs("build/port-assets/data");
    const char* scratch = std::getenv("RACING_BUILD_SCRATCH");
    const std::filesystem::path tmp_root =
        (scratch && scratch[0]) ? (std::filesystem::path(scratch) / "rd_mod_tools_store_test")
                                : (std::filesystem::temp_directory_path() / "rd_mod_tools_store_test");
    std::filesystem::remove_all(tmp_root, ec);

    for (int track_idx : {0, 6}) {
        rd::mod_tools::EditableTrackDocument doc;
        std::string err;
        require(doc.load_from_vfs(retail_vfs, track_idx, &err), "load_from_vfs failed: " + err);

        rd::mod_tools::CompiledTrackBundle bundle;
        rd::mod_tools::TrackStats cstats;
        require(rd::mod_tools::compile_editable_track(doc, bundle, cstats, &err),
                "compile_editable_track failed: " + err);
        require(bundle.srf_build_ms < 50.0,
                "SRF rebuild too slow: " + std::to_string(bundle.srf_build_ms) + " ms");

        // Compare RaceWorldState::raycast() against retail .SRF across road sample points
        auto load_world = [&](rd::hal::IFileSystem& vfs, rd::EngineContext& ctx,
                              rd::Engine& engine) {
            static rd::headless::FixedStepClock clk;
            static rd::headless::HeadlessVideoOutput vid;
            static rd::headless::HeadlessInputSource inp;
            ctx.services.clock = &clk;
            ctx.services.video = &vid;
            ctx.services.input = &inp;
            ctx.services.vfs = &vfs;
            require(engine.init(), "init failed");
            ctx.intro.requested = false;
            for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
                clk.advance();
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
                clk.advance();
                require(engine.tick(), "race load failed");
            }
            require(ctx.game.in_race != 0, "did not enter race");
        };

        rd::EngineContext retail_ctx;
        rd::Engine retail_eng(retail_ctx);
        load_world(retail_vfs, retail_ctx, retail_eng);

        TestMemOverlayVfs ov_vfs(retail_vfs);
        const std::string base = "LEVELS/" + bundle.base_name + "/" + bundle.base_name;
        ov_vfs.set(base + ".PLC", bundle.plc_bytes);
        ov_vfs.set(base + ".MSH", bundle.msh_bytes);
        ov_vfs.set(base + ".SRF", bundle.srf_bytes);
        ov_vfs.set(base + ".TRI", bundle.tri_bytes);
        ov_vfs.set(base + ".POS", bundle.pos_bytes);

        rd::EngineContext built_ctx;
        rd::Engine built_eng(built_ctx);
        load_world(ov_vfs, built_ctx, built_eng);

        std::size_t sampled = 0, matched = 0;
        const auto& seq = retail_ctx.world.track.sequence;
        const auto& objs = retail_ctx.world.track.placements.objects;
        for (std::size_t s = 0; s < seq.size(); s += 2) {
            const auto pi = seq[s].forward.placement;
            if (pi < 0 || static_cast<std::size_t>(pi) >= objs.size()) continue;
            const auto& p = objs[static_cast<std::size_t>(pi)];
            const rd::i32 wx = p.pos_x + 25600;
            const rd::i32 wy = p.pos_y;
            const rd::i32 wz = p.pos_z + 25600;
            const bool ok_r = retail_ctx.world.raycast(retail_ctx.lisa, wx, wy, wz);
            const bool ok_b = built_ctx.world.raycast(built_ctx.lisa, wx, wy, wz);
            ++sampled;
            if (ok_r && ok_b &&
                retail_ctx.world.ray_result.material == built_ctx.world.ray_result.material) {
                ++matched;
            }
        }
        require(sampled > 20, "expected >20 sampled road points");
        const double parity = static_cast<double>(matched) / static_cast<double>(sampled);
        require(parity >= 0.995, "SRF raycast parity below 99.5%: " + std::to_string(parity));

        if (track_idx == 0) {
            // Test atomic save/list/load/delete and read-only retail export guard
            std::filesystem::path saved_dir;
            require(rd::mod_tools::save_track_overlay(tmp_root, doc.manifest, bundle, nullptr,
                                                      &saved_dir, &err),
                    "save_track_overlay failed: " + err);
            const auto list = rd::mod_tools::list_track_overlays(tmp_root);
            require(list.size() == 1 && list[0].manifest.base_track == 0);
            rd::mod_tools::EditableTrackDocument reloaded;
            require(rd::mod_tools::load_track_overlay_document(saved_dir, reloaded, nullptr, &err),
                    "load_track_overlay_document failed: " + err);
            require(reloaded.placements.size() == doc.placements.size());
            require(!rd::mod_tools::export_native_track("build/port-assets/data/LEVELS/CANADA",
                                                        "build/port-assets/data", bundle, &err),
                    "must refuse export into read-only retail data dir");
            require(rd::mod_tools::export_native_track(tmp_root / "exported",
                                                       "build/port-assets/data", bundle, &err),
                    "export_native_track outside retail failed: " + err);
            require(rd::mod_tools::delete_track_overlay(tmp_root, doc.manifest.id, &err));
            require(rd::mod_tools::list_track_overlays(tmp_root).empty());

            // Verify bulk removal of extra standard customizations preserves fixed & spline overlays
            rd::mod_tools::TrackOverlayManifest m_std = doc.manifest;
            m_std.id = "std_custom_0";
            m_std.source = "retail_override";
            rd::mod_tools::TrackOverlayManifest m_fix = doc.manifest;
            m_fix.id = "canada_fixed";
            m_fix.source = "standard_fixed";
            rd::mod_tools::TrackOverlayManifest m_spl = doc.manifest;
            m_spl.id = "spline_custom_0";
            m_spl.source = "spline_project";
            require(rd::mod_tools::save_track_overlay(tmp_root, m_std, bundle, nullptr, nullptr, &err));
            require(rd::mod_tools::save_track_overlay(tmp_root, m_fix, bundle, nullptr, nullptr, &err));
            require(rd::mod_tools::save_track_overlay(tmp_root, m_spl, bundle, nullptr, nullptr, &err));
            std::vector<std::string> removed_ids;
            require(rd::mod_tools::delete_track_overlays_by_source(
                        tmp_root, "retail_override", &removed_ids, &err) == 1u);
            require(removed_ids.size() == 1u && removed_ids[0] == "std_custom_0");
            const auto remaining = rd::mod_tools::list_track_overlays(tmp_root);
            require(remaining.size() == 2u,
                    "retail_override cleanup must preserve standard_fixed and spline_project");
            require(rd::mod_tools::delete_track_overlays_by_source(tmp_root, {}, &removed_ids, &err) == 2u);
            require(rd::mod_tools::list_track_overlays(tmp_root).empty());
        }

        built_eng.shutdown();
        retail_eng.shutdown();
        std::cout << "  [OK] Track " << track_idx << " (" << bundle.base_name
                  << ") round-trip + fast SRF (" << bundle.srf_build_ms << " ms, parity="
                  << matched << "/" << sampled << ")\n";
    }
    std::filesystem::remove_all(tmp_root, ec);
}

void test_spline_track_compiler_and_ai_race() {
    std::error_code ec;
    if (!std::filesystem::is_directory("build/port-assets/data", ec)) {
        std::cout << "  [SKIP] build/port-assets/data not present for spline race tests\n";
        return;
    }
    rd::headless::PosixCaseInsensitiveVfs retail_vfs("build/port-assets/data");

    const rd::mod_tools::SplineTrackProject templates[3] = {
        rd::mod_tools::make_oval_template(0),
        rd::mod_tools::make_figure8_overpass_template(0),
        rd::mod_tools::make_forked_circuit_template(0),
    };

    for (const auto& proj : templates) {
        // JSON round-trip
        const std::string json = rd::mod_tools::serialize_spline_project_json(proj);
        rd::mod_tools::SplineTrackProject parsed;
        std::string err;
        require(rd::mod_tools::deserialize_spline_project_json(json, parsed, &err),
                "spline JSON round-trip failed: " + err);
        require(parsed.mainline.size() == proj.mainline.size());

        rd::mod_tools::EditableTrackDocument doc;
        rd::mod_tools::CompiledTrackBundle bundle;
        rd::mod_tools::TrackStats st;
        require(rd::mod_tools::compile_spline_project(parsed, doc, bundle, st, nullptr, &err),
                "compile_spline_project failed for " + proj.id + ": " + err);
        require(st.error_count() == 0, "compiled spline track has errors: " + proj.id);

        TestMemOverlayVfs ov_vfs(retail_vfs);
        const std::string base = "LEVELS/" + bundle.base_name + "/" + bundle.base_name;
        ov_vfs.set(base + ".PLC", bundle.plc_bytes);
        ov_vfs.set(base + ".MSH", bundle.msh_bytes);
        ov_vfs.set(base + ".SRF", bundle.srf_bytes);
        ov_vfs.set(base + ".TRI", bundle.tri_bytes);
        ov_vfs.set(base + ".POS", bundle.pos_bytes);

        rd::headless::FixedStepClock clk;
        rd::headless::HeadlessVideoOutput vid;
        rd::headless::HeadlessInputSource inp;
        rd::EngineContext ctx;
        ctx.services.clock = &clk;
        ctx.services.video = &vid;
        ctx.services.input = &inp;
        ctx.services.vfs = &ov_vfs;

        rd::Engine eng(ctx);
        require(eng.init(), "spline engine.init failed");
        ctx.intro.requested = false;
        for (int i = 0; i < 20 && ctx.game.menu_state != 1; ++i) {
            clk.advance();
            require(eng.tick(), "spline menu tick failed");
        }
        ctx.menu.selections[23] = 0;
        ctx.menu.selections[18] = 1; // Single race with AI
        ctx.menu.selections[15] = 0;
        ctx.menu.values[10][0] = 0;
        ctx.menu.values[10][1] = 3;
        ctx.menu.pending_callback = 2;
        ctx.menu.transition_timers[1] = 28.8;
        for (int i = 0; i < 30 && !ctx.game.in_race; ++i) {
            clk.advance();
            require(eng.tick(), "spline race load failed: " + ctx.world.load_error);
        }
        require(ctx.game.in_race != 0, "spline track did not enter race: " + proj.id);

        for (int t = 0; t < 200; ++t) {
            clk.advance();
            require(eng.tick(), "spline race tick failed: " + ctx.world.load_error);
        }
        require(!ctx.world.track.sequence.empty() && !ctx.world.track.splines.empty(),
                "spline track missing road sequence or AI splines");
        eng.shutdown();
        std::cout << "  [OK] Spline template '" << proj.id << "' compiled & ran 200 ticks (steps="
                  << st.road_steps << " srf=" << bundle.srf_build_ms << " ms)\n";
    }
}

void test_geometry_auto_bridge_and_srf_hit() {
    using namespace rd::mod_tools;
    using rd::i32;
    EditableTrackDocument doc;
    doc.manifest.base_track = 0;
    doc.manifest.id = "bridge_test";
    doc.manifest.display_name = "Bridge Test";

    // Build two drivable road chunks separated by a 256-unit gap along Z:
    // Chunk 0: Z in [-512, -128], X in [-200, 200], Y = 0
    // Chunk 1: Z in [128, 512],   X in [-200, 200], Y = 0
    auto add_chunk = [&](i32 z0, i32 z1, i32 tag) {
        GeometryBrush rb{};
        rb.material = 0;
        rb.opcode = 0x11;
        rb.tex_page = 0;
        rb.uv_rect = {0.0f, 0.0f, 64.0f, 64.0f};
        std::vector<std::array<i32, 3>> pts = {
            {-200, 0, z0}, {200, 0, z0}, {200, 0, z1}, {-200, 0, z1},
        };
        std::vector<WorldTriangle> tris;
        require(build_plotted_triangles(pts, PlotMode::quads, rb, {0.0, 0.0, 1.0}, tris),
                "chunk quad build failed");
        rd::formats::MshSubmesh sub;
        std::array<i32, 3> origin{};
        create_standalone_submesh_from_world_triangles(tris, sub, origin);
        EditablePlacement p{};
        p.submesh_index = static_cast<i32>(doc.submeshes.size());
        p.archetype_id = tag;
        p.pos_x = origin[0];
        p.pos_y = origin[1];
        p.pos_z = origin[2];
        doc.submeshes.push_back(std::move(sub));
        doc.placements.push_back(p);
        doc.tri_chunks.push_back({});
    };
    add_chunk(-512, -128, 0);
    add_chunk(128, 512, 1);

    GeometryBrush road_brush{};
    road_brush.material = 0;
    road_brush.opcode = 0x11;
    road_brush.tex_page = 1;
    road_brush.uv_rect = {64.0f, 0.0f, 128.0f, 64.0f};
    GeometryBrush wall_brush = road_brush;
    wall_brush.material = 80;

    std::vector<WorldTriangle> bridge_tris;
    std::string err;
    require(build_auto_bridge_between_chunks(doc, 0, 1, road_brush, wall_brush, true, 128.0,
                                             bridge_tris, &err),
            "build_auto_bridge_between_chunks failed: " + err);
    // 2 road triangles + 4 wall triangles (2 per side wall) = 6 triangles.
    require(bridge_tris.size() == 6u, "expected 6 bridge triangles (2 road + 4 wall)");

    // Verify all drivable bridge triangles have upward outward winding (+Y) and 8.8 UVs.
    int drivable_count = 0;
    for (const auto& t : bridge_tris) {
        if ((t.header >> 16) < 40u) {
            ++drivable_count;
            const double e1x = t.v[1][0] - t.v[0][0];
            const double e1z = t.v[1][2] - t.v[0][2];
            const double e2x = t.v[2][0] - t.v[0][0];
            const double e2z = t.v[2][2] - t.v[0][2];
            const double ny = e1z * e2x - e1x * e2z;
            require(ny > 0.0, "bridge road triangle must have upward +Y winding");
            for (int k = 0; k < 3; ++k) {
                require(t.uv[k][0] >= 64 * 256 && t.uv[k][0] <= 128 * 256,
                        "bridge UV U out of 8.8 fixed-point subtile bounds");
                require(t.uv[k][1] >= 0 && t.uv[k][1] <= 64 * 256,
                        "bridge UV V out of 8.8 fixed-point subtile bounds");
            }
        }
    }
    require(drivable_count == 2, "expected 2 drivable bridge triangles");

    // Commit via AddGeometryPlacementCmd and test undo/redo.
    rd::formats::MshSubmesh bridge_sub;
    std::array<i32, 3> bridge_org{};
    create_standalone_submesh_from_world_triangles(bridge_tris, bridge_sub, bridge_org);
    EditablePlacement bp{};
    bp.archetype_id = 50; // Static World (drivable, safe for road chaining)
    bp.pos_x = bridge_org[0];
    bp.pos_y = bridge_org[1];
    bp.pos_z = bridge_org[2];

    EditorCommandStack stack;
    stack.execute(std::make_unique<AddGeometryPlacementCmd>(bp, bridge_sub), doc);
    require(doc.placements.size() == 3u && doc.submeshes.size() == 3u,
            "AddGeometryPlacementCmd redo should add placement + submesh");
    require(stack.undo(doc), "AddGeometryPlacementCmd undo failed");
    require(doc.placements.size() == 2u && doc.submeshes.size() == 2u,
            "AddGeometryPlacementCmd undo should remove placement + submesh");
    require(stack.redo(doc), "AddGeometryPlacementCmd re-redo failed");
    require(doc.placements.size() == 3u && doc.submeshes.size() == 3u,
            "AddGeometryPlacementCmd re-redo should restore placement + submesh");

    // Compile track & verify 0 seam gaps and .SRF coverage across the gap center (0, 0).
    CompiledTrackBundle bundle;
    TrackStats st;
    require(compile_editable_track(doc, bundle, st, &err),
            "compile_editable_track failed on bridged track: " + err);
    require(st.seam_gap_count == 0, "bridged track should have 0 seam gaps");

    rd::formats::SrfFile srf;
    require(rd::formats::load_srf_file(bundle.srf_bytes, srf), "load_srf_file failed");
    require(srf.triangle_count >= 6, "bridged .SRF should contain chunk + bridge triangles");
    // Center cell corresponds to shifted (25600, 25600) -> cell (50, 50) in stride-101 grid.
    const int cx = static_cast<int>(25600 / std::max(1, srf.cell_size_x));
    const int cz = static_cast<int>(25600 / std::max(1, srf.cell_size_z));
    const std::size_t cell_idx = static_cast<std::size_t>(cz * srf.grid_stride_x + cx);
    require(cell_idx < srf.cells.size(), "center cell index out of range");
    require(srf.cells[cell_idx].table1_count > 0 || srf.cells[cell_idx].table2_count > 0,
            "bridge center .SRF cell must have drivable triangles");
    std::cout << "  [OK] Auto-Bridge Gap + AddGeometryPlacementCmd + .SRF coverage\n";
}

void test_geometry_primitives_plot_and_mesh_ops() {
    using namespace rd::mod_tools;
    using rd::i32;
    GeometryBrush rb{};
    rb.material = 0;
    rb.opcode = 0x11;
    rb.tex_page = 0;
    rb.uv_rect = {0.0f, 0.0f, 64.0f, 64.0f};
    GeometryBrush wb = rb;
    wb.material = 80;

    std::vector<WorldTriangle> tris;
    PrimitiveParams pp{};
    pp.width = 256.0;
    pp.length = 512.0;
    pp.height = 128.0;
    pp.yaw_deg = 0.0;
    pp.side_walls = true;

    build_primitive_triangles(PrimitiveKind::road_quad, {0, 0, 0}, pp, rb, wb, tris);
    require(tris.size() == 6u, "road_quad with side walls should produce 6 triangles");

    build_primitive_triangles(PrimitiveKind::ramp, {0, 0, 0}, pp, rb, wb, tris);
    require(tris.size() == 10u, "ramp with side walls should produce 10 triangles");

    build_primitive_triangles(PrimitiveKind::box_wall, {0, 0, 0}, pp, rb, wb, tris);
    require(tris.size() == 10u, "box_wall (5 faces) should produce 10 triangles");

    // Plot modes: triangles, quads, quad_strip.
    std::vector<std::array<i32, 3>> strip_pts = {
        {0, 0, 0}, {100, 0, 0}, {0, 0, 100}, {100, 0, 100}, {0, 0, 200}, {100, 0, 200},
    };
    require(build_plotted_triangles(strip_pts, PlotMode::triangles, rb, {0, 0, 1}, tris) &&
                tris.size() == 2u,
            "triangles plot mode should emit 2 tris for 6 pts");
    require(build_plotted_triangles(strip_pts, PlotMode::quads, rb, {0, 0, 1}, tris) &&
                tris.size() == 2u,
            "quads plot mode should emit 2 tris for 6 pts (1 full quad)");
    require(build_plotted_triangles(strip_pts, PlotMode::quad_strip, rb, {0, 0, 1}, tris) &&
                tris.size() == 4u,
            "quad_strip plot mode should emit 4 tris for 6 pts (2 connected quads)");

    // Test append_world_triangles_to_submesh deduplication + flip + subdivide + delete + EditSubmeshCmd.
    EditableTrackDocument doc;
    EditablePlacement p{};
    p.submesh_index = 0;
    p.archetype_id = 50;
    rd::formats::MshSubmesh base;
    base = append_world_triangles_to_submesh(p, base, tris);
    require(base.vertices.size() == 6u && base.polygons.size() == 4u,
            "quad strip should deduplicate to 6 shared vertices and 4 polygons");
    doc.submeshes.push_back(base);
    doc.placements.push_back(p);
    doc.tri_chunks.push_back({});

    rd::formats::MshSubmesh flipped;
    require(flip_polygon_winding(base, 0, flipped), "flip_polygon_winding failed");
    require(flipped.polygons[0].vi1 == base.polygons[0].vi2 &&
                flipped.polygons[0].vi2 == base.polygons[0].vi1,
            "flip_polygon_winding must swap vi1 and vi2");

    rd::formats::MshSubmesh subdiv;
    require(subdivide_polygon(base, 0, subdiv), "subdivide_polygon failed");
    require(subdiv.polygons.size() == base.polygons.size() + 3u,
            "subdivide_polygon must turn 1 triangle into 4 (+3)");

    rd::formats::MshSubmesh deleted;
    require(delete_polygon_from_submesh(subdiv, 0, deleted), "delete_polygon_from_submesh failed");
    require(deleted.polygons.size() == subdiv.polygons.size() - 1u,
            "delete_polygon_from_submesh must remove 1 polygon");

    EditorCommandStack stack;
    stack.execute(std::make_unique<EditSubmeshCmd>(0, base, subdiv, "Subdivide"), doc);
    require(doc.submeshes[0].polygons.size() == 7u, "EditSubmeshCmd redo failed");
    require(stack.undo(doc), "EditSubmeshCmd undo failed");
    require(doc.submeshes[0].polygons.size() == 4u, "EditSubmeshCmd undo did not restore before");
    require(stack.redo(doc), "EditSubmeshCmd re-redo failed");
    require(doc.submeshes[0].polygons.size() == 7u, "EditSubmeshCmd re-redo failed");

    // Test find_nearest_mesh_vertex snapping.
    std::array<i32, 3> snapped{};
    require(find_nearest_mesh_vertex(doc, {95.0, 4.0, 102.0}, 48.0, -1, snapped),
            "find_nearest_mesh_vertex should snap within 48u");
    require(snapped == (std::array<i32, 3>{100, 0, 100}),
            "find_nearest_mesh_vertex snapped to wrong vertex");
    std::cout << "  [OK] Geometry primitives, click-to-plot, mesh ops & EditSubmeshCmd\n";
}

void test_geometry_face_copy_paste_and_quick_rect_snap() {
    using namespace rd::mod_tools;
    using rd::i32;
    using rd::u32;

    EditableTrackDocument doc;
    doc.manifest.base_track = 0;
    doc.manifest.id = "face_copy_snap_test";
    doc.manifest.display_name = "Face Copy & Snap Test";

    auto add_chunk = [&](i32 z0, i32 z1, i32 tag, u32 mat, u32 page) {
        GeometryBrush rb{};
        rb.material = mat;
        rb.opcode = 0x11;
        rb.tex_page = page;
        rb.uv_rect = {64.0f, 64.0f, 128.0f, 128.0f};
        std::vector<std::array<i32, 3>> pts = {
            {-200, 0, z0}, {200, 0, z0}, {200, 0, z1}, {-200, 0, z1},
        };
        std::vector<WorldTriangle> tris;
        require(build_plotted_triangles(pts, PlotMode::quads, rb, {0.0, 0.0, 1.0}, tris),
                "chunk quad build failed");
        rd::formats::MshSubmesh sub;
        std::array<i32, 3> origin{};
        create_standalone_submesh_from_world_triangles(tris, sub, origin);
        EditablePlacement p{};
        p.submesh_index = static_cast<i32>(doc.submeshes.size());
        p.archetype_id = tag;
        p.pos_x = origin[0];
        p.pos_y = origin[1];
        p.pos_z = origin[2];
        doc.submeshes.push_back(std::move(sub));
        doc.placements.push_back(p);
        doc.tri_chunks.push_back({});
    };
    add_chunk(-512, -128, 0, 0, 2);
    add_chunk(128, 512, 1, 2, 3);

    // 1. Multi-face extraction across placements (with duplicate filtering) & translation.
    std::vector<SelectedFace> sel = {
        {0, 0}, {0, 1}, {0, 0}, {1, 0}, // duplicate {0, 0} should be ignored
    };
    std::vector<WorldTriangle> copied;
    std::array<i32, 3> center{};
    require(extract_world_triangles_from_faces(doc, sel, copied, center),
            "extract_world_triangles_from_faces failed");
    require(copied.size() == 3u, "expected 3 unique copied faces");
    require((copied[0].header >> 16) == 0u && copied[0].page_offset == 2u * 65536u,
            "copied face 0 must preserve material & tex page");
    require((copied[2].header >> 16) == 2u && copied[2].page_offset == 3u * 65536u,
            "copied face 2 must preserve material & tex page");
    const auto shifted = translate_world_triangles(copied, {500, 10, -200});
    require(shifted.size() == 3u && shifted[0].v[0][0] == copied[0].v[0][0] + 500 &&
                shifted[0].v[0][1] == copied[0].v[0][1] + 10 &&
                shifted[0].v[0][2] == copied[0].v[0][2] - 200,
            "translate_world_triangles must shift all vertices by exact delta");

    // 2. Multi-polygon flip & delete.
    rd::formats::MshSubmesh flipped;
    const std::array<i32, 2> both_polys{0, 1};
    require(flip_polygons_winding(doc.submeshes[0], both_polys, flipped),
            "flip_polygons_winding failed");
    require(flipped.polygons[0].vi1 == doc.submeshes[0].polygons[0].vi2 &&
                flipped.polygons[1].vi1 == doc.submeshes[0].polygons[1].vi2,
            "flip_polygons_winding must flip all requested polygons");
    rd::formats::MshSubmesh deleted;
    const std::array<i32, 1> one_poly{0};
    require(delete_polygons_from_submesh(doc.submeshes[0], one_poly, deleted),
            "delete_polygons_from_submesh failed");
    require(deleted.polygons.size() == 1u && deleted.vertices.size() == 3u,
            "delete_polygons_from_submesh must compact orphaned vertex");

    // 3. Quick-drop rectangular face in the 256u gap + move its 4 corners to snap onto
    //    Chunk 0 & Chunk 1 corners -> verify 0 seam gaps & .SRF coverage!
    GeometryBrush rb{};
    rb.material = 0;
    rb.opcode = 0x11;
    rb.tex_page = 0;
    rb.uv_rect = {0.0f, 0.0f, 64.0f, 64.0f};
    PrimitiveParams pp{};
    pp.width = 200.0;
    pp.length = 160.0;
    pp.yaw_deg = 0.0;
    pp.side_walls = false;
    std::vector<WorldTriangle> qtris;
    build_primitive_triangles(PrimitiveKind::road_quad, {0, 0, 0}, pp, rb, rb, qtris);
    require(qtris.size() == 2u, "quick drop road_quad should have 2 triangles");

    rd::formats::MshSubmesh qsub;
    std::array<i32, 3> qorg{};
    create_standalone_submesh_from_world_triangles(qtris, qsub, qorg);
    require(qsub.vertices.size() == 4u, "quick drop road_quad should have 4 corner vertices");

    EditablePlacement qp{};
    qp.archetype_id = 50;
    qp.pos_x = qorg[0];
    qp.pos_y = qorg[1];
    qp.pos_z = qorg[2];

    EditorCommandStack stack;
    auto add_cmd = std::make_unique<AddGeometryPlacementCmd>(qp, qsub);
    const auto* raw_add = add_cmd.get();
    stack.execute(std::move(add_cmd), doc);
    const i32 quad_plc = raw_add->inserted_index();
    require(quad_plc == 2, "dropped quad placement index mismatch");

    // Move each of the 4 corners of the dropped quad to the exact corner of Chunk 0 / Chunk 1.
    std::vector<VertexEdit> snap_edits;
    const auto& cur_sm = doc.submeshes[static_cast<std::size_t>(doc.placements[quad_plc].submesh_index)];
    for (std::size_t vi = 0; vi < cur_sm.vertices.size(); ++vi) {
        const auto& v = cur_sm.vertices[vi];
        const i32 wx = doc.placements[quad_plc].pos_x + v.x;
        const i32 wz = doc.placements[quad_plc].pos_z + v.z;
        const i32 target_x = (wx < 0) ? -200 : 200;
        const i32 target_z = (wz < 0) ? -128 : 128;
        const rd::formats::MshVertex snapped_v{
            target_x - doc.placements[quad_plc].pos_x,
            doc.placements[quad_plc].pos_y - 0,
            target_z - doc.placements[quad_plc].pos_z,
        };
        snap_edits.push_back({quad_plc, static_cast<i32>(vi), v, snapped_v});
    }
    stack.execute(std::make_unique<MoveVerticesCmd>(std::move(snap_edits)), doc);

    CompiledTrackBundle bundle;
    TrackStats st;
    std::string err;
    require(compile_editable_track(doc, bundle, st, &err),
            "compile_editable_track failed on snapped rect: " + err);
    require(st.seam_gap_count == 0, "snapped rectangular face must produce 0 seam gaps");
    std::cout << "  [OK] Face copy/paste, multi-face edit & quick rect vertex snap (0 seam gaps)\n";
}

void test_geometry_face_group_move_and_seam_lock() {
    using namespace rd::mod_tools;
    using rd::i32;

    EditableTrackDocument doc;
    doc.manifest.base_track = 0;
    doc.manifest.id = "face_group_move_test";
    doc.manifest.display_name = "Face Group Move Test";

    // Two adjacent drivable chunks sharing edge at Z = 0:
    // Chunk 0: Z in [-256, 0], X in [-200, 200] (2 triangles, 4 shared vertices)
    // Chunk 1: Z in [0, 256],  X in [-200, 200] (2 triangles, 4 shared vertices)
    auto add_chunk = [&](i32 z0, i32 z1, i32 tag) {
        GeometryBrush rb{};
        rb.material = 0;
        rb.opcode = 0x11;
        rb.tex_page = 0;
        rb.uv_rect = {0.0f, 0.0f, 64.0f, 64.0f};
        std::vector<std::array<i32, 3>> pts = {
            {-200, 0, z0}, {200, 0, z0}, {200, 0, z1}, {-200, 0, z1},
        };
        std::vector<WorldTriangle> tris;
        require(build_plotted_triangles(pts, PlotMode::quads, rb, {0.0, 0.0, 1.0}, tris),
                "chunk quad build failed");
        rd::formats::MshSubmesh sub;
        std::array<i32, 3> origin{};
        create_standalone_submesh_from_world_triangles(tris, sub, origin);
        EditablePlacement p{};
        p.submesh_index = static_cast<i32>(doc.submeshes.size());
        p.archetype_id = tag;
        p.pos_x = origin[0];
        p.pos_y = origin[1];
        p.pos_z = origin[2];
        doc.submeshes.push_back(std::move(sub));
        doc.placements.push_back(p);
        doc.tri_chunks.push_back({});
    };
    add_chunk(-256, 0, 0);
    add_chunk(0, 256, 1);

    // Select both triangles of Chunk 0 (2 faces sharing 2 diagonal vertices -> 4 unique vertices).
    const std::vector<SelectedFace> faces = {{0, 0}, {0, 1}};
    std::vector<SelectedVertexRef> uverts;
    std::array<i32, 3> center{};
    require(collect_unique_vertices_from_faces(doc, faces, uverts, center),
            "collect_unique_vertices_from_faces failed");
    require(uverts.size() == 4u, "2 connected triangles must deduplicate to 4 unique vertices");
    require(center == (std::array<i32, 3>{0, 0, -128}), "face group center mismatch");

    // 1. Move face group WITHOUT Seam-Lock: exactly 4 edits, shared vertices shifted ONCE.
    auto edits_no_sl = build_face_group_vertex_edits(doc, faces, 64, 32, -16, false);
    require(edits_no_sl.size() == 4u, "expected exactly 4 deduplicated VertexEdits");
    EditorCommandStack stack;
    const auto orig_v0 = doc.submeshes[0].vertices[0];
    stack.execute(std::make_unique<MoveVerticesCmd>(edits_no_sl), doc);
    require(doc.submeshes[0].vertices[0].x == orig_v0.x + 64 &&
                doc.submeshes[0].vertices[0].y == orig_v0.y - 32 &&
                doc.submeshes[0].vertices[0].z == orig_v0.z - 16,
            "face group MoveVerticesCmd did not apply exact (dx, -dy_up, dz)");
    require(stack.undo(doc), "face group undo failed");
    require(doc.submeshes[0].vertices[0].x == orig_v0.x &&
                doc.submeshes[0].vertices[0].y == orig_v0.y &&
                doc.submeshes[0].vertices[0].z == orig_v0.z,
            "face group undo did not restore original vertex");

    // 2. Move face group WITH Seam-Lock: pulls co-located Z=0 vertices on Chunk 1 (4 + 2 = 6 edits)
    //    and preserves 0 seam gaps!
    auto edits_sl = build_face_group_vertex_edits(doc, faces, 0, 48, 0, true);
    require(edits_sl.size() == 6u, "Seam-Lock face group move must include 2 co-located Chunk 1 verts");
    stack.execute(std::make_unique<MoveVerticesCmd>(edits_sl), doc);
    CompiledTrackBundle bundle;
    TrackStats st;
    std::string err;
    require(compile_editable_track(doc, bundle, st, &err),
            "compile_editable_track failed after Seam-Lock face group move: " + err);
    require(st.seam_gap_count == 0, "Seam-Lock face group move must maintain 0 seam gaps");
    std::cout << "  [OK] Face group 3D move, deduplication & Seam-Lock (0 seam gaps)\n";
}

void test_geometry_rotate_and_scale_transforms() {
    using namespace rd::mod_tools;
    using rd::i32;
    constexpr double kHalfPi = 1.57079632679489661923;

    // 1. Right-handed +90 deg point rotation around X, Y, Z through pivot (10, 20, 30)
    const std::array<double, 3> piv{10.0, 20.0, 30.0};
    // Around X: u=(0,1,0) -> v=(0,0,1), so (10, 120, 30) -> (10, 20, 130)
    require(rotate_point_around_axis({10, 120, 30}, piv, 0, kHalfPi) ==
                (std::array<i32, 3>{10, 20, 130}),
            "rotate +90 around X mismatch");
    // Around Y: u=(0,0,1) -> v=(1,0,0), so (10, 20, 130) -> (110, 20, 30)
    require(rotate_point_around_axis({10, 20, 130}, piv, 1, kHalfPi) ==
                (std::array<i32, 3>{110, 20, 30}),
            "rotate +90 around Y mismatch");
    // Around Z: u=(1,0,0) -> v=(0,1,0), so (110, 20, 30) -> (10, 120, 30)
    require(rotate_point_around_axis({110, 20, 30}, piv, 2, kHalfPi) ==
                (std::array<i32, 3>{10, 120, 30}),
            "rotate +90 around Z mismatch");

    // 2. Non-uniform scale + [0.05, 20.0] safety clamp
    require(scale_point_around_pivot({110, 70, 50}, piv, {2.0, 0.5, 3.0}) ==
                (std::array<i32, 3>{210, 45, 90}),
            "non-uniform scale mismatch");
    require(scale_point_around_pivot({110, 20, 30}, piv, {-5.0, 1.0, 1.0}) ==
                (std::array<i32, 3>{15, 20, 30}),
            "scale lower clamp 0.05 mismatch");

    // 3. Shared-submesh safety on placement Rotate/Scale via EditSubmeshCmd
    EditableTrackDocument doc;
    rd::formats::MshSubmesh shared_sm;
    shared_sm.vertices = {{0, 0, 0}, {100, 0, 0}, {0, 0, 100}};
    rd::formats::MshPolygon poly{};
    poly.header = 0x11u;
    poly.vi0 = 0;
    poly.vi1 = 1;
    poly.vi2 = 2;
    shared_sm.polygons.push_back(poly);
    doc.submeshes.push_back(shared_sm);

    EditablePlacement p0{};
    p0.submesh_index = 0;
    p0.archetype_id = 200;
    EditablePlacement p1 = p0;
    p1.pos_x = 1000;
    doc.placements.push_back(p0);
    doc.placements.push_back(p1);
    doc.tri_chunks.resize(2);

    const auto after_rot = transform_submesh_around_pivot(
        p0, shared_sm, {0.0, 0.0, 0.0}, 1, kHalfPi, {1.0, 1.0, 1.0});
    EditorCommandStack stack;
    stack.execute(
        std::make_unique<EditSubmeshCmd>(0, shared_sm, after_rot, "Rotate Placement"), doc);
    // Placement 0 should now own a unique rotated submesh; placement 1's shared submesh untouched!
    require(doc.placements[0].submesh_index != doc.placements[1].submesh_index,
            "EditSubmeshCmd must split shared submesh before rotating placement 0");
    const auto& sm0 = doc.submeshes[static_cast<std::size_t>(doc.placements[0].submesh_index)];
    const auto& sm1 = doc.submeshes[static_cast<std::size_t>(doc.placements[1].submesh_index)];
    require(sm0.vertices[2].x == 100 && sm0.vertices[2].z == 0,
            "placement 0 rotated vertex mismatch");
    require(sm1.vertices[2].x == 0 && sm1.vertices[2].z == 100,
            "placement 1 shared submesh must remain untouched");
    require(stack.undo(doc), "Rotate Placement undo failed");
    require(doc.submeshes[static_cast<std::size_t>(doc.placements[0].submesh_index)]
                    .vertices[2]
                    .z == 100,
            "Rotate Placement undo did not restore original vertex");

    // 4. Face-group scale transform with deduplicated VertexEdits
    const std::vector<SelectedFace> faces = {{0, 0}};
    auto edits = build_face_group_transform_edits(
        doc, faces, {0.0, 0.0, 0.0}, -1, 0.0, {2.0, 1.0, 2.0}, false);
    // Vertex 0 is at pivot (0,0,0) so unchanged; vertices 1 and 2 scale to 200.
    require(edits.size() == 2u, "expected 2 non-pivot scaled VertexEdits");
    stack.execute(std::make_unique<MoveVerticesCmd>(edits), doc);
    const auto& sm0_scaled =
        doc.submeshes[static_cast<std::size_t>(doc.placements[0].submesh_index)];
    require(sm0_scaled.vertices[1].x == 200 && sm0_scaled.vertices[2].z == 200,
            "face-group scale edits mismatch");
    std::cout << "  [OK] Rotate & Scale gizmo transforms (placement + face group + shared-submesh isolation)\n";
}

} // namespace

int main() {
    try {
        test_free_fly_camera();
        test_synthetic_track_diagnostics();
        test_retail_tracks_diagnostics();
        test_editable_commands_and_seam_lock();
        test_mod_tools_regressions();
        test_retail_roundtrip_srf_diff_and_overlay_store();
        test_spline_track_compiler_and_ai_race();
        test_geometry_auto_bridge_and_srf_hit();
        test_geometry_primitives_plot_and_mesh_ops();
        test_geometry_face_copy_paste_and_quick_rect_snap();
        test_geometry_face_group_move_and_seam_lock();
        test_geometry_rotate_and_scale_transforms();
        std::cout << "rd_mod_tools_tests: ALL PASSED\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "rd_mod_tools_tests FAILED: " << e.what() << '\n';
        return 1;
    }
}
