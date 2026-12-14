#include <ddraw.h>
#include "surface.h"

static IDirectDrawSurface source_interface, dest_interface;
static IDirectDrawSurfaceVtbl methods;
static unsigned int transfers;
static HRESULT response;

static HRESULT STDMETHODCALLTYPE blt_fast(LPDIRECTDRAWSURFACE to, DWORD x, DWORD y,
    LPDIRECTDRAWSURFACE from, LPRECT rect, DWORD flags)
{
    ++transfers;
    if (flags != DDBLTFAST_WAIT || to != &dest_interface || from != &source_interface
            || x != (DWORD)-17 || y != 0x7FFFFFFFu || rect->left != 0x7FFFFFFF
            || rect->top != -4 || (DWORD)rect->right != 0x80000001u || rect->bottom != -9)
        ExitProcess(42);
    return response;
}

int main(void)
{
    GfxSurfaceRecord source = {0}, destination = {0};

    if (!Gfx_InstallSurfaceDispatch() || g_surfaceBlit != Gfx_SurfaceBlitNative)
        ExitProcess(11);
    if (Gfx_SurfaceBlitDispatch(&source, 0, 0, 0, 0, NULL, 0, 0) != 0 || transfers != 0)
        ExitProcess(12);
    methods.BltFast = blt_fast;
    source_interface.lpVtbl = &methods;
    dest_interface.lpVtbl = &methods;
    source.active = -1;
    source.surface = &source_interface;
    destination.active = 2;
    destination.surface = &dest_interface;
    if (Gfx_SurfaceBlitDispatch(&source, 0x7FFFFFFF, -4, 2, -5, &destination, -17, 0x7FFFFFFF) != 1
            || transfers != 1)
        ExitProcess(13);
    response = E_FAIL;
    if (Gfx_SurfaceBlitDispatch(&source, 0x7FFFFFFF, -4, 2, -5, &destination, -17, 0x7FFFFFFF) != 0
            || transfers != 2)
        ExitProcess(14);
    return 0;
}
