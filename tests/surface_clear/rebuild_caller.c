#include <ddraw.h>
#include <string.h>
#include "geputget.h"
#include "surface.h"

extern LPDIRECTDRAW volatile g_nativeDirectDraw;
extern LPDIRECTDRAWPALETTE g_nativePalette;
extern volatile PALETTEENTRY g_nativeRebuildPaletteEntries[256];

enum { OldPrimary, OldBackbuffer, Offscreen, NewPrimary, FirstAttachment, SecondAttachment };
enum { DisplayMode = 10, CreatePrimary, GetFirst, GetSecond, ReleasePalette, PaletteCreated,
       SetPalette, IsPrimaryLost, IsFirstLost, IsSecondLost };
static IDirectDrawVtbl draw_vtable;
static IDirectDrawSurfaceVtbl surface_vtable;
static IDirectDrawPaletteVtbl palette_vtable;
static IDirectDraw draw;
static IDirectDrawSurface surfaces[6];
static IDirectDrawPalette palette;
static int events[20], used, display_error;
static int attachments;

static void note(int what)
{
    if (used == sizeof(events) / sizeof(events[0]))
        ExitProcess(11);
    events[used++] = what;
}

static ULONG STDMETHODCALLTYPE release_surface(LPDIRECTDRAWSURFACE surface)
{
    note(surface - surfaces);
    return 99;
}

static ULONG STDMETHODCALLTYPE release_palette(LPDIRECTDRAWPALETTE object)
{
    if (object != &palette)
        ExitProcess(12);
    note(ReleasePalette);
    return 99;
}

static HRESULT STDMETHODCALLTYPE set_mode(LPDIRECTDRAW object, DWORD width, DWORD height, DWORD bits)
{
    if (object != &draw || width != 640 || height != 480 || bits != 8 || g_nativePrimarySurface.active ||
        g_nativeType1Surfaces[0].active || g_nativeType2Surfaces[0].active)
        ExitProcess(13);
    note(DisplayMode);
    return display_error ? DDERR_UNSUPPORTED : DD_OK;
}

static HRESULT STDMETHODCALLTYPE create_surface(LPDIRECTDRAW object, LPDDSURFACEDESC desc,
                                                 LPDIRECTDRAWSURFACE *output, IUnknown *outer)
{
    if (object != &draw || outer != NULL || output != &g_nativePrimarySurface.surface ||
        desc->dwSize != sizeof(*desc) || desc->dwFlags != (DDSD_CAPS | DDSD_BACKBUFFERCOUNT) ||
        desc->dwBackBufferCount != 1 || desc->dwHeight || desc->dwWidth ||
        desc->ddsCaps.dwCaps != (DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX))
        ExitProcess(14);
    note(CreatePrimary);
    *output = &surfaces[NewPrimary];
    return DD_OK;
}

static HRESULT STDMETHODCALLTYPE get_attached(LPDIRECTDRAWSURFACE surface, LPDDSCAPS caps,
                                               LPDIRECTDRAWSURFACE *output)
{
    if (attachments > 1 || surface != &surfaces[NewPrimary + attachments] || *output != surface ||
        caps->dwCaps != (attachments == 0 ? DDSCAPS_BACKBUFFER : DDSCAPS_FLIP))
        ExitProcess(15);
    note(GetFirst + attachments);
    *output = &surfaces[FirstAttachment + attachments];
    ++attachments;
    /* The second attachment is driven by a change inside the first callback. */
    g_nativeBackbufferCount = 2;
    return DD_OK;
}

static HRESULT STDMETHODCALLTYPE create_palette(LPDIRECTDRAW object, DWORD flags, LPPALETTEENTRY entries,
                                                 LPDIRECTDRAWPALETTE *output, IUnknown *outer)
{
    int index;
    int shade;

    if (object != &draw || flags != (DDPCAPS_8BIT | DDPCAPS_ALLOW256) || outer != NULL ||
        output != &g_nativePalette || g_nativePalette != NULL ||
        entries != (LPPALETTEENTRY)g_nativeRebuildPaletteEntries)
        ExitProcess(16);
    for (index = 0; index < 256; ++index) {
        shade = index == 0 ? 0 : 255;
        if (entries[index].peRed != shade || entries[index].peGreen != shade ||
            entries[index].peBlue != shade || entries[index].peFlags != index)
            ExitProcess(49);
    }
    note(PaletteCreated);
    *output = &palette;
    return DD_OK;
}

