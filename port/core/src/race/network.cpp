#include <rd/core/hal/game_time.h>
#include <rd/core/context.hpp>
#include <cmath>
#include <cstring>

namespace rd {
const RdLobbyOps& network_callbacks();

namespace {
// The Windows packet routines operate on packed records. Preserve the timing
// history, previous axle positions and unused fields across frames.
constexpr int racer_stride = 0x484c, physics_stride = 0x1d0;
template<class T> void field(u8* record, int offset, T& value, bool read) {
    if (read) std::memcpy(&value, record + offset, sizeof(value));
    else std::memcpy(record + offset, &value, sizeof(value));
}
void transfer(u8* car, u8* body, RacerState& r, RacerPhysics& p, bool read) {
    auto flag = [read](u8* record, int offset, bool& value) {
        i32 word = value;
        field(record, offset, word, read);
        if (read) value = word != 0;
    };
    field(car, 0x008, r.pos_y, read);
    field(car, 0x090, r.rear_slip_angle, read);
    field(car, 0x0a0, p.front_slip_angle, read);
    field(car, 0x0b8, r.lateral_lean, read);
    field(car, 0x0c0, r.longitudinal_lean, read);
    field(car, 0x108, r.pitch, read);
    field(car, 0x110, r.roll, read);
    field(car, 0x374, r.completed_laps, read);
    field(car, 0x3a0, r.finish_position, read);
    field(car, 0x3a4, r.race_time_snapshot, read);
    field(car, 0x528, r.has_quit_or_finished, read);
    field(car, 0x53c, r.turbo_active, read);
    field(car, 0x550, r.turbo_pending, read);
    bool transformed = r.crushed_ticks != 0;
    flag(car, 0x560, transformed);
    if (read && transformed != bool(r.crushed_ticks)) r.crushed_ticks = transformed;
    flag(car, 0x5a8, r.high_throttle);
    field(car, 0x4848, r.tracking_gate, read);
    field(car, 0x4844, r.start_signal, read);
    field(body, 0x28, p.angle, read);
    field(body, 0x30, p.yaw_rate, read);
    field(body, 0x68, p.pos_x, read);
    field(body, 0x70, p.pos_z, read);
    field(body, 0x78, p.velocity_x, read);
    field(body, 0x80, p.velocity_z, read);
    field(body, 0x98, p.speed, read);
    field(body, 0xa0, p.lateral_velocity, read);
    flag(body, 0xa8, p.traction_limited);
    field(body, 0xac, p.smoothed_steering, read);
    field(body, 0xc4, p.traction_coefficient, read);
    flag(body, 0xd4, p.drift_mode);
    field(body, 0xd8, p.engine_force, read);
    field(body, 0x1b8, p.impact, read);
    field(body, 0x1c0, p.contact_x, read);
    field(body, 0x1c8, p.contact_z, read);
}
bool finite_racer_state(const RacerState& r, const RacerPhysics& p) noexcept {
    const f64 vals[] = {
        r.pos_y, r.rear_slip_angle, p.front_slip_angle, r.lateral_lean, r.longitudinal_lean,
        r.pitch, r.roll, r.race_time_snapshot, p.angle, p.yaw_rate, p.pos_x, p.pos_z,
        p.velocity_x, p.velocity_z, p.speed, p.lateral_velocity, p.smoothed_steering,
        p.traction_coefficient, p.engine_force, p.impact, p.contact_x, p.contact_z,
    };
    for (f64 v : vals) {
        if (!std::isfinite(v) || std::abs(v) > 1e7) return false;
    }
    return true;
}
} // namespace

void RaceWorldState::exchange_race(const RdMenuSession& session, hal::INetworkTransport& transport) {
    const auto n = racers.size();
    if (!n || n > 8 || physics.size() != n || players.size() != n) return;
    network_racers.resize(n * racer_stride);
    network_physics.resize(n * physics_stride);
    packets.count = i32(n);
    packets.menu_setting_difficulty = settings.language_id;
    const int action = rd_host_ticks(&packets.host_quit, &packets.host_restart, timing.delta);
    if (action >= 0) results.exit = action ? Results::retry : Results::quit;
    for (std::size_t i = 0; i < n; ++i) {
        auto* car = network_racers.data() + i * racer_stride;
        transfer(car, network_physics.data() + i * physics_stride, racers[i], physics[i], false);
        if (!i || (session.mode == 3 && players[i].controller_kind == 1))
            field(car, 0x614, timing.elapsed, false);
        std::memcpy(packets.players[i] + 0x3c, players[i].driver_name.data(), 15);
    }
    rd_race_packets(&packets, &session, &network_callbacks(), &transport,
                    network_racers.data(), network_physics.data(), timing.elapsed,
                    [](void* world, const char* text, i32 duration, i32 interval, i32 target) {
                        static_cast<RaceWorldState*>(world)->notify(text, duration, interval, target);
                    }, this);
    for (std::size_t i = 0; i < n; ++i) {
        const auto prev_r = racers[i];
        const auto prev_p = physics[i];
        transfer(network_racers.data() + i * racer_stride, network_physics.data() + i * physics_stride,
                 racers[i], physics[i], true);
        if (!finite_racer_state(racers[i], physics[i])) {
            racers[i] = prev_r;
            physics[i] = prev_p;
        }
        if (racers[i].start_signal == 10 && !timing.skip) timing.skip = 1;
    }
}
} // namespace rd
