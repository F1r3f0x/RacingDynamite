#ifndef RD_CORE_CONTEXT_HPP
#define RD_CORE_CONTEXT_HPP

#include <array>
#include <rd/core/math/x87_trig.h>
#include <rd/core/gfx/race_notices.h>
#include <rd/core/race/contact.h>
#include <rd/core/race/spline_stats.h>
#include <rd/core/audio/mixer.hpp>
#include <rd/core/audio/sample_banks.hpp>
#include <rd/core/formats/cdp_video.hpp>
#include <rd/core/formats/fonts.hpp>
#include <rd/core/formats/persistence_formats.hpp>
#include <rd/core/formats/track_formats.hpp>
#include <rd/core/foundation/memory_pool.hpp>
#include <rd/core/gfx/color.hpp>
#include <rd/core/gfx/bitmap_hud.h>
#include <rd/core/gfx/pursue_hud.h>
#include <rd/core/gfx/hud_motion.h>
#include <rd/core/gfx/hud_layout.h>
#include <rd/core/gfx/finish_hud.h>
#include <rd/core/gfx/menu_preview.h>
#include <rd/core/gfx/menu_widgets.h>
#include <rd/core/gfx/font_system.hpp>
#include <rd/core/gfx/lisa/lisa_grid.hpp>
#include <rd/core/gfx/menu_backdrop.hpp>
#include <rd/core/gfx/renderer_2d.hpp>
#include <rd/core/gfx/sprite_atlas.hpp>
#include <rd/core/gfx/surface_system.hpp>
#include <rd/core/hal/audio.hpp>
#include <rd/core/hal/clock.hpp>
#include <rd/core/hal/input.hpp>
#include <rd/core/input/input.hpp>
#include <rd/core/hal/network.hpp>
#include <rd/core/input/menu_session.h>
#include <rd/core/hal/vfs.hpp>
#include <rd/core/hal/video.hpp>
#include <rd/core/types.hpp>
#include <string>
#include <string_view>
#include <vector>

struct SceneryParticle;

