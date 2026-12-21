#include <iomanip>
#include <iostream>
#include <rd/core/context.hpp>
#include <stdexcept>

using namespace rd;

namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error("race timing check failed");
}
void run(int scenario, bool dump) {
    RaceWorldState w;
    PlatformState p;
    w.track.index = 0;
    w.settings.game_mode = scenario == 3 ? 3 : 2;
    w.settings.game_splitscreen = 1;
    w.settings.track_records[0][1].times[0] = 73.25;
    w.racers.resize(2);
    auto& first = w.racers[0];
    auto& second = w.racers[1];
    second.completed_laps = 3;
    second.lap_start = 0.5;
    p.last_frame_time_ms = 1000;
    w.begin_countdown(p);
    auto& t = w.timing;
    check(t.track_best == 73.25);
    t.trial_ticks = 1;
    for (int ms : {1000, 1016, 1027, 1028, 1060, 1100, 1320, 1350, 1390, 1500, 1800,
                   2200, 5000, 6500, 6555, 6556, 6588, 6620, 7000, 7200, 7250, 7300}) {
        p.last_frame_time_ms = ms;
        p.race_paused = (scenario == 1 && ms >= 1100 && ms < 1500);
        if (scenario == 2 && ms == 1060) t.skip = 1;
        if (ms == 7200) {
            first.has_quit_or_finished = second.has_quit_or_finished = 1;
            t.finish = 119.99;
        }
        if (ms == 7250) t.finish = 120;
        bool updated = w.advance_clock(p);
        if (ms == 1027) check(!updated && !t.updates);
        if (ms == 1028) check(updated && t.updates == 1);
        if (ms == 1060 && scenario == 2) check(t.skip == 2 && t.countdown == -1);
        if (ms == 7200) check(!t.merged_view);
        if (dump) {
            std::cout << std::setprecision(17) << ms << ' ' << updated << ' '
                      << p.timer_frame_delta_accumulator << ' ' << p.timer_frame_rate_estimate << ' '
                      << t.rate_sum << ' ' << t.samples << ' ' << t.origin_ms << ' ' << t.seconds << ' '
                      << t.delta << ' ' << t.elapsed << ' ' << t.countdown << ' ' << t.skip << ' '
                      << first.start_signal << ' ' << t.updates << ' ' << t.trial_ticks << ' '
                      << t.trial_limit << ' ' << t.merged_view;
            for (auto& r : w.racers)
                std::cout << ' ' << r.race_time_snapshot << ' ' << r.lap_elapsed;
            std::cout << '\n';
        }
    }
    check(t.trial_limit && t.merged_view && t.countdown == -1 && first.start_signal == 10);
    check((second.lap_elapsed != 0) == (scenario == 3));
}
} // namespace
int main(int argc, char** argv) {
    for (int i = 0; i < 4; ++i)
        run(i, argc == 2 && std::string_view(argv[1]) == "--dump");
}
