/* Verified Windows DirectDraw surface subsystem.
 * Reconstruction ownership is separate from unknown original source filenames.
 */
#include <ddraw.h>
#include <stddef.h>
#include <string.h>
#include "surface.h"

/* Platform backing remains owned by main.c, not duplicated here. */
extern HINSTANCE volatile g_nativeWindowInstance;
extern HWND volatile g_nativeWindow;
extern char g_nativeWindowClassName[];
extern char g_nativeWindowTitle[];

typedef char surface_record_size[(sizeof(GfxSurfaceRecord)==48)?1:-1];
typedef char surface_width_offset[(offsetof(GfxSurfaceRecord,width)==28)?1:-1];
typedef char surface_height_offset[(offsetof(GfxSurfaceRecord,height)==32)?1:-1];
typedef char surface_depth_offset[(offsetof(GfxSurfaceRecord,bit_depth)==36)?1:-1];
typedef char surface_locked_offset[(offsetof(GfxSurfaceRecord,locked)==8)?1:-1];
typedef char surface_mode_offset[(offsetof(GfxSurfaceRecord,lock_mode)==12)?1:-1];
typedef char surface_read_offset[(offsetof(GfxSurfaceRecord,read_pixels)==16)?1:-1];
typedef char surface_write_offset[(offsetof(GfxSurfaceRecord,write_pixels)==20)?1:-1];
typedef char surface_pitch_offset[(offsetof(GfxSurfaceRecord,pitch_bytes)==24)?1:-1];
typedef char surface_descriptor_size[(sizeof(DDSURFACEDESC)==108)?1:-1];
typedef char surface_descriptor_pixels[(offsetof(DDSURFACEDESC,lpSurface)==36)?1:-1];
typedef char surface_descriptor_pitch[(offsetof(DDSURFACEDESC,lPitch)==16)?1:-1];
typedef char surface_lock_slot[(offsetof(IDirectDrawSurfaceVtbl,Lock)==0x64)?1:-1];
typedef char surface_unlock_slot[(offsetof(IDirectDrawSurfaceVtbl,Unlock)==0x80)?1:-1];
typedef char surface_pointer_offset[(offsetof(GfxSurfaceRecord,surface)==44)?1:-1];
typedef char surface_is_lost_slot[(offsetof(IDirectDrawSurfaceVtbl,IsLost)==0x60)?1:-1];
typedef char surface_restore_slot[(offsetof(IDirectDrawSurfaceVtbl,Restore)==0x6c)?1:-1];
typedef char surface_blit_fast_slot[(offsetof(IDirectDrawSurfaceVtbl,BltFast)==0x1c)?1:-1];

extern GfxSurfaceRecord g_nativePrimarySurface;
extern volatile GfxSurfaceRecord g_nativeType1Surfaces[5];
extern volatile GfxSurfaceRecord g_nativeType2Surfaces[20];

/*
 * @original Gfx_InitSurfaceRecords (IGN_WIN.EXE @ 0x00456A40, inferred geputget.c)
 * @fidelity EXACT
 */
int Gfx_InitSurfaceRecords(void) {
    volatile GfxSurfaceRecord *record;
    volatile GfxSurfaceRecord *end;

    /* Each loop ends at its own verified storage bound; banks stay separate. */
    record = &g_nativePrimarySurface;
    end = &g_nativePrimarySurface + 1;
    do {
        record->active = 0;
        record->restore_marker = 0;
        record->locked = 0;
        record->lock_mode = 0;
        record->read_pixels = 0;
        record->write_pixels = 0;
        record->pitch_bytes = 0;
        record->width = 0;
        record->height = 0;
        record->bit_depth = 0;
        record->storage_kind = 0;
        record->surface = 0;
        ++record;
    } while (record < end);
    record = g_nativeType1Surfaces;
    end = g_nativeType1Surfaces + 5;
    do {
        record->active = 0;
        record->restore_marker = 0;
        record->locked = 0;
        record->lock_mode = 0;
        record->read_pixels = 0;
        record->write_pixels = 0;
        record->pitch_bytes = 0;
        record->width = 0;
        record->height = 0;
        record->bit_depth = 0;
        record->storage_kind = 1;
        record->surface = 0;
        ++record;
    } while (record < end);
    record = g_nativeType2Surfaces;
    end = g_nativeType2Surfaces + 20;
    do {
        record->active = 0;
        record->restore_marker = 0;
        record->locked = 0;
        record->lock_mode = 0;
        record->read_pixels = 0;
        record->write_pixels = 0;
        record->pitch_bytes = 0;
        record->width = 0;
        record->height = 0;
        record->bit_depth = 0;
        record->storage_kind = 2;
        record->surface = 0;
        ++record;
    } while (record < end);
    return 1;
}

/*
 * @original Gfx_SurfaceConfigureNative (IGN_WIN.EXE @ 0x0045B730, inferred geputget.c)
 * @fidelity EXACT
 */
int Gfx_SurfaceConfigureNative(unsigned int option0, unsigned int option1,
        unsigned int option2, unsigned int option3) {
    (void)option0;
    (void)option1;
    (void)option2;
    (void)option3;
    return 2;
}

/*
 * @original Gfx_SurfaceRestoreNative (IGN_WIN.EXE @ 0x0045C730, inferred geputget.c)
 * @fidelity EXACT
 */
/* Preserve original interface-field traversal, callback-visible reload order
 * and return flags. Complete-unit C trials differ; see
 * docs/ghidra/windows_surface_lifetime_matching.md. */
