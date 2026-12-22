#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>

namespace rd {
namespace {
using Kind = RaceParticle::Kind;
constexpr double turn = 6.2831853071796;
struct Destination {
    std::array<i32, 3> point{};
    double yaw = 0;
    int section = 0, placement = 0;
};

// Race_ResetVehicleToRoad and the moving particle both use the triangle
// corner mean two road nodes ahead. Repeated corners carry repeated weight.
bool destination(const TrackData& t, int node, Destination& d) {
    if (t.sequence.empty()) return false;
    auto step = std::size_t(std::abs(node)) + 2;
    bool reverse = node < 0;
    if (step >= t.sequence.size()) {
        step = 0;
        reverse = false;
    }
    auto road = reverse ? t.sequence[step].alternate : t.sequence[step].forward;
    if (road.placement == -2) {
        do {
            ++step;
        } while (step < t.sequence.size() && t.sequence[step].alternate.placement == -2);
        step %= t.sequence.size();
        road = t.sequence[step].forward;
    }
    // Missing alternate entries cannot be indexed with a negative signed node.
    if (road.placement == 10000 || road.placement == -1) road = t.sequence[step].forward;
    if (std::size_t(road.placement) >= t.placements.objects.size()) return false;
    const auto& plc = t.placements.objects[road.placement];
    formats::MshSubmesh mesh;
    if (!formats::parse_msh_submesh(t.meshes, plc.submesh_offset, mesh)) return false;
    int count = 0;
    for (const auto& face : mesh.polygons) {
        if ((face.header >> 16) >= 40) continue;
        for (auto id : {face.vi0, face.vi1, face.vi2}) {
            if (id >= mesh.vertices.size()) return false;
            const auto& v = mesh.vertices[id];
            d.point[0] += plc.pos_x + 25600 + v.x;
            d.point[1] += plc.pos_y - v.y;
            d.point[2] += plc.pos_z + 25600 + v.z;
            ++count;
        }
    }
    if (!count) return false;
    for (auto& value : d.point)
        value /= count;
    d.point[1] += 250;
    d.yaw = road.angle - 1.5707963267949;
    if (d.yaw < 0) d.yaw += turn;
    d.placement = road.placement;
    d.section = t.lookup.at(road.placement).step;
    return true;
}

// Race_LookupEasingSample at the 39 fractions used during recovery.
constexpr int easing[] = {0,   1,   2,   3,   4,   6,   7,   9,   11,  13,  16,  19,  22,  27,
                          31,  38,  47,  55,  65,  76,  87,  98,  108, 119, 131, 140, 151, 160,
                          165, 171, 177, 181, 184, 187, 190, 192, 194, 196, 197, 199};

bool link_car(gfx::LisaSystem& lisa, VehicleObjects& car, bool special, bool link) {
    auto change = [&](auto& object) {
        return link ? lisa.move_dynamic_object(object) : lisa.remove_object_from_cell(object);
    };
    if (!change(car.body) || !change(car.shadow) || (special && !change(car.projection))) return false;
    for (auto& wheel : car.wheels)
        if (!change(wheel)) return false;
    return true;
}
} // namespace

bool RaceWorldState::update_offroad(std::size_t index) {
    auto& r = racers[index];
    const auto& wheels = wheel_surfaces[index];
    const bool off =
        !r.airborne && std::ranges::all_of(wheels, [](const auto& w) { return w.hit.material > 40; });
    r.offroad_ticks = off ? r.offroad_ticks + 1 : 0;
    return r.offroad_ticks > 5 ||
           std::ranges::all_of(wheels, [](const auto& w) { return w.hit.material < 0; });
}

bool RaceWorldState::begin_wreck(std::size_t index, Kind kind) {
    auto& r = racers[index];
    RaceParticle wreck;
    wreck.kind = kind;
    wreck.racer = index;
    wreck.lifetime = 80;
    const auto& rear = physics[index].rear_point;
    wreck.position = {i32(rear[0] * 1024), i32(r.pos_y * 1024), i32(rear[1] * 1024)};
    if (!publish_particle(wreck)) return false;
    if (kind == Kind::tumble)
        r.rolling = true;
    else {
        if (kind == Kind::water)
            r.submerged = true;
        else
            r.wrecked = true;
        r.speed_metric = 0;
    }
    return true;
}

bool RaceWorldState::advance_wreck(gfx::LisaSystem& lisa, RaceParticle& wreck) {
    const auto index = wreck.racer;
    auto& r = racers.at(index);
    auto& car = scene.vehicles.at(index);
    const bool special = players[index].car_model_id == 7;
    const auto age = wreck.age;
    r.turbo_charge = 100;
    r.turbo_active = 0;
    if (!age) {
        r.wreck_origin = {r.pos_x, r.pos_y, r.pos_z, r.yaw};
        r.airborne = 1;
    }
    if (wreck.kind == Kind::tumble) {
        // Type 10 moves both the car and its horizontal return origin.
        // Vertical motion leaves the saved height unchanged.
        if (age <= 30) {
            const double step = std::min(10, 30 - age);
            r.wreck_origin[0] += step;
            r.wreck_origin[2] += step;
            r.pos_x += step;
            r.pos_y += age < 10 ? 4 : -10;
            r.pos_z += step;
            r.pitch += .2;
            r.roll += .25;
            // Windows compares the normalized draw to exactly 1, outside [0,1).
            random_unit();
            if (age == 30 && !link_car(lisa, car, special, false)) return false;
        }
    } else if (wreck.kind == Kind::water) {
        if (!age) {
            if (!link_car(lisa, car, special, false)) return false;
            r.splash_sound = true;
            RaceParticle panel;
            panel.kind = Kind::splash;
            panel.position = {i32(r.pos_x * 1024), i32(r.pos_y * 1024), i32(r.pos_z * 1024)};
            panel.texture = 3;
            panel.frame_step = 358;
            panel.lifetime = 31;
            for (int i = 0; i < 12; ++i) {
                panel.splash_face = i;
                publish_particle(panel);
            }
        }
    } else {
        auto flare = [&](bool scatter) {
            RaceParticle fire;
            fire.kind = Kind::flare;
            fire.position = wreck.position;
            fire.size = 0x89800;
            if (scatter) {
                fire.position[0] = i32(fire.position[0] + (random_unit() * 100 - 50) * 1024);
                fire.position[1] = i32(fire.position[1] + random_unit() * 20 * 1024);
                fire.position[2] = i32(fire.position[2] + (random_unit() * 100 - 50) * 1024);
                fire.size = i32((random_unit() * 300 + 250) * 1024);
            }
            fire.texture = 6;
            fire.frame_step = 614;
            fire.lifetime = 26;
            publish_particle(fire);
        };
        if (!age) {
            if (!link_car(lisa, car, special, false)) return false;
            r.wreck_sound = true;
            flare(false);
            for (int n = 0; n < 15; ++n) {
                RaceParticle part;
                part.kind = Kind::debris;
                part.position = wreck.position;
                part.velocity = {i32((random_unit() * 12 - 6) * 1024), i32((random_unit() * 5 + 5) * 1024),
                                 i32((random_unit() * 12 - 6) * 1024)};
                part.gravity = -358;
                part.fiery_trail = true;
                for (auto& spin : part.spin)
                    spin = i32((random_unit() * 100 - 50) * 1024);
                part.lifetime = 60;
                publish_particle(part);
            }
        }
        if (age % 2 && age <= 20) flare(true);
        if (random_unit() > age * .0025 + .8) {
            RaceParticle smoke;
            smoke.position = wreck.position;
            for (int j : {0, 2})
                smoke.position[j] = i32(random_unit() * 40 + smoke.position[j] - 20);
            smoke.velocity = {i32((random_unit() * 2 - 1) * 1024), i32((random_unit() * 4 + 2) * 1024),
                              i32((random_unit() * 2 - 1) * 1024)};
            smoke.texture = 5;
            smoke.frame_step = 102;
            smoke.size = 0x4b000;
            smoke.growth = 2048;
            smoke.lifetime = 79;
            publish_particle(smoke);
        }
        if (age <= 20) cameras.at(index).height_offset = random_unit() * (20 - age) * 25;
    }
    if (age == 60) {
        r.return_sound = true;
        for (int n = 0; n < 10; ++n) {
            RaceParticle orbit;
            orbit.kind = Kind::orbit;
            orbit.racer = index;
            orbit.rotation = {0, i32(random_unit() * 359 * 1024), i32(random_unit() * 359 * 1024)};
            orbit.spin[2] = 10240;
            orbit.lifetime = 60;
            publish_particle(orbit);
        }
    }
    if (age > 40) {
        Destination d;
        if (!destination(track, r.road_section_index, d)) return false;
        const auto [x, y, z, yaw] = r.wreck_origin;
        const double ease = easing[age - 40] * .005;
        const double fraction = (age - 40) * .025;
        r.pos_x = x + ease * (d.point[0] - x);
        r.pos_z = z + ease * (d.point[2] - z);
        r.pos_y = y + fraction * (d.point[1] - y);
        if (std::abs(d.yaw - turn - yaw) < std::abs(d.yaw - yaw)) d.yaw -= turn;
        r.yaw = yaw + fraction * (d.yaw - yaw);
        if (r.yaw > turn / 2) r.yaw -= turn;
        if (r.yaw < -turn / 2) r.yaw += turn;
    }
    if (++wreck.age == wreck.lifetime) {
        // The original keeps a finished car at the last update until its
        // finish gate permits re-entry. Eliminated drivers stay hidden.
        if (r.has_quit_or_finished && !r.follow_finished) {
            --wreck.age;
            return true;
        }
        for (const auto& peer : racers)
            if (&peer != &r && !peer.in_wreck() && std::abs(r.pos_x - peer.pos_x) < 120 &&
                std::abs(r.pos_y - peer.pos_y) < 120 && std::abs(r.pos_z - peer.pos_z) < 120) {
                --wreck.age;
                return true;
            }
        wreck.lifetime = 0;
        if (wreck.kind == Kind::tumble)
            r.rolling = false;
        else if (wreck.kind == Kind::water)
            r.submerged = false;
        else
            r.wrecked = false;
        r.reset_to_road = true;
        if (!link_car(lisa, car, special, true)) return false;
        return wreck.kind == Kind::wreck || move_vehicle(lisa, index);
    }
    return true;
}

bool RaceWorldState::reset_vehicle(gfx::LisaSystem& lisa, std::size_t index) {
    auto& r = racers[index];
    Destination d;
    if (!destination(track, r.road_section_index, d)) return false;
    auto& [x, y, z] = d.point;
    lisa.camera.position = {double(x), y + 500., double(z)};
    lisa.camera.rotation = {850, 0, 0};
    lisa.visibility_region = track.attributes.at(d.placement).nibble_12_15;
    lisa.collect_orthographic_visible_objects();
    GroundQuery query;
    if (!query.run(lisa, d.point, true, 50)) return false;
    if (query.result.material == -1) {
        x -= 20;
        if (!query.run(lisa, d.point, true, 50)) return false;
    }
    const auto& hit = query.result;
    // Race_ResetVehicleToRoad seeds the four saved packets independently
    // of the raw material array, which starts the next tick at -1.
    wheel_surfaces.resize(racers.size());
    for (auto& wheel : wheel_surfaces[index]) {
        wheel.cached_material = hit.material;
        wheel.hit.material = -1;
    }
    const auto [nx, ny, nz] = hit.normal_or_offset;
    const auto& a = hit.vertices[0];
    const auto& b = hit.vertices[1];
    r.ground_y =
        ny ? -a[1] - (double(nz) * (b[2] - z) + double(nx) * (b[0] - x) + double(b[1] - a[1]) * ny) / ny
           : y - 250.;
    r.pos_x = x;
    r.pos_y = y;
    r.pos_z = z;
    r.vel_x = r.vel_y = r.vel_z = r.previous_dx = r.previous_dz = 0;
    r.pitch = r.roll = r.body_pitch = r.body_roll = r.longitudinal_lean = r.lateral_lean = 0;
    r.yaw = d.yaw;
    r.speed_metric = r.motion_heading = r.rear_slip_angle = 0;
    r.skidding = false;
    r.airborne = 1;
    r.gear = 1;
    r.crushed_ticks = r.landing_impact = r.offroad_ticks = 0;
    r.reset_to_road = false;
    r.road_section_index = r.previous_section = d.section;
    ++r.recoveries;
    auto& p = physics[index];
    p.rear_delta = p.front_delta = {};
    p.front_slip_angle = 0;
    p.trails = {};
    p.pos_x = x * .04596;
    p.pos_z = z * .04596;
    p.angle = d.yaw;
    p.speed = p.velocity_x = p.velocity_z = p.lateral_velocity = p.yaw_rate = 0;
    p.raised_terrain = p.check_wall = false;
    const auto& wheels = models.at(players[index].car_model_id).wheels;
    const double front = std::abs(double(wheels[0].offset_x)), rear = std::abs(double(wheels[2].offset_x));
    p.front_point = {x + front * std::cos(r.yaw), z + front * std::sin(r.yaw)};
    p.rear_point = {x - rear * std::cos(r.yaw), z - rear * std::sin(r.yaw)};
    return move_vehicle(lisa, index);
}
bool RaceWorldState::advance_debris(gfx::LisaSystem& lisa, std::size_t slot) {
    auto& p = scene.particle_pool[slot];
    auto& obj = scene.scenery_particles[slot];
    if (!p.age) {
        auto mesh = std::span(scene.particle_geometry).subspan(slot * 800, 84);
        BinaryWriter out(mesh);
        for (int word : {3,
                         2,
                         i32(random_unit() * 5 + 8),
                         0,
                         0,
                         i32(random_unit() * -5 - 4),
                         0,
                         i32(random_unit() * -5 - 4),
                         i32(random_unit() * -5 - 4),
                         0,
                         i32(random_unit() * 5 + 4),
                         15,
                         0,
                         1,
                         2,
                         p.material,
                         15,
                         0,
                         2,
                         1,
                         p.material})
            out.write_i32_le(word);
        if (!lisa.set_dynamic_object_mesh(obj, {mesh, 0, 200, 0, 0})) return false;
    }
    if (random_unit() > .85) {
        RaceParticle trail;
        trail.position = p.position;
        // Only the wreck variant scales the rise to fixed point.
        trail.velocity[1] = i32((random_unit() + 1) * (p.fiery_trail ? 1024 : 1));
        trail.texture = p.fiery_trail ? 7 : p.texture;
        trail.frame_step = p.fiery_trail ? 256 : 409;
        trail.size = 51200;
        trail.growth = 2048;
        trail.lifetime = p.fiery_trail ? 28 : 19;
        if (publish_particle(trail) && p.fiery_trail && random_unit() * 24 < 2 && !sounds.cars.empty())
            sounds.debris_sounds.push_back({p.position[0] / 1024, p.position[2] / 1024});
    }
    for (int j = 0; j < 3; ++j) {
        auto& angle = p.rotation[j];
        angle += p.spin[j];
        if (angle > 3600 * 1024) angle -= 3600 * 1024;
        if (angle < 0) angle += 3600 * 1024;
        obj.parameter[j] = angle / 1024;
    }
    return true;
}
} // namespace rd