namespace rd {

// Naturally aligned runtime structs (NO #pragma pack(1) — avoids UBSan & ARM alignment traps).
struct RacerState {
    RdCaptureCar capture_car() const;
    void damp_body();
    void ease_body_angles();
    f64 previous_dx = 0, previous_dz = 0;
    f64 lateral_lean = 0, longitudinal_lean = 0;
    f64 body_pitch = 0, body_roll = 0; // tenths of a degree
    u8 shift_latch = 0;
    i32 shift_counter = 0;
    f64 grip = 0.4, wheel_angle = 0;
    f64 rear_slip_angle = 0, rank_boost = 0, last_boost = 0;
    i32 finish_position = 0, skid_ticks = 0, torque_bonus = 0, low_torque_ticks = 0;
    bool high_throttle = false, skidding = false;
    f64 pos_x = 0.0;
    f64 pos_y = 0.0;
    f64 pos_z = 0.0;
    f64 vel_x = 0.0;
    f64 vel_y = 0.0;
    f64 vel_z = 0.0;
    f64 yaw = 0.0;
    f64 pitch = 0.0;
    f64 roll = 0.0;
    f64 speed_metric = 0.0;
    f64 ground_y = 0.0;
    f64 rpm = 0.0;
    f64 race_time_snapshot = 0.0;
    f64 lap_start = 0, lap_elapsed = 0, lap_best = 0;
    std::array<f64, 3> splits{};
    i32 start_signal = 0, road_mode = 0;
    int crushed_ticks = 0;
    int spin_ticks = 0;
    bool bounce_sound = false, wreck_sound = false, return_sound = false;
    int offroad_ticks = 0, recoveries = 0;
    std::array<double, 4> wreck_origin{};
    bool follow_finished = false, wrecked = false, rolling = false, submerged = false;
    bool in_wreck() const { return wrecked || rolling || submerged; }
    bool splash_sound = false;
    f64 turbo_charge = 0.0;
    f64 motion_heading = 0;
    i32 airborne = 0;
    i32 landing_impact = 0, dirt_contact = 0;
    i32 water_spray_ticks = 0;
    std::array<i32, 4> water_spray_surfaces{};
    bool reset_to_road = false;
    i32 gear = 0;
    i32 chassis_material = 0;
    i32 road_section_index = 0;
    bool eliminated = false;
    f64 elimination_frame = 0;
    i32 completed_laps = 0;
    i32 current_standing_rank = 0;
    i32 has_quit_or_finished = 0;
    i32 turbo_active = 0, previous_action = 0;
    i32 turbo_pending = 0, turbo_cooldown = 0;
    u32 turbo_counter = 0, turbo_voice = 0, siren_voice = 0;
    bool rear_view = false;
    f64 needle_angle = 0;
    std::array<gfx::LisaVertex,3> update_needle(i32 right, int bottom = 200, int layout = 0);
    static std::string clock_text(f64 seconds);
    static std::string speed_text(f64 speed);
    f64 gear_frame = 0;
    i32 turbo_flash = 0, turbo_icon = 0, start_panel = -1;
    void update_panels(f64 delta, f64 countdown, f64 elapsed, i32 paused = 0, i32 network = 2);
    i32 wrong_way_timer = 0, sign_flash = 0, sign_tile = -1;
    i32 tracking_gate = 0, lap_gate = 0;
    i32 last_wheel_section = 0, previous_section = 0, section_ticks = 0;
};

using WallSegment = RaceCollisionMathSegment;
struct SkidTrail {
    bool active = false;
    i32 x = 0, y = 0, z = 0;
    std::array<i32, 4> edge_x{}, edge_z{};
};

struct RacerPhysics {
    std::array<SkidTrail, 2> trails{};
    f64 front_slip_angle = 0;
    bool collect_edges(const gfx::LisaSystem& lisa, i32 track, i32 x, i32 y, i32 z);
    RaceCollisionMathState collision_body() const;
    bool collide_walls();
    bool raised_terrain = false, check_wall = false, half_footprint = false;
    f64 footprint_scale = 1;
    std::vector<WallSegment> edges;
    f64 edge_x = -1000, edge_z = -1000;
    u32 wall_contacts = 0;
    f64 last_wall_impact = 0;
    bool collide_with(RacerPhysics& other);
    u32 pair_contacts = 0;
    f64 last_impact = 0;
    void integrate(bool airborne, f64 gravity_scale);
    f64 inertia = 8000, restitution = 0.6;
    f64 traction_coefficient = 4.2, resistance_coefficient = 4.2;
    std::array<f64, 2> rear_delta{}, front_delta{}, midpoint_velocity{};
    void publish_motion(RacerState& racer, int index, int mode, int kind, int front, int rear);
    void snapshot_midpoint();
    f32 obstacle_impact = 0;
    f64 yaw_rate = 0, lateral_velocity = 0, pitch = 0, roll = 0;
    f64 engine_force = 0, traction_force = 0, resistance_force = 0;
    bool drift_mode = false, traction_limited = false;
    f64 mass = 0, front_length = 0, rear_length = 0;
    std::array<f64, 2> rear_point{}, front_point{};
    std::array<f64, 4> bounds{};
    f64 angle = 0.0;
    f64 pos_x = 0.0;
    f64 pos_z = 0.0;
    f64 velocity_x = 0.0;
    f64 velocity_z = 0.0;
    f64 speed = 0.0;
    f64 smoothed_steering = 0.0;
    f64 impact = 0.0;
    f64 contact_x = 0.0;
    f64 contact_z = 0.0;
};

struct ChaseCameraConfig {
    f64 pitch_base = 420, height_offset = 0;
    void set_view(gfx::LisaCamera& camera, bool rear, bool secondary = false) const;
    f64 cam_height = 0.0;
    f64 camera_yaw = 0.0;
    f64 camera_pitch = 0.0;
    f64 chase_cam_dist_factor = 0.0;
    f64 yaw_lag_angle = 0.0;
    f64 pitch_lag_angle = 0.0;
    f64 target_pos[3] = {0.0, 0.0, 0.0};
    f64 cam_pos[3] = {0.0, 0.0, 0.0};
    f64 camera_yaw_desired = 0.0;
    f64 elevation_smooth_offset = 450.0;
    f64 reverse_yaw = 0, reverse_desired = 0, target_pitch = 0, terrain_offset = 0;
    f64 converted_yaw = 0, converted_reverse = 0, roll_offset = 0;
    std::array<f64, 3> reverse_pos{};
    i32 region = 0;
    i32 chase_target_height = 400;
    i32 chase_camera_distance = 0;
    i32 viewport_w = 0;
    i32 viewport_h = 0;
    i32 camera_fov_preset = 0;
};

struct DriverControls {
    i32 throttle = 0, brake = 0, steering = 0, action = 0;
};

struct RacerAiStats : RdSplineStats {
    RacerAiStats() : RdSplineStats{} {}
    DriverControls controls;
    u32 decision_step = 0;
    i32 rank_adjustment = 0;
    i32 sight_lookahead = 0;
};

struct GamePlayerDescriptor {
    i32 car_model_id = 0;
    i32 controller_kind = 0;
    i32 input_device = 0;
    i32 gearbox_or_status = 0;
    i32 auto_accelerate = 0;
    std::array<u8, 8> key_bindings{};
    std::array<i32, 4> viewport_bounds{};
    std::array<char, 16> driver_name{};
};

struct PlatformState {
    i32 native_stage = 0;
    i32 native_initialized = 0;
    i32 init_guard = 0;
    i32 shutdown_guard = 0;
    u32 last_frame_time_ms = 0;
    i32 timer_frame_rate_estimate = 0;
    f64 timer_frame_delta_accumulator = 0.0;
    i32 race_paused = 0;
};

struct GameCoreState {
    i32 main_state = 0;
    i32 menu_state = 0;
    i32 menu_selected = 0;
    i32 race_load_stage = 0;
    i32 championship_credits = 0;
    i32 in_race = 0;
    i32 is_attract_demo_mode = 0;
    i32 num_racers = 0;
    i32 state_flag = 0;
};

struct MenuState {
    // Replaces Menu_ProcessControls VC4.2 stack-frame alias at EBP - 0x100 (menu.c:5497-5504).
    i32 numeric_cache = 0;
    // Indices into the first language's page array, including the shared root.
    i32 active_page = 24;
    double idle_time = 0;
    double opening_timer = 0;
    bool returning_from_race = false;
    void reset_navigation();
    i32 selected_item = 0;
    i32 depth = 0;
    i32 callback = 0;
    i32 pending_callback = 0;
    std::array<u8, 7> ghost_reset_order{};
    std::array<f64, 2> transition_timers{};
    std::array<i32, 11> car_map{};
    i32 available_cars = 0;
    RdMenuMotion motion{};
    i32 preview_slot = 0;
    i32 preview_timer() const { return active_page == 15 ? motion.track : motion.car; }
    void advance_preview(double delta);
    i32 cd_track_limit = 7;
    bool pending_track_right = false;
    bool exit_requested = false;
    bool championship_enabled = true;
    u32 locked_graphics_mask = 0;
    std::array<u32, 25> locked_rows_mask{};
    u32 locked_rows(i32 page) const noexcept {
        const u32 mask = (page >= 0 && page < i32(locked_rows_mask.size()))
                             ? locked_rows_mask[std::size_t(page)]
                             : 0u;
        return page == 10 ? (mask | locked_graphics_mask) : mask;
    }
    std::array<i32, 16> page_history{24}, selection_history{};
    RdPreviewSnapshot preview_state{};
    RdPreviewSteps preview_steps{};
    RdMenuNotices notices{};
    RdMenuSession session{};
    i32 previous_page = 24, previous_selection = 0;
    std::array<i32, 25> selections{};
    std::array<std::array<i32, 8>, 25> values{};

