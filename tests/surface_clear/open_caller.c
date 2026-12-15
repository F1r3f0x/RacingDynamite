#include <ddraw.h>
#include <string.h>
#include "geputget.h"
#include "platform.h"
#include "surface.h"

extern HWND volatile g_nativeSurfaceWindow;

static int open_windowed(int backbuffer_count)
{
    DDSURFACEDESC descriptor;
    LPDIRECTDRAWCLIPPER clipper;
    GfxSurfaceRecord *back;
    RECT client;
    HWND window, clipper_window;
    int index;

    g_nativeBackbufferCount = backbuffer_count;
    if (!Gfx_Open())
        return 13;
    window = g_nativeWindow;
    if (!window || window != g_nativeSurfaceWindow || !IsWindowVisible(window) ||
        !GetClientRect(window, &client) || client.right != 640 || client.bottom != 480)
        return 14;
    if (g_nativePrimarySurface.active != 1 || !g_nativePrimarySurface.surface ||
        g_nativeType2Surfaces[0].active != 0)
        return 15;

    if (IDirectDrawSurface_GetClipper(g_nativePrimarySurface.surface, &clipper) != DD_OK)
        return 16;
    if (IDirectDrawClipper_GetHWnd(clipper, &clipper_window) != DD_OK || clipper_window != window)
        return 17;
    IDirectDrawClipper_Release(clipper);

    for (index = 0; index < backbuffer_count; ++index) {
        back = (GfxSurfaceRecord *)&g_nativeType1Surfaces[index];
        if (back->active != 1 || back->restore_marker != 1 || back->storage_kind != 1 ||
            back->width != 320 || back->height != 200 || back->bit_depth != 8 || !back->surface)
            return 18;
        memset(&descriptor, 0, sizeof(descriptor));
        descriptor.dwSize = sizeof(descriptor);
        if (IDirectDrawSurface_GetSurfaceDesc(back->surface, &descriptor) != DD_OK ||
            descriptor.dwHeight != 480 || !(descriptor.ddsCaps.dwCaps & DDSCAPS_OFFSCREENPLAIN))
            return 19;
        if (descriptor.dwWidth != 640)
            return 48;
    }
    if (g_nativeType1Surfaces[index].active != 0 || g_nativeType1Surfaces[index].surface != NULL)
        return 20;
    if (!Gfx_Shutdown() || !DestroyWindow(window))
        return 21;
    return 0;
}

int main(void)
{
    static const int counts[] = {0, 1, 4};
    WNDCLASSA window_class;
    int index, result;

    g_nativeWindowInstance = GetModuleHandleA(NULL);
    g_nativeFullscreen = 0;
    g_nativeSurfaceWidth = 320;
    g_nativeSurfaceHeight = 200;
    g_nativeSurfaceBitDepth = 8;
    g_nativeBackbufferCount = 1;

    if (Gfx_SelectBackend(0) != 1 || g_surfaceOpen != Gfx_SurfaceOpenNative)
        return 10;
    if (Gfx_Open() != 0 || g_nativeWindow != NULL || g_nativeSurfaceWindow != NULL)
        return 11;

    memset(&window_class, 0, sizeof(window_class));
    window_class.hInstance = g_nativeWindowInstance;
    window_class.lpfnWndProc = DefWindowProcA;
    window_class.lpszClassName = g_nativeWindowClassName;
    if (!RegisterClassA(&window_class))
        return 12;

    for (index = 0; index < sizeof(counts) / sizeof(counts[0]); ++index) {
        result = open_windowed(counts[index]);
        if (result != 0)
            return result;
    }
    return UnregisterClassA(g_nativeWindowClassName, g_nativeWindowInstance) ? 0 : 22;
}
