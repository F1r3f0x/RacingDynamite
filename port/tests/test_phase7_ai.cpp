#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <rd/core/context.hpp>
using namespace rd;
int main(int argc, char** argv) {
    RaceWorldState w;
    const bool course = argc == 5;
    if (course) {
        auto read = [](const char* path) {
            std::ifstream file(path, std::ios::binary);
            return std::vector<u8>(std::istreambuf_iterator<char>(file), {});
        };
        w.track.index = std::stoi(argv[4]);
        if (!formats::load_plc_file(read(argv[1]), w.track.placements)) return 5;
        w.track.attributes = formats::unpack_plc_segments(w.track.placements);
        w.track.meshes = read(argv[2]);
        if (!w.track.build_road_sequence() || !formats::load_tri_file(read(argv[3]), w.track.road) ||
            !w.track.build_splines()) return 6;
    }
    int id = 0, sec = 10, prev = 10, model = 0, tier = 0, n = 1, ticks = 0, timer = 0, split = 0,
        second = 0;
    u32 seed = 1;
    double speed = 20, metric = 50, charge = 0, x = 5000, z = 5000, progress = 0;
    do {
        if (argc > 1 && !(std::cin >> id >> sec >> prev >> model >> tier >> seed >> speed >> metric >>
                          charge >> n >> x >> z >> progress >> ticks >> timer >> split >> second))
            break;
        double px = std::abs(sec) * 40, pz = 0, yaw = .2, motion = .3;
        if (course) {
            if (id != w.track.index || !(std::cin >> px >> pz >> yaw >> motion)) return 7;
        } else {
            w = {};
            w.track.index = id;
            w.track.sequence.resize(160);
            w.track.splines.resize(160);
            for (int j = 0; j < 160; ++j) {
                auto& row = w.track.splines[j];
                auto& node = row[0];
                node.kind = SplineNode::Kind::road;
                node.start = {j * 40, j, -10};
                node.end = {j * 40, 0, 10};
                node.inset = {j * 40, -20, j * 40, 20};
                node.tag = 1;
                node.heading[1] = float(.1 * (j % 6));
                if (j == std::abs(sec)) node.split = i8(split);
                if (second) row[1] = node;
            }
        }
        w.ai_stats.clear();
        w.ai_random = seed;
        w.settings.difficulty_tier = tier;
        w.racers.resize(n);
        w.players.resize(n);
        w.physics.resize(n);
        w.ai_stats.resize(n);
        auto& r = w.racers[0];
        auto& a = w.ai_stats[0];
        w.players[0].car_model_id = model;
        r.road_section_index = sec;
        r.pos_x = px;
        r.pos_z = pz;
        r.yaw = yaw;
        r.motion_heading = motion;
        r.speed_metric = metric;
        r.turbo_charge = charge;
        r.transform_timer = timer;
        w.physics[0].speed = speed;
        w.physics[0].front_point = {px, pz};
        a.tuning_params[0] = .5;
        a.tuning_params[2] = .8;
        a.tuning_params[3] = .7;
        a.tuning_params[4] = .6;
        a.tuning_params[5] = .9;
        a.curve_influence = .5;
        a.slope_influence = .4;
        a.prev_section_index = prev;
        a.stuck_recovery_ticks = ticks;
        if (n > 1) {
            w.racers[1].pos_x = x;
            w.racers[1].pos_z = z;
            w.physics[1].rear_point = {x, z};
            w.ai_stats[1].segment_lateral_progress = progress;
        }
        if (!w.decide_ai(0)) return 1;
        auto c = a.controls;
        if (argc == 1) {
            if (c.throttle != 100 || c.brake || c.steering >= 0 || a.sight_lookahead != 8) return 2;
            w.physics[0].speed = 0;
            a.stuck_recovery_ticks = 60;
            if (!w.decide_ai(0) || a.controls.brake != 100 || a.controls.steering != 70) return 3;
            w.track.splines.clear();
            if (w.decide_ai(0)) return 4;
            break;
        }
        std::cout << std::setprecision(17) << a.last_throttle << ' ' << a.segment_lateral_progress << ' '
                  << a.stuck_recovery_ticks << ' ' << a.selected_fork_rail << ' ' << a.decision_point_mode
                  << ' ' << a.prev_section_index << ' ' << a.fork_random_roll << ' ' << a.smoothed_steering
                  << ' ' << c.throttle << ' ' << c.brake << ' ' << c.steering << ' ' << c.action;
        if (course) std::cout << ' ' << w.ai_random << ' ' << a.sight_lookahead;
        std::cout << '\n';
    } while (argc > 1);
}