    using SettingsImage = std::array<u8, formats::kBtzFileSize>;
    MenuState();
    i32 course_count() const;
    bool editing_name = false;
    std::array<char, 15> draft_name{};
    bool binding_key = false;
    i32 control_delay = 0;
    struct MenuSound {
        u8 slot;
        i32 volume;
        MenuSound(u8 sample, i32 gain = 50000) : slot(sample), volume(gain) {}
    };
    std::vector<MenuSound> sound_events;
    std::array<u32, 7> codes{};
    const formats::BtzSettings& saved_settings() const { return settings_; }
    bool load_settings(std::span<const u8> bytes);
    void sync_unlocks(const formats::BtzSettings& source);
    bool sync_race_settings(struct RaceWorldState& world);
    void sync_records(const formats::BtzSettings& source) { settings_.track_records = source.track_records; }
    SettingsImage export_settings() const;
    void prepare_names();
    formats::BtzSettings apply_settings();
    void tick_ready(hal::INetworkTransport& network);
    void tick_lobby(hal::INetworkTransport& network, bool closing = false);
    void process_controls(input::InputState& input, double delta = 0,
                          hal::INetworkTransport* network = nullptr, double* intro = nullptr);

private:
    formats::BtzSettings settings_{};
    i32 difficulty_limit_ = 0;
    bool reset_back_ = false;
    bool lobby_initialized_ = false;
    void save_preview();
    void poll_controls(input::InputState& input, hal::INetworkTransport* network, double* intro,
                       const std::array<u8, 256>& actions);
    void read_defaults(const SettingsImage& image);
    void configure_cars();
    void poll_codes(input::InputState& input);
    formats::BtzSettings snapshot() const;
    void transition(bool forward);
    void apply_action(i32 action, hal::INetworkTransport* network);
};

struct SurfaceState {
    i32 active = 0;
    i32 locked = 0;
    i32 pitch_bytes = 0;
    i32 width = 640;
    i32 height = 480;
    i32 bit_depth = 8;
    i32 storage_kind = 0;
    std::vector<u8> pixels;
    hal::Palette256 palette{};

    void resize(u32 w, u32 h) {
        width = static_cast<i32>(w);
        height = static_cast<i32>(h);
        pitch_bytes = 0;
        pixels.assign(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), 0);
        active = 1;
    }
};

struct CdState {
    static constexpr std::size_t kMaxSlots = 150;
    i32 media_present = 0;
    i32 disc_changed = 0;
    i32 last_length_raw = 0;
    i32 current_frame = 0;
    i32 current_track = 0;
    i32 elapsed_frames = 0;
    hal::CdMsf position{}, elapsed{};
    i32 is_playing = 0;
    i32 track_count = 0;
    i32 race_track = 0, last_check = 0;
    u32 paused_ms = 0;
    std::array<i32, kMaxSlots> track_start_frames{};
    std::array<i32, kMaxSlots> track_lengths{};
};

struct RoadLink {
    i32 placement = -1;
    f64 angle = -1;
};

