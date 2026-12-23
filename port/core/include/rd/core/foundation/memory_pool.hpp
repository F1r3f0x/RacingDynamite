#ifndef RD_CORE_FOUNDATION_MEMORY_POOL_HPP
#define RD_CORE_FOUNDATION_MEMORY_POOL_HPP

#include <array>
#include <cstdio>
#include <functional>
#include <memory>
#include <rd/core/types.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace rd {

inline constexpr std::string_view kOutOfMemoryMessage =
    "Out of memory, please refer to the manual!\n";
[[noreturn]] void fatal_out_of_memory(FILE* stream = stderr);

// 64-bit-safe pool allocator and shutdown handle registry (port of decomp/src/mem.c).
class MemoryPoolSystem {
public:
    static constexpr std::size_t kMaxPools = 256;
    static constexpr std::size_t kMaxHandles = 200;

    using ShutdownCallback = std::function<void(u32 param)>;

    MemoryPoolSystem() = default;
    ~MemoryPoolSystem();

    MemoryPoolSystem(const MemoryPoolSystem&) = delete;
    MemoryPoolSystem& operator=(const MemoryPoolSystem&) = delete;

    bool create_pool(std::size_t pool_id, std::string_view name);
    void* alloc(std::size_t pool_id, std::size_t size);
    void* alloc_zeroed(std::size_t pool_id, std::size_t size);
    bool free_ptr(std::size_t pool_id, void* ptr);
    void reset_pool(std::size_t pool_id);
    void destroy_pool(std::size_t pool_id);
    std::size_t pool_bytes(std::size_t pool_id) const noexcept;
    bool pool_exists(std::size_t pool_id) const noexcept;

    i16 next_handle_id() noexcept;
    bool register_handle(u32 handle_id, std::string_view context_label,
                         ShutdownCallback callback, u32 param = 0);
    bool close_handle_id(u32 handle_id);
    bool release_handle_id(u32 handle_id);
    void shutdown_all();

private:
    struct Allocation {
        std::vector<u8> storage;
    };
    struct Pool {
        bool active = false;
        std::string name;
        std::vector<std::unique_ptr<Allocation>> allocations;
        std::size_t total_bytes = 0;
    };
    struct HandleSlot {
        bool active = false;
        u32 handle_id = 0;
        std::string context_label;
        ShutdownCallback callback;
        u32 param = 0;
    };

    std::array<Pool, kMaxPools> pools_{};
    std::array<HandleSlot, kMaxHandles> handles_{};
    i16 handle_cursor_ = 1;
};

} // namespace rd

#endif // RD_CORE_FOUNDATION_MEMORY_POOL_HPP
