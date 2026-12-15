#include <ddraw.h>
#include <string.h>
#include "platform.h"
#include "race.h"
#include "surface.h"

enum { Rows = 3, Pitch = 176, Guard = 16 };
static unsigned char pixels[Rows * Pitch + 2 * Guard];
static IDirectDrawSurfaceVtbl callbacks;
static IDirectDrawSurface device;
static GfxSurfaceRecord *target;
static int locks, unlocks, losses, presents;

static HRESULT STDMETHODCALLTYPE is_lost(LPDIRECTDRAWSURFACE object)
{
    if (object != &device || losses != locks)
        ExitProcess(10);
    ++losses;
    return DD_OK;
}

static HRESULT STDMETHODCALLTYPE lock_pixels(LPDIRECTDRAWSURFACE object, LPRECT area,
    LPDDSURFACEDESC descriptor, DWORD flags, HANDLE event)
{
    DWORD expected = DDLOCK_WAIT | (locks == 0 ? DDLOCK_WRITEONLY : DDLOCK_READONLY);

    if (object != &device || area != NULL || event != NULL || descriptor->dwSize != sizeof(*descriptor)
        || flags != expected || losses != locks + 1 || unlocks != locks + 1
        || target->locked || target->lock_mode)
        ExitProcess(11);
    ++locks;
    descriptor->lpSurface = pixels + Guard;
    descriptor->lPitch = Pitch;
    return DD_OK;
}

static HRESULT STDMETHODCALLTYPE unlock_pixels(LPDIRECTDRAWSURFACE object, LPVOID arg)
{
    if (object != &device || arg != &target->surface || unlocks != locks ||
        target->lock_mode != (unlocks == 0 ? 1 : 3) || target->locked != 1)
        ExitProcess(12);
    ++unlocks;
    return DD_OK;
}

static int presented(GfxSurfaceRecord *surface)
{
    if (surface != target || locks != 2 || unlocks != 2 || losses != 2 || presents)
        ExitProcess(13);
    ++presents;
    return 1;
}

static void present_frame(int width, int primary)
{
    unsigned int index;

    locks = unlocks = losses = presents = 0;
    target = primary ? &g_nativePrimarySurface : (GfxSurfaceRecord *)&g_nativeType1Surfaces[0];
    memset(pixels, 0xad, sizeof(pixels));
    memset(target, 0, sizeof(*target));
    target->active = 1;
    target->locked = 1;
    target->lock_mode = 1;
    target->surface = &device;
    g_raceViewportMode4949C4 = primary;
    g_gameWidth553000 = width;
    g_gameHeight563C10 = Rows;
    for (index = 0; index < (unsigned int)(Rows * width); ++index)
        g_gameSurfaceBuffer563DB0[index] = (unsigned char)((index * 29u) ^ (index / 7u));

    Race_PresentScreen();
    if (locks != 2 || unlocks != 2 || losses != 2 || presents != !primary ||
        target->locked != 1 || target->lock_mode != 1 || target->pitch_bytes != Pitch ||
        target->read_pixels != pixels + Guard || target->write_pixels != NULL)
        ExitProcess(14);

    for (index = 0; index < sizeof(pixels); ++index) {
        unsigned int offset = index - Guard;
        unsigned int row = offset / Pitch;
        unsigned int x = offset % Pitch;
        unsigned char expected = 0xad;
        if (row < Rows && x < (unsigned int)width)
            expected = g_gameSurfaceBuffer563DB0[row * width + x];
        if (pixels[index] != expected)
            ExitProcess(47);
    }
}

int main(void)
{
    callbacks.IsLost = is_lost;
    callbacks.Lock = lock_pixels;
    callbacks.Unlock = unlock_pixels;
    device.lpVtbl = &callbacks;
    if (((uintptr_t)g_gameSurfaceBuffer563DB0 & 3u) != 0 ||
        !Gfx_InstallSurfaceDispatch() || g_surfaceCopyPixels != Gfx_SurfaceCopyPixelsNative)
        ExitProcess(15);
    g_surfacePresent = presented;
    present_frame(160, 1);
    present_frame(159, 0);
    return 0;
}