struct RoadStep {
    RoadLink forward, alternate;
};

struct RoadLookup {
    i32 step = 10000; // Negative indices refer to the alternate rail.
    f64 angle = 0;
};

struct SplineNode {
    enum class Kind { missing, marker, road } kind = Kind::missing;
    u8 tag = 0;
    i8 split = 0;
    std::array<i32, 2> centroid{};
    std::array<i32, 3> start{}, end{};
    std::array<i32, 4> inset{};
    std::array<f32, 8> heading{};
};

struct TrackData {
    std::vector<std::array<SplineNode, 2>> splines;
    bool build_splines();
    const SplineNode* find_spline(i32 section, int rail, int direction,
                                  std::array<i16, 3>* location = nullptr) const;
    i32 road_candidates = 0;
    std::vector<RoadStep> sequence;
    std::vector<RoadLookup> lookup;
    bool build_road_sequence();
    i32 index = -1;
    std::string_view name;
    formats::PlcFile placements;
    std::vector<formats::PlcSegmentAttrs> attributes;
    std::vector<u8> meshes;
    formats::TriFile road;
    formats::SrfFile surface;
    formats::PosFile animations;
};

struct WheelModel {
    i32 offset_x = 0, offset_z = 0, tread_half_width = 0;
    formats::MshSubmesh mesh;
};

struct VehicleModel {
    formats::MshSubmesh body;
    std::array<WheelModel, 4> wheels{};
    std::array<std::array<i16, 200>, 3> torque{};
    std::array<i32, 4> bounds{}; // min X, max X, min Z, max Z
};

struct SceneSource {
    i32 placement = 0, kind = 0, timer = 0, phase = 0;
};

struct Checkpoint {
    i32 placement = 0, kind = 0;
    f32 mass = 0, inertia = 0;
    i32 timer = 0, ticks = 0;
    std::array<f64, 3> position{}, velocity{}, angle{}, spin{};
    std::array<f64, 2> impulse_velocity{};
    f64 angular_velocity = 0;
    f32 impact = 0;
    bool active = false;
};

struct VehicleObjects {
    std::array<std::size_t, 4> wheel_streams{};
    std::size_t body_stream = 0, shadow_stream = 0;
    bool crushed = false;
    std::size_t projection_stream = 0;
    gfx::LisaObjectDescriptor body, shadow, projection, name;
    std::array<gfx::LisaObjectDescriptor, 4> wheels{};
};

struct RaceWeather {
    struct View {
        int x = 0, y = 0, volume = 0;
        double phase = 0;
        bool thunder = false, lightning = false;
    };
    std::array<View, 2> views{};
    bool lightning_active = false;
    void restore_resolution_palette(hal::Palette256& palette, bool split) const;
    hal::Palette256 clear_palette{};
    int tick = 0;
    void advance(std::span<const RacerState> local, double elapsed, double finish, u32& seed,
                 hal::Palette256& palette, int projection_x, int projection_y, struct RaceWorldState* world = nullptr);
    i32 type = 0;
    std::array<i32, 2> sound_samples{-1, -1};
    std::array<bool, 2> active{};
    std::array<std::vector<u8>, 2> meshes;
    std::vector<gfx::LisaObjectDescriptor> objects;
    void update_bounds(i32 track, i32 view, i32 split, i32 section);
};

struct RaceParticle {
    // Windows particle tags index the original admission priority table.
    enum class Kind { smoke = 1, point, wreck, flare, debris, lightning, water, dirt, splash, tumble, orbit };
    static RaceParticle from_point(const SceneryParticle& packet);
    std::size_t racer = 0;
    Kind kind = Kind::smoke;
    std::array<i32, 3> rotation{}, spin{}; // Fixed point for dirt, descriptor angles for smoke.
    std::array<i32, 3> vertex{};
    std::array<i32, 3> position{}, velocity{}; // 10 fractional bits
    i32 drag = 1024, gravity = 0, texture = 4;
    i32 material = 0, splash_face = 0;
    bool fiery_trail = false;
    i32 frame = 0, frame_step = 0, size = 0, growth = 0;
    int first_frame = 0, age = 0, lifetime = 0;
};

struct RaceScene {
    struct TextureGroup {
        // One zero-terminated list of mesh byte offsets per layer.
        std::vector<u32> coords, layers, items;
        u32 previous = 0, current = 1;
    };
    std::vector<TextureGroup> texture_groups;
    f32 texture_ticks = 0;
    bool bind_texture_groups(const TrackData& track);
    void tick_textures(TrackData& track);
    std::array<RaceParticle, 200> particle_pool{};
    RaceWeather weather;
    RdRaceProjection projection = rd_race_projection(320, 200);
    std::vector<u8> flare_mesh;
    void set_projection(int width, int height);
    void update_attachment_size(std::size_t racer);
    std::vector<gfx::LisaObjectDescriptor> skids, scenery_particles;
    std::size_t skid_cursor = 0;
    std::vector<u8> skid_geometry, particle_geometry;
    std::vector<gfx::LisaObjectDescriptor> placements, flares, arrows;
    std::vector<VehicleObjects> vehicles;
    std::vector<Checkpoint> checkpoints;
    std::vector<SceneSource> doppler, environment, particles;
    // Lisa bindings borrow these buffers and the recentered track meshes.
    std::vector<std::vector<u8>> streams;
    u32 object_count = 0;
};