__declspec(naked)
int Gfx_SurfaceRestoreNative(void)
{
    enum {
        RESTORE_RECORD_BYTES = sizeof(GfxSurfaceRecord),
        RESTORE_INTERFACE = offsetof(GfxSurfaceRecord, surface),
        RESTORE_ACTIVE = offsetof(GfxSurfaceRecord, active) - RESTORE_INTERFACE,
        RESTORE_MARKER = offsetof(GfxSurfaceRecord, restore_marker) - RESTORE_INTERFACE,
        RESTORE_TYPE1_BYTES = sizeof(g_nativeType1Surfaces),
        RESTORE_TYPE2_BYTES = sizeof(g_nativeType2Surfaces),
        RESTORE_IS_LOST = offsetof(IDirectDrawSurfaceVtbl, IsLost),
        RESTORE_API = offsetof(IDirectDrawSurfaceVtbl, Restore)
    };
    __asm {
        push ebx
        push esi
        push edi
        mov esi, 1
        xor edi, edi
        cmp g_nativePrimarySurface.active, esi
        jne restore_type1
        mov eax, g_nativePrimarySurface.surface
        push eax
        mov ebx, [eax]
        call dword ptr [ebx+RESTORE_IS_LOST]
        cmp eax, 0887601c2h
        jne restore_type1
        mov eax, g_nativePrimarySurface.surface
        mov edi, esi
        push eax
        mov ebx, [eax]
        call dword ptr [ebx+RESTORE_API]
        mov g_nativePrimarySurface.restore_marker, esi
restore_type1:
        mov esi, offset g_nativeType1Surfaces + RESTORE_INTERFACE
        mov ebx, 1
restore_type1_record:
        cmp [esi+RESTORE_ACTIVE], ebx
        jne restore_type1_next
        mov eax, [esi]
        push eax
        mov eax, [eax]
        call dword ptr [eax+RESTORE_IS_LOST]
        cmp eax, 0887601c2h
        jne restore_type1_next
        mov eax, [esi]
        inc edi
        push eax
        mov eax, [eax]
        call dword ptr [eax+RESTORE_API]
        mov [esi+RESTORE_MARKER], ebx
restore_type1_next:
        add esi, RESTORE_RECORD_BYTES
        cmp esi, offset g_nativeType1Surfaces + RESTORE_TYPE1_BYTES + RESTORE_INTERFACE
        jb restore_type1_record
        mov esi, offset g_nativeType2Surfaces + RESTORE_INTERFACE
        mov ebx, 1
restore_type2_record:
        cmp [esi+RESTORE_ACTIVE], ebx
        jne restore_type2_next
        mov eax, [esi]
        push eax
        mov eax, [eax]
        call dword ptr [eax+RESTORE_IS_LOST]
        cmp eax, 0887601c2h
        jne restore_type2_next
        mov eax, [esi]
        inc edi
        push eax
        mov eax, [eax]
        call dword ptr [eax+RESTORE_API]
        mov [esi+RESTORE_MARKER], ebx
restore_type2_next:
        add esi, RESTORE_RECORD_BYTES
        cmp esi, offset g_nativeType2Surfaces + RESTORE_TYPE2_BYTES + RESTORE_INTERFACE
        jb restore_type2_record
        mov eax, 0
        test edi, edi
        jg restore_done
        mov eax, 1
restore_done:
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* Independently recovered Windows dispatch slots; loader-zeroed .data tail. */
extern GfxSurfaceConfigureProc volatile g_surfaceConfigure; /* VA 0x0050EB68 */
extern GfxSurfaceOpenProc volatile g_surfaceOpen; /* VA 0x0050EB6C */
extern GfxSurfaceRebuildProc volatile g_surfaceRebuild; /* VA 0x0050EB70 */
extern GfxSurfaceShutdownProc volatile g_surfaceShutdown; /* VA 0x0050EB74 */
extern GfxSurfaceConfigureSurfaceProc volatile g_surfaceConfigureSurface; /* VA 0x0050EB78 */
extern GfxSurfaceBlitProc volatile g_surfaceBlit; /* VA 0x0050EB7C */
extern GfxSurfaceCopyPixelsProc volatile g_surfaceCopyPixels; /* VA 0x0050EB80 */
extern GfxSurfaceClearProc volatile g_surfaceClear; /* VA 0x0050EB84 */
extern GfxSurfacePresentProc volatile g_surfacePresent; /* VA 0x0050EB88 */
extern GfxSurfaceReservedProc volatile g_surfaceReserved; /* VA 0x0050EB8C */
extern GfxSurfaceLockProc volatile g_surfaceLock; /* VA 0x0050EB90 */
extern GfxSurfaceUnlockProc volatile g_surfaceUnlock; /* VA 0x0050EB94 */
extern GfxSurfaceSetPaletteProc volatile g_surfaceSetPalette; /* VA 0x0050EB98 */
extern GfxSurfaceRestoreProc volatile g_surfaceRestore; /* VA 0x0050EB9C */

/*
 * @original Gfx_InstallSurfaceDispatch (IGN_WIN.EXE @ 0x0045B690, geputget.c)
 * @fidelity EXACT
 */
int Gfx_InstallSurfaceDispatch(void) {
    g_surfaceConfigure = Gfx_SurfaceConfigureNative;
    g_surfaceOpen = Gfx_SurfaceOpenNative;
    g_surfaceRebuild = Gfx_SurfaceRebuildNative;
    g_surfaceShutdown = Gfx_SurfaceShutdownNative;
    g_surfaceConfigureSurface = Gfx_SurfaceConfigureSurfaceNative;
    g_surfaceBlit = Gfx_SurfaceBlitNative;
    g_surfaceCopyPixels = Gfx_SurfaceCopyPixelsNative;
    g_surfaceClear = Gfx_SurfaceClearNative;
    g_surfacePresent = Gfx_SurfacePresentNative;
    g_surfaceReserved = Gfx_SurfaceReservedNative;
    g_surfaceLock = Gfx_SurfaceLockNative;
    g_surfaceUnlock = Gfx_SurfaceUnlockNative;
    g_surfaceSetPalette = Gfx_SurfaceSetPaletteNative;
    g_surfaceRestore = Gfx_SurfaceRestoreNative;
    return 1;
}


/* Native surface constructor state; independently recovered Windows initializers. */

extern LPDIRECTDRAW volatile g_nativeDirectDraw; /* VA 0x00512C50 */
extern LPDIRECTDRAWPALETTE g_nativePalette; /* VA 0x00512448 */
extern volatile PALETTEENTRY g_nativePaletteEntries[256]; /* VA 0x00512048 */
HWND volatile g_nativeSurfaceWindow = 0; /* VA 0x00493738 */
volatile int32_t g_nativeFullscreen = 1; /* VA 0x00493728 */
/* Authenticated writable span at4BAC8C. This describes known fields and two
 * trailing alignment bytes, without inferring the original allocation type.
 * const text views retain their source interface inside writable PE data.
 * See docs/ghidra/windows_surface_initialized_state.md. */
struct NativeSurfaceState {
    LPDIRECTDRAWCLIPPER volatile clipper;
    volatile int32_t desktop_bit_depth;
    const char backbuffer_message[32];
    const char backbuffer_limit_message[46];
};
struct NativeSurfaceState g_nativeSurfaceState = {
    0, 8, "Backbuffer couldn't be obtained",
    "The maximum amount of backbuffers is exceeded"
};
#define g_nativeClipper g_nativeSurfaceState.clipper
#define g_nativeDesktopBitDepth g_nativeSurfaceState.desktop_bit_depth
#define g_nativeBackbufferMessage g_nativeSurfaceState.backbuffer_message
#define g_nativeBackbufferLimitMessage g_nativeSurfaceState.backbuffer_limit_message
typedef char surface_state_size[(sizeof(struct NativeSurfaceState)==88 && sizeof(void *)==4)?1:-1];
typedef char surface_state_clipper[(offsetof(struct NativeSurfaceState,clipper)==0)?1:-1];
typedef char surface_state_desktop[(offsetof(struct NativeSurfaceState,desktop_bit_depth)==4)?1:-1];
typedef char surface_state_message[(offsetof(struct NativeSurfaceState,backbuffer_message)==8 && sizeof(g_nativeBackbufferMessage)==32)?1:-1];
typedef char surface_state_limit[(offsetof(struct NativeSurfaceState,backbuffer_limit_message)==40 && sizeof(g_nativeBackbufferLimitMessage)==46)?1:-1];

/*
 * @original Gfx_SurfaceOpenNative (IGN_WIN.EXE @ 0x0045B740, inferred geputget.c)
 * @fidelity EXACT
 */
int Gfx_SurfaceOpenNative(void) {
    HINSTANCE instance;
    HWND window;
    LPDIRECTDRAW draw;
    LPDIRECTDRAWSURFACE chain;
    LPDIRECTDRAWCLIPPER clipper;
    LPDIRECTDRAWPALETTE palette;
    DDSURFACEDESC descriptor;
    DDSCAPS caps;
    RECT rectangle;
    RECT work_area;
    HDC dc;
    LONG style;
    LONG extended_style;
    BOOL has_menu;
    int screen_width;
    int screen_height;
    int width;
    int height;
    int depth;
    int index;
    int backbuffer_limit;
    DWORD flags;
    volatile GfxSurfaceRecord *record;

    Gfx_InitSurfaceRecords();
    instance = g_nativeWindowInstance;
    screen_height = GetSystemMetrics(SM_CYSCREEN);
    screen_width = GetSystemMetrics(SM_CXSCREEN);
    window = CreateWindowExA(WS_EX_APPWINDOW, g_nativeWindowClassName,
        g_nativeWindowTitle, WS_POPUP | WS_SYSMENU, 0, 0,
        screen_width, screen_height, 0, 0, instance, 0);
    g_nativeWindow = window;
    g_nativeSurfaceWindow = window;
    if (!window) {
        return 0;
    }
    UpdateWindow(g_nativeWindow);
    SetFocus(g_nativeWindow);
    if (DirectDrawCreate(0, (LPDIRECTDRAW *)&g_nativeDirectDraw, 0) != DD_OK) {
        return 0;
    }
    flags = g_nativeFullscreen != 0 ? 0x53 : DDSCL_NORMAL;
    window = g_nativeWindow;
    draw = g_nativeDirectDraw;
    if (draw->lpVtbl->SetCooperativeLevel(draw, window, flags) != DD_OK) {
        return 0;
    }
    if (g_nativeFullscreen != 0) {
        depth = g_nativeSurfaceBitDepth;
        height = g_nativeSurfaceHeight;
        width = g_nativeSurfaceWidth;
        draw = g_nativeDirectDraw;
        if (draw->lpVtbl->SetDisplayMode(draw, width, height, depth) != DD_OK) {
            return 0;
        }
    } else {
        dc = GetDC(0);
        depth = GetDeviceCaps(dc, BITSPIXEL);
        depth = (int32_t)((uint32_t)depth * (uint32_t)GetDeviceCaps(dc, PLANES));
        g_nativeDesktopBitDepth = depth;
        ReleaseDC(0, dc);
        style = GetWindowLongA(g_nativeWindow, GWL_STYLE);
        style = (style & 0x7fffffffL) | 0xc60000L;
        SetWindowLongA(g_nativeWindow, GWL_STYLE, style);
        SetRect(&rectangle, 0, 0, 640, 480);
        extended_style = GetWindowLongA(g_nativeWindow, GWL_EXSTYLE);
        has_menu = GetMenu(g_nativeWindow) != 0;
        style = GetWindowLongA(g_nativeWindow, GWL_STYLE);
        AdjustWindowRectEx(&rectangle, style, has_menu, extended_style);
        height = (int32_t)((uint32_t)rectangle.bottom - (uint32_t)rectangle.top);
        width = (int32_t)((uint32_t)rectangle.right - (uint32_t)rectangle.left);
        SetWindowPos(g_nativeWindow, 0, 0, 0, width, height, 0x16);
        SetWindowPos(g_nativeWindow, HWND_NOTOPMOST, 0, 0, 0, 0, 0x13);
        SystemParametersInfoA(SPI_GETWORKAREA, 0, &work_area, 0);
        GetWindowRect(g_nativeWindow, &rectangle);
        if (rectangle.left < work_area.left) {
            rectangle.left = work_area.left;
        }
        if (rectangle.top < work_area.top) {
            rectangle.top = work_area.top;
        }
        SetWindowPos(g_nativeWindow, 0, rectangle.left, rectangle.top, 0, 0, 0x15);
    }
    memset(&descriptor, 0, sizeof(descriptor));
    descriptor.dwSize = sizeof(descriptor);
    if (g_nativeFullscreen != 0) {
        descriptor.dwBackBufferCount = g_nativeBackbufferCount;
        descriptor.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
        descriptor.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
        draw = g_nativeDirectDraw;
        if (draw->lpVtbl->CreateSurface(draw, &descriptor,
                (LPDIRECTDRAWSURFACE *)&g_nativePrimarySurface.surface, 0) != DD_OK) {
            return 0;
        }
        width = g_nativeSurfaceWidth;
        height = g_nativeSurfaceHeight;
        g_nativePrimarySurface.active = 1;
        g_nativePrimarySurface.restore_marker = 1;
        g_nativePrimarySurface.width = width;
        depth = g_nativeSurfaceBitDepth;
        g_nativePrimarySurface.height = height;
        index = g_nativeBackbufferCount;
        g_nativePrimarySurface.bit_depth = depth;
        if (index >= 5) {
            MessageBoxA(g_nativeWindow, g_nativeBackbufferLimitMessage, 0, 0);
            return 0;
        }
        if (g_nativeBackbufferCount > 0) {
            chain = g_nativePrimarySurface.surface;
            caps.dwCaps = DDSCAPS_BACKBUFFER;
            index = 0;
            do {
                record = &g_nativeType1Surfaces[index];
                if (index != 0) {
                    caps.dwCaps = DDSCAPS_FLIP;
                }
                if (chain->lpVtbl->GetAttachedSurface(chain, &caps, &chain) != DD_OK) {
                    MessageBoxA(g_nativeWindow, g_nativeBackbufferMessage, 0, 0);
                    return 0;
                }
                width = g_nativeSurfaceWidth;
                record->surface = chain;
                height = g_nativeSurfaceHeight;
                record->active = 1;
                depth = g_nativeSurfaceBitDepth;
                record->restore_marker = 1;
                record->width = width;
                record->height = height;
                index++;
                backbuffer_limit = g_nativeBackbufferCount;
                record->bit_depth = depth;
            } while (index < backbuffer_limit);
        }
    } else {
        descriptor.dwFlags = DDSD_CAPS;
        descriptor.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
        draw = g_nativeDirectDraw;
        if (draw->lpVtbl->CreateSurface(draw, &descriptor,
                (LPDIRECTDRAWSURFACE *)&g_nativePrimarySurface.surface, 0) != DD_OK) {
            return 0;
        }
        width = g_nativeSurfaceWidth;
        height = g_nativeSurfaceHeight;
        g_nativePrimarySurface.active = 1;
        g_nativePrimarySurface.restore_marker = 1;
        g_nativePrimarySurface.width = width;
        depth = g_nativeSurfaceBitDepth;
        g_nativePrimarySurface.height = height;
        descriptor.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
        descriptor.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        descriptor.dwWidth = 640;
        descriptor.dwHeight = 480;
        index = g_nativeBackbufferCount;
        g_nativePrimarySurface.bit_depth = depth;
        if (index >= 5) {
            MessageBoxA(g_nativeWindow, g_nativeBackbufferLimitMessage, 0, 0);
            return 0;
        }
        if (g_nativeBackbufferCount > 0) {
            index = 0;
            do {
                record = &g_nativeType1Surfaces[index];
                draw = g_nativeDirectDraw;
                if (draw->lpVtbl->CreateSurface(draw, &descriptor,
                        (LPDIRECTDRAWSURFACE *)&record->surface, 0) != DD_OK) {
                    return 0;
                }
                record->active = 1;
                width = g_nativeSurfaceWidth;
                record->restore_marker = 1;
                height = g_nativeSurfaceHeight;
                record->width = width;
                depth = g_nativeSurfaceBitDepth;
                record->height = height;
                record->bit_depth = depth;
                index++;
            } while (index < g_nativeBackbufferCount);
        }
        draw = g_nativeDirectDraw;
        if (draw->lpVtbl->CreateClipper(draw, 0, (LPDIRECTDRAWCLIPPER *)&g_nativeClipper, 0) != DD_OK) {
            return 0;
        }
        window = g_nativeWindow;
        clipper = g_nativeClipper;
        if (clipper->lpVtbl->SetHWnd(clipper, 0, window) != DD_OK) {
            return 0;
        }
        clipper = g_nativeClipper;
        chain = g_nativePrimarySurface.surface;
        if (chain->lpVtbl->SetClipper(chain, clipper) != DD_OK) {
            /* VA 0x0045BD11 returns success before restoration/show here. */
            return 1;
        }
    }
    descriptor.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
    descriptor.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
    if (g_nativeFullscreen != 0) {
        if (g_nativePalette != 0) {
            palette = g_nativePalette;
            palette->lpVtbl->Release(palette);
            g_nativePalette = 0;
        }
        g_nativePaletteEntries[0].peRed = 0;
        g_nativePaletteEntries[0].peGreen = 0;
        g_nativePaletteEntries[0].peBlue = 0;
        for (index = 1; index < 256; index++) {
            g_nativePaletteEntries[index].peRed = 255;
            g_nativePaletteEntries[index].peGreen = 255;
            g_nativePaletteEntries[index].peBlue = 255;
        }
        draw = g_nativeDirectDraw;
        if (draw->lpVtbl->CreatePalette(draw, DDPCAPS_8BIT | DDPCAPS_ALLOW256,
                (LPPALETTEENTRY)g_nativePaletteEntries, (LPDIRECTDRAWPALETTE *)&g_nativePalette, 0) != DD_OK) {
            return 0;
        }
        palette = g_nativePalette;
        chain = g_nativePrimarySurface.surface;
        if (chain->lpVtbl->SetPalette(chain, palette) != DD_OK) {
            return 0;
        }
    }
    Gfx_SurfaceRestoreNative();
    ShowWindow(g_nativeWindow, SW_SHOW);
    return 1;
}

/* End native surface constructor. */
/* Native surface resource shutdown. */
/*
 * @original Gfx_SurfaceShutdownNative (IGN_WIN.EXE @ 0x0045C060, inferred geputget.c)
 * @fidelity EXACT
 */
/* Keep the original three interface-field loops, live fullscreen checks,
 * callback-visible clearing order and retained clipper cell. Complete-unit
 * C trials differ; see docs/ghidra/windows_surface_lifetime_matching.md. */
__declspec(naked)
int Gfx_SurfaceShutdownNative(void)
{
    enum {
        SHUTDOWN_RECORD_BYTES = sizeof(GfxSurfaceRecord),
        SHUTDOWN_INTERFACE = offsetof(GfxSurfaceRecord, surface),
        SHUTDOWN_ACTIVE = offsetof(GfxSurfaceRecord, active) - SHUTDOWN_INTERFACE,
        SHUTDOWN_TYPE1_BYTES = sizeof(g_nativeType1Surfaces),
        SHUTDOWN_TYPE2_BYTES = sizeof(g_nativeType2Surfaces),
        SHUTDOWN_RELEASE = offsetof(IDirectDrawSurfaceVtbl, Release)
    };
    __asm {
        cmp g_nativeFullscreen, 0
        push esi
        push edi
        jne shutdown_primary
        cmp dword ptr g_nativeClipper, 0
        je shutdown_primary
        mov eax, g_nativeClipper
        push eax
        mov esi, [eax]
        call dword ptr [esi+SHUTDOWN_RELEASE]
shutdown_primary:
        mov esi, offset g_nativePrimarySurface + SHUTDOWN_INTERFACE
        xor edi, edi
shutdown_primary_record:
        cmp g_nativeFullscreen, edi
        jne shutdown_primary_next
        mov eax, [esi]
        test eax, eax
        je shutdown_primary_next
        push eax
        mov eax, [eax]
        call dword ptr [eax+SHUTDOWN_RELEASE]
        mov [esi], edi
        mov [esi+SHUTDOWN_ACTIVE], edi
shutdown_primary_next:
        add esi, SHUTDOWN_RECORD_BYTES
        cmp esi, offset g_nativePrimarySurface + SHUTDOWN_RECORD_BYTES + SHUTDOWN_INTERFACE
        jb shutdown_primary_record
        mov esi, offset g_nativeType1Surfaces + SHUTDOWN_INTERFACE
        xor edi, edi
shutdown_type1_record:
        cmp g_nativeFullscreen, edi
        jne shutdown_type1_next
        mov eax, [esi]
        test eax, eax
        je shutdown_type1_next
        push eax
        mov eax, [eax]
        call dword ptr [eax+SHUTDOWN_RELEASE]
        mov [esi], edi
        mov [esi+SHUTDOWN_ACTIVE], edi
shutdown_type1_next:
        add esi, SHUTDOWN_RECORD_BYTES
        cmp esi, offset g_nativeType1Surfaces + SHUTDOWN_TYPE1_BYTES + SHUTDOWN_INTERFACE
        jb shutdown_type1_record
        mov esi, offset g_nativeType2Surfaces + SHUTDOWN_INTERFACE
        xor edi, edi
shutdown_type2_record:
        mov eax, [esi]
        test eax, eax
        je shutdown_type2_next
        push eax
        mov eax, [eax]
        call dword ptr [eax+SHUTDOWN_RELEASE]
        mov [esi], edi
        mov [esi+SHUTDOWN_ACTIVE], edi
shutdown_type2_next:
        add esi, SHUTDOWN_RECORD_BYTES
        cmp esi, offset g_nativeType2Surfaces + SHUTDOWN_TYPE2_BYTES + SHUTDOWN_INTERFACE
        jb shutdown_type2_record
        cmp g_nativeFullscreen, 0
        je shutdown_draw
        cmp g_nativePalette, 0
        je shutdown_draw
        mov eax, g_nativePalette
        push eax
        mov esi, [eax]
        call dword ptr [esi+SHUTDOWN_RELEASE]
        mov g_nativePalette, 0
shutdown_draw:
        cmp g_nativeDirectDraw, 0
        je shutdown_done
        mov eax, g_nativeDirectDraw
        push eax
        mov esi, [eax]
        call dword ptr [esi+SHUTDOWN_RELEASE]
        mov g_nativeDirectDraw, 0
shutdown_done:
        mov eax, 1
        pop edi
        pop esi
        ret
    }
}

/* End native surface resource shutdown. */
/* Native surface rebuild and its independently recovered palette backing. */
extern volatile PALETTEENTRY g_nativeRebuildPaletteEntries[256]; /* VA 0x00512850 */
/*
 * @original Gfx_SurfaceRebuildNative (IGN_WIN.EXE @ 0x0045BD70, inferred geputget.c)
 * @fidelity EXACT
 */
/* Keep the original116-byte area, live API/publication order and inherited-DF
 * descriptor clearing. Complete-unit C trials differ; see
 * docs/ghidra/windows_surface_rebuild_matching.md. */
__declspec(naked)
int Gfx_SurfaceRebuildNative(void)
{
    typedef struct SurfaceRebuildFrame {
        uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
        LPDIRECTDRAWSURFACE attached;
        DDSCAPS caps;
        DDSURFACEDESC descriptor;
        void *return_address;
    } SurfaceRebuildFrame;
    enum {
        REBUILD_RECORD = sizeof(GfxSurfaceRecord),
        REBUILD_INTERFACE = offsetof(GfxSurfaceRecord, surface),
        REBUILD_ACTIVE = offsetof(GfxSurfaceRecord, active) - REBUILD_INTERFACE,
        REBUILD_MARKER = offsetof(GfxSurfaceRecord, restore_marker) - REBUILD_INTERFACE,
        REBUILD_NEXT_WIDTH = offsetof(GfxSurfaceRecord, width) - REBUILD_INTERFACE - REBUILD_RECORD,
        REBUILD_NEXT_HEIGHT = offsetof(GfxSurfaceRecord, height) - REBUILD_INTERFACE - REBUILD_RECORD,
        REBUILD_NEXT_DEPTH = offsetof(GfxSurfaceRecord, bit_depth) - REBUILD_INTERFACE - REBUILD_RECORD,
        REBUILD_TYPE2_BYTES = sizeof(g_nativeType2Surfaces),
        REBUILD_SAVED = offsetof(SurfaceRebuildFrame, attached),
        REBUILD_CHAIN = offsetof(SurfaceRebuildFrame, attached),
        REBUILD_CAPS = offsetof(SurfaceRebuildFrame, caps),
        REBUILD_DESC = offsetof(SurfaceRebuildFrame, descriptor),
        REBUILD_DESC_BYTES = sizeof(DDSURFACEDESC),
        REBUILD_DESC_WORDS = sizeof(DDSURFACEDESC) / sizeof(uint32_t),
        REBUILD_AREA = offsetof(SurfaceRebuildFrame, return_address) - REBUILD_SAVED,
        REBUILD_RELEASE = offsetof(IDirectDrawSurfaceVtbl, Release),
        REBUILD_DISPLAY_MODE = offsetof(IDirectDrawVtbl, SetDisplayMode),
        REBUILD_CREATE_SURFACE = offsetof(IDirectDrawVtbl, CreateSurface),
        REBUILD_GET_ATTACHED = offsetof(IDirectDrawSurfaceVtbl, GetAttachedSurface),
        REBUILD_CREATE_PALETTE = offsetof(IDirectDrawVtbl, CreatePalette),
        REBUILD_SET_PALETTE = offsetof(IDirectDrawSurfaceVtbl, SetPalette),
        REBUILD_PALETTE_ENTRY = sizeof(PALETTEENTRY),
        REBUILD_PALETTE_BYTES = sizeof(g_nativeRebuildPaletteEntries)
    };
    typedef char Surface_RebuildFrame136[(sizeof(SurfaceRebuildFrame)==136 && REBUILD_SAVED==16 && REBUILD_CHAIN==16 && REBUILD_CAPS==20 && REBUILD_DESC==24 && REBUILD_AREA==116 && REBUILD_DESC_BYTES==108)?1:-1];
    __asm {
        sub esp, REBUILD_AREA
        push ebx
        push esi
        push edi
        mov esi, offset g_nativePrimarySurface + REBUILD_INTERFACE
        push ebp
        xor edi, edi
rebuild_primary_record:
        cmp g_nativeFullscreen, edi
        je rebuild_primary_next
        mov eax, [esi]
        test eax, eax
        je rebuild_primary_next
        push eax
        mov eax, [eax]
        call dword ptr [eax+REBUILD_RELEASE]
        mov [esi], edi
        mov [esi+REBUILD_ACTIVE], edi
rebuild_primary_next:
        add esi, REBUILD_RECORD
        cmp esi, offset g_nativePrimarySurface + REBUILD_RECORD + REBUILD_INTERFACE
        jb rebuild_primary_record
        mov esi, offset g_nativeType2Surfaces + REBUILD_INTERFACE
        xor edi, edi
rebuild_type2_record:
        mov eax, [esi]
        test eax, eax
        je rebuild_type2_next
        push eax
        mov eax, [eax]
        call dword ptr [eax+REBUILD_RELEASE]
        mov [esi], edi
        mov [esi+REBUILD_ACTIVE], edi
rebuild_type2_next:
        add esi, REBUILD_RECORD
        cmp esi, offset g_nativeType2Surfaces + REBUILD_TYPE2_BYTES + REBUILD_INTERFACE
        jb rebuild_type2_record
        cmp g_nativeFullscreen, 0
        je rebuild_reset_records
        cmp g_nativePalette, 0
        je rebuild_reset_records
        mov eax, g_nativePalette
        push eax
        mov ebx, [eax]
        call dword ptr [ebx+REBUILD_RELEASE]
        mov g_nativePalette, 0
rebuild_reset_records:
        call Gfx_InitSurfaceRecords
        cmp g_nativeFullscreen, 0
        je rebuild_descriptor
        mov eax, g_nativeSurfaceBitDepth
        mov ecx, g_nativeSurfaceHeight
        push eax
        mov edx, g_nativeSurfaceWidth
        push ecx
        mov eax, g_nativeDirectDraw
        mov ebx, [eax]
        push edx
        push eax
        call dword ptr [ebx+REBUILD_DISPLAY_MODE]
        test eax, eax
        je rebuild_descriptor
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, REBUILD_AREA
        ret
rebuild_descriptor:
        lea edi, [esp+REBUILD_DESC]
        xor eax, eax
        mov ecx, REBUILD_DESC_WORDS
        rep stosd
        mov [esp+REBUILD_DESC]DDSURFACEDESC.dwSize, REBUILD_DESC_BYTES
        cmp g_nativeFullscreen, eax
        je rebuild_offscreen_flags
        mov eax, g_nativeBackbufferCount
        push 0
        lea ecx, [esp+REBUILD_DESC+4]
        push offset g_nativePrimarySurface.surface
        push ecx
        mov edx, g_nativeDirectDraw
        mov [esp+REBUILD_DESC+12]DDSURFACEDESC.dwBackBufferCount, eax
        push edx
        mov [esp+REBUILD_DESC+16]DDSURFACEDESC.dwFlags, DDSD_CAPS or DDSD_BACKBUFFERCOUNT
        mov [esp+REBUILD_DESC+16]DDSURFACEDESC.ddsCaps.dwCaps, DDSCAPS_PRIMARYSURFACE or DDSCAPS_FLIP or DDSCAPS_COMPLEX
        mov eax, [edx]
        call dword ptr [eax+REBUILD_CREATE_SURFACE]
        test eax, eax
        je rebuild_primary_created
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, REBUILD_AREA
        ret
rebuild_primary_created:
        mov eax, 1
        mov ecx, g_nativeSurfaceWidth
        mov edx, g_nativeSurfaceHeight
        mov g_nativePrimarySurface.active, eax
        mov g_nativePrimarySurface.restore_marker, eax
        mov g_nativePrimarySurface.width, ecx
        mov eax, g_nativeSurfaceBitDepth
        mov g_nativePrimarySurface.height, edx
        cmp g_nativeBackbufferCount, 5
        mov g_nativePrimarySurface.bit_depth, eax
        jl rebuild_backbuffer_count
        push 0
        mov eax, g_nativeWindow
        push 0
        push offset g_nativeBackbufferLimitMessage
        push eax
        call dword ptr [MessageBoxA]
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, REBUILD_AREA
        ret
rebuild_backbuffer_count:
        cmp g_nativeBackbufferCount, 0
        jle rebuild_offscreen_flags
        mov eax, g_nativePrimarySurface.surface
        xor esi, esi
        mov edi, offset g_nativeType1Surfaces + REBUILD_INTERFACE
        mov ebx, DDSCAPS_FLIP
        mov ebp, 1
        mov [esp+REBUILD_CHAIN], eax
        mov [esp+REBUILD_CAPS]DDSCAPS.dwCaps, DDSCAPS_BACKBUFFER
rebuild_attached:
        cmp edi, offset g_nativeType1Surfaces + REBUILD_INTERFACE
        je rebuild_attached_call
        mov [esp+REBUILD_CAPS]DDSCAPS.dwCaps, ebx
rebuild_attached_call:
        lea eax, [esp+REBUILD_CHAIN]
        lea ecx, [esp+REBUILD_CAPS]
        mov edx, [esp+REBUILD_CHAIN]
        push eax
        mov eax, [edx]
        push ecx
        push edx
        call dword ptr [eax+REBUILD_GET_ATTACHED]
        test eax, eax
        jne rebuild_attachment_error
        mov eax, [esp+REBUILD_CHAIN]
        mov ecx, g_nativeSurfaceWidth
        mov [edi], eax
        mov edx, g_nativeSurfaceHeight
        mov [edi+REBUILD_ACTIVE], ebp
        mov eax, g_nativeSurfaceBitDepth
        mov [edi+REBUILD_MARKER], ebp
        add edi, REBUILD_RECORD
        inc esi
        mov [edi+REBUILD_NEXT_WIDTH], ecx
        mov [edi+REBUILD_NEXT_HEIGHT], edx
        cmp g_nativeBackbufferCount, esi
        mov [edi+REBUILD_NEXT_DEPTH], eax
        jg rebuild_attached
rebuild_offscreen_flags:
        mov [esp+REBUILD_DESC]DDSURFACEDESC.dwFlags, DDSD_CAPS or DDSD_WIDTH or DDSD_HEIGHT
        mov [esp+REBUILD_DESC]DDSURFACEDESC.ddsCaps.dwCaps, DDSCAPS_OFFSCREENPLAIN
        cmp g_nativeFullscreen, 0
        je rebuild_restore
        cmp g_nativePalette, 0
        je rebuild_palette_entries
        mov eax, g_nativePalette
        push eax
        mov ebx, [eax]
        call dword ptr [ebx+REBUILD_RELEASE]
        mov g_nativePalette, 0
rebuild_palette_entries:
        xor eax, eax
        mov ecx, 255
        mov byte ptr g_nativeRebuildPaletteEntries.peRed, al
        mov byte ptr g_nativeRebuildPaletteEntries.peGreen, al
        mov byte ptr g_nativeRebuildPaletteEntries.peBlue, al
        mov eax, offset g_nativeRebuildPaletteEntries + REBUILD_PALETTE_ENTRY
rebuild_palette_rgb:
        mov [eax]PALETTEENTRY.peRed, cl
        add eax, REBUILD_PALETTE_ENTRY
        cmp eax, offset g_nativeRebuildPaletteEntries + REBUILD_PALETTE_BYTES
        mov [eax-REBUILD_PALETTE_ENTRY]PALETTEENTRY.peGreen, cl
        mov [eax-REBUILD_PALETTE_ENTRY]PALETTEENTRY.peBlue, cl
        jb rebuild_palette_rgb
        push 0
        mov eax, g_nativeDirectDraw
        push offset g_nativePalette
        push offset g_nativeRebuildPaletteEntries
        push DDPCAPS_8BIT or DDPCAPS_ALLOW256
        mov ebx, [eax]
        push eax
        call dword ptr [ebx+REBUILD_CREATE_PALETTE]
        test eax, eax
        je rebuild_attach_palette
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, REBUILD_AREA
        ret
rebuild_attachment_error:
        push 0
        mov eax, g_nativeWindow
        push 0
        push offset g_nativeBackbufferMessage
        push eax
        call dword ptr [MessageBoxA]
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, REBUILD_AREA
        ret
rebuild_attach_palette:
        mov eax, g_nativePalette
        mov ecx, g_nativePrimarySurface.surface
        push eax
        push ecx
        mov eax, [ecx]
        call dword ptr [eax+REBUILD_SET_PALETTE]
        test eax, eax
        je rebuild_restore
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, REBUILD_AREA
        ret
rebuild_restore:
        call Gfx_SurfaceRestoreNative
        push SW_SHOW
        mov eax, g_nativeWindow
        push eax
        call dword ptr [ShowWindow]
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, REBUILD_AREA
        ret
    }
}

/* End native surface rebuild. */
/* Native surface access implementation. */
/* @original Gfx_SurfaceLockNative (IGN_WIN.EXE @ 0x0045C530, inferred surface backend)
 * @fidelity EXACT */
/* Preserve the original108-byte descriptor and pre-HRESULT publication/fault
 * order. Complete-unit C trials differ; see windows_surface_pixels_matching. */
__declspec(naked)
int Gfx_SurfaceLockNative(GfxSurfaceRecord *surface, int mode)
{
    typedef struct SurfaceLockFrame {
        uint32_t saved_edi, saved_esi, saved_ebx;
        DDSURFACEDESC descriptor;
        void *return_address;
        GfxSurfaceRecord *surface;
        int mode;
    } SurfaceLockFrame;
    enum {
        LOCK_DESC = offsetof(SurfaceLockFrame, descriptor),
        LOCK_BYTES = sizeof(((SurfaceLockFrame *)0)->descriptor),
        LOCK_SURFACE = offsetof(SurfaceLockFrame, surface),
        LOCK_MODE = offsetof(SurfaceLockFrame, mode),
        LOCK_PIXELS = LOCK_DESC + offsetof(DDSURFACEDESC, lpSurface),
        LOCK_PITCH = LOCK_DESC + offsetof(DDSURFACEDESC, lPitch),
        LOCK_API = offsetof(IDirectDrawSurfaceVtbl, Lock),
        LOCK_UNLOCK = offsetof(IDirectDrawSurfaceVtbl, Unlock),
        LOCK_IS_LOST = offsetof(IDirectDrawSurfaceVtbl, IsLost),
        LOCK_RESTORE = offsetof(IDirectDrawSurfaceVtbl, Restore)
    };
    typedef char Surface_LockFrame132[(sizeof(SurfaceLockFrame)==132 && LOCK_DESC==12 && LOCK_BYTES==108 && LOCK_SURFACE==124 && LOCK_MODE==128 && LOCK_PIXELS==48 && LOCK_PITCH==28)?1:-1];
    __asm {
        sub esp, LOCK_BYTES
        push ebx
        push esi
        mov esi, [esp+LOCK_SURFACE-4]
        push edi
        cmp [esi]GfxSurfaceRecord.active, 0
        jne lock_active
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, LOCK_BYTES
        ret
lock_active:
        cmp [esi]GfxSurfaceRecord.locked, 1
        mov edi, [esp+LOCK_MODE]
        jne lock_check_lost
        cmp [esi]GfxSurfaceRecord.lock_mode, edi
        jne lock_change_mode
        mov eax, 1
        pop edi
        pop esi
        pop ebx
        add esp, LOCK_BYTES
        ret
lock_change_mode:
        lea ecx, [esi]GfxSurfaceRecord.surface
        push ecx
        mov eax, [ecx]
        push eax
        mov ebx, [eax]
        call dword ptr [ebx+LOCK_UNLOCK]
        test eax, eax
        je lock_clear_mode
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, LOCK_BYTES
        ret
lock_clear_mode:
        mov [esi]GfxSurfaceRecord.lock_mode, 0
lock_check_lost:
        mov eax, [esi]GfxSurfaceRecord.surface
        push eax
        mov ebx, [eax]
        call dword ptr [ebx+LOCK_IS_LOST]
        cmp eax, 0887601c2h
        jne lock_descriptor
        mov eax, [esi]GfxSurfaceRecord.surface
        push eax
        mov ebx, [eax]
        call dword ptr [ebx+LOCK_RESTORE]
        mov [esi]GfxSurfaceRecord.restore_marker, 1
lock_descriptor:
        mov [esp+LOCK_DESC]DDSURFACEDESC.dwSize, LOCK_BYTES
        cmp edi, 1
        jne lock_read_write
        mov eax, [esi]GfxSurfaceRecord.surface
        push 0
        lea ecx, [esp+LOCK_DESC+4]
        push DDLOCK_WAIT or DDLOCK_READONLY
        push ecx
        mov ebx, [eax]
        push 0
        push eax
        call dword ptr [ebx+LOCK_API]
        lea edx, [esi]GfxSurfaceRecord.read_pixels
        mov ecx, [esp+LOCK_PIXELS]
        lea ebx, [esi]GfxSurfaceRecord.write_pixels
        mov [edx], ecx
        mov dword ptr [ebx], 0
        jmp lock_result
lock_read_write:
        cmp edi, 2
        jne lock_write_only
        mov eax, [esi]GfxSurfaceRecord.surface
        push 0
        lea ecx, [esp+LOCK_DESC+4]
        push DDLOCK_WAIT
        push ecx
        mov ebx, [eax]
        push 0
        push eax
        call dword ptr [ebx+LOCK_API]
        lea edx, [esi]GfxSurfaceRecord.read_pixels
        mov ecx, [esp+LOCK_PIXELS]
        lea ebx, [esi]GfxSurfaceRecord.write_pixels
        mov [edx], ecx
        jmp lock_publish_write
lock_write_only:
        cmp edi, 3
        jne lock_invalid
        mov eax, [esi]GfxSurfaceRecord.surface
        push 0
        lea ecx, [esp+LOCK_DESC+4]
        push DDLOCK_WAIT or DDLOCK_WRITEONLY
        push ecx
        mov ebx, [eax]
        push 0
        push eax
        call dword ptr [ebx+LOCK_API]
        lea edx, [esi]GfxSurfaceRecord.read_pixels
        lea ebx, [esi]GfxSurfaceRecord.write_pixels
        mov ecx, [esp+LOCK_PIXELS]
        mov dword ptr [edx], 0
lock_publish_write:
        mov [ebx], ecx
lock_result:
        test eax, eax
        je lock_success
        xor eax, eax
        pop edi
        mov dword ptr [edx], 0
        mov dword ptr [ebx], 0
        mov [esi]GfxSurfaceRecord.locked, 0
        pop esi
        pop ebx
        add esp, LOCK_BYTES
        ret
lock_success:
        mov eax, [esp+LOCK_PITCH]
        mov [esi]GfxSurfaceRecord.lock_mode, edi
        pop edi
        mov [esi]GfxSurfaceRecord.pitch_bytes, eax
        mov [esi]GfxSurfaceRecord.locked, 1
        mov eax, 1
        pop esi
        pop ebx
        add esp, LOCK_BYTES
        ret
lock_invalid:
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, LOCK_BYTES
        ret
    }
}

/* @original Gfx_SurfaceUnlockNative (IGN_WIN.EXE @ 0x0045C680, inferred surface backend)
 * @fidelity EXACT */
int Gfx_SurfaceUnlockNative(GfxSurfaceRecord *surface) {
    volatile GfxSurfaceRecord *record;
    LPDIRECTDRAWSURFACE object;

    record = surface;
    if (record->active == 0) {
        return 0;
    }
    if (record->locked == 0) {
        return 1;
    }
    object = record->surface;
    if (object->lpVtbl->Unlock(object, (void *)&record->surface) != 0) {
        return 0;
    }
    record->locked = 0;
    record->lock_mode = 0;
    return 1;
}

/* @original Gfx_SurfaceClearNative (IGN_WIN.EXE @ 0x0045C3D0, inferred surface backend)
 * @fidelity EXACT */
/* Retain the original live dimensions and DWORD-index use of byte pitch.
 * Complete-unit C allocation trials differ; see windows_surface_pixels_matching. */
__declspec(naked)
int Gfx_SurfaceClearNative(GfxSurfaceRecord *surface)
{
    __asm {
        push ebx
        push esi
        mov esi, [esp+12]
        push edi
        cmp [esi]GfxSurfaceRecord.active, 0
        jne clear_active
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
clear_active:
        mov edi, [esi]GfxSurfaceRecord.lock_mode
        test edi, edi
        jne clear_read_mode
        push 3
        push esi
        call Gfx_SurfaceLockNative
        add esp, 8
        test eax, eax
        jne clear_pixels
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
clear_read_mode:
        cmp edi, 1
        jne clear_pixels
        push esi
        call Gfx_SurfaceUnlockNative
        add esp, 4
        test eax, eax
        jne clear_lock_write
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
clear_lock_write:
        push 3
        push esi
        call Gfx_SurfaceLockNative
        add esp, 8
        test eax, eax
        jne clear_pixels
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
clear_pixels:
        mov edx, [esi]GfxSurfaceRecord.write_pixels
        xor ecx, ecx
        cmp [esi]GfxSurfaceRecord.height, ecx
        jle clear_restore_mode
clear_row:
        xor eax, eax
        cmp [esi]GfxSurfaceRecord.width, eax
        jle clear_next_row
clear_column:
        mov ebx, [esi]GfxSurfaceRecord.pitch_bytes
        imul ebx, ecx
        add ebx, eax
        inc eax
        mov dword ptr [edx+ebx*4], 0
        cmp [esi]GfxSurfaceRecord.width, eax
        jg clear_column
clear_next_row:
        inc ecx
        cmp [esi]GfxSurfaceRecord.height, ecx
        jg clear_row
clear_restore_mode:
        cmp [esi]GfxSurfaceRecord.lock_mode, edi
        je clear_done
        push esi
        test edi, edi
        jne clear_restore_nonzero
        call Gfx_SurfaceUnlockNative
        add esp, 4
        test eax, eax
        jne clear_done
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
clear_restore_nonzero:
        call Gfx_SurfaceUnlockNative
        add esp, 4
        test eax, eax
        jne clear_relock
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
clear_relock:
        push edi
        push esi
        call Gfx_SurfaceLockNative
        add esp, 8
        test eax, eax
        jne clear_done
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
clear_done:
        mov eax, 1
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* @original Gfx_SurfacePresentNative (IGN_WIN.EXE @ 0x0045C4B0, inferred surface backend)
 * @fidelity EXACT */
/* The SDK call and ordinary primary-record hypothesis retain live Flip receivers.
 * GetCaps failures leave the original four-byte output uninitialized; HRESULT
 * is ignored. Complete-owner qualification: windows_surface_present_c_recovery. */
int Gfx_SurfacePresentNative(GfxSurfaceRecord *surface) {
    typedef struct SurfacePresentFrame {
        uint32_t saved_esi;
        DDSCAPS caps;
        void *return_address;
        GfxSurfaceRecord *surface;
    } SurfacePresentFrame;
    enum {
        PRESENT_CAPS = offsetof(SurfacePresentFrame, caps),
        PRESENT_BYTES = sizeof(((SurfacePresentFrame *)0)->caps),
        PRESENT_SURFACE = offsetof(SurfacePresentFrame, surface)
    };
    typedef char Surface_PresentFrame16[(sizeof(SurfacePresentFrame)==16 && PRESENT_CAPS==4 && PRESENT_BYTES==4 && PRESENT_SURFACE==12)?1:-1];
    DDSCAPS caps;
    LPDIRECTDRAWSURFACE receiver;
    HRESULT result;
    if (surface->storage_kind != 1) return 0;
    if (surface->active == 0) return 0;
    receiver = surface->surface;
    receiver->lpVtbl->GetCaps(receiver, &caps);
    if ((caps.dwCaps & DDSCAPS_FLIP) == 0) return 0;
    do {
        result = IDirectDrawSurface_Flip(g_nativePrimarySurface.surface,
                surface->surface, 0);
    } while (result == DDERR_WASSTILLDRAWING);
    return result == DD_OK;
}

extern volatile PALETTEENTRY g_nativeSetPaletteEntries[256]; /* VA 0x00512450, separate from constructor/rebuild */

/* @original Gfx_SurfaceSetPaletteNative (IGN_WIN.EXE @ 0x0045C6D0, inferred surface backend)
 * @fidelity EXACT */
/* The ordinary interface-cell hypothesis and SDK call macro retain the native
 * guard, interleaved RGB stores, untouched flags and single post-copy reload.
 * Complete-owner C qualification: windows_surface_palette_c_recovery.md. */
int Gfx_SurfaceSetPaletteNative(const unsigned char *rgb) {
    volatile PALETTEENTRY *entry;
    const unsigned char *input;
    if (g_nativePalette == 0) return 0;
    input = rgb;
    entry = g_nativeSetPaletteEntries;
    do {
        entry->peRed = input[0];
        entry->peGreen = input[1];
        entry->peBlue = input[2];
        input += 3;
        ++entry;
    } while (entry < g_nativeSetPaletteEntries + 256);
    return IDirectDrawPalette_SetEntries(g_nativePalette, 0, 0, 256,
            (LPPALETTEENTRY)g_nativeSetPaletteEntries) == DD_OK;
}

/* End native surface access implementation. */

/* @original Gfx_SurfaceBlitNative (IGN_WIN.EXE @ 0x0045C160, unknown original source)
 * @fidelity EXACT
 */
/* Retain the shared inactive return, original argument reads around RECT
 * publication and the actual SDK stdcall slot. No bounds/coordinate repair.
 * Complete-unit C trials differ; see windows_surface_access_matching. */
__declspec(naked)
int Gfx_SurfaceBlitNative(GfxSurfaceRecord *source, int x, int y,
        int width, int height, GfxSurfaceRecord *destination,
        int destination_x, int destination_y)
{
    typedef struct SurfaceBlitFrame {
        uint32_t saved_edi, saved_esi;
        RECT rectangle;
        void *return_address;
        GfxSurfaceRecord *source;
        int x, y, width, height;
        GfxSurfaceRecord *destination;
        int destination_x, destination_y;
    } SurfaceBlitFrame;
    enum {
        BLIT_RECT = offsetof(SurfaceBlitFrame, rectangle),
        BLIT_BYTES = sizeof(((SurfaceBlitFrame *)0)->rectangle),
        BLIT_SOURCE = offsetof(SurfaceBlitFrame, source),
        BLIT_X = offsetof(SurfaceBlitFrame, x),
        BLIT_Y = offsetof(SurfaceBlitFrame, y),
        BLIT_WIDTH = offsetof(SurfaceBlitFrame, width),
        BLIT_HEIGHT = offsetof(SurfaceBlitFrame, height),
        BLIT_DEST = offsetof(SurfaceBlitFrame, destination),
        BLIT_DEST_X = offsetof(SurfaceBlitFrame, destination_x),
        BLIT_DEST_Y = offsetof(SurfaceBlitFrame, destination_y),
        BLIT_FAST = offsetof(IDirectDrawSurfaceVtbl, BltFast),
        BLIT_ENTRY_SOURCE = BLIT_SOURCE - BLIT_RECT - BLIT_BYTES
    };
    typedef char Surface_BlitFrame60[(sizeof(SurfaceBlitFrame)==60 && BLIT_RECT==8 && BLIT_BYTES==16 && BLIT_SOURCE==28 && BLIT_DEST==48 && BLIT_DEST_Y==56 && BLIT_ENTRY_SOURCE==4)?1:-1];
    __asm {
        mov edx, [esp+BLIT_ENTRY_SOURCE]
        sub esp, BLIT_BYTES
        push esi
        cmp [edx]GfxSurfaceRecord.active, 0
        push edi
        je blit_inactive
        mov esi, [esp+BLIT_DEST]
        cmp [esi]GfxSurfaceRecord.active, 0
        je blit_inactive
        mov eax, [esp+BLIT_X]
        mov edi, [esp+BLIT_Y]
        mov [esp+BLIT_RECT]RECT.left, eax
        mov [esp+BLIT_RECT]RECT.top, edi
        add eax, [esp+BLIT_WIDTH]
        mov ecx, [esi]GfxSurfaceRecord.surface
        lea esi, [esp+BLIT_RECT]
        push DDBLTFAST_WAIT
        mov [esp+BLIT_RECT+4]RECT.right, eax
        push esi
        mov eax, [esp+BLIT_HEIGHT+8]
        mov esi, [esp+BLIT_DEST_X+8]
        add eax, edi
        mov [esp+BLIT_RECT+8]RECT.bottom, eax
        mov eax, [edx]GfxSurfaceRecord.surface
        mov edx, [esp+BLIT_DEST_Y+8]
        push eax
        push edx
        mov eax, [ecx]
        push esi
        push ecx
        call dword ptr [eax+BLIT_FAST]
        pop edi
        cmp eax, 1
        sbb eax, eax
        pop esi
        neg eax
        add esp, BLIT_BYTES
        ret
blit_inactive:
        xor eax, eax
        pop edi
        pop esi
        add esp, BLIT_BYTES
        ret
    }
}

/* @original Gfx_SurfaceBlitDispatch (IGN_WIN.EXE @ 0x00456B30, unknown original source)
 * @fidelity EXACT
 */
int Gfx_SurfaceBlitDispatch(GfxSurfaceRecord *source, int x, int y,
        int width, int height, GfxSurfaceRecord *destination,
        int destination_x, int destination_y) {
    return g_surfaceBlit(source, x, y, width, height, destination,
            destination_x, destination_y);
}

/* @original Gfx_SurfaceCopyPixelsNative (IGN_WIN.EXE @ 0x0045C1D0, unknown original source)
 * @fidelity EXACT
 */
/* The aligned branch retains incoming DF and all five prefetches; only the
 * generic branch clears DF. Borrow the original checked48-byte frame, including
 * unchecked REP counts and live restore reads. See windows_surface_pixels_matching. */
__declspec(naked)
int Gfx_SurfaceCopyPixelsNative(const unsigned char *pixels, int stride,
        int source_x, int source_y, int width, int height,
        GfxSurfaceRecord *destination, int destination_x, int destination_y)
{
    typedef struct SurfaceCopyFrame {
        int32_t groups;
        uint32_t source_step, destination_step, rows_left;
        int32_t middle;
        uint32_t leading, trailing, pitch;
        uint32_t source_cursor, destination_cursor;
        int32_t original_mode;
        uint32_t source_address;
        uint32_t saved_ebp;
        void *return_address;
        const unsigned char *pixels;
        int stride, source_x, source_y, width, height;
        GfxSurfaceRecord *destination;
        int destination_x, destination_y;
    } SurfaceCopyFrame;
    enum {
        COPY_BYTES = offsetof(SurfaceCopyFrame, saved_ebp),
        COPY_GROUPS = offsetof(SurfaceCopyFrame, groups) - COPY_BYTES,
        COPY_SOURCE_STEP = offsetof(SurfaceCopyFrame, source_step) - COPY_BYTES,
        COPY_DEST_STEP = offsetof(SurfaceCopyFrame, destination_step) - COPY_BYTES,
        COPY_ROWS = offsetof(SurfaceCopyFrame, rows_left) - COPY_BYTES,
        COPY_MIDDLE = offsetof(SurfaceCopyFrame, middle) - COPY_BYTES,
        COPY_LEADING = offsetof(SurfaceCopyFrame, leading) - COPY_BYTES,
        COPY_TRAILING = offsetof(SurfaceCopyFrame, trailing) - COPY_BYTES,
        COPY_PITCH = offsetof(SurfaceCopyFrame, pitch) - COPY_BYTES,
        COPY_SOURCE_CURSOR = offsetof(SurfaceCopyFrame, source_cursor) - COPY_BYTES,
        COPY_DEST_CURSOR = offsetof(SurfaceCopyFrame, destination_cursor) - COPY_BYTES,
        COPY_OLD_MODE = offsetof(SurfaceCopyFrame, original_mode) - COPY_BYTES,
        COPY_SOURCE_ADDRESS = offsetof(SurfaceCopyFrame, source_address) - COPY_BYTES,
        COPY_PIXELS = offsetof(SurfaceCopyFrame, pixels) - COPY_BYTES,
        COPY_STRIDE = offsetof(SurfaceCopyFrame, stride) - COPY_BYTES,
        COPY_SOURCE_X = offsetof(SurfaceCopyFrame, source_x) - COPY_BYTES,
        COPY_SOURCE_Y = offsetof(SurfaceCopyFrame, source_y) - COPY_BYTES,
        COPY_WIDTH = offsetof(SurfaceCopyFrame, width) - COPY_BYTES,
        COPY_HEIGHT = offsetof(SurfaceCopyFrame, height) - COPY_BYTES,
        COPY_DEST = offsetof(SurfaceCopyFrame, destination) - COPY_BYTES,
        COPY_DEST_X = offsetof(SurfaceCopyFrame, destination_x) - COPY_BYTES,
        COPY_DEST_Y = offsetof(SurfaceCopyFrame, destination_y) - COPY_BYTES,
        COPY_BURST_WORDS = 40,
        COPY_BURST_BYTES = COPY_BURST_WORDS * sizeof(uint32_t)
    };
    typedef char Surface_CopyFrame92[(sizeof(SurfaceCopyFrame)==92 && COPY_BYTES==48 && COPY_OLD_MODE==-8 && COPY_SOURCE_ADDRESS==-4 && COPY_PIXELS==8 && COPY_DEST==32 && COPY_DEST_Y==40)?1:-1];
    __asm {
        push ebp
        mov eax, [esp+COPY_DEST]
        mov ebp, esp
        sub esp, COPY_BYTES
        cmp [eax]GfxSurfaceRecord.active, 0
        push ebx
        push esi
        push edi
        jne copy_active
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
copy_active:
        mov eax, [ebp+COPY_DEST]
        mov eax, [eax]GfxSurfaceRecord.lock_mode
        mov [ebp+COPY_OLD_MODE], eax
        test eax, eax
        jne copy_read_mode
        push 3
        mov eax, [ebp+COPY_DEST]
        push eax
        call Gfx_SurfaceLockNative
        add esp, 8
        test eax, eax
        jne copy_addresses
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
copy_read_mode:
        cmp eax, 1
        jne copy_addresses
        mov eax, [ebp+COPY_DEST]
        push eax
        call Gfx_SurfaceUnlockNative
        add esp, 4
        test eax, eax
        jne copy_lock_write
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
copy_lock_write:
        push 3
        mov eax, [ebp+COPY_DEST]
        push eax
        call Gfx_SurfaceLockNative
        add esp, 8
        test eax, eax
        jne copy_addresses
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
copy_addresses:
        mov ecx, [ebp+COPY_SOURCE_Y]
        mov eax, [ebp+COPY_DEST]
        imul ecx, [ebp+COPY_STRIDE]
        add ecx, [ebp+COPY_SOURCE_X]
        mov edx, [eax]GfxSurfaceRecord.pitch_bytes
        add ecx, [ebp+COPY_PIXELS]
        mov ebx, [ebp+COPY_DEST_X]
        mov [ebp+COPY_SOURCE_ADDRESS], ecx
        mov [ebp+COPY_PITCH], edx
        mov ecx, edx
        imul ecx, [ebp+COPY_DEST_Y]
        add ecx, [eax]GfxSurfaceRecord.write_pixels
        add ebx, ecx
        test byte ptr [ebp+COPY_SOURCE_ADDRESS], 3
        jne copy_generic_width
        test byte ptr [ebp+COPY_STRIDE], 3
        jne copy_generic_width
        mov esi, COPY_BURST_BYTES
        mov ecx, [ebp+COPY_WIDTH]
        mov eax, ecx
        cdq
        idiv esi
        test edx, edx
        jne copy_generic_counts
        mov esi, [ebp+COPY_SOURCE_ADDRESS]
        mov eax, [ebp+COPY_HEIGHT]
        mov [ebp+COPY_SOURCE_CURSOR], esi
        mov [ebp+COPY_DEST_CURSOR], ebx
        mov [ebp+COPY_ROWS], eax
        mov eax, [ebp+COPY_PITCH]
        sub eax, ecx
        mov esi, COPY_BURST_BYTES
        mov [ebp+COPY_DEST_STEP], eax
        mov eax, [ebp+COPY_STRIDE]
        sub eax, ecx
        mov [ebp+COPY_SOURCE_STEP], eax
        mov eax, ecx
        cdq
        idiv esi
        mov [ebp+COPY_GROUPS], eax
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov esi, [ebp+COPY_SOURCE_CURSOR]
        mov edi, [ebp+COPY_DEST_CURSOR]
copy_fast_row:
        mov edx, [ebp+COPY_GROUPS]
copy_fast_group:
        mov eax, [esi]
        mov ebx, [esi+32]
        mov ecx, [esi+64]
        mov eax, [esi+96]
        mov ebx, [esi+128]
        mov ecx, COPY_BURST_WORDS
        rep movsd
        dec edx
        jne copy_fast_group
        add esi, [ebp+COPY_SOURCE_STEP]
        add edi, [ebp+COPY_DEST_STEP]
        dec dword ptr [ebp+COPY_ROWS]
        jne copy_fast_row
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        pop eax
        jmp copy_restore_mode
copy_generic_width:
        mov ecx, [ebp+COPY_WIDTH]
copy_generic_counts:
        mov eax, ebx
        neg eax
        and eax, 3
        mov [ebp+COPY_LEADING], eax
        lea eax, [ebx+ecx]
        and eax, 3
        sub ecx, eax
        mov [ebp+COPY_TRAILING], eax
        sub ecx, [ebp+COPY_LEADING]
        mov eax, ecx
        cdq
        and edx, 3
        add eax, edx
        sar eax, 2
        mov [ebp+COPY_MIDDLE], eax
        mov eax, [ebp+COPY_HEIGHT]
        test eax, eax
        jle copy_restore_mode
        mov edx, [ebp+COPY_PITCH]
copy_generic_row:
        mov esi, [ebp+COPY_SOURCE_ADDRESS]
        mov [ebp+COPY_DEST_CURSOR], ebx
        mov [ebp+COPY_SOURCE_CURSOR], esi
        cld
        mov esi, [ebp+COPY_SOURCE_CURSOR]
        mov edi, [ebp+COPY_DEST_CURSOR]
        mov ecx, [ebp+COPY_LEADING]
        rep movsb
        mov ecx, [ebp+COPY_MIDDLE]
        rep movsd
        mov ecx, [ebp+COPY_TRAILING]
        rep movsb
        mov esi, [ebp+COPY_STRIDE]
        add ebx, edx
        add [ebp+COPY_SOURCE_ADDRESS], esi
        dec eax
        jne copy_generic_row
copy_restore_mode:
        mov ecx, [ebp+COPY_OLD_MODE]
        mov eax, [ebp+COPY_DEST]
        cmp [eax]GfxSurfaceRecord.lock_mode, ecx
        je copy_done
        test ecx, ecx
        jne copy_restore_nonzero
        push eax
        call Gfx_SurfaceUnlockNative
        add esp, 4
        test eax, eax
        jne copy_done
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
copy_restore_nonzero:
        mov eax, [ebp+COPY_DEST]
        push eax
        call Gfx_SurfaceUnlockNative
        add esp, 4
        test eax, eax
        jne copy_relock
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
copy_relock:
        mov ecx, [ebp+COPY_OLD_MODE]
        mov eax, [ebp+COPY_DEST]
        push ecx
        push eax
        call Gfx_SurfaceLockNative
        add esp, 8
        test eax, eax
        jne copy_done
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
copy_done:
        mov eax, 1
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    }
}

/* @original Gfx_SurfaceCopyPixelsDispatch (IGN_WIN.EXE @ 0x00456B70, unknown original source)
 * @fidelity EXACT
 */
int Gfx_SurfaceCopyPixelsDispatch(const unsigned char *pixels, int stride,
        int source_x, int source_y, int width, int height,
        GfxSurfaceRecord *destination, int destination_x, int destination_y) {
    return g_surfaceCopyPixels(pixels, stride, source_x, source_y, width, height,
            destination, destination_x, destination_y);
}

/* @original Gfx_SurfaceConfigureSurfaceNative (IGN_WIN.EXE @ 0x0045C150, unknown original source)
 * @fidelity EXACT
 */
int Gfx_SurfaceConfigureSurfaceNative(unsigned int option0, unsigned int option1,
        unsigned int option2, unsigned int option3, unsigned int option4) {
    (void)option0;
    (void)option1;
    (void)option2;
    (void)option3;
    (void)option4;
    return 2;
}

/* @original Gfx_SurfaceReservedNative (IGN_WIN.EXE @ 0x0045C520, unknown original source)
 * @fidelity EXACT
 */
int Gfx_SurfaceReservedNative(void) {
    return 2;
}

/* @original Gfx_SurfaceConfigureSurfaceDispatch (IGN_WIN.EXE @ 0x00456C60, unknown original source)
 * @fidelity EXACT
 */
int Gfx_SurfaceConfigureSurfaceDispatch(unsigned int option0, unsigned int option1,
        unsigned int option2, unsigned int option3, unsigned int option4) {
    return g_surfaceConfigureSurface(option0, option1, option2, option3, option4);
}

/* @original Gfx_SurfaceConfigureDispatch (IGN_WIN.EXE @ 0x00456B10, unknown original source)
 * @fidelity EXACT
 */
int Gfx_SurfaceConfigureDispatch(unsigned int option0, unsigned int option1,
        unsigned int option2, unsigned int option3) {
    return g_surfaceConfigure(option0, option1, option2, option3);
}

/* @original Gfx_SurfaceLockDispatch (IGN_WIN.EXE @ 0x00456C10, unknown original source)
 * @fidelity EXACT
 */
int Gfx_SurfaceLockDispatch(GfxSurfaceRecord *surface, int mode) {
    return g_surfaceLock(surface, mode);
}

/* @original Gfx_SurfaceUnlockDispatch (IGN_WIN.EXE @ 0x00456C30, unknown original source)
 * @fidelity EXACT
 */
int Gfx_SurfaceUnlockDispatch(GfxSurfaceRecord *surface) {
    return g_surfaceUnlock(surface);
}

/* @original Gfx_SurfaceRestoreDispatch (IGN_WIN.EXE @ 0x00456C50, unknown original source)
 * @fidelity EXACT
 */
int Gfx_SurfaceRestoreDispatch(void) {
    return g_surfaceRestore();
}

/* Original palette bank and SDK method slots; existing surface checks remain. */
typedef char GfxAdapterPaletteEntrySize[(sizeof(PALETTEENTRY) == 4) ? 1 : -1];
typedef char GfxAdapterPalettePointerSize[(sizeof(LPDIRECTDRAWPALETTE) == 4) ? 1 : -1];
typedef char GfxAdapterPaletteBankSize[(sizeof(g_nativeSetPaletteEntries) == 1024) ? 1 : -1];
typedef char GfxAdapterPaletteRed[(offsetof(PALETTEENTRY, peRed) == 0) ? 1 : -1];
typedef char GfxAdapterPaletteGreen[(offsetof(PALETTEENTRY, peGreen) == 1) ? 1 : -1];
typedef char GfxAdapterPaletteBlue[(offsetof(PALETTEENTRY, peBlue) == 2) ? 1 : -1];
typedef char GfxAdapterPaletteFlags[(offsetof(PALETTEENTRY, peFlags) == 3) ? 1 : -1];
typedef char GfxAdapterPaletteSetEntriesSlot[(offsetof(IDirectDrawPaletteVtbl, SetEntries) == 0x18) ? 1 : -1];
typedef char GfxAdapterSurfaceUnlockSlot[(offsetof(IDirectDrawSurfaceVtbl, Unlock) == 0x80) ? 1 : -1];

typedef char Surface_DirectDrawPointer4[(sizeof(g_nativeDirectDraw)==4)?1:-1];

/* Initialized native mode defaults immediately follow this version string. */
#pragma data_seg(".data$KG")
char g_surfaceVersion[8] = "1.01.0";
volatile int32_t g_nativeSurfaceWidth = 640; /* VA 0x004BA6E0 */
volatile int32_t g_nativeSurfaceHeight = 480; /* VA 0x004BA6E4 */
volatile int32_t g_nativeSurfaceBitDepth = 8; /* VA 0x004BA6E8 */
volatile int32_t g_nativeBackbufferCount = 1; /* VA 0x004BA6EC */
#pragma data_seg()
