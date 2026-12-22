#include "../core/src/race/particle_c.h"
#include <rd/core/race/standings.h>
#include <bit>
#include <algorithm>
#include <deque>
#include <rd/core/hal/game_time.h>
#include <iomanip>
#include <iostream>
#include <limits>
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
    const int track = scenario < 4 ? 0 : (scenario - 4) / 9;
    const int count = scenario < 4 ? 2 : (scenario - 4) % 9;
    w.track.index = track;
    w.settings.game_mode = scenario < 4 ? (scenario == 3 ? 3 : 2) : track % 4;
    w.settings.game_splitscreen = count >= 2;
    w.settings.track_records[track][1].times[0] = 73.25 + track;
    w.racers.resize(count);
    for (int i = 0; i < count; ++i) {
        auto& r = w.racers[i];
        r.completed_laps = scenario < 4 ? 3*i : (i+track)%5;
        r.lap_start = i*0.5;
        r.has_quit_or_finished = i < 2 ? 0 : i%3;
        r.race_time_snapshot = 100+i;
        r.lap_elapsed = 200+i;
        r.lap_best = 300+i;
        r.splits = {400.+i, 500.+i, 600.+i};
    }
    p.last_frame_time_ms = 1000;
    w.begin_countdown(p);
    auto& t = w.timing;
    if (!count) {
        t.track_best = 17.5;
        w.reset_racer_timing(1234);
        check(t.track_best == 17.5);
        if (dump) std::cout << t.track_best << ' ' << t.origin_ms << '\n';
        return;
    }
    hal::Palette256 palette{};
    w.scene.weather.clear_palette[42].r = 101;
    auto& first = w.racers[0];
    check(t.track_best == 73.25 + track);
    t.trial_ticks = 1;
    const bool skip = scenario == 2 || (scenario >= 4 && track%2);
    for (int ms : {1000, 1016, 1027, 1028, 1060, 1100, 1320, 1350, 1390, 1500, 1800,
                   2200, 5000, 6500, 6555, 6556, 6588, 6620, 7000, 7200, 7250, 7300}) {
        p.last_frame_time_ms = ms;
        p.race_paused = (scenario == 1 && ms >= 1100 && ms < 1500);
        if (ms == 1060) {
            if (skip) t.skip = 1;
            for (auto& r : w.racers) {
                r.lap_best = 42;
                r.splits = {1, 2, 3};
            }
        }
        if (ms == 7200) {
            first.has_quit_or_finished = 1;
            if (count >= 2) w.racers[1].has_quit_or_finished = 1;
            t.finish = 119.99;
        }
        if (ms == 7250) t.finish = 120;
        palette[42].r = 0;
        w.raster.display_dirty = false;
        bool updated = w.advance_clock(p, palette);
        check(palette[42].r == (w.raster.display_dirty ? 101 : 0));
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
                      << t.trial_limit << ' ' << t.merged_view << ' ' << w.raster.display_dirty << ' ' << t.track_best;
            for (auto& r : w.racers)
                std::cout << ' ' << r.race_time_snapshot << ' ' << r.lap_elapsed << ' ' << r.lap_best
                          << ' ' << r.splits[0] << ' ' << r.splits[1] << ' ' << r.splits[2] << ' ' << r.lap_start;
            std::cout << '\n';
        }
    }
    check(t.trial_limit && t.merged_view == (count >= 2) && t.countdown == -1 && first.start_signal == 10);
    check(first.lap_best == (skip ? 42 : 0));
}
void check_messages() {
    RaceWorldState w;
    w.track.index = 0;
    w.settings.game_mode = 2;
    w.settings.language_id = 3;
    w.settings.game_splitscreen = 1;
    w.settings.track_records[0][0].times[0] = 120;
    w.timing.track_best = 40;
    w.racers.resize(3);
    auto& r = w.racers[1];
    r.lap_best = 39;
    r.race_time_snapshot = 119;
    r.completed_laps = 3;
    w.check_records(1);
    check(std::string_view(w.notifications[0].text) == "RECORD DE VUELTA" && w.notifications[0].target_player == 1);
    check(std::string_view(w.notifications[1].text) == "RECORD DE PISTA" && w.notifications[1].target_player == 1);
    w.racers[2].lap_best = 30;
    w.check_records(2);
    check(w.timing.track_best == 30 && !w.notifications[2].active);
    w.players.resize(3);
    w.players[0].driver_name = {'A', 'L'};
    w.pursuit.remaining = 3;
    w.racers[2].completed_laps = 3;
    check(w.update_elimination() == 0);
    check(std::string_view(w.notifications[2].text) == "AL ESTA FUERA" && w.notifications[2].target_player == 0);
    check(std::string_view(w.notifications[3].text) == "AL ESTA FUERA" && w.notifications[3].target_player == 1);
    check(w.notify("warning", 0, 1, -1) == 4 && w.notify("overflow", 0, 1, -1) == -1);
    for (int i = 0; i <= 80; ++i) {
        const auto draws = w.notice_layout(320, 6);
        check(w.notifications[0].active && draws[0].visible == (i % 16 <= 8));
        check(draws[4].visible == (i == 0));
        w.tick_notifications();
    }
    check(w.notify("reuse", 0, 1, -1) == 0);
    check(w.notify(std::string(100, 'x'), 1, 1, 0) == -1);
    check(w.notify(std::string(99, 'x'), 1, 1, 0) == 1 && w.notifications[1].text[99] == 0);
    check(w.notify("invalid", 1, 1, 2) == -1);
    w.notifications[0].elapsed_ticks = std::numeric_limits<i32>::max();
    w.tick_notifications();
    check(w.notifications[0].elapsed_ticks == std::numeric_limits<i32>::min() && w.notifications[0].active);
}
// Exercise the normal host send and client receive paths with the local
// driver's slot swapped. The client must never eliminate from local laps.
void check_pursue_exchange() {
    struct Wire final : hal::INetworkTransport {
        std::deque<std::vector<u8>> sent, incoming;
        void close_session() override {}
        Setup setup_session() override { return Setup::host; }
        void poll_players() override {}
        bool active() const noexcept override { return true; }
        bool send(u32, std::span<const u8> packet) override {
            sent.emplace_back(packet.begin(), packet.end());
            return true;
        }
        std::size_t receive(u32& peer, std::span<u8> dst) override {
            if (incoming.empty()) return 0;
            const auto size = incoming.front().size();
            check(size <= dst.size());
            std::ranges::copy(incoming.front(), dst.begin());
            incoming.pop_front();
            peer = 0;
            return size;
        }
    };
    for (int victim = 0; victim < 3; ++victim) {
        RaceWorldState host, client;
        audio::AudioEngine host_mixer, client_mixer;
        auto sample = std::make_shared<formats::SoundSampleData>();
        sample->length = 4;
        sample->pcm.resize(4);
        check(host_mixer.configure(44100, 6) && client_mixer.configure(44100, 6));
        for (auto* w : {&host, &client}) {
            w->settings.game_mode = 3;
            w->settings.multiplayer_mode = w == &host ? 3 : 4;
            w->racers.resize(3);
            w->physics.resize(3);
            w->players.resize(3);
            w->pursuit.remaining = 3;
            check(w->sounds.banks.store(0, 2, 4, sample));
            w->results.leader = 2;
            w->racers[2].pos_x = 937.5;
            for (auto& body : w->physics) body.rear_point = {11.25, -22.5};
            for (auto& r : w->racers) r.completed_laps = 2;
            w->racers[victim].completed_laps = 1;
        }
        auto verify = [&](const RaceWorldState& world, const audio::AudioEngine& mixer, int index) {
            check(mixer.active_slots().size() == 1);
            const auto* voice = mixer.resolve((u32(mixer.active_slots()[0]) << 16) | 1);
            check(voice && voice->sample == sample && voice->volume == 24576 && voice->frequency == 22000);
            const auto& wreck = world.scene.particle_pool[0];
            check(wreck.kind == RaceParticle::Kind::wreck && int(wreck.racer) == index);
            check(wreck.position[0] == 11520 && wreck.position[2] == -23040);
            check(wreck.drag == 1 && wreck.lifetime == 80 && !world.scene.particle_pool[1].lifetime);
        };
        check(client.update_elimination(&client_mixer) == -1 && client.pursuit.remaining == 3);
        check(client_mixer.active_slots().empty() && !client.scene.particle_pool[0].lifetime);
        check(host.update_elimination(&host_mixer) == victim && host.packets.event == 3);
        verify(host, host_mixer, victim);
        RdMenuSession session{};
        session.mode = 3;
        session.peers = session.connected[0] = 1;
        session.racers = 3;
        Wire wire;
        host.exchange_race(session, wire);
        check(host.packets.event == 0 && wire.sent.size() == 3);
        wire.incoming.swap(wire.sent);
        session.mode = 4;
        session.selected = 1;
        client.exchange_race(session, wire);
        const int mapped = victim == 2 ? 2 : 1 - victim;
        check(client.packets.event == 3 && client.packets.quitting == mapped);
        check(client.update_elimination(&client_mixer) == mapped && client.racers[mapped].eliminated);
        check(client.update_elimination(&client_mixer) == -1 && client.pursuit.remaining == 2);
        verify(client, client_mixer, mapped);
        client.packets.quitting = 8;
        check(client.update_elimination(&client_mixer) == -1 && client.pursuit.remaining == 2);
        verify(client, client_mixer, mapped);
    }
}
// Capture calls at the same three boundaries as the Windows replay.
void dump_elimination_calls(const RaceWorldState& world) {
    RdEliminationCar cars[8]{};
    for (std::size_t i = 0; i < world.racers.size(); ++i) {
        const auto& r = world.racers[i];
        cars[i] = {r.completed_laps, r.has_quit_or_finished, r.current_standing_rank, r.finish_position,
                   r.eliminated, {}, 15.25+i, -12.125-i, -30.75+i, 777.625+i, -157.75-i};
        std::ranges::copy(world.players[i].driver_name, cars[i].name);
    }
    RdElimination state{world.pursuit.remaining, world.packets.event, world.packets.quitting,
                        0, 0, world.timing.finish, {}};
    const RdEliminationEffects effects{
        nullptr,
        [](void*, const SceneryParticle* p) {
            std::cout << " 1 " << p->type << ' ' << p->pos_x << ' ' << p->pos_y << ' ' << p->pos_z
                      << ' ' << p->vel_x << ' ' << p->vel_y << ' ' << p->vel_z << ' ' << p->drag;
        },
        [](void*, int bank, int group, int sample, int loops, int volume, int frequency, int priority,
           float x, float z) {
            std::cout << " 2 " << bank << ' ' << group << ' ' << sample << ' ' << loops << ' '
                      << volume << ' ' << frequency << ' ' << priority << ' ' << std::bit_cast<u32>(x)
                      << ' ' << std::bit_cast<u32>(z);
        },
        [](void*, const char*, int duration, int interval, int target) {
            std::cout << " 3 " << duration << ' ' << interval << ' ' << target;
        }};
    rd_eliminate(&state, cars, int(world.racers.size()), world.settings.game_splitscreen,
                 world.settings.multiplayer_mode, world.settings.language_id, &effects);
    std::cout << " 0 ";
}
} // namespace
int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--save-settings") {
        RaceWorldState w;
        MenuState menu;
        auto& s = w.settings;
        int count;
        while (std::cin >> s.game_mode >> count >> s.multiplayer_mode >> w.ai_random >>
               s.screen_size >> s.resolution_mode) {
            w.racers.resize(count);
            for (int i = 0; i < 8; ++i) s.driver_order[i] = 0x13570000 + i;
            check(menu.sync_race_settings(w));
            formats::BtzSettings saved;
            check(formats::load_btz_settings(menu.export_settings(), saved));
            check(saved.driver_order == s.driver_order);
            std::cout << w.ai_random << ' ' << saved.screen_size << ' ' << saved.resolution_mode;
            for (auto slot : saved.driver_order) std::cout << ' ' << slot;
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--midpoint") {
        RacerPhysics p;
        u64 rx, rz, fx, fz;
        while (std::cin >> rx >> rz >> fx >> fz) {
            p.rear_delta = {std::bit_cast<double>(rx), std::bit_cast<double>(rz)};
            p.front_delta = {std::bit_cast<double>(fx), std::bit_cast<double>(fz)};
            p.snapshot_midpoint();
            std::cout << std::bit_cast<u64>(p.midpoint_velocity[0]) << ' '
                      << std::bit_cast<u64>(p.midpoint_velocity[1]) << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--ai-dispatch") {
        int toggle, cursor, index, mode, kind, automatic, gear, follow;
        double countdown;
        while (std::cin >> toggle >> cursor >> index >> mode >> kind >> automatic >> gear >> follow >>
               countdown)
            std::cout << rd_ai_dispatch(toggle, cursor, index, mode, kind, automatic, gear, follow,
                                        countdown) << '\n';
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--pos-ticks") {
        u32 tick, origin;
        u64 prior, previous;
        while (std::cin >> tick >> origin >> prior >> previous) {
            auto fraction = std::bit_cast<double>(prior);
            auto elapsed = std::bit_cast<double>(previous);
            auto steps = rd_pos_ticks(tick, origin, &fraction, &elapsed);
            std::cout << steps << ' ' << std::bit_cast<u64>(fraction) << ' '
                      << std::bit_cast<u64>(elapsed) << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--race-ticks") {
        double prior, delta;
        int count;
        while (std::cin >> prior >> delta >> count) {
            std::vector<RdTickDriver> drivers(count);
            for (auto& driver : drivers)
                std::cin >> driver.kind >> driver.follow >> driver.reset;
            auto read = [](void* data, i32 i) { return static_cast<RdTickDriver*>(data)[i]; };
            auto run = [](void*, RdTickEvent event, i32 i) {
                std::cout << int(event) << ' ' << i << ' ';
                return 1;
            };
            check(rd_race_ticks(&prior, delta, count, drivers.data(), read, run));
            std::cout << std::bit_cast<u64>(prior) << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--display-mode") {
        int mode, success, prior;
        while (std::cin >> mode >> success >> prior) {
            RdDisplayMode state{11, 12, 13, 14, prior, {}};
            struct Calls { int result, count; } calls{success, 0};
            auto rebuild = [](void* data, const RdDisplayMode* s) -> i32 {
                auto& calls = *static_cast<Calls*>(data);
                check(s->depth == 8 && s->buffers == 1);
                ++calls.count;
                return calls.result;
            };
            auto result = rd_set_resolution(mode, &state, rebuild, &calls);
            std::cout << result << ' ' << calls.count << ' ' << state.width << ' ' << state.height
                      << ' ' << state.depth << ' ' << state.buffers << ' ' << state.failed;
            for (unsigned char byte : state.error) std::cout << ' ' << int(byte);
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--game-time") {
        RdGameClock clock{};
        int active, available;
        long long start, counter, frequency;
        u32 fallback;
        while (std::cin >> clock.last >> clock.accumulated >> active >> available >> start >> counter >>
               frequency >> fallback) {
            const auto result = rd_game_time(&clock, active, available, start, counter, frequency, fallback);
            std::cout << result << ' ' << clock.last << ' ' << clock.accumulated << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--timer-delta") {
        RdRaceClock clock{};
        u32 now;
        i32 paused, mode;
        u64 prior, seconds;
        while (std::cin >> now >> paused >> mode >> prior >> seconds >> clock.rate >> clock.sum >>
               clock.count >> clock.origin) {
            clock.accumulator = std::bit_cast<double>(prior);
            clock.seconds = std::bit_cast<double>(seconds);
            const auto result = rd_timer_delta(&clock, now, paused, mode);
            std::cout << std::bit_cast<u64>(result) << ' ' << std::bit_cast<u64>(clock.accumulator)
                      << ' ' << std::bit_cast<u64>(clock.seconds) << ' ' << clock.rate << ' '
                      << clock.sum << ' ' << clock.count << ' ' << clock.origin << '\n';
        }
        return 0;
    }
    check_messages();
    check_pursue_exchange();
    if (argc == 2 && std::string_view(argv[1]) == "--notifications") {
        for (const int width : {320, 640, 800, 641}) {
            RaceWorldState w;
            const int bottom = width == 320 ? 200 : width * 3 / 4;
            const int layout = width == 320 ? 6 : 7;
            w.raster.viewports[0] = {width/2+1, 0, width-1, bottom-1};
            w.raster.viewports[1] = {0, 0, width/2-2, bottom-1};
            if (width == 641) {
                w.raster.viewports[0] = {351, 12, 609, 428};
                w.raster.viewports[1] = {31, 7, 299, 410};
            }
            for (int i = 0; i < 6; ++i)
                std::cout << w.notify(std::to_string(i), i * 20, i ? 8 : 1, i % 3 - 1) << '\n';
            for (int tick = 0; tick <= 81; ++tick) {
                if (tick == 2) std::cout << w.notify("6", 30, 4, -1) << '\n';
                const auto draws = w.notice_layout(width, layout);
                for (int i = 0; i < 5; ++i) {
                    auto& slot = w.notifications[i];
                    auto [visible, x, y] = draws[i];
                    if (!visible) continue;
                    std::cout << tick << ' ' << slot.text << ' ' << x << ' ' << y << '\n';
                }
                w.tick_notifications();
                for (auto byte : std::as_bytes(std::span(w.notifications)))
                    std::cout << std::hex << std::setfill('0') << std::setw(2) << int(byte);
                std::cout << std::dec << '\n';
            }
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--save-trial") {
        RaceWorldState w;
        w.players.emplace_back();
        w.players.front().car_model_id = 9;
        w.players.front().driver_name = {'A', 'B', 'C'};
        auto& car = w.racers.emplace_back();
        car.has_quit_or_finished = 1;
        int best, count;
        if (!(std::cin >> w.settings.game_mode >> w.settings.ghost_car_enabled >> w.track.index >>
              best >> car.race_time_snapshot >> count)) return 1;
        w.replay.captured.assign(count, {123, -4, 17, 91, -31, 35, 65});
        if (w.beats_ghost(best)) {
            auto data = w.export_trial();
            std::cout.write(reinterpret_cast<const char*>(data.data()), data.size());
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--records") {
        int track, split, cpu;
        while (std::cin >> track >> split >> cpu) {
            RaceWorldState w;
            w.track.index = track;
            w.settings.game_splitscreen = split;
            w.results.page = 1;
            w.players.resize(2);
            w.players[0].controller_kind = cpu;
            w.racers.resize(2);
            w.settings.player1_custom_name = {'A', 'L'};
            w.settings.driver_names[0] = {'B', 'O'};
            for (auto& car : w.racers) {
                std::cin >> car.has_quit_or_finished >> car.race_time_snapshot;
                for (auto& t : car.splits)
                    std::cin >> t;
            }
            auto& records = w.settings.track_records[track];
            for (int i = 0; i < 5; ++i) {
                records[0].names[i] = {'R', char('0' + i)};
                records[1].names[i] = {'L', char('0' + i)};
                records[0].times[i] = 100 + 10 * i;
                records[1].times[i] = 30 + 5 * i;
            }
            w.publish_records();
            check(!w.publish_records());
            auto data = formats::save_btz_settings(w.settings);
            for (int i = 0; i < 120; ++i)
                std::cout << std::hex << std::setw(2) << std::setfill('0')
                          << unsigned(data[0x1bf + 120 * track + i]);
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--finish") {
        int done, split, other, limit;
        double timer, delta;
        while (std::cin >> timer >> delta >> done >> split >> other >> limit) {
            RaceWorldState w;
            w.racers.resize(2);
            w.racers[0].has_quit_or_finished = done;
            w.racers[1].has_quit_or_finished = other;
            w.timing.delta = delta;
            w.timing.finish = timer;
            w.timing.trial_limit = limit;
            w.settings.game_splitscreen = split;
            w.update_results();
            std::cout << std::setprecision(14) << w.timing.finish << ' ' << w.results.page << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--eliminate") {
        int split, n, network, event, player, lang;
        double timer;
        while (std::cin >> n >> split >> timer >> network >> event >> player >> lang) {
            if (n < 2 || n > 8) return 1;
            RaceWorldState w;
            w.timing.finish = timer;
            w.settings.multiplayer_mode = network;
            w.packets.event = event;
            w.packets.quitting = player;
            w.settings.language_id = lang;
            w.finish_hud.age[0] = 11;
            w.finish_hud.age[1] = 22;
            w.players.resize(n);
            for (int j = 0; j < n; ++j) w.players[j].driver_name = {'P', char('0'+j)};
            w.settings.game_splitscreen = split;
            w.racers.resize(n);
            for (int i = 0; i < n; ++i) {
                auto& r = w.racers[i];
                std::cin >> r.completed_laps >> r.has_quit_or_finished >> r.eliminated;
                r.current_standing_rank = 1000 + i;
                if (!r.has_quit_or_finished) ++w.pursuit.remaining;
            }
            dump_elimination_calls(w);
            const int victim = w.update_elimination();
            std::cout << victim << ' ' << w.pursuit.remaining << ' ' << w.timing.finish;
            for (const auto& r : w.racers)
                std::cout << ' ' << r.has_quit_or_finished << ' ' << r.finish_position << ' ' << r.wrecked;
            std::cout << ' ' << w.results.angle << ' ' << w.results.debounce << ' ' << w.packets.event
                      << ' ' << w.packets.quitting << ' ' << w.finish_hud.age[0] << ' ' << w.finish_hud.age[1];
            for (const auto& slot : w.notifications) {
                if (!slot.active) continue;
                std::cout << ' ' << slot.duration_ticks << ' ' << slot.y_offset << ' ' << slot.target_player;
                for (unsigned char c : std::string_view(slot.text)) std::cout << ' ' << int(c);
            }
            std::cout << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--capture-gates") {
        std::vector<RdCaptureRecord> records(formats::kGstRecordCount);
        const RdCaptureCar car{25601, 2, 25603, 0, 0, 0, 0, -7, 2, 1};
        int limit, index, elapsed;
        while (std::cin >> index >> limit >> elapsed) {
            if (index < 0 || index >= int(records.size())) return 1;
            RdCaptureCursor cursor{index, 0};
            records[index] = {11, 12, 13, 14, 15, 16, 17};
            rd_capture_frame(&car, 179, elapsed == 2 ? std::numeric_limits<double>::quiet_NaN() : elapsed,
                             limit, records.data(), &cursor);
            const auto& a = records[index];
            std::cout << cursor.index << ' ' << cursor.disabled << ' ' << a.x << ' ' << a.y << ' ' << a.z
                      << ' ' << a.pitch << ' ' << a.heading << ' ' << a.roll << ' ' << a.progress << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--capture") {
        RacerState r;
        RaceReplay replay;
        i32 sections;
        while (std::cin >> sections >> r.pos_x >> r.pos_y >> r.pos_z >> r.pitch >> r.yaw >> r.roll >>
               r.wrecked >> r.road_section_index >> r.completed_laps >> r.lap_gate) {
            replay.capture(r, sections, 0, false);
            const auto& a = replay.captured.back();
            std::cout << a.x << ' ' << a.y << ' ' << a.z << ' ' << a.pitch << ' ' << a.heading << ' '
                      << a.roll << ' ' << a.progress << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--standings") {
        int n, nodes, game, ghost;
        double elapsed;
        formats::GstCaptureRecord record{};
        while (std::cin >> n >> nodes >> game >> elapsed >> ghost >> record.progress) {
            if (n < 1 || n > 8 || nodes < 1 || nodes > 4096) return 1;
            RaceWorldState w;
            w.racers.resize(n);
            w.track.sequence.resize(nodes);
            w.settings.game_mode = game;
            w.timing.elapsed = elapsed;
            for (int i = 0; i < n; ++i) {
                auto& r = w.racers[i];
                if (!(std::cin >> w.settings.driver_order[i] >> r.road_section_index >> r.completed_laps >>
                      r.lap_gate >> r.section_ticks >> r.has_quit_or_finished >> r.finish_position >>
                      r.race_time_snapshot))
                    return 1;
            }
            w.timing.ordering_updates = 99;
            w.update_standings(ghost ? &record : nullptr);
            std::cout << w.ghost_result << ' ' << w.timing.ordering_updates;
            for (auto& r : w.racers)
                std::cout << ' ' << r.current_standing_rank << ' ' << r.finish_position;
            std::cout << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    // The timer rejects 27 ms and accepts 28 ms, including the ordinary
    // unsigned rollover from the final negative signed tick back to zero.
    for (u32 tick : {1000u, 0xfffffff0u}) {
        RdRaceClock clock{};
        const double accumulator = static_cast<double>(i32(tick)) * .036;
        clock.accumulator = accumulator;
        check(rd_race_timer_wait_ms(tick, accumulator) == 28);
        check(rd_race_timer_wait_ms(tick + 16, accumulator) == 12);
        check(rd_race_timer_wait_ms(tick + 27, accumulator) == 1);
        check(rd_timer_delta(&clock, tick + 27, 0, 2) < 1 && clock.accumulator == accumulator);
        check(rd_race_timer_wait_ms(tick + 28, accumulator) == 0);
        check(rd_timer_delta(&clock, tick + 28, 0, 2) >= 1 && clock.accumulator != accumulator);
    }
    check(rd_race_timer_wait_ms(0x80000000u, static_cast<double>(0x7fffffffu) * .036) == 0);
    RaceWorldState w;
    check(w.export_trial().empty());
    w.players.emplace_back();
    w.racers.emplace_back();
    auto& car = w.racers.front();
    car.pos_x = 25601.875;
    car.pos_y = 15.5;
    car.pos_z = 25598.125;
    car.completed_laps = 1;
    car.road_section_index = -16;
    w.replay.capture(car, 40, 0, false);
    auto pose = w.replay.captured.back();
    check(pose.x == 1 && pose.y == 15 && pose.z == -1 && pose.progress == 50);
    car.lap_gate = 1;
    w.replay.captured.clear();
    w.replay.capture(car, 40, 0, false);
    pose = w.replay.captured.back();
    check(pose.progress == 66);

    formats::GstGhost exported;
    check(formats::load_gst_ghost(w.export_trial(), exported));
    check(exported.records.front().progress == 66 && exported.records.back().progress == 0 &&
          exported.records.back().x == pose.x && w.replay.captured.size() == 1);
    w.replay.captured.resize(formats::kGstRecordCount - 1);
    w.replay.capture(car, 40, -1, false);
    w.replay.capture(car, 40, 1, true);
    check(w.replay.captured.size() == formats::kGstRecordCount - 1);
    w.replay.capture(car, 40, 1, false);
    car.pos_x = 25700;
    w.replay.capture(car, 40, 2, false);
    check(w.replay.captured.size() == formats::kGstRecordCount &&
          w.replay.captured.front().x == 1 && w.replay.captured.back().x == 1);
    w.racers.clear();
    w.racers.resize(2);
    w.track.sequence.resize(40);
    w.settings.driver_order[0] = 1;
    w.update_standings();
    check(w.racers[0].current_standing_rank == 2);
    w.timing.elapsed = 250;
    w.racers[0].road_section_index = -11;
    w.racers[1].road_section_index = 1;
    w.update_standings();
    check(w.racers[0].current_standing_rank == 2);
    w.racers[0].lap_gate = 1;
    w.update_standings();
    check(w.racers[0].current_standing_rank == 1);
    for (int i = 0; i < 4 + 7*9; ++i)
        run(i, argc == 2 && std::string_view(argv[1]) == "--dump");
}
