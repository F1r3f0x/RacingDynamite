#pragma once
namespace {
void packet_replay() {
    using namespace rd;
    struct Trace {
        std::deque<std::array<u8, 198>> packets;
    };
    auto emit = [](const auto& value) {
        std::cout.write(reinterpret_cast<const char*>(&value), sizeof(value));
    };
    const RdLobbyOps ops{
        nullptr,
        [](void*, i32 peer, const void* data, u32 size) {
            CHECK(size == 198);
            std::cout.put('S').put(char(peer)).write(static_cast<const char*>(data), size);
        },
        [](void* opaque, i32* peer, void* data, u32 capacity) {
            auto& queue = static_cast<Trace*>(opaque)->packets;
            CHECK(capacity == 1024);
            std::cout.put('R').put(char(*peer));
            if (queue.empty()) return 0u;
            std::memcpy(data, queue.front().data(), 198);
            queue.pop_front();
            return 198u;
        }
    };
    RdMenuSession s{};
    while (std::cin >> s.mode) {
        RdRacePackets p{};
        Trace t;
        int count;
        CHECK(std::cin >> s.peers >> s.selected >> p.count >> p.event >> p.quitting >>
              p.menu_setting_difficulty >> count);
        CHECK(std::cin.get() == '\n');
        for (int i = 0; i < s.peers; ++i) s.connected[i] = i % 3 != 1;
        for (int i = 0; i < p.count; ++i) std::memcpy(p.players[i]+60, "GUEST", 6);
        std::vector<u8> cars(p.count*0x484c), bodies(p.count*0x1d0);
        auto load = [](auto& v) { CHECK(std::cin.read(reinterpret_cast<char*>(v.data()), v.size())); };
        load(cars);
        load(bodies);
        while (count--) load(t.packets.emplace_back());
        rd_race_packets(&p, &s, &ops, &t, cars.data(), bodies.data(), 19.75,
                        [](void*, const char* text, int duration, int interval, int target) {
                            CHECK(duration == 80 && interval == 8 && target == -1);
                            std::cout << "N" << text << '\n';
                        }, nullptr);
        emit(p.event);
        emit(p.quitting);
        emit(p.host_quit);
        emit(p.host_restart);
        emit(p.quit);
        std::cout.write(reinterpret_cast<const char*>(cars.data()), cars.size());
        std::cout.write(reinterpret_cast<const char*>(bodies.data()), bodies.size());
    }
}
}
