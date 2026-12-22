#pragma once

namespace {
void transport_tests() {
    using namespace rd;
    using headless::TcpTransport;
    using Setup = TcpTransport::Setup;
    TcpTransport host;
    CHECK(!host.configure(Setup::join, "127.0.0.1:0"));
    CHECK(!host.configure(Setup::host, "127.0.0.1:65536"));
    CHECK(!host.configure(Setup::host, "127.0.0.1"));
    CHECK(host.setup_session() == Setup::cancelled);
    CHECK(host.configure(Setup::host, "127.0.0.1:0"));
    CHECK(!host.configure(Setup::join, "127.0.0.1:1111"));
    CHECK(host.setup_session() == Setup::host);
    TcpTransport clients[7];
    std::array<u8, 1024> msg{}, received{};
    for (u32 i = 0; i < 7; ++i) {
        auto& c = clients[i];
        CHECK(c.configure(Setup::join, "127.0.0.1:" + std::to_string(host.port())));
        CHECK(c.setup_session() == Setup::join);
        host.poll_players();
        CHECK(host.peer_count() == i + 1 && host.peer_active(i));
        msg.fill(u8(i+1));
        CHECK(c.send(0, msg));
        CHECK(c.send(0, std::span(msg).first(4)));
        CHECK(!c.send(1, msg));
    }
    host.service();
    for (u32 j = 7; j > 0; --j) {
        u32 slot = j - 1;
        CHECK(host.receive(slot, received) == 1024 && slot == j - 1);
        CHECK(std::ranges::all_of(received, [j](auto b) { return b == j; }));
    }
    u32 mask = 0;
    for (int i = 0; i < 7; ++i) {
        u32 slot = u32(-1);
        CHECK(host.receive(slot, received) == 4 && received[0] == slot + 1);
        mask |= 1u << slot;
    }
    CHECK(mask == 127);
    clients[3].close_session();
    host.service();
    CHECK(host.disconnected() && host.peer_count() == 7 && !host.peer_active(3) && host.peer_active(4));
    host.close_session();
    CHECK(!host.active() && !host.peer_count());
    CHECK(host.setup_session() == Setup::host && !host.disconnected());
}

void roster_replay() {
    using namespace rd;
    RdRoster r{};
    int reset, count;
    while (std::cin >> reset >> count) {
        if (reset) r = {};
        u32 ids[7]{};
        CHECK(count >= 0 && count <= 7);
        for (int i = 0; i < count; ++i) CHECK(std::cin >> ids[i]);
        CHECK(rd_poll_roster(&r, ids, count) == 1);
        std::cout << r.enumerated << ' ' << r.count;
        for (int i = 0; i < r.enumerated; ++i) std::cout << ' ' << r.incoming[i] << ' ' << r.seen[i];
        for (int i = 0; i < r.count; ++i) std::cout << ' ' << r.ids[i] << ' ' << r.active[i];
        std::cout << '\n';
    }
}
}
