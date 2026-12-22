#ifndef RD_CORE_GFX_SURFACE_SYSTEM_HPP
#define RD_CORE_GFX_SURFACE_SYSTEM_HPP

#include <array>
#include <rd/core/hal/video.hpp>
#include <rd/core/types.hpp>
#include <vector>

namespace rd {
struct SurfaceState;
} // namespace rd

namespace rd::gfx {

// Pure-RAM 8-bit replacement for DirectDraw GfxSurfaceRecord (decomp/src/surface.c).
struct GfxSurfaceBuffer {
    i32 active = 0;
    u32 restore_marker = 0;
    u32 locked = 0;
    i32 lock_mode = 0; // 0 = unlocked, 1 = read-only, 2 = read-write, 3 = write-only
    const u8* read_pixels = nullptr;
    u8* write_pixels = nullptr;
    i32 pitch_bytes = 0;
    u32 width = 0;
    u32 height = 0;
    u32 bit_depth = 8;
    u32 storage_kind = 0; // 0 = primary, 1 = type1 backbuffer, 2 = type2 offscreen
    bool lost = false;
    bool flip_capable = false;
    std::vector<u8> storage;

    void allocate_ram(u32 w, u32 h, u32 depth, u32 kind) {
        lost = false;
        flip_capable = kind == 1;
        width = w;
        height = h;
        pitch_bytes = static_cast<i32>(w);
        bit_depth = depth;
        storage_kind = kind;
        storage.assign(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), 0u);
        active = 1;
        restore_marker = 1;
        locked = 0;
        lock_mode = 0;
        read_pixels = nullptr;
        write_pixels = nullptr;
    }

};

struct SurfaceSystem {
    i32 fullscreen = 1;
    i32 surface_width = 640;
    i32 surface_height = 480;
    i32 surface_bit_depth = 8;
    i32 backbuffer_count = 1;
    bool palette_created = false;
    hal::Palette256 palette{};

    GfxSurfaceBuffer primary{};
    std::array<GfxSurfaceBuffer, 5> type1{};
    std::array<GfxSurfaceBuffer, 20> type2{};

    SurfaceSystem() { install(); }
    i32 install() noexcept;
    i32 init_records() noexcept;
    i32 configure(u32 o0, u32 o1, u32 o2, u32 o3) noexcept;
    i32 configure_surface(u32 o0, u32 o1, u32 o2, u32 o3, u32 o4) noexcept;
    i32 reserved() noexcept;

    i32 open(SurfaceState& ctx_primary, hal::IVideoOutput* video);
    i32 rebuild(SurfaceState& ctx_primary, hal::IVideoOutput* video);
    i32 shutdown() noexcept;
    i32 release_banks() noexcept;
    i32 restore() noexcept;

    i32 lock(GfxSurfaceBuffer& surf, i32 mode) noexcept;
    i32 unlock(GfxSurfaceBuffer& surf) noexcept;
    i32 clear(GfxSurfaceBuffer& surf) noexcept;
    i32 blit(GfxSurfaceBuffer& src, i32 sx, i32 sy, i32 w, i32 h,
             GfxSurfaceBuffer& dst, i32 dx, i32 dy) noexcept;
    i32 copy_pixels(const u8* pixels, i32 stride, i32 sx, i32 sy, i32 w, i32 h,
                    GfxSurfaceBuffer& dst, i32 dx, i32 dy) noexcept;
    i32 set_palette(SurfaceState& ctx_primary, const u8* rgb_768) noexcept;
    bool flip_menu(SurfaceState& frame, hal::IVideoOutput* video);
    i32 present(SurfaceState& ctx_primary, hal::IVideoOutput* video, GfxSurfaceBuffer& surf);

    // Typed per-engine equivalents of the 14 installed surface callbacks.
    struct Dispatch {
        decltype(&SurfaceSystem::configure) configure;
        decltype(&SurfaceSystem::open) open;
        decltype(&SurfaceSystem::rebuild) rebuild;
        decltype(&SurfaceSystem::release_banks) shutdown;
        decltype(&SurfaceSystem::configure_surface) configure_surface;
        decltype(&SurfaceSystem::blit) blit;
        decltype(&SurfaceSystem::copy_pixels) copy_pixels;
        decltype(&SurfaceSystem::clear) clear;
        decltype(&SurfaceSystem::present) present;
        decltype(&SurfaceSystem::reserved) reserved;
        decltype(&SurfaceSystem::lock) lock;
        decltype(&SurfaceSystem::unlock) unlock;
        decltype(&SurfaceSystem::set_palette) set_palette;
        decltype(&SurfaceSystem::restore) restore;
    } dispatch{};

private:
    i32 publish(SurfaceState& frame, hal::IVideoOutput* video, GfxSurfaceBuffer& back);
    static i32 blit_ram(GfxSurfaceBuffer& src, i32 sx, i32 sy, i32 w, i32 h,
                        GfxSurfaceBuffer& dst, i32 dx, i32 dy) noexcept;
    i32 begin_mode(SurfaceState& frame, hal::IVideoOutput* video, bool rebuilding);
    i32 finish_mode(SurfaceState& frame);
};

} // namespace rd::gfx

#endif // RD_CORE_GFX_SURFACE_SYSTEM_HPP
