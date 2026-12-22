#include "obstacle_math.h"
#include <algorithm>
#include <rd/core/context.hpp>

namespace rd {
namespace {
void contact(RaceWorldState& w, RdObstacle& c, audio::AudioEngine* mixer) {
    for (std::size_t i = 0; i < w.racers.size(); ++i) {
        auto& r = w.racers[i];
        auto& p = w.physics[i];
        const auto& b = w.models.at(w.players[i].car_model_id).bounds;
        RdObstacleCar car{r.pos_x, r.pos_y, r.pos_z, r.yaw, p.yaw_rate,
                          p.midpoint_velocity[0], p.midpoint_velocity[1], 10, 4000, p.obstacle_impact,
                          r.wrecked, r.submerged, r.rolling,
                          {1.1*b[0], 1.1*b[0], 1.1*b[1], 1.1*b[1]},
                          {1.1*b[2], 1.1*b[3], 1.1*b[3], 1.1*b[2]}};
        const int volume = rd_obstacle_contact(&c, &car, &w.ai_random);
        r.pos_x = car.x;
        r.pos_z = car.z;
        p.yaw_rate = car.yaw_rate;
        p.obstacle_impact = car.impact;
        if (volume >= 0) w.play_collision(mixer, i, 1, volume);
    }
}
} // namespace

bool RaceWorldState::update_checkpoints(gfx::LisaSystem& lisa, audio::AudioEngine* mixer) {
    for (auto& c : scene.checkpoints) {
        RdObstacle state{c.position.data(), c.velocity.data(), c.angle.data(), c.spin.data(),
                         c.impulse_velocity.data(), c.angular_velocity, c.mass, c.inertia, c.impact,
                         float(c.timer), c.active, c.kind, c.ticks};
        if (!c.active) {
            contact(*this, state, mixer);
            c.angular_velocity = state.angular;
            c.impact = state.impact;
        } else {
            rd_obstacle_advance(&state);
            const auto& [x, y, z] = c.position;
            if (!raycast(lisa, i32(x), i32(y) + 150, i32(z))) return false;
            if (ray_result.normal_or_offset[1]) {
                i32 ground[13]{ray_result.material};
                std::ranges::copy(ray_result.normal_or_offset, ground + 1);
                for (int i = 0; i < 3; ++i)
                    std::ranges::copy(ray_result.vertices[i], ground + 4 + 3*i);
                rd_obstacle_bounce(&state, ground);
            }
            auto& object = scene.placements.at(c.placement);
            for (int i = 0; i < 3; ++i) {
                object.position[i] = i32(c.position[i]);
                object.parameter[i] = i32(c.angle[i]);
            }
            // Windows logs moves outside the grid and continues the race.
            lisa.update_object_spatial_grid(object);
        }
        c.active = state.active;
        SceneryParticle marker{};
        rd_obstacle_light(&state, &marker);
        c.timer = i32(state.timer);
        if (marker.type) {
            RaceParticle light;
            light.texture = marker.field_24;
            light.size = marker.rot_x;
            light.lifetime = marker.field_58;
            light.frame = marker.rot_z * 1024;
            light.position = {marker.pos_x, marker.pos_y, marker.pos_z};
            publish_particle(light);
        }
    }
    return true;
}
} // namespace rd
