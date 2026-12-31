#ifndef RD_ENHANCED_INTERPOLATION_HPP
#define RD_ENHANCED_INTERPOLATION_HPP

#include <rd/core/context.hpp>
#include <rd/core/types.hpp>

#include <array>
#include <cstddef>
#include <vector>

namespace rd::enhanced {

f64 lerp_scalar(f64 a, f64 b, f64 alpha) noexcept;
f64 wrap_angle_tenths(f64 angle) noexcept;
f64 shortest_arc_delta_tenths(f64 from_tenths, f64 to_tenths) noexcept;
f64 lerp_angle_tenths(f64 from_tenths, f64 to_tenths, f64 alpha) noexcept;

enum class InterpEntityKind : u8 {
    static_obj = 0,
    vehicle,
    ghost,
    animated_scenery,
    checkpoint,
    particle,
    weather,
};

struct InterpObjectPose {
    std::array<f64, 3> position{};
    std::array<f64, 3> angles_tenths{};
    bool has_rotation = false;
};

struct CameraSnap {
    bool valid = false;
    gfx::LisaCamera cam{};
    bool rear_view = false;
    bool orbit_view = false;
    bool cinematic = false;
    i32 results_angle = 0;
    i32 results_leader = 0;
};

struct ObjectSnap {
    std::array<i32, 3> position{};
    std::array<u16, 3> parameter{};
    bool linked = false;
    InterpEntityKind kind = InterpEntityKind::static_obj;
    i32 aux_state = 0;
};

struct RaceSnapshot {
    bool valid = false;
    i32 track_index = -1;
    std::array<CameraSnap, 2> cameras{};
    std::vector<ObjectSnap> objects;
    std::vector<u32> tagged_handles;
    std::size_t skid_cursor = 0;
    std::array<f64, 2> needle_angle{};
    f64 countdown = -1.0;
    f64 results_fade = 100.0;
};

class InterpolationState {
  public:
    void reset() noexcept;
    bool ready() const noexcept { return curr_.valid; }
    void set_interpolate_particles(bool enabled) noexcept { include_particles_ = enabled; }
    bool interpolate_particles() const noexcept { return include_particles_; }

    void capture_before_tick(const EngineContext& ctx);
    void capture_after_tick(const EngineContext& ctx);

    gfx::LisaCamera interpolated_camera(std::size_t view_idx, f64 alpha) const noexcept;
    InterpObjectPose interpolated_object(u32 handle, f64 alpha) const noexcept;
    f64 interpolated_needle(std::size_t view_idx, f64 alpha) const noexcept;
    f64 interpolated_countdown(f64 alpha) const noexcept;
    f64 interpolated_results_fade(f64 alpha) const noexcept;

    void set_snapshots_for_test(RaceSnapshot prev, RaceSnapshot curr);

  private:
    RaceSnapshot prev_{};
    RaceSnapshot curr_{};
    bool include_particles_ = true;

    static void capture_snapshot(const EngineContext& ctx, RaceSnapshot& out,
                                 const RaceSnapshot* prev_hint = nullptr,
                                 bool include_particles = true);
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_INTERPOLATION_HPP