struct RaceReplay {
    formats::GstGhost ghost;
    // A live rival advances on capture steps, independently of the standalone viewer.
    formats::GstGhost opponent;
    std::array<gfx::LisaObjectDescriptor,5> parts{};
    std::array<std::vector<u8>,5> meshes;
    bool setup_opponent(gfx::LisaSystem& lisa, const VehicleModel& model);
    bool advance_opponent(gfx::LisaSystem& lisa, double elapsed, bool limit);
    const formats::GstCaptureRecord* opponent_pose() const;
    std::vector<formats::GstCaptureRecord> captured;
    void capture(const RacerState& racer, i32 sections, double elapsed, bool limit);
    std::size_t next = 0;
    bool draw = false;
};

struct RaceRasterTables {
    bool display_dirty = false;
    std::array<gfx::LisaViewport, 2> viewports{};
    int view_count = 0;
    void set_viewports(int size, bool split);
    int draw_background(std::span<u8> pixels, int track, int section, bool orbit, int projection) const;
    i32 width = 320, height = 200, layout = 0;
    std::vector<u8> wide_panel, wide_gears;
    std::vector<u8> table, shade, panel_lookup, transparency, small_panel, normal_panel;
    std::array<std::vector<u8>, 3> signs;
    formats::HudBitmapFont bitmap_font;
    RdDebugCoords debug_coords{};
    std::unique_ptr<gfx::SpriteAtlas> result_sprites;
    RdProgressSprites progress{};
    bool load_progress_sprites();
    std::array<gfx::SpriteHandleId, 6> badges{};
    std::array<gfx::SpriteHandleId, 12> result_cars{};
    std::vector<u8> result_layer;
    gfx::SpriteHandleId credit{}, game_over{};
    std::array<gfx::SpriteHandleId, 3> trophies{}, finish_panels{};
    void draw_start(std::span<u8> pixels, gfx::LisaViewport clip, int top, const RacerState& racer) const;
    void draw_gear(std::span<u8> pixels, gfx::LisaViewport clip, const RdHudBounds& bounds, const RacerState& racer) const;
    void draw_panels(std::span<u8> pixels, gfx::LisaViewport clip, const RdHudBounds& bounds, const RacerState& racer) const;
    void draw_sign(std::span<u8> pixels, gfx::LisaViewport clip, i32 tile, int top = 0) const;
};

struct GroundResult {
    i32 material = 0;
    std::array<i32, 3> normal_or_offset{};
    std::array<std::array<i32, 3>, 3> vertices{};
    gfx::LisaHandle object{};
    i32 section = 0, kind = 0;
};

struct BakedSrfTriangle {
    i32 material = -1;
    i32 option_a = 0;
    i32 option_b = 0;
    i32 height = 0;
    i32 poly_offset = 0;
    u32 owner_index = 0;
    std::array<i32, 3> owner_pos{};
    std::array<i32, 3> normal{};
    std::array<std::array<i32, 3>, 3> vertices{};
    gfx::LisaHandle object{};
    const u8* mesh_ptr = nullptr;
    std::size_t mesh_size = 0;
    bool valid = false;
};

struct GroundQuery {
    struct Contact {
        gfx::LisaHandle object;
        u32 face;
    };
    GroundResult result;
    std::array<std::vector<Contact>, 4> contacts;
    bool run(const gfx::LisaSystem& lisa, std::array<i32, 3> point, bool wide, i32 margin, int wheel = 0);
};

struct RaceTiming {
    f64 physics_accumulator = 0;
    u32 physics_steps = 0;
    u32 origin_ms = 0, rate_sum = 0, samples = 0, updates = 0, ordering_updates = 0;
    f64 seconds = 0, elapsed = 0, delta = 0, countdown = 0, finish = -1, track_best = 0;
    i32 skip = 0, trial_ticks = 0;
    bool active = false, merged_view = false, trial_limit = false;
    f64 sample(PlatformState& platform, i32 mode = 2);
};

struct WheelSurface {
    GroundResult hit;
    f64 height = 0;
    i32 outer_material = -1, previous_material = -1;
    i32 cached_material = 0; // Last valid packet at 0x170, separate from the raw wheel result.
};

struct WheelSamplePoint {
    f64 x = 0;
    rd_ext80_t ray_z = 0;
    f64 z = 0;
};

f64 footprint_scale(f64 speed_metric);
WheelSamplePoint project_wheel_point(f64 pos_x, f64 pos_z, f64 yaw, f64 scale, f64 lx, f64 lz);
f64 wheel_plane_height(f64 x, f64 z, const GroundResult& hit, bool half, bool remote);

