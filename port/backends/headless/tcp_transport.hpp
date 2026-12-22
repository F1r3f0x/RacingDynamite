#pragma once
#include <array>
#include <functional>
#include <string>
#include <rd/core/hal/network.hpp>
#include <rd/core/hal/roster.h>
#include <string_view>
#include <vector>

namespace rd::headless {
// Shared POSIX backend for the SDL and headless applications.
class TcpTransport final : public hal::INetworkTransport {
public:
    TcpTransport() = default;
    TcpTransport(const TcpTransport&) = delete;
    TcpTransport& operator=(const TcpTransport&) = delete;
    ~TcpTransport() override { close_session(); }
    std::function<Setup(std::string&, bool)> prompt;
    bool configure(Setup role, std::string_view endpoint);
    u16 port() const noexcept { return bound_port_; }
    Setup setup_session() override;
    void close_session() override;
    void poll_players() override;
    void service() override;
    void limit_peers(u32 count) override { limit_ = count; }
    void seal() override;
    bool active() const noexcept override { return running_; }
    bool disconnected() const noexcept override { return lost_; }
    u32 peer_count() const noexcept override { return u32(roster_.count); }
    bool peer_active(u32 slot) const noexcept override;
    bool send(u32 slot, std::span<const u8> payload) override;
    std::size_t receive(u32& slot, std::span<u8> dst) override;
private:
    struct Peer {
        int fd = -1;
        std::vector<u8> input, output;
        bool flush();
        bool pump();
    };
    Setup open_session();
    void attach(int fd);
    void refresh();
    Setup role_ = Setup::cancelled;
    u32 limit_ = 7;
    u32 address_ = 0, cursor_ = 0;
    u16 port_ = 0, bound_port_ = 0;
    int listener_ = -1;
    bool running_ = false, lost_ = false;
    RdRoster roster_{};
    std::array<Peer, 7> peers_{};
};
}
