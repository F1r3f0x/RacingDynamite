#pragma once
#include <deque>
#include <cstring>

namespace {
struct LobbyEndpoint final : rd::hal::INetworkTransport {
    LobbyEndpoint* other = nullptr;
    Setup mode = Setup::host;
    std::deque<std::vector<rd::u8>> queue;
    void close_session() override { queue.clear(); }
    Setup setup_session() override { return mode; }
    void poll_players() override {}
    rd::u32 peer_count() const noexcept override { return 1; }
    bool active() const noexcept override { return true; }
    bool send(rd::u32 peer, std::span<const rd::u8> packet) override {
        if (peer) return false;
        other->queue.emplace_back(packet.begin(), packet.end());
        return true;
    }
    std::size_t receive(rd::u32& peer, std::span<rd::u8> dst) override {
        if (queue.empty()) return 0;
        auto packet = std::move(queue.front());
        queue.pop_front();
        peer = 0;
        CHECK(packet.size() <= dst.size());
        std::ranges::copy(packet, dst.begin());
        return packet.size();
    }
};

void paired_lobby() {
    using namespace rd;
    LobbyEndpoint host, client;
    host.other = &client;
    client.other = &host;
    client.mode = LobbyEndpoint::Setup::join;
    MenuState a, b;
    auto enter = [](MenuState& menu, LobbyEndpoint& endpoint, std::initializer_list<u8> keys) {
        headless::HeadlessInputSource source;
        input::InputState input;
        u32 now = 0;
        for (u8 key : keys) {
            for (bool pressed : {true, false}) {
                source.push_key({key, pressed});
                input.poll(source, ++now);
                menu.process_controls(input, 0, &endpoint);
            }
        }
    };
    enter(a, host, {28, 208, 28, 208, 28, 28, 28, 208, 28});
    b.values[17][0] = 2;
    enter(b, client, {28, 208, 28, 208, 28, 28});
    CHECK(a.active_page == 14 && b.active_page == 14);
    enter(a, host, {28});
    CHECK(!a.pending_callback);
    for (int tick = 0; tick < 12; ++tick) {
        a.tick_lobby(host);
        b.tick_lobby(client);
    }
    CHECK(b.session.host == 0 && b.session.selected == 1 && b.session.stage == 1);
    CHECK(a.saved_settings().player_car_ids[1] == 3);
    CHECK(b.saved_settings().player_car_ids[0] == 3 && b.saved_settings().player_car_ids[1] == 0);
    CHECK(b.saved_settings().track_index == 1 && b.saved_settings().game_mode == 1);
    enter(a, host, {28});
    CHECK(a.pending_callback == 2);
    a.tick_lobby(host, true);
    // The second roster precedes the start signal in the client queue.
    b.tick_lobby(client);
    CHECK(b.session.stage == 1);
    b.tick_lobby(client);
    CHECK(a.session.stage == 2 && b.session.stage == 2 && b.pending_callback == 2);
}

void lobby_engines() {
    using namespace rd;
    using namespace rd::headless;
    struct Side {
        FixedStepClock clock{16};
        HeadlessInputSource keys;
        PosixCaseInsensitiveVfs files{"build/port-assets/data"};
        LobbyEndpoint link;
        EngineContext ctx;
        Engine engine{ctx};
        void init() {
            ctx.services.clock = &clock;
            ctx.services.input = &keys;
            ctx.services.vfs = &files;
            ctx.services.network = &link;
            CHECK(engine.init());
        }
        void tick() {
            CHECK(engine.tick());
            clock.advance();
        }
        void tap(u8 scan) {
            keys.push_key({scan, true});
            tick();
            keys.push_key({scan, false});
            tick();
        }
    };
    auto host = std::make_unique<Side>(), client = std::make_unique<Side>();
    host->link.other = &client->link;
    client->link.other = &host->link;
    client->link.mode = LobbyEndpoint::Setup::join;
    for (auto side : {host.get(), client.get()}) {
        side->init();
        for (u8 scan : {28, 208, 28, 208, 28}) side->tap(scan);
    }
    client->ctx.menu.values[17][0] = 2;
    client->tap(28);
    for (u8 scan : {28, 28, 208, 28}) host->tap(scan);
    CHECK(host->ctx.menu.active_page == 14 && client->ctx.menu.active_page == 14);
    for (int i = 0; i < 18; ++i) {
        host->tick();
        client->tick();
    }
    CHECK(client->ctx.menu.session.stage == 1);
    CHECK(host->ctx.menu.saved_settings().player_car_ids[1] == 3);
    host->tap(28);
    for (auto side : {host.get(), client.get()}) {
        for (int i = 0; i < 90 && !side->ctx.game.race_load_stage; ++i) side->tick();
        CHECK(side->ctx.game.race_load_stage == 1);
        CHECK(side->ctx.world.track.index == 1 && side->ctx.world.players.size() == 6);
        const int local = side == host.get() ? 0 : 1;
        CHECK(side->ctx.world.players[local].car_model_id == 0);
        CHECK(side->ctx.world.players[1-local].car_model_id == 3);
        side->engine.shutdown();
    }
}

void lobby_replay() {
    using namespace rd;
    struct Trace {
        int count, sender, size;
        std::array<u8, 1024> packet;
    };
    const RdLobbyOps ops{
        [](void* ctx, u32* flags) {
            std::cout.put('P');
            auto count = static_cast<Trace*>(ctx)->count;
            for (int i = 0; i < count; ++i) flags[i] = (i % 3 != 1);
            return count;
        },
        [](void*, i32 peer, const void* data, u32 bytes) {
            std::cout.put('S').put(char(peer)).put(char(bytes));
            std::cout.write(static_cast<const char*>(data), bytes);
        },
        [](void* ctx, i32* sender, void* data, u32 capacity) {
            auto& t = *static_cast<Trace*>(ctx);
            std::cout.put('R').put(char(*sender));
            if (!t.size) return 0u;
            CHECK(unsigned(t.size) <= capacity);
            *sender = t.sender;
            std::memcpy(data, t.packet.data(), t.size);
            return unsigned(t.size);
        }
    };
    int sync;
    while (std::cin >> sync) {
        RdMenuSession s{};
        Trace t{};
        MenuState::SettingsImage image;
        CHECK(std::cin >> s.mode >> s.ticks >> s.host >> s.selected >> t.count >> t.sender >> t.size);
        CHECK(std::cin.get() == '\n' && t.size >= 0 && t.size <= 1024 && t.count >= 0 && t.count <= 7);
        CHECK(std::cin.read(reinterpret_cast<char*>(image.data()), image.size()));
        CHECK(std::cin.read(reinterpret_cast<char*>(t.packet.data()), t.size));
        s.peers = t.count;
        s.stage = sync;
        int change = rd_menu_exchange(&s, image.data(), sync, &ops, &t);
        std::cout << 'E' << change << ' ' << s.ticks << ' ' << s.host << ' ' << s.selected << ' '
                  << s.stage << ' ' << s.ready << ' ' << s.racers << '\n';
        std::cout.write(reinterpret_cast<const char*>(image.data()), image.size());
    }
}
} // namespace
