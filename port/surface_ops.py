"""Compile the original surface operations over per-engine indexed RAM banks."""
from pathlib import Path
import sys
import re

ACCESS = tuple('Gfx_Surface' + suffix for suffix in (
    'ConfigureNative', 'ConfigureSurfaceNative', 'ReservedNative', 'LockNative',
    'UnlockNative', 'ClearNative', 'CopyPixelsNative', 'ConfigureDispatch',
    'ConfigureSurfaceDispatch', 'LockDispatch', 'UnlockDispatch', 'CopyPixelsDispatch',
)) + ('Gfx_ClearSurfaceNative',)


FUNCTIONS = ACCESS + (
    'Gfx_InstallSurfaceDispatch', 'Gfx_SurfaceOpenNative', 'Gfx_SurfaceRebuildNative',
    'Gfx_SurfaceShutdownNative',
    'Gfx_InitSurfaceRecords', 'Gfx_SurfaceRestoreNative', 'Gfx_SurfaceRestoreDispatch',
    'Gfx_SurfaceBlitNative', 'Gfx_SurfaceBlitDispatch', 'Gfx_SurfacePresentNative',
    'Gfx_PresentSurfaceNative', 'Gfx_SurfaceSetPaletteNative',
)


def lifecycle(function):
    def body(name):
        text = function('Gfx_' + name)
        return text[text.index('{') + 1:text.rindex('}')].strip()

    def banks(text):
        return (text.replace('g_nativePrimarySurface', 'primary')
                .replace('sizeof(g_nativeType1Surfaces) / sizeof(*record)', 'type1.size()')
                .replace('sizeof(g_nativeType2Surfaces) / sizeof(*record)', 'type2.size()')
                .replace('g_nativeType1Surfaces', 'type1.data()')
                .replace('g_nativeType2Surfaces', 'type2.data()')
                .replace('volatile GfxSurfaceRecord', 'GfxSurfaceRecord'))

    def slot(name):
        return re.sub(r'(?<!^)([A-Z])', r'_\1', name).lower()

    def assignment(match):
        field, callback = map(slot, match.groups())
        if callback == 'shutdown':
            callback = 'release_banks'
        return f'dispatch.{field} = &SurfaceSystem::{callback};'

    install, count = re.subn(r'g_surface(\w+) = Gfx_Surface(\w+)Native;',
                             assignment, body('InstallSurfaceDispatch'))
    assert count == 14

    def mode(rebuild):
        text = body('SurfaceRebuildNative' if rebuild else 'SurfaceOpenNative')
        # Keep the record writes after successful primary and attached surface
        # creation. Storage and the video mode request replace the COM calls.
        first = text.index('        width = g_nativeSurfaceWidth;', text.index('DDSCAPS_PRIMARYSURFACE'))
        limit = 'count' if rebuild else 'index'
        header = text[first:text.index('        if (' + limit + ' >= 5)', first)]
        start = text.index('                width = g_nativeSurfaceWidth;', first)
        end = text.index('        }\n', text.index('            } while (index <', start))
        attached = text[start:end]
        attached = re.sub(r'^ +(?:record->surface =|cursor \+=).*\n', '', attached, flags=re.M)
        entries = 'g_nativeRebuildPaletteEntries' if rebuild else 'g_nativePaletteEntries'
        start = text.index('        ' + entries + '[0].peRed')
        colors = text[start:text.index('        draw =', start)]
        colors = (colors.replace(entries, 'palette').replace('peRed', 'r')
                  .replace('peGreen', 'g').replace('peBlue', 'b'))
        op = 'rebuild' if rebuild else 'open'
        counter = 'count' if rebuild else 'backbuffer_limit'
        code = f"""
i32 SurfaceSystem::{op}(SurfaceState& frame, hal::IVideoOutput* video) {{
    int width, height, depth, index, {counter};
    if (!begin_mode(frame, video, {'true' if rebuild else 'false'})) return 0;
    // Windowed rebuild only resets records. Windowed open creates
    // offscreen buffers with the same published dimensions but no flip cap.
    {'if (!fullscreen) return finish_mode(frame);' if rebuild else ''}
    {{
{header}        primary.storage.assign(size_t(width) * height, 0);
        if ({limit} >= 5) return 0;
        if (backbuffer_count > 0) {{
            index = 0;
            do {{
                auto* record = &type1[index];
                record->storage.assign(size_t(surface_width) * surface_height, 0);
                record->flip_capable = fullscreen != 0;
{attached}        }}
    }}
    if (fullscreen) {{
{colors}        palette_created = true;
    }}
    return finish_mode(frame);
}}
"""
        return (code.replace('g_nativePrimarySurface.', 'primary.').replace('primary->', 'primary.')
                .replace('g_nativeSurfaceWidth', 'surface_width').replace('g_nativeSurfaceHeight', 'surface_height')
                .replace('g_nativeSurfaceBitDepth', 'surface_bit_depth').replace('g_nativeBackbufferCount', 'backbuffer_count'))

    shutdown = banks(body('SurfaceShutdownNative'))
    loop = shutdown[shutdown.index('    for (bank'):shutdown.index('    if (g_nativeFullscreen != 0 && *palette_cell')]
    loop = loop.replace('g_nativeFullscreen', 'fullscreen')
    loop = loop[:loop.index('            surface =')] + """            if (!record->storage.empty()) {
                record->storage.clear();
                record->read_pixels = record->write_pixels = nullptr;
""" + loop[loop.index('                record->active ='):]
    constructors = f"""
i32 SurfaceSystem::install() noexcept {{
    {install}
}}
{mode(False)}
{mode(True)}
i32 SurfaceSystem::release_banks() noexcept {{
    int bank;
    GfxSurfaceRecord *record, *end;
{loop}
    if (fullscreen) palette_created = false;
    return 1;
}}
"""

    init = banks(body('InitSurfaceRecords')).replace('record->surface = 0;', """
        record->storage.clear();
        record->flip_capable = record->lost = false;""".strip())
    restore = banks(body('SurfaceRestoreNative')).replace('    LPDIRECTDRAWSURFACE object;', '')
    restore = restore[:restore.index('            object =')] + """            if (!record->lost) continue;
            record->lost = false;
""" + restore[restore.index('            record->restore_marker'):]
    palette = body('SurfaceSetPaletteNative')
    palette = palette[:palette.index('    return IDirectDrawPalette')] + """    frame.palette = palette;
    return 1;"""
    palette = (palette.replace('volatile PALETTEENTRY', 'hal::RgbColor')
               .replace('g_nativePalette == 0', '!palette_created || !rgb')
               .replace('g_nativeSetPaletteEntries', 'palette.data()')
               .replace('peRed', 'r').replace('peGreen', 'g').replace('peBlue', 'b'))

    blit = body('SurfaceBlitNative')
    blit = blit[:blit.index('    image =')].replace('    receiver = to->surface;', '')
    blit = blit.replace('    LPDIRECTDRAWSURFACE receiver, image;', '')
    blit += """    return blit_ram(*source, rectangle.left, rectangle.top,
        i32(u32(rectangle.right) - u32(rectangle.left)),
        i32(u32(rectangle.bottom) - u32(rectangle.top)), *destination, destination_x, destination_y);"""

    # RAM presentation is synchronous. There is no pending driver queue to poll.
    present = body('SurfacePresentNative')
    present = present[present.index('if (surface->storage_kind'):present.index('    receiver =')]
    present += """    if (!surface->flip_capable) return 0;
    return publish(frame, video, *surface);"""
    return constructors + f"""
i32 SurfaceSystem::init_records() noexcept {{
    {init}
}}

i32 SurfaceSystem::restore() noexcept {{
    auto g_surfaceRestore = [&]() -> int {{
        {restore}
    }};
    {body('SurfaceRestoreDispatch')}
}}

i32 SurfaceSystem::set_palette(SurfaceState& frame, const u8* rgb) noexcept {{
    static_assert(sizeof(hal::RgbColor) == 3);
    {palette}
}}

i32 SurfaceSystem::blit(GfxSurfaceBuffer& src, i32 x, i32 y, i32 width, i32 height,
                        GfxSurfaceBuffer& dst, i32 destination_x, i32 destination_y) noexcept {{
    auto* source = &src;
    auto* destination = &dst;
    auto g_surfaceBlit = [](GfxSurfaceRecord *source, int x, int y, int width, int height,
                            GfxSurfaceRecord *destination, int destination_x, int destination_y) -> int {{
        using LONG = i32;
        struct RECT {{ i32 left, top, right, bottom; }};
        {blit}
    }};
    {body('SurfaceBlitDispatch')}
}}

i32 SurfaceSystem::present(SurfaceState& frame, hal::IVideoOutput* video, GfxSurfaceBuffer& back) {{
    auto* surface = &back;
    auto g_surfacePresent = [&](GfxSurfaceRecord* surface) -> int {{
        {present}
    }};
    {body('PresentSurfaceNative')}
}}
"""


def generate(surface, dispatch):
    source = surface.read_text() + '\n' + dispatch.read_text()

    def function(name):
        start = source.index('int ' + name + '(')
        return 'static ' + source[start:source.index('\n}', start) + 2]

    code = '\n'.join(map(function, ACCESS))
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
    if (surface->lost) {
        surface->lost = false;
        record->restore_marker = 1;
    }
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
#include <rd/core/context.hpp>
#include <algorithm>
#include <cstring>
namespace rd::gfx {
using GfxSurfaceRecord = GfxSurfaceBuffer;
static void copy_word(uintptr_t dst, uintptr_t src) {
    uint32_t value;
    std::memcpy(&value, (const void*)src, sizeof(value));
    std::memcpy((void*)dst, &value, sizeof(value));
}
''' + lifecycle(function) + code + '''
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