struct RaceSounds {
    struct Car {
        formats::EngineInfCurves curves;
        std::array<u32, 2> engine{}, road{};
        u32 skid = 0;
        bool crushed = false;
    };
    std::vector<Car> cars;
    using Sample = audio::SampleBanks::Sample;
    audio::SampleBanks banks;
    Sample skid(int slot) const { return banks.get(0, 1, slot); }
    Sample collision(int slot) const { return banks.get(0, 2, slot); }
    Sample boost(int slot) const { return banks.get(0, 3, slot); }
    Sample misc(int slot) const { return banks.get(0, 4, slot); }
    Sample environment(int slot) const { return banks.get(1, 0, slot); }
    std::vector<std::array<i32, 2>> debris_sounds;
    int beep = 0;
    u32 ghost_voice = 0;
    std::array<u32, 2> weather{};
    std::vector<u32> scenery_voices;
};

struct RaceLoading {
    std::vector<u8> colors, car_placements, car_meshes, trophy_sheet;
    std::array<std::vector<u8>, 8> pages;
    bool load_pages(hal::IFileSystem& fs, const std::string& track_file, std::string& error);
    std::vector<u8> top;
    int label_width = 0;
};

struct RaceWorldState {
    RdRacePackets packets{};
    std::vector<u8> network_racers, network_physics;
    void exchange_race(const RdMenuSession&, hal::INetworkTransport&);

