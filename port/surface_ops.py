"""Compile the original surface operations over per-engine indexed RAM banks."""
from pathlib import Path
import sys

FUNCTIONS = tuple('Gfx_Surface' + suffix for suffix in (
    'ConfigureNative', 'ConfigureSurfaceNative', 'ReservedNative', 'LockNative',
    'UnlockNative', 'ClearNative', 'CopyPixelsNative', 'ConfigureDispatch',
    'ConfigureSurfaceDispatch', 'LockDispatch', 'UnlockDispatch', 'CopyPixelsDispatch',
)) + ('Gfx_ClearSurfaceNative',)


def generate(surface, dispatch):
    source = surface.read_text() + '\n' + dispatch.read_text()

    def function(name):
        start = source.index('int ' + name + '(')
        return 'static ' + source[start:source.index('\n}', start) + 2]

    code = '\n'.join(map(function, FUNCTIONS))
    for slot in ('ConfigureSurface', 'Configure', 'Lock', 'Unlock', 'Clear', 'CopyPixels'):
        code = code.replace('g_surface' + slot + '(', 'Gfx_Surface' + slot + 'Native(')

    # RAM is resident, has a fixed pitch and needs no COM unlock or restore.
    # Keep the original flag changes, including a mode switch to an invalid mode.
    def splice(start, stop, replacement):
        nonlocal code
        a = code.index(start)
        b = code.index(stop, a)
        code = code[:a] + replacement + code[b:]

    splice('    volatile DDSURFACEDESC', '    if (record->active', '')
    splice('        object = record->surface;', '        record->lock_mode = 0;', '')
    splice('    object = record->surface;', '    record->read_pixels = mode', '''
    if (mode < 1 || mode > 3) return 0;
    auto *pixels = surface->storage.data();
''')
    splice('    if (result != DD_OK)', '    record->lock_mode = mode;', '')
    code = code.replace('record->pitch_bytes = pitch;', 'record->pitch_bytes = (int32_t)surface->width;')
    code = code.replace('    LPDIRECTDRAWSURFACE object;', '')
    splice('    object = record->surface;', '    record->locked = 0;', '')

    # Clear uses DWORD units in the old driver. RAM surfaces have one byte per pixel.
    splice('            /* The original indexes', '            ++column;', '''
            ((unsigned char *)pixels)[record->pitch_bytes * row + column] = 0;
''')
    # The x86 copier loads before storing each word. memcpy through a local
    # preserves that ordering without unaligned accesses or type punning.
    splice('                const volatile uint32_t *prefetch', '                for (i = 0; i < 40;', '')
    for dst, src in [('output', 'source'), ('to', 'from')]:
        old = f'*(volatile uint32_t *){dst} = *(const volatile uint32_t *){src};'
        code = code.replace(old, f'copy_word({dst}, {src});')
    # A span shorter than its alignment prefix has no complete word.
    code = code.replace('        middle =', '''        if (leading + trailing > (uint32_t)width) {
            leading = (uint32_t)width;
            trailing = 0;
        }
        middle =''')
    return '''#include <rd/core/gfx/surface_system.hpp>
#include <algorithm>
#include <cstring>
namespace rd::gfx {
using GfxSurfaceRecord = GfxSurfaceBuffer;
static void copy_word(uintptr_t dst, uintptr_t src) {
    uint32_t value;
    std::memcpy(&value, (const void*)src, sizeof(value));
    std::memcpy((void*)dst, &value, sizeof(value));
}
''' + code + '''
i32 SurfaceSystem::configure(u32 a, u32 b, u32 c, u32 d) noexcept {
    return Gfx_SurfaceConfigureDispatch(a, b, c, d);
}
i32 SurfaceSystem::configure_surface(u32 a, u32 b, u32 c, u32 d, u32 e) noexcept {
    return Gfx_SurfaceConfigureSurfaceDispatch(a, b, c, d, e);
}
i32 SurfaceSystem::reserved() noexcept { return Gfx_SurfaceReservedNative(); }
i32 SurfaceSystem::lock(GfxSurfaceBuffer& s, i32 mode) noexcept {
    return Gfx_SurfaceLockDispatch(&s, mode);
}
i32 SurfaceSystem::unlock(GfxSurfaceBuffer& s) noexcept {
    return Gfx_SurfaceUnlockDispatch(&s);
}
i32 SurfaceSystem::clear(GfxSurfaceBuffer& s) noexcept { return Gfx_ClearSurfaceNative(&s); }

i32 SurfaceSystem::copy_pixels(const u8* pixels, i32 stride, i32 sx, i32 sy, i32 w, i32 h,
                               GfxSurfaceBuffer& dst, i32 dx, i32 dy) noexcept {
    if (!dst.active || !pixels || stride <= 0 || sx < 0 || sy < 0) return 0;
    // Linux callers also pass clipped patches. Intersect before entering
    // the original do-while loops, which require positive, in-bounds spans.
    const auto left = std::max<int64_t>(0, -int64_t(dx));
    const auto top = std::max<int64_t>(0, -int64_t(dy));
    const auto right = std::min<int64_t>(w, int64_t(dst.width) - dx);
    const auto bottom = std::min<int64_t>(h, int64_t(dst.height) - dy);
    if (right <= left || bottom <= top) return 1;
    if (sx + right > stride || sy + bottom > INT32_MAX ||
        (sy + bottom) * stride > UINT32_MAX) return 0;
    return Gfx_SurfaceCopyPixelsDispatch(pixels, stride, int(sx + left), int(sy + top),
        int(right - left), int(bottom - top), &dst, int(dx + left), int(dy + top));
}
} // namespace rd::gfx
'''


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]), Path(sys.argv[2])))
