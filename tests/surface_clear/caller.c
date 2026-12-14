#include <ddraw.h>
#include <string.h>
#include "surface.h"

static unsigned char pixels[192];
static GfxSurfaceRecord record;
static IDirectDrawSurfaceVtbl callbacks;
static IDirectDrawSurface device;
static unsigned int event_count;
static unsigned int events[8];

static HRESULT STDMETHODCALLTYPE is_lost(LPDIRECTDRAWSURFACE self)
{
    if (self != &device || event_count >= 8)
        ExitProcess(10);
    events[event_count++] = 0x100;
    return DD_OK;
}

static HRESULT STDMETHODCALLTYPE lock_pixels(LPDIRECTDRAWSURFACE self, LPRECT area,
    LPDDSURFACEDESC descriptor, DWORD flags, HANDLE event)
{
    if (self != &device || area != NULL || event != NULL || descriptor->dwSize != sizeof(*descriptor)
            || event_count >= 8)
        ExitProcess(11);
    events[event_count++] = flags;
    descriptor->lpSurface = pixels;
    descriptor->lPitch = 9;
    return DD_OK;
}

static HRESULT STDMETHODCALLTYPE unlock_pixels(LPDIRECTDRAWSURFACE self, LPVOID argument)
{
    if (self != &device || argument != &record.surface || event_count >= 8)
        ExitProcess(12);
    events[event_count++] = 0x200;
    return DD_OK;
}

static void clear_surface(int mode)
{
    unsigned int index;
    static const unsigned int initial[] = {0x100, DDLOCK_WAIT | DDLOCK_WRITEONLY, 0x200};
    static const unsigned int restore[] = {0x200, 0x100, DDLOCK_WAIT | DDLOCK_WRITEONLY,
                                           0x200, 0x100, DDLOCK_WAIT | DDLOCK_READONLY};

    memset(pixels, 0xa5, sizeof(pixels));
    memset(&record, 0, sizeof(record));
    record.active = -1;
    record.lock_mode = mode;
    record.locked = mode != 0;
    record.write_pixels = pixels;
    record.width = 3;
    record.height = 2;
    record.pitch_bytes = 9;
    record.surface = &device;
    event_count = 0;

    if (!Gfx_ClearSurfaceNative(&record))
        ExitProcess(13);
    for (index = 0; index < sizeof(pixels); ++index) {
        int cleared = index < 12 || (index >= 36 && index < 48);
        if (pixels[index] != (cleared ? 0 : 0xa5))
            ExitProcess(42);
    }
    if (record.lock_mode != mode || record.locked != (mode != 0))
        ExitProcess(14);
    if (mode == 0 && (event_count != 3 || memcmp(events, initial, sizeof(initial)) != 0))
        ExitProcess(15);
    if (mode == 1 && (event_count != 6 || memcmp(events, restore, sizeof(restore)) != 0))
        ExitProcess(16);
    if (mode == 3 && event_count != 0)
        ExitProcess(17);
}

int main(void)
{
    callbacks.IsLost = is_lost;
    callbacks.Lock = lock_pixels;
    callbacks.Unlock = unlock_pixels;
    device.lpVtbl = &callbacks;
    if (!Gfx_InstallSurfaceDispatch() || g_surfaceClear != Gfx_SurfaceClearNative)
        ExitProcess(18);
    clear_surface(0);
    clear_surface(1);
    clear_surface(3);
    return 0;
}
