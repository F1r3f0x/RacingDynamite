#include <ddraw.h>
#include "surface.h"

static IDirectDrawSurfaceVtbl methods;
static IDirectDrawSurface objects[3];
static unsigned int count;
static unsigned int calls[8];

static HRESULT STDMETHODCALLTYPE is_lost(LPDIRECTDRAWSURFACE surface)
{
    unsigned int id = (unsigned int)(surface - objects);
    if (id >= 3 || count >= 8)
        ExitProcess(10);
    calls[count++] = id;
    if (id == 0) {
        g_nativePrimarySurface.surface = &objects[1];
        return DDERR_SURFACELOST;
    }
    return id == 2 ? DDERR_SURFACELOST : DD_OK;
}

static HRESULT STDMETHODCALLTYPE restore(LPDIRECTDRAWSURFACE surface)
{
    unsigned int id = (unsigned int)(surface - objects);
    if (id >= 3 || count >= 8)
        ExitProcess(11);
    calls[count++] = 10 + id;
    return E_FAIL;
}

int main(void)
{
    unsigned int i;
    for (i = 0; i < 3; ++i)
        objects[i].lpVtbl = &methods;
    methods.IsLost = is_lost;
    methods.Restore = restore;

    if (!Gfx_InitSurfaceRecords() || !Gfx_InstallSurfaceDispatch()
            || g_surfaceRestore != Gfx_SurfaceRestoreNative || !Gfx_SurfaceRestoreDispatch())
        ExitProcess(12);
    g_nativePrimarySurface.active = 1;
    g_nativePrimarySurface.surface = &objects[0];
    g_nativeType1Surfaces[4].active = 1;
    g_nativeType1Surfaces[4].surface = &objects[2];
    g_nativeType2Surfaces[0].active = 2;
    g_nativeType2Surfaces[0].surface = &objects[2];
    g_nativeType2Surfaces[19].active = 1;
    g_nativeType2Surfaces[19].surface = &objects[1];
    if (Gfx_SurfaceRestoreDispatch() != 0 || count != 5
            || calls[0] != 0 || calls[1] != 11 || calls[2] != 2 || calls[3] != 12 || calls[4] != 1
            || g_nativePrimarySurface.restore_marker != 1 || g_nativeType1Surfaces[4].restore_marker != 1
            || g_nativeType2Surfaces[0].restore_marker != 0 || g_nativeType2Surfaces[19].restore_marker != 0)
        ExitProcess(42);
    return 0;
}
