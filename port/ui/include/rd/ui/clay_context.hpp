#ifndef RD_UI_CLAY_CONTEXT_HPP
#define RD_UI_CLAY_CONTEXT_HPP

#include <clay.h>

#include <rd/core/types.hpp>

#include <cstddef>
#include <memory>
#include <new>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace rd::ui {

inline Clay_SizingAxis sizing_fit(f32 min_px = 0.0f, f32 max_px = 0.0f) noexcept {
    Clay_SizingAxis a{};
    a.size.minMax.min = min_px;
    a.size.minMax.max = max_px;
    a.type = CLAY__SIZING_TYPE_FIT;
    return a;
}

inline Clay_SizingAxis sizing_grow(f32 min_px = 0.0f, f32 max_px = 0.0f) noexcept {
    Clay_SizingAxis a{};
    a.size.minMax.min = min_px;
    a.size.minMax.max = max_px;
    a.type = CLAY__SIZING_TYPE_GROW;
    return a;
}

inline Clay_SizingAxis sizing_fixed(f32 px) noexcept {
    Clay_SizingAxis a{};
    a.size.minMax.min = px;
    a.size.minMax.max = px;
    a.type = CLAY__SIZING_TYPE_FIXED;
    return a;
}

inline Clay_SizingAxis sizing_percent(f32 frac) noexcept {
    Clay_SizingAxis a{};
    a.size.percent = frac;
    a.type = CLAY__SIZING_TYPE_PERCENT;
    return a;
}

inline Clay_Padding padding_all(u16 px) noexcept {
    return Clay_Padding{px, px, px, px};
}

inline Clay_Padding padding_xy(u16 px, u16 py) noexcept {
    return Clay_Padding{px, px, py, py};
}

inline Clay_CornerRadius corner_radius_all(f32 r) noexcept {
    return Clay_CornerRadius{r, r, r, r};
}

inline void open_element(const Clay_ElementDeclaration& decl) noexcept {
    Clay__OpenElement();
    Clay__ConfigureOpenElement(decl);
}

inline void close_element() noexcept {
    Clay__CloseElement();
}

struct ClayElementScope {
    explicit ClayElementScope(const Clay_ElementDeclaration& decl) noexcept { open_element(decl); }
    ~ClayElementScope() noexcept { close_element(); }

    ClayElementScope(const ClayElementScope&) = delete;
    ClayElementScope& operator=(const ClayElementScope&) = delete;
};

inline void emit_text(Clay_String text, const Clay_TextElementConfig& cfg) noexcept {
    Clay__OpenTextElement(text, Clay__StoreTextElementConfig(cfg));
}

class ClayContext {
  public:
    ClayContext() = default;
    ~ClayContext();

    ClayContext(const ClayContext&) = delete;
    ClayContext& operator=(const ClayContext&) = delete;

    bool init(float width, float height, std::size_t arena_bytes = 0);
    void shutdown();

    void make_current() const noexcept;
    void set_dimensions(float width, float height);
    void set_pointer_state(float x, float y, bool down);
    void update_scroll_containers(bool enable_drag, float wheel_x, float wheel_y, float dt_sec);
    void set_measure_text_fn(Clay_Dimensions (*fn)(Clay_StringSlice, Clay_TextElementConfig*,
                                                   void*),
                             void* user_data);

    void begin_layout();
    Clay_RenderCommandArray end_layout();

    // Stable per-frame scratch arena (reset on begin_layout(); pointers stay valid until next frame).
    void* alloc_frame_bytes(std::size_t size, std::size_t align = alignof(std::max_align_t));

    template <typename T, typename... Args>
    T* alloc_frame(Args&&... args) {
        static_assert(std::is_trivially_destructible_v<T>,
                      "Frame slab objects must be trivially destructible");
        void* mem = alloc_frame_bytes(sizeof(T), alignof(T));
        return ::new (mem) T(std::forward<Args>(args)...);
    }

    template <typename T>
    T* alloc_frame_array(std::size_t count) {
        static_assert(std::is_trivially_destructible_v<T>,
                      "Frame slab arrays must be trivially destructible");
        if (count == 0) return nullptr;
        void* mem = alloc_frame_bytes(sizeof(T) * count, alignof(T));
        auto* arr = static_cast<T*>(mem);
        for (std::size_t i = 0; i < count; ++i) {
            ::new (&arr[i]) T{};
        }
        return arr;
    }

    Clay_String intern_string(std::string_view s);
    Clay_ElementId hash_id(std::string_view label, u32 index = 0);

    bool pointer_over(u32 id) const noexcept;
    Clay_ElementData element_data(u32 id) const noexcept;
    Clay_ScrollContainerData scroll_container_data(u32 id) const noexcept;

    bool initialized() const noexcept { return ctx_ != nullptr; }
    const void* arena_ptr() const noexcept { return arena_mem_.get(); }
    std::size_t arena_capacity() const noexcept { return arena_capacity_; }
    std::size_t frame_slab_count() const noexcept { return slabs_.size(); }
    std::size_t error_count() const noexcept { return error_count_; }
    const std::string& last_error() const noexcept { return last_error_; }
    void clear_errors() noexcept {
        error_count_ = 0;
        last_error_.clear();
    }

  private:
    struct AlignedDeleter {
        void operator()(std::byte* ptr) const noexcept;
    };

    struct FrameSlab {
        std::unique_ptr<std::byte[], AlignedDeleter> mem;
        std::size_t capacity = 0;
        std::size_t used = 0;
    };

    static constexpr std::size_t kDefaultSlabBytes = 16384;

    void reset_frame_slabs() noexcept;

    static void on_clay_error(Clay_ErrorData err);
    static Clay_Dimensions default_measure_text(Clay_StringSlice text,
                                                Clay_TextElementConfig* config, void* user_data);

    std::unique_ptr<std::byte[], AlignedDeleter> arena_mem_{};
    std::size_t arena_capacity_ = 0;
    Clay_Context* ctx_ = nullptr;
    Clay_Dimensions (*measure_fn_)(Clay_StringSlice, Clay_TextElementConfig*, void*) = nullptr;
    void* measure_user_data_ = nullptr;
    std::size_t error_count_ = 0;
    std::string last_error_;

    std::vector<FrameSlab> slabs_;
    std::size_t active_slab_ = 0;
};

} // namespace rd::ui

#endif // RD_UI_CLAY_CONTEXT_HPP
