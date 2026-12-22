#include <algorithm>
#include <cstring>
#include <rd/core/context.hpp>
#include <rd/core/gfx/surface_system.hpp>

namespace rd::gfx {

i32 SurfaceSystem::allocate_banks(SurfaceState& ctx_primary, hal::IVideoOutput* video) {
    if (backbuffer_count < 0 || backbuffer_count >= static_cast<i32>(type1.size()) ||
        surface_width <= 0 || surface_height <= 0 || surface_bit_depth <= 0) {
        return 0;
    }

    init_records();

    const u32 w = static_cast<u32>(surface_width);
    const u32 h = static_cast<u32>(surface_height);
    const u32 d = static_cast<u32>(surface_bit_depth);

    // SetDisplayMode precedes primary and backbuffer creation. A rejected
    // mode leaves the old banks inactive and publishes no new palette.
    palette_created = false;
    ctx_primary.active = ctx_primary.locked = ctx_primary.pitch_bytes = 0;
    if (video && !video->set_mode(w, h)) return 0;

    primary.allocate_ram(w, h, d, 0);
    for (i32 i = 0; i < backbuffer_count; ++i) {
        type1[static_cast<std::size_t>(i)].allocate_ram(w, h, d, 1);
    }

    palette[0] = {0, 0, 0};
    for (std::size_t i = 1; i < palette.size(); ++i) {
        palette[i] = {255, 255, 255};
    }
    palette_created = true;

    ctx_primary.resize(w, h);
    // The unlocked primary record has no pitch until the first lock.
    ctx_primary.bit_depth = surface_bit_depth;
    ctx_primary.storage_kind = 0;
    ctx_primary.palette = palette;
    restore();
    return 1;
}

i32 SurfaceSystem::open(SurfaceState& ctx_primary, hal::IVideoOutput* video) {
    return allocate_banks(ctx_primary, video);
}

i32 SurfaceSystem::rebuild(SurfaceState& ctx_primary, hal::IVideoOutput* video) {
    return allocate_banks(ctx_primary, video);
}

i32 SurfaceSystem::shutdown() noexcept {
    palette_created = false;
    return init_records();
}

i32 SurfaceSystem::blit_ram(GfxSurfaceBuffer& src, i32 sx, i32 sy, i32 w, i32 h,
                            GfxSurfaceBuffer& dst, i32 dx, i32 dy) noexcept {
    // Intersect in wide arithmetic before computing either row address.
    const auto left = std::max<int64_t>({0, -int64_t(sx), -int64_t(dx)});
    const auto top = std::max<int64_t>({0, -int64_t(sy), -int64_t(dy)});
    const auto right = std::min<int64_t>({w, int64_t(src.width) - sx, int64_t(dst.width) - dx});
    const auto bottom = std::min<int64_t>({h, int64_t(src.height) - sy, int64_t(dst.height) - dy});
    if (right <= left || bottom <= top) return 1;
    const bool reverse = &src == &dst && dy > sy;
    for (auto i = top; i < bottom; ++i) {
        const auto row = reverse ? bottom - 1 - (i - top) : i;
        const auto* from = src.storage.data() + (sy + row) * src.width + (sx + left);
        auto* to = dst.storage.data() + (dy + row) * dst.width + (dx + left);
        std::memmove(to, from, static_cast<size_t>(right - left));
    }
    return 1;
}

bool SurfaceSystem::flip_menu(SurfaceState& frame, hal::IVideoOutput* video) {
    auto& back = type1[0];
    if (frame.width != i32(back.width) || frame.height != i32(back.height) ||
        frame.pixels.size() != back.storage.size()) return false;
    if (!copy_pixels(frame.pixels.data(), frame.width, 0, 0, frame.width, frame.height, back, 0, 0))
        return false;
    if (!set_palette(frame, reinterpret_cast<const u8*>(frame.palette.data()))) return false;
    return present(frame, video, back) == 1;
}

i32 SurfaceSystem::publish(SurfaceState& ctx_primary, hal::IVideoOutput* video, GfxSurfaceBuffer& surf) {
    if (!primary.active || primary.lost || surf.lost ||
        primary.width != surf.width || primary.height != surf.height ||
        primary.storage.size() != surf.storage.size()) return 0;
    std::memcpy(primary.storage.data(), surf.storage.data(), surf.storage.size());

    if (ctx_primary.pixels.size() != surf.storage.size() ||
        ctx_primary.width != static_cast<i32>(surf.width) ||
        ctx_primary.height != static_cast<i32>(surf.height)) {
        ctx_primary.resize(surf.width, surf.height);
    }
    std::memcpy(ctx_primary.pixels.data(), surf.storage.data(), surf.storage.size());
    ctx_primary.pitch_bytes = (surf.pitch_bytes > 0) ? surf.pitch_bytes : static_cast<i32>(surf.width);
    ctx_primary.bit_depth = static_cast<i32>(surf.bit_depth);
    ctx_primary.palette = palette;

    if (video != nullptr) {
        const hal::FrameView frame{
            surf.width,
            surf.height,
            static_cast<u32>(ctx_primary.pitch_bytes),
            ctx_primary.pixels,
            &ctx_primary.palette,
        };
        video->present(frame);
    }

    return 1;
}

} // namespace rd::gfx