static HRESULT STDMETHODCALLTYPE set_palette(LPDIRECTDRAWSURFACE surface, LPDIRECTDRAWPALETTE object)
{
    if (surface != &surfaces[NewPrimary] || object != &palette)
        ExitProcess(17);
    note(SetPalette);
    return DD_OK;
}

static HRESULT STDMETHODCALLTYPE is_lost(LPDIRECTDRAWSURFACE surface)
{
    if (surface < &surfaces[NewPrimary] || surface > &surfaces[SecondAttachment])
        ExitProcess(18);
    note(IsPrimaryLost + (surface - &surfaces[NewPrimary]));
    return DD_OK;
}

static void seed(int fullscreen)
{
    g_nativeFullscreen = fullscreen;
    g_nativeBackbufferCount = 1;
    g_nativeSurfaceWidth = 640;
    g_nativeSurfaceHeight = 480;
    g_nativeSurfaceBitDepth = 8;
    g_nativePalette = &palette;
    g_nativePrimarySurface.surface = &surfaces[OldPrimary];
    g_nativePrimarySurface.active = 1;
    g_nativeType1Surfaces[0].surface = &surfaces[OldBackbuffer];
    g_nativeType1Surfaces[0].active = 1;
    g_nativeType2Surfaces[19].surface = &surfaces[Offscreen];
    g_nativeType2Surfaces[19].active = 1;
    attachments = 0;
    used = 0;
}

int main(void)
{
    static const int expected[] = {OldPrimary, Offscreen, ReleasePalette, DisplayMode, CreatePrimary,
        GetFirst, GetSecond, PaletteCreated, SetPalette, IsPrimaryLost, IsFirstLost, IsSecondLost};
    int index;

    draw_vtable.SetDisplayMode = set_mode;
    draw_vtable.CreateSurface = create_surface;
    draw_vtable.CreatePalette = create_palette;
    draw.lpVtbl = &draw_vtable;
    g_nativeDirectDraw = &draw;
    palette_vtable.Release = release_palette;
    palette.lpVtbl = &palette_vtable;
    surface_vtable.Release = release_surface;
    surface_vtable.GetAttachedSurface = get_attached;
    surface_vtable.SetPalette = set_palette;
    surface_vtable.IsLost = is_lost;
    for (index = 0; index < 6; ++index)
        surfaces[index].lpVtbl = &surface_vtable;
    for (index = 0; index < 256; ++index)
        g_nativeRebuildPaletteEntries[index].peFlags = (BYTE)index;

    if (Gfx_SelectBackend(0) != 1 || g_surfaceRebuild != Gfx_SurfaceRebuildNative)
        return 21;
    seed(0);
    if (!Gfx_Rebuild() || used != 1 || events[0] != Offscreen || g_nativePalette != &palette ||
        g_nativePrimarySurface.surface || g_nativeType1Surfaces[0].surface || g_nativeType2Surfaces[19].surface)
        return 22;
    seed(1);
    display_error = 1;
    if (Gfx_Rebuild() || used != 4 || memcmp(expected, events, used * sizeof(events[0])) != 0)
        return 23;
    seed(1);
    display_error = 0;
    if (!Gfx_Rebuild() || used != sizeof(expected) / sizeof(expected[0]) ||
        memcmp(expected, events, sizeof(expected)) != 0 || g_nativeBackbufferCount != 2 ||
        g_nativePrimarySurface.surface != &surfaces[NewPrimary] || g_nativePalette != &palette ||
        g_nativeType1Surfaces[0].surface != &surfaces[FirstAttachment] ||
        g_nativeType1Surfaces[1].surface != &surfaces[SecondAttachment] ||
        g_nativeType1Surfaces[2].active != 0 || g_nativeType2Surfaces[19].active != 0)
        return 24;
    return 0;
}
