#ifndef RD_CORE_HAL_NETWORK_HPP
#define RD_CORE_HAL_NETWORK_HPP

#include <rd/core/types.hpp>
#include <span>

namespace rd::hal {

class INetworkTransport {
public:
    virtual ~INetworkTransport() = default;

    virtual bool active() const noexcept = 0;
    virtual bool send(u32 peer_id, std::span<const u8> payload) = 0;
    virtual std::size_t receive(u32& out_peer_id, std::span<u8> dst) = 0;
};

class NullNetworkTransport final : public INetworkTransport {
public:
    bool active() const noexcept override { return false; }
    bool send(u32, std::span<const u8>) override { return false; }
    std::size_t receive(u32&, std::span<u8>) override { return 0; }
};

} // namespace rd::hal

#endif // RD_CORE_HAL_NETWORK_HPP
