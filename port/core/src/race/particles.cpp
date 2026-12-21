#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>

namespace rd {
// Race_PublishSceneryParticle admits nearby sprites from either viewport.
// All smoke slots have priority 5, so a full pool rejects another puff.
bool RaceWorldState::publish_smoke(const SmokeParticle& p) {
    if (racers.empty()) return false;
    auto near = [&](const RacerState& r, int radius) {
        return std::abs(p.position[0] / 1024 - i32(r.pos_x)) < radius &&
               std::abs(p.position[2] / 1024 - i32(r.pos_z)) < radius;
    };
    if (timing.finish < 120 && !pause.prompt && !near(racers.at(results.leader), 3500) &&
        !(settings.game_splitscreen && racers.size() > 1 && near(racers[1], 2500)))
        return false;
    for (auto& slot : scene.smoke)
        if (!slot.lifetime) {
            slot = p;
            return true;
        }
    return false;
}

void RaceWorldState::wheel_particles(std::size_t index) {
    const auto& r = racers[index];
    if (r.wrecked || r.rolling || index >= wheel_surfaces.size()) return;
    const auto& wheels = wheel_surfaces[index];
    int material = wheels[2].hit.material;
    if (material < 0 || material > 39) material = wheels[3].hit.material;
    // Race_SpawnLandingPuffParticles runs before tire smoke. The surface
    // table repeats the same three dusty materials in each of three banks.
    if (r.landing_impact == 1 && material >= 0 && material < 30 &&
        (material % 10 == 1 || material % 10 == 3 || material % 10 == 4)) {
        const auto& model = models.at(players[index].car_model_id);
        const double radius = std::abs(double(model.wheels[0].offset_z));
        const auto angle = r.yaw + 1.5707963267949;
        const auto dx = std::cos(angle) * radius, dz = std::sin(angle) * radius;
        const auto& body = physics[index];
        for (const auto& center : {body.front_point, body.rear_point}) {
            for (int side : {1, -1}) {
                SmokeParticle dust;
                dust.position = {i32((center[0] + side * dx) * 1024), i32(r.pos_y * 1024),
                                 i32((center[1] + side * dz) * 1024)};
                dust.velocity = {i32((random_unit() * 2 - 1) * 1024), -1024,
                                 i32((random_unit() * 2 - 1) * 1024)};
                dust.frame_step = 204;
                dust.size = i32((random_unit() * 50 + 50) * 1024);
                dust.growth = i32((random_unit() * 2 + 2) * 1024);
                dust.lifetime = 40;
                publish_smoke(dust);
            }
        }
    }
    if (r.airborne || r.speed_metric <= 20 || (material != 4 && material != 14 && material != 24)) return;
    const auto chance = r.speed_metric * r.speed_metric * .001;
    if (random_unit() * 70 >= chance) return;
    const auto& rear = physics[index].rear_point;
    SmokeParticle p;
    p.position = {i32(rear[0] * 1024), i32(r.pos_y * 1024), i32(rear[1] * 1024)};
    p.velocity[1] = i32((random_unit() * .5 - 1) * 1024);
    p.drag = 1013;
    p.frame = 2048;
    p.frame_step = 61;
    p.size = i32((random_unit() * 150 + 150) * 1024);
    p.growth = i32((random_unit() * 2 + chance * .125) * 1024);
    p.lifetime = 100;
    publish_smoke(p);
}

// Race_UpdateSpriteParticleType1 publishes the current pose before integration.
bool RaceWorldState::advance_smoke(gfx::LisaSystem& lisa) {
    for (std::size_t i = 0; i < scene.smoke.size(); ++i) {
        auto& p = scene.smoke[i];
        if (!p.lifetime) continue;
        auto& object = scene.scenery_particles.at(i);
        auto mesh = std::span(scene.particle_geometry).subspan(i * 800, 56);
        // Each nine-frame strip repeats its last rectangle.
        const int tile = (p.first_frame == 9 ? 8 : 0) + std::min(7, p.frame / 1024);
        const int u = (tile % 4) << 14, v = (tile / 4) << 14;
        const int size = (p.size / 32) * (65535 / 32);
        BinaryWriter out(mesh);
        for (int word : {1, 1, 0, 0, 0, 7, 0, u, v, u + 16384, v + 16384, 0, size, size})
            out.write_i32_le(word);
        if (!p.age && !lisa.set_dynamic_object_mesh(object, {mesh, u32(p.texture), 200, 0, 20}))
            return false;
        for (int j = 0; j < 3; ++j) {
            object.position[j] = p.position[j] / 1024;
            p.position[j] = i32(u32(p.position[j]) + u32(p.velocity[j]));
        }
        if (!(object.runtime_state ? lisa.update_object_spatial_grid(object)
                                   : lisa.move_dynamic_object(object)))
            return false;
        for (int j : {0, 2})
            p.velocity[j] = i32(u32(p.drag) * u32(p.velocity[j])) / 1024;
        p.velocity[1] += p.gravity;
        p.frame += p.frame_step;
        p.size += p.growth;
        if (++p.age >= p.lifetime) {
            if (!lisa.remove_object_from_cell(object)) return false;
            p.lifetime = 0;
        }
    }
    return true;
}

// The emitter clock advances independently of half-tick vehicle physics.
bool RaceWorldState::update_emitters(gfx::LisaSystem& lisa) {
    emitter_accumulator += timing.delta;
    while (emitter_accumulator > 1) {
        --emitter_accumulator;
        if (!advance_smoke(lisa)) return false;
        for (auto& source : scene.particles) {
            const auto& pos = scene.placements.at(source.placement).position;
            auto scatter = [&](int center, int spread) {
                return i32(random_unit() * spread + center - spread / 2) * 1024;
            };
            if (source.kind == 302) {
                if (++source.timer > random_unit() + 1) {
                    SmokeParticle p;
                    p.position = {scatter(pos[0], 150), pos[1] * 1024, scatter(pos[2], 150)};
                    p.velocity[1] = i32((random_unit() * .5 + .5) * 1024);
                    p.frame_step = 271;
                    p.size = i32((random_unit() * 150 + 150) * 1024);
                    p.growth = i32((random_unit() * 3 + 3) * 1024);
                    p.lifetime = 30;
                    publish_smoke(p);
                    source.timer = 0;
                }
                // Reserve the flying part's draws until type 5 is rendered.
                if (int(random_unit() * 10) == 1)
                    for (int i = 0; i < 10; ++i)
                        random_unit();
            }
            if (source.kind != 305) continue;
            if (++source.timer > 40 && !source.phase) source.phase = 1;
            if (!source.phase) continue;
            SmokeParticle p;
            p.position = {scatter(pos[0], 50), pos[1] * 1024, scatter(pos[2], 50)};
            if (!(source.phase % 2)) {
                p.velocity[0] = i32((random_unit() * 2 - 1) * 1024);
                random_unit(); // The executable consumes a draw even with fixed lift.
                p.velocity[1] = 10240;
                p.velocity[2] = i32((random_unit() * 2 - 1) * 1024);
                p.frame_step = 399;
                p.size = i32((random_unit() * 150 + 100) * 1024);
                p.growth = i32((random_unit() * 3 + 3) * 1024);
                p.first_frame = 9;
                p.lifetime = 20;
                publish_smoke(p);
            }
            if (++source.phase > 15) source.timer = source.phase = 0;
        }
    }
    return true;
}
} // namespace rd
