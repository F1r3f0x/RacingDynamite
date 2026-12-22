#pragma once
#include "tcp_transport.hpp"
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

void lobby_engines(bool sockets, bool quit_results) {
    using namespace rd;
    using namespace rd::headless;
    struct Side {
        FixedStepClock clock{16};
        HeadlessInputSource keys;
        PosixCaseInsensitiveVfs files{"build/port-assets/data"};
        LobbyEndpoint link;
        TcpTransport tcp;
        EngineContext ctx;
        Engine engine{ctx};
        void exchange() {
            ctx.services.network->service();
            ctx.world.exchange_race(ctx.menu.session, *ctx.services.network);
        }
        void init(bool sockets) {
            ctx.services.clock = &clock;
            ctx.services.input = &keys;
            ctx.services.vfs = &files;
            if (sockets) ctx.services.network = &tcp;
            else ctx.services.network = &link;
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
        if (sockets) {
            if (side == host.get()) CHECK(side->tcp.configure(TcpTransport::Setup::host, "127.0.0.1:0"));
            else CHECK(side->tcp.configure(TcpTransport::Setup::join, "127.0.0.1:" + std::to_string(host->tcp.port())));
        }
        side->init(sockets);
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
    }
    auto wait = [](Side& side, int phase) {
        CHECK(side.ctx.game.in_race && side.ctx.menu.session.stage == phase);
        CHECK(!side.ctx.world.timing.active);
    };
    for (int i = 0; i < 12; ++i) host->tick();
    wait(*host, 2);
    CHECK(std::ranges::any_of(host->ctx.primary_surface.pixels, [](auto p) { return p != 0; }));
    for (int i = 0; i < 15; ++i) {
        client->tick();
        if (client->ctx.game.in_race && client->ctx.menu.session.retry == 0) break;
    }
    wait(*client, 2);
    host->tick();
    wait(*host, 3);
    CHECK(!host->ctx.menu.session.active[0]);
    client->tick();
    wait(*client, 3);
    CHECK(client->ctx.menu.session.retry == 2);
    for (int i = 0; i < 12; ++i) host->tick();
    wait(*host, 3);
    for (int i = 0; i < 9; ++i) client->tick();
    wait(*client, 3);
    for (auto side : {host.get(), client.get()}) {
        side->tick();
        CHECK(side->ctx.menu.session.stage == 4 && side->ctx.world.timing.active);
        for (int i = 0; i < 5; ++i) side->tick();
    }
    auto& a = host->ctx.world;
    auto& b = client->ctx.world;
    CHECK(a.packets.count == 6 && b.packets.count == 6);
    for (auto side : {host.get(), client.get()}) {
        auto& world = side->ctx.world;
        auto& lisa = side->ctx.lisa;
        const auto sheet = lisa.textures.sheets.at(8).mip_level(0);
        CHECK(std::ranges::any_of(sheet, [](auto byte) { return byte != 0; }));
        for (int i = 0; i < 6; ++i)
            CHECK(world.scene.vehicles[i].name.object.valid() == (i == 1));
        auto& name = world.scene.vehicles[1].name;
        CHECK(name.runtime_state && name.position == world.scene.vehicles[1].wheels[0].position);
    }
    CHECK(host->ctx.menu.session.racers == 6 && client->ctx.menu.session.racers == 6);
    const auto x = b.physics[0].pos_x + 5.;
    b.physics[0].pos_x = x;
    b.racers[0].start_signal = 10;
    client->exchange();
    host->exchange();
    CHECK(a.physics[1].pos_x == x && a.timing.skip == 1 && a.racers[1].tracking_gate == 1);
    CHECK(b.racers[0].start_signal == 0);
    a.physics[0].pos_z += 3.;
    host->exchange();
    client->exchange();
    CHECK(b.physics[1].pos_z == a.physics[0].pos_z && b.physics[0].pos_x == x);
    // The client predicts both the remote human and host-controlled AI.
    CHECK(b.settings.multiplayer_mode == 4);
    CHECK(b.players[1].controller_kind == 2 && b.players[2].controller_kind == 1);
    const auto delta = b.timing.delta;
    const auto accumulator = b.timing.physics_accumulator;
    b.timing.delta = .5;
    b.timing.physics_accumulator = .25;
    const auto human = b.physics[1].pos_x, computer = b.physics[2].pos_x;
    for (int i : {1, 2}) {
        CHECK(b.racers[i].tracking_gate == 1);
        b.physics[i].velocity_x = 18;
    }
    CHECK(b.step_drivers(client->ctx.lisa, client->ctx.input));
    CHECK(b.physics[1].pos_x == human && b.physics[2].pos_x == computer);
    CHECK(!b.racers[1].tracking_gate && !b.racers[2].tracking_gate);
    CHECK(b.step_drivers(client->ctx.lisa, client->ctx.input));
    CHECK(b.physics[1].pos_x == human + .25 && b.physics[2].pos_x == computer + .25);
    // Keep the physics clock still while exercising the post-physics
    // label removal and republication paths on the remote human.
    b.timing.delta = 0;
    for (auto flag : {&b.racers[1].wrecked, &b.racers[1].submerged}) {
        *flag = true;
        b.racers[1].speed_metric = 50;
        CHECK(b.step_drivers(client->ctx.lisa, client->ctx.input));
        CHECK(!b.scene.vehicles[1].name.runtime_state && b.racers[1].speed_metric == 0);
        *flag = false;
        CHECK(b.step_drivers(client->ctx.lisa, client->ctx.input));
        CHECK(b.scene.vehicles[1].name.runtime_state == 1);
    }
    b.racers[1].rolling = true;
    CHECK(b.step_drivers(client->ctx.lisa, client->ctx.input));
    CHECK(b.scene.vehicles[1].name.runtime_state == 1);
    b.racers[1].rolling = false;
    b.timing.delta = delta;
    b.timing.physics_accumulator = accumulator;
    host->ctx.platform.race_paused = 1;
    a.cameras[0].cam_pos[0] = -1;
    auto updates = a.timing.updates;
    for (int i = 0; i < 5; ++i) {
        host->tick();
        client->tick();
    }
    CHECK(a.timing.updates > updates && host->ctx.platform.race_paused);
    CHECK(a.cameras[0].cam_pos[0] > 0 && a.cameras[0].cam_pos[1] == a.racers[0].pos_y);
    a.pause.prompt = 2;
    host->tap(21);
    auto await_reload = [&] {
        bool host_reload = false, client_reload = false;
        for (int i = 0; i < 220; ++i) {
            host->tick();
            client->tick();
            host_reload |= host->ctx.menu.session.stage == 2;
            client_reload |= client->ctx.menu.session.stage == 2;
            if (host_reload && client_reload && a.timing.active && b.timing.active) break;
        }
        CHECK(host_reload && client_reload && a.timing.active && b.timing.active);
        CHECK(!a.packets.host_restart && !b.packets.host_restart);
    };
    await_reload();
    for (auto world : {&a, &b}) {
        world->racers[0].has_quit_or_finished = 1;
        world->racers[0].finish_position = 1;
        world->timing.finish = 119;
    }
    for (int i = 0; i < 10 && (!a.results.page || !b.results.page); ++i) {
        host->tick();
        client->tick();
    }
    CHECK(a.results.page && b.results.page);
    for (u8 scan : {21, 49}) {
        client->tap(scan);
        CHECK(b.results.page && !b.results.exit && !b.packets.host_restart && !b.packets.host_quit);
    }
    if (quit_results) {
        host->keys.push_key({49, true});
        host->tick();
        CHECK(a.packets.host_quit == 1 && a.packets.event == 100 && !a.results.exit);
        for (int i = 0; i < 5; ++i) {
            client->tick();
            host->tick();
            CHECK(a.packets.host_quit == 1 && !a.results.exit);
        }
        host->keys.push_key({49, false});
        bool received = false;
        for (int i = 0; i < 220 && (host->ctx.game.in_race || client->ctx.game.in_race); ++i) {
            if (host->ctx.game.in_race) host->tick();
            if (client->ctx.game.in_race) client->tick();
            received |= b.packets.host_quit != 0;
        }
        CHECK(received);
        CHECK(!host->ctx.game.in_race);
        CHECK(!client->ctx.game.in_race);
        client->engine.shutdown();
        host->engine.shutdown();
        return;
    }
    host->tap(21);
    CHECK(a.packets.host_restart && !a.results.exit);
    await_reload();
    client->ctx.platform.race_paused = 1;
    b.pause.prompt = 1;
    client->tap(21);
    for (int i = 0; i < 5; ++i) {
        client->tick();
        host->tick();
    }
    CHECK(a.packets.quit[1] && !a.packets.host_quit && b.packets.host_quit);
    CHECK(a.racers[1].has_quit_or_finished && !a.racers[1].completed_laps);
    client->engine.shutdown();
    if (sockets) {
        for (int i = 0; i < 10 && host->ctx.game.in_race; ++i) host->tick();
        CHECK(!host->ctx.game.in_race && !host->tcp.active());
    }
    host->engine.shutdown();
}

void ready_replay() {
    using namespace rd;
    struct Packet { i32 peer; u32 marker, size; };
    struct Trace {
        std::deque<Packet> packets;
    };
    const RdLobbyOps ops{
        nullptr,
        [](void*, i32 peer, const void* data, u32 bytes) {
            u32 marker;
            CHECK(bytes == sizeof(marker));
            std::memcpy(&marker, data, bytes);
            std::cout << "S" << peer << "/" << marker << " ";
        },
        [](void* ctx, i32* peer, void* data, u32 capacity) {
            CHECK(capacity == 1024);
            std::cout << "R" << *peer << " ";
            auto& queue = static_cast<Trace*>(ctx)->packets;
            if (queue.empty()) return 0u;
            auto packet = queue.front();
            queue.pop_front();
            *peer = packet.peer;
            std::memcpy(data, &packet.marker, sizeof(packet.marker));
            return packet.size;
        }
    };
    RdMenuSession s{};
    while (std::cin >> s.stage) {
        Trace t;
        CHECK(std::cin >> s.mode >> s.peers >> s.retry >> s.host);
        for (auto& v : s.connected) CHECK(std::cin >> v);
        for (auto& v : s.active) CHECK(std::cin >> v);
        int count;
        CHECK(std::cin >> count);
        while (count-- > 0) {
            auto& p = t.packets.emplace_back();
            CHECK(std::cin >> p.peer >> p.marker >> p.size);
        }
        rd_menu_ready(&s, &ops, &t);
        std::cout << s.stage << " " << u32(s.retry);
        for (auto v : s.active) std::cout << " " << v;
        std::cout << '\n';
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
