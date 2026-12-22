#include "../core/src/race/particle_c.h"
#include <rd/core/race/suspension.h>
#include <rd/core/race/transmission.h>
#include <iomanip>
#include <iostream>
#include <rd/core/context.hpp>
#include <stdexcept>
#include <string_view>

using namespace rd;
namespace {
void check_suspension_fallback_ground() {
    constexpr double ulp = 0x1p-52;
    RdSuspension suspension{};
    suspension.half = 1;
    suspension.scale = 1;
    suspension.ground = -1;
    suspension.vy = ulp;
    suspension.height[0] = 1 + ulp;
    suspension.height[1] = 1;
    suspension.height[2] = suspension.height[3] = 2;
    suspension.material[0] = suspension.material[1] = 14;
    suspension.material[2] = suspension.material[3] = 110;
    // The two fallback heights are 1 + ulp. Sum all four before rounding.
    rd_suspension(&suspension, 0);
    if (suspension.ground != -1 - ulp)
        throw std::runtime_error("suspension fallback ground rounding");
}

void check_live_integration() {
    // Player's first accelerating physics step in Windows Canada Pursue.
    RaceCollisionMathState car{};
    car.mass = 500;
    car.inertia = 8000;
    car.front_length = car.rear_length = 1.65456;
    car.heading = 3.4767318675079975;
    car.yaw_rate = -7.727788978082828e-05;
    car.x = 1290.9097086615761;
    car.z = 1140.0921672561262;
    car.vx = 0.000643749632397107;
    car.vz = -0.00018494916272560703;
    car.pitch = -0.004015456414238945;
    car.roll = 0.002835884492932424;
    car.traction_coefficient = car.resistance_coefficient = 5.2;
    car.engine_force = 6000.2187505051525;
    Race_IntegrateVehicleDynamics(&car, 0, 1.0);
    if (car.vx != -0.15636640430476864 || car.vz != -0.05445914799768342 ||
        car.lateral_velocity != 0.0007725007939873717)
        throw std::runtime_error("live vehicle integration velocity");
}

void check_live_drift_integration() {
    // Countdown drift step 3, racer 3: angle - vel_angle is near 2*pi,
    // distinguishing x87 fsin range reduction from libm sinl().
    RaceCollisionMathState car{};
    car.mass = 1000.0;
    car.inertia = 8000.0;
    car.front_length = 2.34396;
    car.rear_length = 4.96368;
    car.heading = 3.477144088315229;
    car.x = 1296.9015376355176;
    car.z = 1148.0249004918464;
    car.vx = -0.0010064986171268863;
    car.vz = -0.00035100770915462784;
    car.pitch = 0.003935125284109223;
    car.roll = 0.0044356956010466;
    car.traction_coefficient = 5.2;
    car.resistance_coefficient = 6.916;
    car.drift_mode = 1;
    car.engine_force = -0.26489298094598884;
    Race_IntegrateVehicleDynamics(&car, 0, 1.0);
    if (car.yaw_rate != -3.5671004273247403e-10 ||
        car.vx != -0.00030724611184601553 ||
        car.vz != -0.0007472071727777491)
        throw std::runtime_error("live countdown drift integration");
}

void check_live_grip_integration() {
    // Green-flag grounded grip step 687, racer 3.
    RaceCollisionMathState car{};
    car.mass = 1000.0;
    car.inertia = 8000.0;
    car.front_length = 2.34396;
    car.rear_length = 4.96368;
    car.heading = 4.715171448176415;
    car.yaw_rate = 0.12902947559278713;
    car.x = 1201.0451857522423;
    car.z = 1080.3543729103956;
    car.vx = 0.10001998895335279;
    car.vz = -35.92480791531183;
    car.steering = 0.02625;
    car.pitch = -0.14080144545405676;
    car.roll = -0.004155759806623176;
    car.traction_coefficient = 5.2;
    car.resistance_coefficient = 6.916;
    car.engine_force = 2204.5975955479867;
    Race_IntegrateVehicleDynamics(&car, 0, 1.0);
    if (car.vx != 0.16447573943213037 ||
        car.lateral_velocity != -0.06497003773936291)
        throw std::runtime_error("live grip integration");
}

void check_live_airborne_integration() {
    // A window of airborne steps in Windows Caribbean Pursue.
    RaceCollisionMathState car{};
    car.x = 1217.634250405286;
    car.z = 994.9601144202892;
    car.vx = 7.4706583134605316;
    car.vz = -35.662336119643854;
    car.pitch = 0.3788032072210941;
    car.roll = -0.018943587293823356;
    car.heading = 4.918884425150192;
    car.yaw_rate = -0.5945468253971151;
    Race_IntegrateVehicleDynamics(&car, 1, 1.0);
    if (car.x != 1217.7375252008867 || car.z != 994.49927712454 ||
        car.lateral_velocity != -3.5952144039619327e-16)
        throw std::runtime_error("live airborne integration");
}

void check_live_pair_center() {
    // Windows Canada Pursue contact at physics half-step 474.
    RaceCollisionMathState a{}, b{};
    a.mass = 570;
    b.mass = 1000;
    a.inertia = b.inertia = 8000;
    a.restitution = b.restitution = 0.6;
    a.radius = b.radius = 4;
    a.x = 1269.441200587141;
    a.z = 1137.5976306191767;
    a.vx = -24.703218171930082;
    a.vz = -10.854601531177217;
    a.yaw_rate = -0.1047884574439258;
    b.x = 1273.569107779054;
    b.z = 1139.4101776133325;
    b.vx = -36.93315540378768;
    b.vz = -13.988506191704532;
    b.yaw_rate = 0.020361360950727988;
    const RaceCollisionMathState::PointXZ a_corners[] = {
        {1271.045039599205, 1139.3515575315485}, {1271.81786530423, 1137.5927303023877},
        {1268.0225012834098, 1135.925053781018}, {1267.2496755783848, 1137.6838810101788},
    };
    const RaceCollisionMathState::PointXZ b_corners[] = {
        {1277.1759263430909, 1142.0196563518289}, {1278.0175431463626, 1139.7975662461233},
        {1271.7295009323445, 1137.4159697602693}, {1270.8878841290727, 1139.6380598659748},
    };
    for (int i = 0; i < 4; ++i) {
        a.unscaled[i] = a_corners[i];
        b.unscaled[i] = b_corners[i];
    }
    if (!Race_FindVehiclePairContacts(&a, &b) ||
        a.contact_x != 1271.344024786399 || a.contact_z != 1138.4337283489303 ||
        b.contact_x != a.contact_x || b.contact_z != a.contact_z)
        throw std::runtime_error("live vehicle contact center");
    if (a.yaw_rate != 0.06220075561942604 || b.yaw_rate != 0.21339175208689282 ||
        a.impact != 12.555864598302097 || b.impact != a.impact)
        throw std::runtime_error("live vehicle contact response");
}

void check_live_wall_contact() {
    // Windows Canada Pursue contact at physics half-step 639.
    RaceCollisionMathState car{};
    car.mass = 570;
    car.inertia = 8000;
    car.restitution = 0.6;
    car.angle = 4.526399337898219;
    car.yaw_rate = 1.87635715454562;
    car.x = 1195.4643702856458;
    car.z = 1102.1226352207657;
    car.vx = -9.258501200525096;
    car.vz = -27.615350473330547;
    const RaceCollisionMathState::PointXZ corners[] = {
        {1194.9223697592008, 1104.4366781373715}, {1196.810365463195, 1104.0814246868836},
        {1196.0437659121421, 1100.007328694054}, {1194.1557702081482, 1100.3625821445419},
    };
    for (int i = 0; i < 4; ++i) car.scaled[i] = corners[i];
    const RaceCollisionMathSegment edge{25967, 23783, 26001, 24126};
    if (!Race_FindSegmentQuadContacts(&car, &edge, 1) ||
        car.x != 1195.7131510337192 || car.z != 1102.0979747384492)
        throw std::runtime_error("live wall contact position");
    if (car.yaw_rate != 2.1833190467432098 || car.impact != 3.074763743206781)
        throw std::runtime_error("live wall contact response");
}

void check_live_contact_corner() {
    // Original corner after the wall response at physics half-step 1048.
    RaceCollisionMathState car{};
    car.x = 1130.8829595427346;
    car.z = 1014.5492467902518;
    car.angle = 2.949452312697377;
    car.local_x[0] = -2.4266880000000004;
    car.local_z[0] = 1.01112;
    Race_TransformFourPoints(&car, 1.0);
    if (car.unscaled[0].z != 1013.0933326282883 || car.scaled[0].z != car.unscaled[0].z)
        throw std::runtime_error("live wall contact corner");
}

void setup_collision_mixer(RaceWorldState& w, audio::AudioEngine& mixer) {
    if (!mixer.configure(44100, 6)) throw std::runtime_error("mixer");
    for (int i : {0, 3, 9}) {
        auto sample = std::make_shared<formats::SoundSampleData>();
        sample->length = 4;
        sample->pcm.resize(4);
        if (!w.sounds.banks.store(0, 2, i, sample)) throw std::runtime_error("collision bank");
    }
}

void dump_collision_voices(const RaceWorldState& w, const audio::AudioEngine& mixer) {
    for (auto slot : mixer.active_slots()) {
        const auto* voice = mixer.resolve((u32(slot) << 16) | 1);
        if (!voice) throw std::runtime_error("collision voice");
        for (int i : {0, 3, 9})
            if (voice->sample == w.sounds.collision(i))
                std::cout << ' ' << i << ' ' << voice->volume << ' ' << voice->frequency;
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--dispatch") {
        RdWheelEffects car{};
        car.speed = 300;
        car.surface[2] = 4;
        car.landing = 1;
        car.force_dirt = 1;
        car.wheel_z[0] = 3;
        u32 seed;
        while (std::cin >> car.wrecked >> car.submerged >> car.rolling >> seed) {
            SceneryParticle out[13]{};
            int calls = 0;
            auto skids = [](void* ctx) -> int { return ++*static_cast<int*>(ctx); };
            int count = rd_wheel_effects(&car, &seed, out, &calls, skids);
            std::cout << calls << ' ' << seed;
            for (int i = 0; i < count; ++i) {
                const auto& p = out[i];
                std::cout << ' ' << p.type << ' ' << p.pos_x << ' ' << p.pos_z << ' '
                          << p.vel_x << ' ' << p.vel_y << ' ' << p.vel_z << ' ' << p.field_2c;
            }
            std::cout << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--publish") {
        RaceWorldState w;
        w.racers.resize(3);
        w.results.leader = 2;
        auto& leader = w.racers[2];
        auto& second = w.racers[1];
        int kind, split, free, fill, low;
        RaceParticle p;
        p.lifetime = 123;
        while (std::cin >> kind >> p.position[0] >> p.position[2] >> leader.pos_x >> leader.pos_z >>
               second.pos_x >> second.pos_z >> split >> w.timing.finish >> w.pause.prompt >>
               free >> fill >> low) {
            w.settings.game_splitscreen = split;
            p.kind = RaceParticle::Kind(kind);
            auto& pool = w.scene.particle_pool;
            for (int i = 0; i < 200; ++i) {
                pool[i].lifetime = i < free ? 42 : 0;
                pool[i].kind = i == low || i == low + 1 ? RaceParticle::Kind::point : RaceParticle::Kind(fill);
            }
            bool accepted = w.publish_particle(p);
            int result = -1;
            for (int i = 0; i < 200; ++i) {
                if (pool[i].lifetime != 123) continue;
                if (result != -1 || pool[i].kind != p.kind || pool[i].position != p.position) return 1;
                result = i;
            }
            if (accepted != (result >= 0)) return 1;
            std::cout << result << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--tire") {
        RaceWorldState w;
        w.players.resize(1);
        w.racers.resize(1);
        w.physics.resize(1);
        w.wheel_surfaces.resize(1);
        auto& r = w.racers[0];
        auto& wheels = w.wheel_surfaces[0];
        w.physics[0].rear_point = {-2.5, 3.125};
        r.pos_y = 1.25;
        while (std::cin >> wheels[2].hit.material >> wheels[3].hit.material >> r.speed_metric >>
               r.airborne >> w.ai_random) {
            w.scene.particle_pool.fill({});
            w.wheel_particles(0);
            std::cout << w.ai_random;
            for (const auto& p : w.scene.particle_pool) {
                if (!p.lifetime) break;
                if (p.kind != RaceParticle::Kind::smoke) return 1;
                for (auto v : p.position) std::cout << ' ' << v;
                for (auto v : p.velocity) std::cout << ' ' << v;
                std::cout << ' ' << p.drag << ' ' << p.gravity << ' ' << p.texture << ' ' << p.frame
                          << ' ' << p.frame_step << ' ' << p.size << ' ' << p.growth << ' ' << p.lifetime;
            }
            std::cout << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--steer") {
        RdSteering s{};
        int steer;
        std::cout << std::setprecision(17);
        while (std::cin >> s.model >> s.kind >> s.override_8 >> s.control_a8 >> s.filtered_b0 >>
               s.speed >> s.scale_148 >> s.steering >> steer) {
            rd_steer(&s, steer);
            std::cout << s.filtered_b0 << ' ' << s.steering << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--transmission") {
        i16 first[200], second[200];
        for (int j = 0; j < 200; ++j) {
            first[j] = j % 3 - 1;
            second[j] = 0;
        }
        int op, throttle, brake;
        RdTransmission t{};
        while (std::cin >> op >> t.speed >> t.angle >> t.gear >> t.counter >> t.limit >> t.ai
                        >> t.finished >> t.finish_gate >> t.elapsed >> t.countdown >> throttle >> brake) {
            t.rear_x = -13.75;
            t.rear_z = 23.5;
            t.rank = 2;
            t.count = 7;
            t.finish_time = 3;
            t.sounds = t.drift_mode = 0;
            t.sound_x = t.sound_z = 0;
            t.event_2f8 = 4;
            if (op == 0) rd_select_gear(&t, first, second);
            if (op == 1) rd_brake(&t, brake);
            if (op == 2) rd_drive_direction(&t, throttle, brake);
            std::cout << t.gear << ' ' << t.counter << ' ' << t.drift_mode << ' ' << t.event_2f8
                      << ' ' << t.sounds << ' ' << t.sound_x << ' ' << t.sound_z << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--suspension") {
        RaceWorldState w;
        w.players.resize(1);
        w.racers.resize(1);
        w.physics.resize(1);
        w.wheel_surfaces.resize(1);
        auto& r = w.racers[0];
        auto& p = w.physics[0];
        auto& driver = w.players[0];
        auto& wheels = w.wheel_surfaces[0];
        bool remote;
        std::cout << std::setprecision(17);
        while (std::cin >> remote >> driver.car_model_id >> driver.controller_kind >>
               w.settings.difficulty_tier >> r.speed_metric >> r.pos_y >> r.airborne >> p.raised_terrain >> r.spin_ticks) {
            w.models.at(driver.car_model_id).bounds = {-40, 40, -20, 20};
            r.ground_y = -4;
            r.vel_y = 3;
            r.pitch = r.roll = 0;
            r.grip = .4;
            p.traction_coefficient = p.resistance_coefficient = 4.2;
            auto outer = wheels;
            p.half_footprint = false;
            for (auto& wheel : outer) {
                if (!(std::cin >> wheel.hit.material >> wheel.height)) return 1;
                if (!remote && wheel.hit.material > 19) p.half_footprint = true;
            }
            for (auto& wheel : wheels)
                if (!(std::cin >> wheel.hit.material >> wheel.height >> wheel.cached_material)) return 1;
            w.resolve_suspension(0, outer, remote);
            if (remote) w.apply_terrain(0, 0, true);
            std::cout << r.spin_ticks << ' ' << p.check_wall << ' ' << p.raised_terrain << ' ' << r.ground_y << ' ' << r.pitch
                      << ' ' << r.roll << ' ' << r.grip << ' ' << p.traction_coefficient << ' '
                      << p.resistance_coefficient;
            for (const auto& wheel : wheels) std::cout << ' ' << wheel.cached_material;
            std::cout << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--contact-effects") {
        int timer;
        double vy, impact, x, z;
        while (std::cin >> timer >> vy >> impact >> x >> z) {
            RaceWorldState w;
            w.racers.resize(1);
            w.physics.resize(1);
            auto& r = w.racers[0];
            r.landing_impact = timer;
            r.vel_y = vy;
            r.pos_x = x;
            r.pos_z = z;
            auto& p = w.physics[0];
            p.impact = impact;
            p.check_wall = true;
            audio::AudioEngine mixer;
            setup_collision_mixer(w, mixer);
            w.step_landing_contact(0, &mixer);
            w.finish_wall_contact(0, &mixer);
            if (p.impact || p.check_wall) return 1;
            std::cout << r.landing_impact;
            dump_collision_voices(w, mixer);
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--pair-effects") {
        double impact, contact, speed;
        int leader, split, merged, finished, track, camera, seed, fill;
        while (std::cin >> impact >> contact >> speed >> seed >> leader >> split >> merged >> finished
                        >> track >> camera >> fill) {
            RaceWorldState w;
            w.physics.resize(3);
            w.racers.resize(3);
            w.ai_random = seed;
            w.results.leader = leader;
            w.settings.game_splitscreen = split;
            w.timing.merged_view = merged;
            w.timing.finish = finished ? 120 : 0;
            w.track.index = track;
            w.results.angle = camera;
            for (int i = 0; i < 3; ++i) {
                auto& r = w.racers[i];
                r.pos_x = -2.751 * i;
                r.pos_y = 8.125 * i;
                r.pos_z = 3.501 * i;
                r.has_quit_or_finished = finished;
                auto& p = w.physics[i];
                p.midpoint_velocity = {speed * i, -speed * (i + 1)};
                p.impact = i == 1 ? impact : 0;
                p.contact_x = contact * i;
                p.contact_z = 2.123 * i;
            }
            audio::AudioEngine mixer;
            setup_collision_mixer(w, mixer);
            if (fill) {
                RaceParticle occupied;
                occupied.lifetime = 60;
                occupied.kind = fill == 1 ? RaceParticle::Kind::smoke : RaceParticle::Kind::wreck;
                w.scene.particle_pool.fill(occupied);
            }
            w.pair_effects(1, 2, &mixer);
            std::cout << w.ai_random;
            dump_collision_voices(w, mixer);
            for (const auto& p : w.scene.particle_pool) {
                if (!p.lifetime) continue;
                if (p.kind != RaceParticle::Kind::debris) {
                    if (!fill || p.lifetime != 60) return 1;
                    continue;
                }
                if (&p - w.scene.particle_pool.data() >= 6) return 1;
                std::cout << " 5";
                for (int v : p.position) std::cout << ' ' << v;
                for (int v : p.velocity) std::cout << ' ' << v;
                std::cout << ' ' << p.drag << ' ' << p.gravity;
                for (int v : p.rotation) std::cout << ' ' << v;
                for (int v : p.spin) std::cout << ' ' << v;
                std::cout << ' ' << p.material << ' ' << p.texture - 4 << ' ' << p.fiery_trail
                          << ' ' << p.age << ' ' << p.lifetime;
            }
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--environment") {
        RaceWorldState w;
        gfx::LisaSystem lisa;
        w.racers.resize(1);
        w.scene.placements.resize(1);
        w.scene.placements[0].position = {-10, 7, 20};
        w.track.animations.offsets.resize(1);
        w.scene.environment.resize(1);
        auto& source = w.scene.environment[0];
        while (std::cin >> source.kind >> source.timer >> w.ai_random >> w.settings.tire_smoke_enabled >>
               w.settings.obstacles_enabled >> w.settings.game_mode >> w.track.animations.offsets[0]) {
            w.scene.particle_pool.fill({});
            w.timing.delta = 1.1;
            w.emitter_accumulator = 0;
            if (!w.update_emitters(lisa)) return 1;
            const auto& p = w.scene.particle_pool[0];
            std::cout << source.timer << ' ' << w.ai_random;
            if (p.lifetime) {
                for (auto v : p.position) std::cout << ' ' << v;
                for (auto v : p.velocity) std::cout << ' ' << v;
                std::cout << ' ' << p.drag << ' ' << p.gravity << ' ' << p.texture << ' ' << p.frame << ' '
                          << p.frame_step << ' ' << p.size << ' ' << p.growth << ' ' << p.first_frame
                          << ' ' << p.lifetime;
            }
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--emitters") {
        RaceWorldState w;
        gfx::LisaSystem lisa;
        w.racers.resize(1);
        w.scene.placements.resize(1);
        w.scene.placements[0].position = {-10, 7, 20};
        w.scene.particles.resize(1);
        auto& source = w.scene.particles[0];
        while (std::cin >> source.kind >> source.timer >> source.phase >> w.ai_random) {
            w.scene.particle_pool.fill({});
            w.timing.delta = 1.1;
            w.emitter_accumulator = 0;
            if (!w.update_emitters(lisa)) return 1;
            std::cout << source.timer << ' ' << source.phase << ' ' << w.ai_random;
            for (const auto& p : w.scene.particle_pool) {
                if (!p.lifetime) continue;
                const bool spark = p.kind == RaceParticle::Kind::debris;
                std::cout << ' ' << (spark ? 5 : 1);
                for (auto v : p.position) std::cout << ' ' << v;
                for (auto v : p.velocity) std::cout << ' ' << v;
                std::cout << ' ' << p.drag << ' ' << p.gravity;
                if (spark) {
                    for (auto v : p.spin) std::cout << ' ' << v;
                    std::cout << ' ' << p.material;
                } else {
                    std::cout << ' ' << p.texture << ' ' << p.frame_step << ' ' << p.size << ' '
                              << p.growth << ' ' << p.first_frame;
                }
                std::cout << ' ' << p.lifetime;
            }
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--impact") {
        RaceWorldState w;
        w.racers.resize(1);
        w.physics.resize(1);
        w.physics[0].rear_point = {12, 22};
        auto& r = w.racers[0];
        int event;
        while (std::cin >> event >> r.pos_y) {
            r.wrecked = r.rolling = false;
            w.scene.particle_pool.fill({});
            w.apply_terrain(0, event);
            const auto& job = w.scene.particle_pool[0];
            if (job.kind != RaceParticle::Kind::wreck && job.kind != RaceParticle::Kind::tumble) return 1;
            std::cout << r.wrecked << ' ' << r.rolling << ' '
                      << (job.kind == RaceParticle::Kind::tumble ? 10 : 3);
            for (auto v : job.position) std::cout << ' ' << v;
            std::cout << ' ' << job.racer << ' ' << job.age << ' ' << job.lifetime << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--terrain") {
        RaceWorldState w;
        w.racers.resize(1);
        w.physics.resize(1);
        auto& r = w.racers[0];
        int event;
        std::cout << std::setprecision(17);
        while (std::cin >> event >> r.spin_ticks >> r.crushed_ticks >> r.vel_y >> w.ai_random) {
            r.airborne = 0;
            r.roll = .1;
            w.physics[0].yaw_rate = 10;
            w.apply_terrain(0, event);
            std::cout << r.spin_ticks << ' ' << r.roll << ' ' << r.crushed_ticks << ' ' << r.vel_y
                      << ' ' << r.airborne << ' ' << w.physics[0].yaw_rate << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--turbo-audio") {
        RaceWorldState w;
        w.racers.resize(3);
        w.physics.resize(3);
        w.players.resize(3);
        for (int i = 0; i < 16; ++i) {
            auto sample = std::make_shared<formats::SoundSampleData>();
            sample->length = 4;
            sample->pcm.resize(4);
            sample->sample_rate = 16000;
            sample->loop_length = 4;
            if (!w.sounds.banks.store(0, 3, i, sample)) return 1;
        }
        for (int model = 0; model < 11; ++model) {
            audio::AudioEngine mixer;
            if (!mixer.configure(44100, 6)) return 1;
            w.players[0].car_model_id = model;
            auto& r = w.racers[0];
            r.turbo_voice = r.siren_voice = 0;
            r.turbo_charge = 100;
            w.physics[0].rear_point = {300.8, -400.1};
            w.update_turbo(0, 2, &mixer);
            const u32 siren = r.siren_voice;
            w.update_turbo(0, 2, &mixer);
            if (siren != r.siren_voice || bool(siren) != (model == 3)) return 1;
            int specific = 0, loops = 0;
            for (auto slot : mixer.active_slots()) {
                const auto* voice = mixer.resolve((u32(slot) << 16) | 1);
                if (!voice) return 1;
                if (voice->sample == w.sounds.boost(model + 4)) {
                    ++specific;
                    if (voice->frequency != 22000 || voice->volume != 48059) return 1;
                }
                if (voice->sample == w.sounds.boost(3)) {
                    ++loops;
                    if (voice->loop_remaining != 1 || voice->frequency != 16000 ||
                        voice->volume != 0xe000) return 1;
                }
            }
            if (specific != 2 || loops != (model == 3)) return 1;
        }
        w.players[0].car_model_id = 0;
        w.physics[0].rear_point = {};
        int index, action;
        while (std::cin >> index >> action) {
            audio::AudioEngine mixer;
            if (!mixer.configure(44100, 6)) return 1;
            auto& r = w.racers[index];
            if (!(std::cin >> r.turbo_charge >> w.timing.countdown >> r.turbo_active >> r.turbo_cooldown
                  >> r.has_quit_or_finished >> w.players[index].controller_kind >> w.settings.game_splitscreen
                  >> r.turbo_pending)) return 1;
            r.turbo_counter = 0;
            r.turbo_voice = mixer.play(w.sounds.boost(1), {5000, 22050});
            const u32 previous = r.turbo_voice;
            w.update_turbo(index, action, &mixer);
            const auto* old = mixer.resolve(previous);
            const auto* voice = mixer.resolve(r.turbo_voice);
            if (!voice) return 1;
            int sample = -1;
            if (previous != r.turbo_voice)
                for (int i : {0, 1, 2, 15})
                    if (voice->sample == w.sounds.boost(i)) sample = i;
            std::cout << r.turbo_active << ' ' << r.turbo_cooldown << ' ' << (old ? old->frequency : 0)
                      << ' ' << sample << ' ' << voice->volume << ' ' << voice->frequency
                      << ' ' << r.turbo_pending << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--turbo") {
        RaceWorldState w;
        w.racers.resize(1);
        w.physics.resize(1);
        w.players.resize(1);
        auto& r = w.racers[0];
        auto& p = w.physics[0];
        auto& driver = w.players[0];
        std::cout << std::setprecision(17);
        while (std::cin >> r.turbo_active >> r.turbo_charge >> driver.car_model_id >> p.speed >>
               driver.controller_kind >> r.yaw) {
            p.velocity_x = 1;
            p.velocity_z = 2;
            p.engine_force = 100;
            w.update_turbo(0, 0);
            std::cout << r.turbo_charge << ' ' << r.turbo_active << ' ' << p.velocity_x << ' '
                      << p.velocity_z << ' ' << p.engine_force << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--walls") {
        std::cout << std::setprecision(17);
        RacerPhysics p;
        p.mass = 1200;
        p.bounds = {-2, 2, -1, 1};
        int n;
        while (std::cin >> p.angle >> p.yaw_rate >> p.velocity_x >> p.velocity_z >> p.footprint_scale >>
               n) {
            if (n < 0 || n > 500) return 1;
            p.pos_x = p.pos_z = p.impact = p.last_wall_impact = 0;
            p.edges.resize(n);
            for (auto& e : p.edges)
                if (!(std::cin >> e.x1 >> e.z1 >> e.x2 >> e.z2)) return 1;
            std::cout << p.collide_walls();
            if (p.impact != p.last_wall_impact) return 1;
            for (auto v : {p.pos_x, p.pos_z, p.velocity_x, p.velocity_z, p.yaw_rate, p.last_wall_impact})
                std::cout << ' ' << v;
            std::cout << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--pairs") {
        auto read = [](RacerPhysics& p) -> bool {
            return bool(std::cin >> p.mass >> p.inertia >> p.restitution >> p.angle >> p.yaw_rate >>
                        p.pos_x >> p.pos_z >> p.velocity_x >> p.velocity_z >> p.bounds[0] >> p.bounds[1] >>
                        p.bounds[2] >> p.bounds[3]);
        };
        RacerPhysics a, b;
        std::cout << std::setprecision(17);
        while (read(a) && read(b)) {
            if (!(std::cin >> a.footprint_scale >> b.footprint_scale)) return 1;
            const auto corners = a.collision_body();
            std::cout << a.collide_with(b);
            for (const auto& p : {a, b})
                for (auto x : {p.pos_x, p.pos_z, p.velocity_x, p.velocity_z, p.yaw_rate, p.impact,
                               p.contact_x, p.contact_z})
                    std::cout << ' ' << x;
            for (const auto& pt : corners.unscaled) std::cout << ' ' << pt.x << ' ' << pt.z;
            for (const auto& pt : corners.scaled) std::cout << ' ' << pt.x << ' ' << pt.z;
            // Keep both post-pair bodies alive through the wall pass.
            for (auto* p : {&a, &b}) {
                p->edges.resize(2);
                for (auto& e : p->edges)
                    if (!(std::cin >> e.x1 >> e.z1 >> e.x2 >> e.z2)) return 1;
                std::cout << ' ' << p->collide_walls();
                for (auto x : {p->pos_x, p->pos_z, p->velocity_x, p->velocity_z, p->yaw_rate,
                               p->impact, p->contact_x, p->contact_z})
                    std::cout << ' ' << x;
            }
            std::cout << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--motion") {
        RacerState r;
        RacerPhysics p;
        int index, mode, kind, front, rear;
        std::cout << std::setprecision(17);
        while (std::cin >> index >> mode >> kind >> front >> rear >> p.angle >> p.pos_x >> p.pos_z >>
               p.speed >> p.smoothed_steering >> r.pos_x >> r.pos_z >> r.vel_x >> r.vel_z >>
               p.rear_point[0] >> p.rear_point[1] >> p.front_point[0] >> p.front_point[1] >>
               r.rear_slip_angle >> p.front_slip_angle >> r.skid_ticks) {
            p.publish_motion(r, index, mode, kind, front, rear);
            p.snapshot_midpoint();
            for (auto x : {r.pos_x, r.pos_z, r.vel_x, r.vel_z, r.previous_dx, r.previous_dz,
                           p.rear_point[0], p.rear_point[1], p.rear_delta[0], p.rear_delta[1],
                           p.front_point[0], p.front_point[1], p.front_delta[0], p.front_delta[1],
                           r.rear_slip_angle, p.front_slip_angle, r.yaw, r.motion_heading, r.speed_metric,
                           p.midpoint_velocity[0], p.midpoint_velocity[1]})
                std::cout << x << ' ';
            std::cout << r.skid_ticks << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--visual-ticks") {
        RaceWorldState w;
        gfx::LisaSystem lisa;
        w.racers.resize(1);
        auto& r = w.racers[0];
        std::cout << std::setprecision(17);
        while (std::cin >> w.emitter_accumulator >> w.timing.delta >> r.spin_ticks >> r.pitch >>
               r.roll >> r.lateral_lean >> r.longitudinal_lean >> r.body_pitch >> r.body_roll) {
            if (!w.update_emitters(lisa)) return 1;
            std::cout << w.emitter_accumulator << ' ' << r.body_pitch << ' ' << r.body_roll << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--lean") {
        RacerState r;
        std::cout << std::setprecision(17);
        while (std::cin >> r.vel_x >> r.vel_z >> r.previous_dx >> r.previous_dz >> r.yaw >>
               r.lateral_lean >> r.longitudinal_lean >> r.pitch >> r.roll >> r.body_pitch >> r.body_roll) {
            r.damp_body();
            r.ease_body_angles();
            std::cout << r.lateral_lean << ' ' << r.longitudinal_lean << ' ' << r.body_pitch << ' '
                      << r.body_roll << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--damage") {
        RaceWorldState w;
        w.racers.resize(3);
        w.physics.resize(3);
        w.wheel_surfaces.resize(3);
        int index, free;
        auto& leader = w.racers[0];
        std::cout << std::setprecision(17);
        while (std::cin >> index >> free >> leader.has_quit_or_finished >> leader.follow_finished) {
            if (index < 0 || index >= 3 || free < 0 || free > 2) return 1;
            for (int i = 0; i < 3; ++i) w.racers[i].pos_y = i + 7;
            auto& r = w.racers[index];
            double previous;
            if (!(std::cin >> r.pos_y >> r.vel_y >> previous >> r.ground_y >> r.speed_metric >>
                  r.airborne >> w.wheel_surfaces[index][0].hit.material >> w.physics[index].raised_terrain))
                return 1;
            w.physics[index].rear_point = {12.75, -22.5};
            w.scene.particle_pool.fill({});
            for (auto& job : std::span(w.scene.particle_pool).subspan(free)) {
                job.kind = RaceParticle::Kind::wreck;
                job.lifetime = 80;
            }
            r.wrecked = r.submerged = false;
            r.start_signal = 3;
            r.landing_impact = 0;
            const int volume = w.step_vertical(index, previous);
            std::cout << r.wrecked << ' ' << r.submerged << ' ' << volume << ' ' << r.start_signal
                      << ' ' << r.speed_metric;
            for (const auto& car : w.racers) std::cout << ' ' << car.pos_y;
            for (const auto& job : std::span(w.scene.particle_pool).subspan(free))
                if (job.position[0] || job.kind != RaceParticle::Kind::wreck) return 1;
            for (const auto& job : std::span(w.scene.particle_pool).first(free)) {
                if (!job.lifetime) continue;
                std::cout << ' ' << (job.kind == RaceParticle::Kind::wreck ? 3 : 7);
                for (auto v : job.position) std::cout << ' ' << v;
                std::cout << ' ' << job.racer << ' ' << job.age << ' ' << job.lifetime;
            }
            std::cout << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--vertical") {
        RaceWorldState world;
        world.racers.resize(1);
        world.physics.resize(1);
        world.wheel_surfaces.resize(1);
        auto& car = world.racers[0];
        double previous;
        int steps;
        std::cout << std::setprecision(17);
        while (std::cin >> steps >> car.pos_y >> car.vel_y >> previous >> car.ground_y >>
               car.speed_metric >> car.airborne >> car.landing_impact) {
            for (int step = 0; step < steps; ++step) {
                world.step_vertical(0, previous);
                previous = car.ground_y;
                std::cout << car.pos_y << ' ' << car.vel_y << ' ' << car.airborne << ' '
                          << car.landing_impact << '\n';
            }
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--powertrain") {
        int throttle, mode, boost, varying;
        std::cout << std::setprecision(17);
        while (std::cin >> throttle >> mode) {
            RaceWorldState w;
            w.racers.resize(4);
            auto& r = w.racers[0];
            auto& d = w.players.emplace_back();
            auto& p = w.physics.emplace_back();
            if (!(std::cin >> r.gear >> p.speed >> w.timing.countdown >> d.input_device >>
                  d.controller_kind >> r.rear_slip_angle >> r.speed_metric >> boost >> w.timing.elapsed >>
                  r.has_quit_or_finished >> w.timing.seconds >> r.skidding >> d.car_model_id >>
                  w.settings.difficulty_tier >> w.settings.game_mode >> r.airborne >> p.traction_limited >>
                  r.follow_finished >> r.torque_bonus >> r.low_torque_ticks >> r.rank_boost >>
                  r.last_boost >> r.current_standing_rank >> varying))
                return 1;
            for (int m = 0; m < 11; ++m)
                for (int g = 0; g < 3; ++g)
                    for (int j = 0; j < 200; ++j)
                        w.models[m].torque[g][j] = varying ? (m * 7 + g * 13 + j) % 101 - 25 : 50;
            w.ai_stats.emplace_back().rank_adjustment = 10;
            r.finish_position = 1;
            r.race_time_snapshot = 5;
            r.rpm = 10;
            p.engine_force = 100;
            w.update_powertrain(0, throttle, mode, boost);
            std::cout << p.engine_force << ' ' << r.rpm << ' ' << r.rank_boost << ' ' << r.high_throttle
                      << ' ' << r.skid_ticks << ' ' << r.torque_bonus << ' ' << r.low_torque_ticks << ' '
                      << r.last_boost << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    RaceWorldState w;
    auto& r = w.racers.emplace_back();
    auto& car = w.physics.emplace_back();
    w.players.emplace_back();
    w.ai_stats.emplace_back();
    w.settings.difficulty_tier = 1;
    w.timing.countdown = -1;
    r.gear = 1;
    car.speed = 10;
    w.models[0].torque[1][31] = 20;
    w.update_powertrain(0, 100, false);
    if (car.engine_force != 4000) throw std::runtime_error("tier speed bin");
    r.rear_slip_angle = 3;
    r.speed_metric = 36;
    for (int i = 0; i < 15; ++i)
        w.update_powertrain(0, 100, false);
    if (r.torque_bonus != 1 || r.low_torque_ticks || r.skid_ticks != 10)
        throw std::runtime_error("low torque recovery");
    r.rear_slip_angle = 0;
    car.traction_limited = true;
    w.update_powertrain(0, 100, false);
    if (r.torque_bonus || r.skid_ticks != 30) throw std::runtime_error("traction loss");
    // The first follow-camera step may reuse the last local command before
    // the AI cursor selects this slot. Automatic shifting overrides manual mode.
    input::InputState keys;
    w.players[0].auto_accelerate = 1;
    w.players[0].gearbox_or_status = 0;
    w.apply_controls(0, {}, keys, nullptr);
    if (w.ai_stats[0].controls.throttle != 100) throw std::runtime_error("local control cache");
    w.players[0].auto_accelerate = 0;
    r.has_quit_or_finished = 1;
    r.follow_finished = true;
    r.gear = 0;
    r.shift_counter = 30;
    w.apply_controls(0, w.ai_stats[0].controls, keys, nullptr, true);
    if (!r.gear || w.ai_stats[0].controls.throttle != 100)
        throw std::runtime_error("finish control handoff");
    RacerPhysics first;
    first.mass = 1000;
    first.bounds = {-2, 2, -1, 1};
    for (int speed : {10, 20}) {
        RaceWorldState pair;
        pair.racers.resize(2);
        pair.racers[1].pos_x = 80;
        pair.physics.assign(2, first);
        pair.physics[1].pos_x = 3.8;
        pair.physics[1].pos_z = .1;
        // A finish flag alone does not disable pair contacts.
        pair.racers[0].has_quit_or_finished = speed == 20;
        pair.physics[0].velocity_x = speed;
        pair.collide_cars();
        if (!pair.physics[0].pair_contacts || pair.scene.particle_pool[5].lifetime != (speed == 20 ? 15 : 0))
            throw std::runtime_error("collision particle threshold");
    }
    auto second = first;
    second.pos_x = 3.8;
    second.pos_z = .1;
    first.velocity_x = 20;
    if (!first.collide_with(second) || second.velocity_x <= 0 || first.impact != second.impact)
        throw std::runtime_error("pair impulse");
    second.pos_x = 20;
    if (first.collide_with(second) || first.impact || second.contact_x || first.last_impact <= 0)
        throw std::runtime_error("pair separation");
    check_live_integration();
    check_live_drift_integration();
    check_live_grip_integration();
    check_live_airborne_integration();
    check_live_pair_center();
    check_live_wall_contact();
    check_live_contact_corner();
    check_suspension_fallback_ground();
    RaceWorldState jump;
    jump.racers.resize(1);
    jump.physics.resize(1);
    jump.wheel_surfaces.resize(1);
    auto& falling = jump.racers[0];
    falling.pos_y = 200;
    falling.airborne = 1;
    int steps = 0;
    while (falling.airborne && steps++ < 100)
        jump.step_vertical(0, 0);
    if (falling.pos_y != 5 || falling.vel_y >= 0 || !falling.landing_impact)
        throw std::runtime_error("hard landing");
    jump.step_vertical(0, 0);
    if (falling.pos_y <= 5) throw std::runtime_error("rebound");
    RacerPhysics p;
    if (argc == 2 && std::string_view(argv[1]) == "--dump") {
        bool air;
        double scale;
        int frames;
        std::cout << std::setprecision(17);
        while (std::cin >> frames >> air >> scale >> p.mass >> p.inertia >> p.restitution >>
               p.front_length >> p.rear_length >> p.angle >> p.yaw_rate >> p.pos_x >> p.pos_z >>
               p.velocity_x >> p.velocity_z >> p.traction_force >> p.resistance_force >>
               p.smoothed_steering >> p.pitch >> p.roll >> p.traction_coefficient >>
               p.resistance_coefficient >> p.engine_force >> p.drift_mode >>
               p.lateral_velocity) {
            for (int i = 0; i < frames; ++i) {
                p.integrate(air, scale);
                std::cout << p.angle << ' ' << p.yaw_rate << ' ' << p.pos_x << ' ' << p.pos_z << ' '
                          << p.velocity_x << ' ' << p.velocity_z << ' ' << p.speed << ' '
                          << p.lateral_velocity << ' ' << p.traction_force << ' ' << p.resistance_force
                          << ' ' << p.traction_limited << '\n';
            }
        }
        return std::cin.eof() ? 0 : 1;
    }
    p.mass = 1000;
    p.front_length = p.rear_length = 1;
    p.engine_force = 50000;
    p.integrate(false, 1);
    if (!p.traction_limited || p.speed != 0 || p.pos_x <= 0) throw std::runtime_error("launch");
    const auto vx = p.velocity_x;
    p.integrate(true, 4);
    if (p.velocity_x != vx || p.traction_force != 0 || p.speed != vx) throw std::runtime_error("airborne");
    p.drift_mode = true;
    p.integrate(false, 1);
    if (p.velocity_x >= vx || p.traction_limited) throw std::runtime_error("drift");
}