    bool tall_cars = false, orbit_view = false, wave_view = false;
    f32 wave_phase = 0;
    void update_view_zoom(gfx::LisaCamera& camera);
    RaceLoading loading;
    RdFinishHud finish_hud{};
    struct Results {
        std::array<bool, 2> published{};
        int page = 0, selection = 0, fade = 100;
        i32 angle = 0, leader = 0, debounce = 0;
        bool cinematic = false;
        int award_tier = -1;
        double reject_phase = 0;
        int revealed = 0, reveal_width = 0;
        bool visible = true;
        void cycle_camera() { angle = (angle + 1) % 4; }
        std::array<i32, 8> scores{};
        enum Exit { none, quit, retry, advance } exit = none;
    } results;
    void begin_finish();
    void update_finish_leader();
    bool render_viewport(gfx::LisaSystem& lisa, std::size_t view, const gfx::LisaRasterContext& frame);
    void configure_viewport(gfx::LisaSystem& lisa, std::size_t view) const;
    void set_race_view(gfx::LisaCamera& camera, std::size_t view) const;
    void update_results();
    void advance_results_animation();
    bool publish_records();
    bool qualified() const;
    bool last_track() const;
    int points(std::size_t index) const;
    int championship_place(std::size_t driver) const;
    struct AwardLine {
        int x, y, slot;
        std::string text; // x < 0 => centered on pitch / 2
    };
    std::vector<AwardLine> award_lines(int pitch, int screen_height) const;
    void finalize_championship();
    void accept_results(i32& credits, int prompt = 0);
    bool results_fading() const;
    struct Pause {
        i32 selection = 0, prompt = 0, last = 0;
        i32 previous_x = 0, previous_y = 0;
        std::vector<u8> backdrop, scratch;
    } pause;
    RaceSounds sounds;
    bool start_scenery_sounds(audio::AudioEngine& mixer);
    bool load_sounds(hal::IFileSystem& files, audio::AudioEngine& mixer);
    void update_car_audio(std::size_t index, audio::AudioEngine& mixer) const;
    void update_sounds(audio::AudioEngine& mixer);
    void update_weather_audio(audio::AudioEngine& mixer) const;
    void update_scenery_volumes(audio::AudioEngine& mixer) const;
    formats::GstGhost record_trial() const;
    bool beats_ghost(i32 best_centiseconds) const;
    std::vector<u8> export_trial() const;
    void update_standings(const formats::GstCaptureRecord* ghost = nullptr);
    i32 ghost_result = 0;
    struct Pursuit {
        int remaining = 0, last = -1;
    } pursuit;
    int update_elimination(audio::AudioEngine* mixer = nullptr);
    std::array<RdRaceNoticeSlot, 5> notifications{};
    std::array<RdRaceTextPosition, 5> notice_layout(int width, int layout) const;
    int notify(std::string_view text, i32 duration, i32 interval, i32 target);
    void tick_notifications();
    void check_records(std::size_t index);
    void collide_cars(audio::AudioEngine* mixer = nullptr);
    void pair_effects(std::size_t i, std::size_t j, audio::AudioEngine* mixer);
    u32 play_spatial(audio::AudioEngine& mixer, int bank, int group, int sample, int loops,
                     int volume, int frequency, int priority, float x, float z) const;
    void update_crush(std::size_t index);
    double random_unit();
    bool update_emitters(gfx::LisaSystem& lisa, audio::AudioEngine* mixer = nullptr,
                         hal::Palette256* palette = nullptr, input::InputState* keys = nullptr);
    bool tick_scenery(gfx::LisaSystem& lisa, audio::AudioEngine* mixer, hal::Palette256* palette);
    bool update_checkpoints(gfx::LisaSystem& lisa, audio::AudioEngine* mixer);
    bool advance_particles(gfx::LisaSystem& lisa, hal::Palette256* palette = nullptr);
    bool advance_lightning(gfx::LisaSystem& lisa, std::size_t slot, hal::Palette256* palette);
    bool begin_wreck(std::size_t index, RaceParticle::Kind kind = RaceParticle::Kind::wreck);
    int step_vertical(std::size_t index, double previous_ground);
    void step_landing_contact(std::size_t index, audio::AudioEngine* mixer);
    void finish_wall_contact(std::size_t index, audio::AudioEngine* mixer);
    void play_collision(audio::AudioEngine* mixer, std::size_t index, int sample, int volume) const;
    bool update_offroad(std::size_t index);
    bool advance_wreck(gfx::LisaSystem& lisa, RaceParticle& wreck);
    bool reset_vehicle(gfx::LisaSystem& lisa, std::size_t index);
    bool advance_debris(gfx::LisaSystem& lisa, std::size_t slot);
    bool update_skids(gfx::LisaSystem& lisa, std::size_t index, audio::AudioEngine* mixer = nullptr);
    bool wheel_particles(std::size_t index, gfx::LisaSystem* lisa = nullptr,
                         audio::AudioEngine* mixer = nullptr);
    bool publish_particle(const RaceParticle& particle);
    int terrain_event(gfx::LisaSystem& lisa, std::size_t index);
    void apply_terrain(std::size_t index, int event, bool remote = false);
    int bounce_cooldown = 0;
    double emitter_accumulator = 0;
    bool step_drivers(gfx::LisaSystem& lisa, input::InputState& keys, audio::AudioEngine* mixer = nullptr);
    bool move_vehicle(gfx::LisaSystem& lisa, std::size_t index);
    u32 ai_random = 1;
    bool decide_ai(std::size_t index);
    DriverControls joystick_controls(std::size_t index, input::InputState& keys);
    void apply_controls(std::size_t index, DriverControls controls, input::InputState& keys,
                        audio::AudioEngine* mixer, bool ai_shift = false);
    enum class TurboPhase { advance, activate, both };
    void update_turbo(std::size_t index, i32 action, audio::AudioEngine* mixer = nullptr,
                      TurboPhase phase = TurboPhase::both);
    void update_powertrain(std::size_t index, i32 throttle, bool remap, bool boost_enabled = true);
    void update_lap(std::size_t index, f64 seconds);
    GroundResult ray_result;
    std::vector<BakedSrfTriangle> baked_srf_triangles;
    bool baked_srf_valid = false;
    void bake_srf_triangles(const gfx::LisaSystem& lisa);
    i32 force_dirt = 0;
    std::vector<std::array<WheelSurface, 4>> wheel_surfaces;
    bool raycast(const gfx::LisaSystem& lisa, i32 x, i32 y, i32 z);
    void resolve_suspension(std::size_t index, const std::array<WheelSurface, 4>& outer, bool remote);
    bool update_contact(const gfx::LisaSystem& lisa, std::size_t index);
    bool sample_wheels(const gfx::LisaSystem& lisa, std::size_t racer, bool half = false,
                       bool remote = false);
    RaceRasterTables raster;
    // Race_LoadHudFonts allocates all three groups once. Only these
    // instrument handles belong to the race. The system fonts stay live.
    std::array<std::array<i32, 3>, 3> instruments{{{-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1}}};
    i32& instrument_slot(int slot) {
        // Slots 17..19, 23..25 and 26..28 are yellow, position and speed.
        const int column = slot < 23 ? 0 : slot < 26 ? 1 : 2;
        constexpr int base[] = {17, 23, 26};
        return instruments.at(slot - base[column])[column];
    }
    std::array<i32, 9> hud_fonts{-1, -1, -1, -1, -1, -1, -1, -1, -1};
    i32 camera_shake = 0;
    void update_sign(std::size_t index);
    bool update_camera(std::size_t index);
    RaceTiming timing;
    void reset_racer_timing(u32 now);
    void begin_countdown(PlatformState& platform);
    bool advance_clock(PlatformState& platform, hal::Palette256& palette);
    GroundQuery ground;
    RaceReplay replay;
    u32 animation_start = 0;
    f64 animation_elapsed = 0, animation_fraction = 0;
    bool advance_scenery(gfx::LisaSystem& lisa, u32 now);
    RaceScene scene;
    bool draw_driver_names(gfx::LisaSystem& lisa, gfx::FontSystem& fonts, const gfx::SpriteAtlas& sprites,
                           std::span<const u8> lookup) const;
    bool setup_scene(hal::IFileSystem& fs, gfx::LisaSystem& lisa, hal::Palette256& palette,
                     hal::IFileSystem* texture_cache = nullptr);
    bool setup_vehicles(hal::IFileSystem& fs);
    std::array<VehicleModel, 11> models{};
    formats::BtzSettings settings{};
    TrackData track{};
    std::string load_error;
    std::vector<RacerState> racers;
    std::vector<RacerPhysics> physics;
    std::vector<ChaseCameraConfig> cameras;
    std::array<double, 6> free_camera{};
    i32 debug_camera = 0;
    // The original tuning table survives roster and race changes.
    std::array<double, 11> model_passing{};
    std::vector<RacerAiStats> ai_stats;
    std::vector<GamePlayerDescriptor> players;
};

