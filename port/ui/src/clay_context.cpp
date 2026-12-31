#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmissing-field-initializers"
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wsign-compare"
#pragma clang diagnostic ignored "-Wpedantic"
#pragma clang diagnostic ignored "-Wc99-extensions"
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-variable"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wpedantic"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"
#endif

#define CLAY_IMPLEMENTATION
#include <clay.h>

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

#include <rd/ui/clay_context.hpp>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <new>

namespace rd::ui {

void ClayContext::AlignedDeleter::operator()(std::byte* ptr) const noexcept {
    if (ptr) {
        ::operator delete(ptr, std::align_val_t{alignof(std::max_align_t)});
    }
}

ClayContext::~ClayContext() {
    shutdown();
}

void ClayContext::on_clay_error(Clay_ErrorData err) {
    auto* self = static_cast<ClayContext*>(err.userData);
    if (!self) return;
    ++self->error_count_;
    if (err.errorText.chars && err.errorText.length > 0) {
        self->last_error_.assign(err.errorText.chars, static_cast<std::size_t>(err.errorText.length));
    } else {
        self->last_error_ = "Clay error #" + std::to_string(static_cast<int>(err.errorType));
    }
}

Clay_Dimensions ClayContext::default_measure_text(Clay_StringSlice text,
                                                  Clay_TextElementConfig* config,
                                                  void* /*user_data*/) {
    const float font_size = (config && config->fontSize > 0) ? static_cast<float>(config->fontSize)
                                                             : 16.0f;
    const float letter_spacing = config ? static_cast<float>(config->letterSpacing) : 0.0f;
    const float line_h = (config && config->lineHeight > 0) ? static_cast<float>(config->lineHeight)
                                                            : font_size;
    const float char_w = font_size * 0.6f;
    const int32_t len = std::max<int32_t>(0, text.length);
    const float w =
        len > 0 ? (static_cast<float>(len) * char_w + static_cast<float>(len - 1) * letter_spacing)
                : 0.0f;
    return Clay_Dimensions{w, line_h};
}

bool ClayContext::init(float width, float height, std::size_t arena_bytes) {
    shutdown();
    const std::size_t min_bytes = static_cast<std::size_t>(Clay_MinMemorySize());
    const std::size_t cap = std::max(min_bytes, arena_bytes);
    auto* raw = static_cast<std::byte*>(
        ::operator new(cap, std::align_val_t{alignof(std::max_align_t)}));
    arena_mem_.reset(raw);
    arena_capacity_ = cap;
    error_count_ = 0;
    last_error_.clear();

    Clay_Arena arena = Clay_CreateArenaWithCapacityAndMemory(cap, arena_mem_.get());
    Clay_ErrorHandler handler{};
    handler.errorHandlerFunction = &ClayContext::on_clay_error;
    handler.userData = this;

    ctx_ = Clay_Initialize(arena, Clay_Dimensions{width, height}, handler);
    if (!ctx_) {
        shutdown();
        return false;
    }
    Clay_SetCurrentContext(ctx_);
    measure_fn_ = &ClayContext::default_measure_text;
    measure_user_data_ = nullptr;
    Clay_SetMeasureTextFunction(measure_fn_, measure_user_data_);
    return true;
}

void ClayContext::shutdown() {
    if (ctx_) {
        if (Clay_GetCurrentContext() == ctx_) {
            Clay_SetCurrentContext(nullptr);
        }
        ctx_ = nullptr;
    }
    measure_fn_ = nullptr;
    measure_user_data_ = nullptr;
    arena_mem_.reset();
    arena_capacity_ = 0;
    slabs_.clear();
    active_slab_ = 0;
}

void ClayContext::make_current() const noexcept {
    if (ctx_) {
        Clay_SetCurrentContext(ctx_);
        Clay_SetMeasureTextFunction(
            measure_fn_ ? measure_fn_ : &ClayContext::default_measure_text,
            measure_user_data_);
    }
}

void ClayContext::set_dimensions(float width, float height) {
    if (!ctx_) return;
    make_current();
    Clay_SetLayoutDimensions(Clay_Dimensions{width, height});
}

void ClayContext::set_pointer_state(float x, float y, bool down) {
    if (!ctx_) return;
    make_current();
    Clay_SetPointerState(Clay_Vector2{x, y}, down);
}

void ClayContext::update_scroll_containers(bool enable_drag, float wheel_x, float wheel_y,
                                           float dt_sec) {
    if (!ctx_) return;
    make_current();
    Clay_UpdateScrollContainers(enable_drag, Clay_Vector2{wheel_x, wheel_y}, dt_sec);
}

void ClayContext::set_measure_text_fn(Clay_Dimensions (*fn)(Clay_StringSlice,
                                                            Clay_TextElementConfig*, void*),
                                      void* user_data) {
    if (!ctx_) return;
    measure_fn_ = fn ? fn : &ClayContext::default_measure_text;
    measure_user_data_ = user_data;
    make_current();
}

void ClayContext::reset_frame_slabs() noexcept {
    for (auto& slab : slabs_) {
        slab.used = 0;
    }
    active_slab_ = 0;
}

void* ClayContext::alloc_frame_bytes(std::size_t size, std::size_t align) {
    const std::size_t req_align = std::max<std::size_t>(1, align);
    const std::size_t req_size = std::max<std::size_t>(1, size);

    while (active_slab_ < slabs_.size()) {
        auto& slab = slabs_[active_slab_];
        const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(slab.mem.get());
        const std::uintptr_t cur = base + slab.used;
        const std::uintptr_t aligned = (cur + req_align - 1u) & ~(req_align - 1u);
        const std::size_t next_used = static_cast<std::size_t>(aligned - base) + req_size;
        if (next_used <= slab.capacity) {
            slab.used = next_used;
            return reinterpret_cast<void*>(aligned);
        }
        ++active_slab_;
    }

    const std::size_t cap = std::max(kDefaultSlabBytes, req_size + req_align);
    FrameSlab slab{};
    slab.mem.reset(
        static_cast<std::byte*>(::operator new(cap, std::align_val_t{alignof(std::max_align_t)})));
    slab.capacity = cap;
    slab.used = 0;
    slabs_.push_back(std::move(slab));
    active_slab_ = slabs_.size() - 1;

    auto& cur_slab = slabs_[active_slab_];
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(cur_slab.mem.get());
    const std::uintptr_t aligned = (base + req_align - 1u) & ~(req_align - 1u);
    cur_slab.used = static_cast<std::size_t>(aligned - base) + req_size;
    return reinterpret_cast<void*>(aligned);
}

Clay_String ClayContext::intern_string(std::string_view s) {
    char* dst = static_cast<char*>(alloc_frame_bytes(s.size() + 1u, alignof(char)));
    if (!s.empty()) {
        std::memcpy(dst, s.data(), s.size());
    }
    dst[s.size()] = '\0';
    Clay_String out{};
    out.isStaticallyAllocated = false;
    out.length = static_cast<int32_t>(s.size());
    out.chars = dst;
    return out;
}

Clay_ElementId ClayContext::hash_id(std::string_view label, u32 index) {
    const Clay_String str = intern_string(label);
    return Clay__HashString(str, index, 0);
}

bool ClayContext::pointer_over(u32 id) const noexcept {
    if (!ctx_ || id == 0) return false;
    make_current();
    Clay_ElementId eid{};
    eid.id = id;
    return Clay_PointerOver(eid);
}

Clay_ElementData ClayContext::element_data(u32 id) const noexcept {
    if (!ctx_ || id == 0) return Clay_ElementData{};
    make_current();
    Clay_ElementId eid{};
    eid.id = id;
    return Clay_GetElementData(eid);
}

Clay_ScrollContainerData ClayContext::scroll_container_data(u32 id) const noexcept {
    if (!ctx_ || id == 0) return Clay_ScrollContainerData{};
    make_current();
    Clay_ElementId eid{};
    eid.id = id;
    return Clay_GetScrollContainerData(eid);
}

void ClayContext::begin_layout() {
    if (!ctx_) return;
    reset_frame_slabs();
    make_current();
    Clay_BeginLayout();
}

Clay_RenderCommandArray ClayContext::end_layout() {
    if (!ctx_) return Clay_RenderCommandArray{};
    make_current();
    return Clay_EndLayout();
}

} // namespace rd::ui
