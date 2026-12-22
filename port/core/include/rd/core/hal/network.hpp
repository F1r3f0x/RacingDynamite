#ifndef RD_CORE_HAL_NETWORK_HPP
#define RD_CORE_HAL_NETWORK_HPP

#include <rd/core/types.hpp>
#include <span>

namespace rd::hal {

class INetworkTransport {
public:
    virtual ~INetworkTransport() = default;

    // Native setup returns the mode consumed by Menu_ToggleScreenModeCallback.
    enum class Setup { cancelled = 0, host = 3, join = 4 };
    virtual void close_session() = 0;
    virtual Setup setup_session() = 0;
    virtual void poll_players() = 0;
    virtual void service() {}
    virtual void limit_peers(u32) {}
    virtual void seal() {}
    virtual bool disconnected() const noexcept { return false; }
    // Contiguous remote slots after polling. Slot numbers exclude the local player.
    virtual u32 peer_count() const noexcept { return 0; }
    virtual bool peer_active(u32 slot) const noexcept { return slot < peer_count(); }
    virtual bool active() const noexcept = 0;
    virtual bool send(u32 peer_id, std::span<const u8> payload) = 0;
    virtual std::size_t receive(u32& out_peer_id, std::span<u8> dst) = 0;
};

class NullNetworkTransport final : public INetworkTransport {
public:
    void close_session() override {}
    Setup setup_session() override { return Setup::cancelled; }
    void poll_players() override {}
    bool active() const noexcept override { return false; }
    bool send(u32, std::span<const u8>) override { return false; }
    std::size_t receive(u32&, std::span<u8>) override { return 0; }
};

} // namespace rd::hal

#endif // RD_CORE_HAL_NETWORK_HPP