struct PlatformServices {
    hal::IFileSystem* vfs = nullptr;
    hal::IVideoOutput* video = nullptr;
    hal::IAudioOutput* audio = nullptr;
    hal::ICdAudio* cd_audio = nullptr;
    bool automatic_music = true;
    hal::IInputSource* input = nullptr;
    hal::IClock* clock = nullptr;
    hal::INetworkTransport* network = nullptr;
    hal::IFileSystem* texture_cache = nullptr;
    bool audio_device_failed = false;
    bool skip_software_race_render = false;
    bool skip_software_menu_3d = false;
};

struct MenuIntro {
    bool requested = false, started = false;
    f64 elapsed = 0, accumulator = 0;
    int clip = 0, frame = 0;
    u32 final_frame_hash = 0;
    std::vector<u8> bytes;
    formats::CdpDecoder decoder;
    hal::Palette256 menu_palette{};
    std::array<u32, 2> voices{};
};

struct MenuModels {
    std::array<RdPreviewCar, 4> passes{};
    std::array<u32, 4> pass_offsets{};
    std::array<std::array<f64, 3>, 4> pass_cam_pos{};
    std::array<std::array<f64, 3>, 4> pass_cam_rot{};
    std::array<u16, 4> pass_car_angle{};
    std::array<u8, 320 * 200> raster_target{};
    int pass_count = 0;
    std::vector<u8> meshes, transparency;
    std::array<i32, 11> ids{};
    std::array<gfx::LisaObjectDescriptor, 11> cars{};
    auto& car(i32 id) { return cars[rd_preview_slot(ids.data(), id)]; }
    const auto& car(i32 id) const { return cars[rd_preview_slot(ids.data(), id)]; }
    gfx::LisaSystem scene;
};

struct MenuGraphics {
    std::unique_ptr<gfx::MenuBackdrop> backdrop;
    std::unique_ptr<MenuModels> models;
    bool ready = false;
    int panel_page = -1;
    std::array<i32, 4> panel_rect{0, 0, 320, 200};
    bool gpu_menu_active = false;
    struct OverlayCacheKey {
        i32 page = -1;
        i32 lang = 0;
        i32 idle = 0;
        i32 credits_sprite = 0;
        i32 preview_slot = -1;
        i32 preview_timer = 0;
        i32 selections_23 = 0;
        i32 selections_20 = 0;
        i32 layers = 0;
        u32 panel_generation = 0;
        bool operator==(const OverlayCacheKey&) const noexcept = default;
    };
    u32 panel_generation = 0;
    u32 overlay_generation = 0;
    bool overlay_cache_valid = false;
    OverlayCacheKey overlay_cache{};
    void invalidate_overlay_cache() noexcept {
        overlay_cache_valid = false;
        ++overlay_generation;
    }
    hal::Palette256 palette{};
    std::vector<u8> cars, tracks, lookup, shade, panel_tiles, panel_layer;
    std::vector<u8> system_picture, podium_pixels;
    gfx::SpriteHandleId cursor = 0;
    std::array<gfx::SpriteHandleId, 12> flags{}, lobby_cars{};
    gfx::SpriteHandleId logo = 0, selection = 0;
    std::array<gfx::SpriteHandleId, 4> corners{};
    std::array<gfx::SpriteHandleId, 2> credit_logos{};
    gfx::SpriteHandleId preview = 0;
    int preview_image = -1;
    float preview_scale = 1;
};

struct EngineContext {
    input::InputState input{};
    PlatformServices services{};
    PlatformState platform{};
    GameCoreState game{};
    MenuState menu{};
    MenuIntro intro{};
    audio::SampleBanks menu_samples;
    MenuGraphics menu_graphics{};
    SurfaceState primary_surface{};
    gfx::ColorState color{};
    gfx::SurfaceSystem surfaces{};
    gfx::SpriteAtlas sprites{};
    gfx::Renderer2D renderer_2d{};
    gfx::FontSystem fonts{};
    gfx::LisaSystem lisa{};
    audio::AudioEngine mixer{};
    CdState cd{};
    MemoryPoolSystem memory_pools{};
    RaceWorldState world{};

    // Emit one NDJSON record matching tools/port_trace.py diff schema.
    std::string to_trace_json(u64 tick, std::string_view site, u64 elapsed_ms) const;
};

} // namespace rd

#endif // RD_CORE_CONTEXT_HPP
