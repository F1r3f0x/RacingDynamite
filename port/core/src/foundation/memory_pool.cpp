#include <rd/core/foundation/memory_pool.hpp>

#include <algorithm>
#include <cstdlib>
#include <memory>

namespace rd {

void fatal_out_of_memory(FILE* stream) {
    FILE* out = stream ? stream : stderr;
    std::fwrite(kOutOfMemoryMessage.data(), 1, kOutOfMemoryMessage.size(), out);
    std::fflush(out);
    std::exit(1);
}

MemoryPoolSystem::~MemoryPoolSystem() {
    shutdown_all();
}

bool MemoryPoolSystem::create_pool(std::size_t pool_id, std::string_view name) {
    if (pool_id >= kMaxPools) return false;
    destroy_pool(pool_id);
    pools_[pool_id].active = true;
    pools_[pool_id].name.assign(name);
    pools_[pool_id].total_bytes = 0;
    return true;
}

void* MemoryPoolSystem::alloc(std::size_t pool_id, std::size_t size) {
    if (pool_id >= kMaxPools || !pools_[pool_id].active || size == 0) {
        return nullptr;
    }
    auto node = std::make_unique<Allocation>();
    node->storage.resize(size);
    void* ptr = node->storage.data();
    pools_[pool_id].total_bytes += size;
    pools_[pool_id].allocations.push_back(std::move(node));
    return ptr;
}

void* MemoryPoolSystem::alloc_zeroed(std::size_t pool_id, std::size_t size) {
    void* ptr = alloc(pool_id, size);
    if (ptr != nullptr) {
        std::fill_n(static_cast<u8*>(ptr), size, static_cast<u8>(0));
    }
    return ptr;
}

bool MemoryPoolSystem::free_ptr(std::size_t pool_id, void* ptr) {
    if (pool_id >= kMaxPools || !pools_[pool_id].active || ptr == nullptr) {
        return false;
    }
    auto& list = pools_[pool_id].allocations;
    for (auto it = list.begin(); it != list.end(); ++it) {
        if ((*it)->storage.data() == ptr) {
            pools_[pool_id].total_bytes -= (*it)->storage.size();
            list.erase(it);
            return true;
        }
    }
    return false;
}

void MemoryPoolSystem::reset_pool(std::size_t pool_id) {
    if (pool_id >= kMaxPools || !pools_[pool_id].active) return;
    pools_[pool_id].allocations.clear();
    pools_[pool_id].total_bytes = 0;
}

void MemoryPoolSystem::destroy_pool(std::size_t pool_id) {
    if (pool_id >= kMaxPools) return;
    pools_[pool_id].allocations.clear();
    pools_[pool_id].name.clear();
    pools_[pool_id].total_bytes = 0;
    pools_[pool_id].active = false;
}

std::size_t MemoryPoolSystem::pool_bytes(std::size_t pool_id) const noexcept {
    if (pool_id >= kMaxPools || !pools_[pool_id].active) return 0;
    return pools_[pool_id].total_bytes;
}

bool MemoryPoolSystem::pool_exists(std::size_t pool_id) const noexcept {
    return pool_id < kMaxPools && pools_[pool_id].active;
}

i16 MemoryPoolSystem::next_handle_id() noexcept {
    const i16 id = handle_cursor_;
    handle_cursor_ = static_cast<i16>(handle_cursor_ + 1);
    return id;
}

bool MemoryPoolSystem::register_handle(u32 handle_id, std::string_view context_label,
                                       ShutdownCallback callback, u32 param) {
    for (auto& slot : handles_) {
        if (!slot.active) {
            slot.active = true;
            slot.handle_id = handle_id;
            slot.context_label.assign(context_label);
            slot.callback = std::move(callback);
            slot.param = param;
            return true;
        }
    }
    return false;
}

bool MemoryPoolSystem::close_handle_id(u32 handle_id) {
    for (auto& slot : handles_) {
        if (slot.active && slot.handle_id == handle_id) {
            auto cb = std::move(slot.callback);
            const u32 p = slot.param;
            slot.active = false;
            slot.callback = nullptr;
            slot.context_label.clear();
            if (cb) cb(p);
        }
    }
    return true;
}

bool MemoryPoolSystem::release_handle_id(u32 handle_id) {
    bool found = false;
    for (auto& slot : handles_) {
        if (slot.active && slot.handle_id == handle_id) {
            slot.active = false;
            slot.callback = nullptr;
            slot.context_label.clear();
            found = true;
        }
    }
    return found;
}

void MemoryPoolSystem::shutdown_all() {
    for (auto& slot : handles_) {
        if (slot.active) {
            auto cb = std::move(slot.callback);
            const u32 p = slot.param;
            slot.active = false;
            slot.callback = nullptr;
            slot.context_label.clear();
            if (cb) cb(p);
        }
    }
    for (std::size_t i = 0; i < kMaxPools; ++i) {
        destroy_pool(i);
    }
}

} // namespace rd
