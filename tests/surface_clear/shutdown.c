#include <ddraw.h>
#include "geputget.h"
#include "surface.h"

struct NativeSurfaceState {
    LPDIRECTDRAWCLIPPER volatile clipper;
    volatile int32_t desktop_bit_depth;
    const char backbuffer_message[32];
    const char backbuffer_limit_message[46];
};
extern struct NativeSurfaceState g_nativeSurfaceState;
extern LPDIRECTDRAWPALETTE g_nativePalette;
extern LPDIRECTDRAW volatile g_nativeDirectDraw;

static IDirectDrawSurfaceVtbl surface_methods;
static IDirectDrawClipperVtbl clipper_methods;
static IDirectDrawPaletteVtbl palette_methods;
static IDirectDrawVtbl draw_methods;
static IDirectDrawSurface initial_primary, secondary;
static IDirectDrawClipper clipper;
static IDirectDrawPalette palette;
static IDirectDraw draw;
static unsigned int call_order[10], count;

static ULONG STDMETHODCALLTYPE release_surface(LPDIRECTDRAWSURFACE object)
{
    if (count >= 10 || (object != &secondary && object != &initial_primary))
        ExitProcess(10);
    call_order[count++] = object == &secondary ? 2 : 6;
    return 300;
}

static ULONG STDMETHODCALLTYPE release_clipper(LPDIRECTDRAWCLIPPER object)
{
    if (count >= 10 || object != &clipper)
        ExitProcess(11);
    call_order[count++] = 1;
    g_nativeFullscreen = -1;
    return 301;
}

static ULONG STDMETHODCALLTYPE release_palette(LPDIRECTDRAWPALETTE object)
{
    if (count >= 10 || object != &palette)
        ExitProcess(12);
    call_order[count++] = 3;
    return 302;
}

static ULONG STDMETHODCALLTYPE release_draw(LPDIRECTDRAW object)
{
    if (count >= 10 || object != &draw)
        ExitProcess(13);
    call_order[count++] = 4;
    return 303;
}

static int shutdown_sprite(void)
{
    if (count >= 10)
        ExitProcess(14);
    call_order[count++] = 5;
    return 19;
}

int main(void)
{
    surface_methods.Release = release_surface;
    initial_primary.lpVtbl = &surface_methods;
    secondary.lpVtbl = &surface_methods;
    clipper_methods.Release = release_clipper;
    clipper.lpVtbl = &clipper_methods;
    palette_methods.Release = release_palette;
    palette.lpVtbl = &palette_methods;
    draw_methods.Release = release_draw;
    draw.lpVtbl = &draw_methods;

    if (!Gfx_InitSurfaceRecords() || !Gfx_InstallSurfaceDispatch())
        ExitProcess(15);
    g_spriteShutdown = shutdown_sprite;
    g_nativeFullscreen = 0;
    g_nativePrimarySurface.active = 1;
    g_nativePrimarySurface.surface = &initial_primary;
    g_nativeType2Surfaces[19].active = 0;
    g_nativeType2Surfaces[19].surface = &secondary;
    g_nativeType2Surfaces[19].restore_marker = 23;
    g_nativeSurfaceState.clipper = &clipper;
    g_nativePalette = &palette;
    g_nativeDirectDraw = &draw;

    if (Gfx_Shutdown() != 19 || count != 5 || call_order[0] != 1 || call_order[1] != 2
            || call_order[2] != 3 || call_order[3] != 4 || call_order[4] != 5)
        ExitProcess(42);
    if (g_nativePrimarySurface.surface != &initial_primary || g_nativePrimarySurface.active != 1
            || g_nativeType2Surfaces[19].surface != NULL || g_nativeType2Surfaces[19].active != 0
            || g_nativeSurfaceState.clipper != &clipper || g_nativePalette != NULL || g_nativeDirectDraw != NULL
            || g_nativeType2Surfaces[19].restore_marker != 23)
        ExitProcess(43);
    return 0;
}
