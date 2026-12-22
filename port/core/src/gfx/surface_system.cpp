#include <algorithm>
#include <cstring>
#include <rd/core/context.hpp>
#include <rd/core/gfx/surface_system.hpp>

namespace rd::gfx {

i32 SurfaceSystem::init_records() noexcept {
    primary.reset(0);
    for (auto& s : type1) {
        s.reset(1);
    }
    for (auto& s : type2) {
        s.reset(2);
    }
    return 1;
}

i32 SurfaceSystem::configure(u32, u32, u32, u32) noexcept {
    return 2;
}

i32 SurfaceSystem::configure_surface(u32, u32, u32, u32, u32) noexcept {
    return 2;
}

i32 SurfaceSystem::reserved() noexcept {
    return 2;
}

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

i32 SurfaceSystem::restore() noexcept {
    // Pure-RAM surfaces are never lost.
    return 1;
}

i32 SurfaceSystem::lock(GfxSurfaceBuffer& surf, i32 mode) noexcept {
    if (surf.active == 0) {
        return 0;
    }
    if (surf.locked == 1 && surf.lock_mode == mode) {
        return 1;
    }
    if (mode < 1 || mode > 3) {
        return 0;
    }

    u8* base = surf.storage.data();
    surf.read_pixels = (mode == 3) ? nullptr : base;
    surf.write_pixels = (mode == 1) ? nullptr : base;
    surf.pitch_bytes = static_cast<i32>(surf.width);
    surf.lock_mode = mode;
    surf.locked = 1;
    return 1;
}

i32 SurfaceSystem::unlock(GfxSurfaceBuffer& surf) noexcept {
    if (surf.active == 0) {
        return 0;
    }
    if (surf.locked == 0) {
        return 1;
    }
    surf.locked = 0;
    surf.lock_mode = 0;
    surf.read_pixels = nullptr;
    surf.write_pixels = nullptr;
    return 1;
}

i32 SurfaceSystem::clear(GfxSurfaceBuffer& surf) noexcept {
    if (surf.active == 0) {
        return 0;
    }
    const i32 old_mode = surf.lock_mode;
    if (old_mode == 1 && unlock(surf) == 0) {
        return 0;
    }
    if ((old_mode == 0 || old_mode == 1) && lock(surf, 3) == 0) {
        return 0;
    }

    std::fill(surf.storage.begin(), surf.storage.end(), static_cast<u8>(0));

    if (surf.lock_mode == old_mode) {
        return 1;
    }
    if (unlock(surf) == 0) {
        return 0;
    }
    return (old_mode == 0) ? 1 : lock(surf, old_mode);
}

i32 SurfaceSystem::blit(GfxSurfaceBuffer& src, i32 sx, i32 sy, i32 w, i32 h,
                        GfxSurfaceBuffer& dst, i32 dx, i32 dy) noexcept {
    if (src.active == 0 || dst.active == 0) {
        return 0;
    }
    if (w <= 0 || h <= 0) {
        return 1;
    }

    // Clip against source and destination bounds.
    if (sx < 0) {
        dx -= sx;
        w += sx;
        sx = 0;
    }
    if (sy < 0) {
        dy -= sy;
        h += sy;
        sy = 0;
    }
    if (dx < 0) {
        sx -= dx;
        w += dx;
        dx = 0;
    }
    if (dy < 0) {
        sy -= dy;
        h += dy;
        dy = 0;
    }

    const i32 sw = static_cast<i32>(src.width);
    const i32 sh = static_cast<i32>(src.height);
    const i32 dw = static_cast<i32>(dst.width);
    const i32 dh = static_cast<i32>(dst.height);
    if (sx + w > sw) w = sw - sx;
    if (sy + h > sh) h = sh - sy;
    if (dx + w > dw) w = dw - dx;
    if (dy + h > dh) h = dh - dy;
    if (w <= 0 || h <= 0) {
        return 1;
    }

    const i32 src_pitch = (src.pitch_bytes > 0) ? src.pitch_bytes : sw;
    const i32 dst_pitch = (dst.pitch_bytes > 0) ? dst.pitch_bytes : dw;
    const bool reverse_y = (&src == &dst && dy > sy);

    for (i32 i = 0; i < h; ++i) {
        const i32 row = reverse_y ? (h - 1 - i) : i;
        const u8* srow = src.storage.data() + static_cast<std::size_t>(sy + row) * static_cast<std::size_t>(src_pitch) + static_cast<std::size_t>(sx);
        u8* drow = dst.storage.data() + static_cast<std::size_t>(dy + row) * static_cast<std::size_t>(dst_pitch) + static_cast<std::size_t>(dx);
        std::memmove(drow, srow, static_cast<std::size_t>(w));
    }
    return 1;
}

i32 SurfaceSystem::copy_pixels(const u8* pixels, i32 stride, i32 sx, i32 sy, i32 w, i32 h,
                               GfxSurfaceBuffer& dst, i32 dx, i32 dy) noexcept {
    if (dst.active == 0 || pixels == nullptr) {
        return 0;
    }
    const i32 old_mode = dst.lock_mode;
    if (old_mode == 1 && unlock(dst) == 0) {
        return 0;
    }
    if ((old_mode == 0 || old_mode == 1) && lock(dst, 3) == 0) {
        return 0;
    }

    i32 csx = sx;
    i32 csy = sy;
    i32 cdx = dx;
    i32 cdy = dy;
    i32 cw = w;
    i32 ch = h;

    if (cdx < 0) {
        csx -= cdx;
        cw += cdx;
        cdx = 0;
    }
    if (cdy < 0) {
        csy -= cdy;
        ch += cdy;
        cdy = 0;
    }
    const i32 dw = static_cast<i32>(dst.width);
    const i32 dh = static_cast<i32>(dst.height);
    if (cdx + cw > dw) cw = dw - cdx;
    if (cdy + ch > dh) ch = dh - cdy;

    if (cw > 0 && ch > 0 && stride > 0) {
        const i32 pitch = dst.pitch_bytes;
        for (i32 row = 0; row < ch; ++row) {
            const u8* srow = pixels + static_cast<std::ptrdiff_t>(csy + row) * static_cast<std::ptrdiff_t>(stride) + csx;
            u8* drow = dst.write_pixels + static_cast<std::size_t>(cdy + row) * static_cast<std::size_t>(pitch) + static_cast<std::size_t>(cdx);
            std::memmove(drow, srow, static_cast<std::size_t>(cw));
        }
    }

    if (dst.lock_mode == old_mode) {
        return 1;
    }
    if (unlock(dst) == 0) {
        return 0;
    }
    return (old_mode == 0) ? 1 : lock(dst, old_mode);
}

i32 SurfaceSystem::set_palette(SurfaceState& ctx_primary, const u8* rgb_768) noexcept {
    if (!palette_created || rgb_768 == nullptr) {
        return 0;
    }
    for (std::size_t i = 0; i < 256; ++i) {
        palette[i].r = rgb_768[i * 3 + 0];
        palette[i].g = rgb_768[i * 3 + 1];
        palette[i].b = rgb_768[i * 3 + 2];
    }
    ctx_primary.palette = palette;
    return 1;
}

i32 SurfaceSystem::present(SurfaceState& ctx_primary, hal::IVideoOutput* video, GfxSurfaceBuffer& surf) {
    if (surf.active == 0) {
        return 0;
    }

    if (&surf != &primary) {
        if (primary.active == 0 || primary.width != surf.width || primary.height != surf.height) {
            primary.allocate_ram(surf.width, surf.height, surf.bit_depth, 0);
        }
        std::memcpy(primary.storage.data(), surf.storage.data(), surf.storage.size());
    }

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

    // Matches Gfx_SurfacePresentNative: returns 1 for type-1 flip backbuffers.
    return (surf.storage_kind == 1) ? 1 : 0;
}

} // namespace rd::gfx
