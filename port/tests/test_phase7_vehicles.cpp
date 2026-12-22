#include "headless_backend.hpp"
#include <bit>
#include <cstring>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {
using namespace rd;
void check(bool condition) {
    if (!condition) throw std::runtime_error("vehicle setup check failed");
}

RaceWorldState fixture(int count, int style, int locals, int model, int x, int y, int z, double angle) {
    RaceWorldState w;
    w.settings.difficulty_tier = style;
    w.track.placements.objects.push_back({0, 0, x, y, z});
    w.track.sequence.push_back({{0, angle}, {}});
    for (int i = 0; i < count; ++i) {
        GamePlayerDescriptor p;
        p.car_model_id = i ? i : model;
        p.controller_kind = i < locals ? 0 : 1;
        w.players.push_back(p);
        w.settings.driver_order[i] = count - 1 - i;
    }
    return w;
}
void vertices(const formats::MshSubmesh& mesh) {
    for (auto v : mesh.vertices)
        std::cout << v.x << ' ' << v.y << ' ' << v.z << ' ';
    std::cout << '\n';
}
void dump(const RaceWorldState& w) {
    std::cout << std::setprecision(17);
    for (std::size_t i = 0; i < w.players.size(); ++i) {
        auto& r = w.racers[i];
        auto& p = w.physics[i];
        auto& c = w.cameras[i];
        std::cout << w.players[i].car_model_id << ' ' << w.ai_stats[i].rank_adjustment << ' '
                  << r.current_standing_rank << ' ' << r.gear;
        for (auto v : {r.pos_x, r.pos_y, r.pos_z, r.yaw, r.turbo_charge, p.mass, p.front_length,
                       p.rear_length, p.pos_x, p.pos_z, p.rear_point[0], p.rear_point[1], p.front_point[0],
                       p.front_point[1], c.cam_height, c.cam_pos[0], c.cam_pos[1], c.cam_pos[2]})
            std::cout << ' ' << v;
        for (auto v : p.bounds)
            std::cout << ' ' << v;
        std::cout << '\n';
        for (auto& wheel : w.models[w.players[i].car_model_id].wheels)
            vertices(wheel.mesh);
    }
    for (auto& model : w.models) {
        vertices(model.body);
        for (auto& wheel : model.wheels)
            std::cout << wheel.offset_x << ' ' << wheel.offset_z << ' ';
        for (auto& curve : model.torque)
            for (auto v : curve)
                std::cout << v << ' ';
        std::cout << '\n';
    }
}
} // namespace

int main(int argc, char** argv) {
    const std::filesystem::path root = "build/port-assets/data";
    headless::PosixCaseInsensitiveVfs fs(root);
    if (argc == 2 && std::string_view(argv[1]) == "--rosters") {
        int count, style;
        auto race = fixture(1, 0, 1, 0, 0, 0, 0, 0);
        int origin;
        while (std::cin >> count >> style >> origin) {
            race.track.placements.objects[0].pos_x = origin;
            race.track.sequence[0].forward.angle = 0.37;
            check(count >= 1 && count <= 8);
            race.players.resize(count);
            race.settings.difficulty_tier = style;
            for (auto& player : race.players) {
                check(bool(std::cin >> player.car_model_id >> player.controller_kind));
                player.driver_name.fill('X');
            }
            check(race.setup_vehicles(fs));
            std::cout << std::bit_cast<u64>(race.racers[0].pos_x) << ' ' << race.ai_random << '\n';
            for (std::size_t i = 0; i < race.players.size(); ++i) {
                const auto& player = race.players[i];
                const auto& stats = race.ai_stats[i];
                std::cout << player.car_model_id << ' ' << stats.rank_adjustment;
                for (auto c : player.driver_name) std::cout << ' ' << int(c);
                // Repack only the last two naturally aligned doubles.
                static_assert(offsetof(RdSplineStats, prev_section_index) == 104);
                std::array<u8, 124> row;
                std::memcpy(row.data(), static_cast<const RdSplineStats*>(&stats), 108);
                std::memcpy(row.data() + 108, &stats.fork_random_roll, 8);
                std::memcpy(row.data() + 116, &stats.smoothed_steering, 8);
                for (auto byte : row) std::cout << ' ' << int(byte);
                std::cout << '\n';
            }
            for (auto value : race.model_passing) std::cout << std::bit_cast<u64>(value) << ' ';
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && (std::string_view(argv[1]) == "--dump" || std::string_view(argv[1]) == "--tall")) {
        int count, style, locals, model, x, y, z, slot;
        double angle;
        while (std::cin >> count >> style >> locals >> model >> x >> y >> z >> angle >> slot) {
            check(count >= 1 && count <= 8);
            auto w = fixture(count, style, locals, model, x, y, z, angle);
            w.settings.driver_order[0] = slot;
            w.tall_cars = std::string_view(argv[1]) == "--tall";
            check(w.setup_vehicles(fs));
            dump(w);
        }
        return 0;
    }
    auto w = fixture(6, 0, 1, 1, 0, 0, 0, 1.5707963267949);
    headless::PosixCaseInsensitiveVfs absent({});
    check(!w.setup_vehicles(absent) && w.racers.empty() && !w.model_passing[6]);
    if (!std::filesystem::exists(root)) return 0;
    check(w.setup_vehicles(fs));
    check(w.players[1].car_model_id == 6 && std::string_view(w.players[1].driver_name.data()) == "MON");
    check(w.racers[0].pos_x == 25040 && w.racers[0].pos_z == 25540);
    check(w.racers[1].pos_z == 25660 && w.physics[1].mass == 1000);
    // A second race reuses the model table, but another engine starts
    // from the retail defaults even when both games are alive.
    auto fresh = fixture(2, 1, 2, 0, 0, 0, 0, 0.);
    fresh.players[1].car_model_id = 6;
    w.players = fresh.players;
    w.settings = fresh.settings;
    check(w.setup_vehicles(fs) && fresh.setup_vehicles(fs));
    check(w.ai_stats[1].tuning_params[5] == .4 && fresh.ai_stats[1].tuning_params[5] == .5);
    for (auto& m : w.models) {
        for (auto v : m.body.vertices)
            check(v.y <= 0);
        for (auto& wheel : m.wheels)
            check(!wheel.mesh.vertices.empty());
    }
}
