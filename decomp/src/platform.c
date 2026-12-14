#include "platform.h"
#include "surface.h"
#include "geputget.h"
#include "mem.h"

/* Input subsystem entry points called without arguments in IGN_WIN.EXE */
int Input_InitNative();
int Input_ShutdownNative(void);
int Input_ReadHeldNative(int scan_code);
void Input_PollNative(void);
void Race_PresentScreen(void);
extern const unsigned char *volatile g_spriteRenderLookup;

extern HINSTANCE volatile g_nativeWindowInstance; /* VA 0x004C5398 */
extern HWND volatile g_nativeWindow; /* VA 0x004C539C */
extern HCURSOR volatile g_nativeCursor; /* VA 0x004C5360 */
extern RECT volatile g_nativeWindowRect; /* VA 0x004C5350 */
extern int32_t g_nativeIsAppActive; /* VA 0x004C5384 */
extern volatile int32_t g_nativeInitialized; /* VA 0x004C5390, shared zero backing */
volatile int32_t g_nativeIsChangingDisplayMode = 0; /* VA 0x0049372C */
extern volatile LARGE_INTEGER g_nativePerfFrequency; /* VA 0x004C5348 */
volatile int32_t g_nativePerfFrequencyAvailable = 0; /* VA 0x00493720 */
extern LARGE_INTEGER g_nativeStartCounter; /* VA 0x004C5368 */
extern LARGE_INTEGER g_nativeCurrentCounter; /* VA 0x004C5378 */
const GUID g_nativeApplicationGuid = {
    0x1d29fda4, 0x955e, 0x11d0,
    {0x98, 0x33, 0x00, 0x40, 0x05, 0x23, 0xdf, 0xfd}
}; /* VA 0x00479558; immutable DirectPlay application identity */
extern const GUID * volatile g_nativeApplicationGuidPtr; /* VA 0x004C53A0 */
volatile int32_t g_nativeStage = 0; /* VA 0x00493734 */
volatile uint32_t g_nativeLastFrameTime = 0; /* VA 0x0049373C */
/* File-backed spans through the next named address. */
char g_nativeWindowClassName[0x38] = "Ignition"; /* VA 0x00493740 */
char g_nativeWindowTitle[0x34] = "Ignition"; /* VA 0x00493778 */
volatile uint32_t g_nativeAccumulatedActiveTime = 0; /* VA 0x004937AC */
int32_t g_nativeInitGuard = 0; /* VA 0x004937B0 */
volatile int32_t g_nativeShutdownGuard = 0; /* VA 0x004937B4 */
uint32_t g_nativeLastActiveTime = 0; /* VA 0x004937B8 */
extern volatile double g_timerFrameDeltaAccumulator; /* VA 0x00603AD0 */
double g_gameVersionNumber = 6.53; /* VA 0x00494978 */
int32_t g_variable494980 = 0; /* VA 0x00494980 */
volatile int32_t g_timerFrameRateEstimate = 0; /* VA 0x00494984 */
volatile int32_t g_frameRateEstimateSum = 0; /* VA 0x00494988 */
volatile int32_t g_frameRateSampleCount = 0; /* VA 0x0049498C */
volatile int32_t g_racePaused = 0; /* VA 0x00494990 */

extern volatile int32_t g_gameMainState; /* VA 0x00639394 */
extern volatile int32_t g_gameMenuState; /* VA 0x00563C3C */
extern volatile int32_t g_gameMenuSelected; /* VA 0x00563D9C */
extern volatile int32_t g_gameRaceLoadStage; /* VA 0x00553290 */
extern volatile int32_t g_gameInRace; /* VA 0x00525E5C */
extern volatile int32_t g_gameFlag563BF4; /* VA 0x00563BF4 */
extern volatile int32_t g_gameGraphicsInitErrorFlag; /* VA 0x0054F970 */
extern volatile int32_t g_cdAudioMediaPresent; /* VA 0x0050EF4C */
volatile int32_t g_CameraShakeActive = 0; /* VA 0x004949E0 */
extern volatile int32_t g_gameStateFlag5530DC; /* VA 0x005530DC */

/*
 * @original WinMain (IGN_WIN.EXE @ 0x004120A0, platform.c)
 * @fidelity EXACT
 */
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd) {
    BOOL (WINAPI *peek_message)(LPMSG, HWND, UINT, UINT, UINT);
    BOOL (WINAPI *get_message)(LPMSG, HWND, UINT, UINT);
    LRESULT (WINAPI *dispatch_message)(const MSG *);
    BOOL (WINAPI *translate_message)(const MSG *);
    MSG msg;
    WNDCLASSA wc;
    DWORD class_atom;
    BOOL has_frequency;
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nShowCmd;

    g_nativeApplicationGuidPtr = &g_nativeApplicationGuid;
    g_nativeWindowInstance = hInstance;
    g_nativeCursor = LoadCursorA(NULL, MAKEINTRESOURCEA(32512));

    wc.style = CS_DBLCLKS; /* 8 */
    wc.lpfnWndProc = Game_WindowProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = g_nativeWindowInstance;
    wc.hIcon = LoadIconA(NULL, MAKEINTRESOURCEA(32512));
    wc.hCursor = g_nativeCursor;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); /* 4 */
    wc.lpszMenuName = NULL;
    wc.lpszClassName = g_nativeWindowClassName;

    class_atom = RegisterClassA(&wc);
    if (class_atom == 0) {
        return 0;
    }

    has_frequency = QueryPerformanceFrequency((LARGE_INTEGER *)&g_nativePerfFrequency) != 0;
    g_nativePerfFrequencyAvailable = has_frequency;
    if (has_frequency == 1) {
        QueryPerformanceCounter(&g_nativeStartCounter);
    } else {
        timeBeginPeriod(1);
    }

    Mem_InitSystem();
    if (!Game_InitSubsystems()) {
        return 0;
    }

    peek_message = PeekMessageA;
    get_message = GetMessageA;
    dispatch_message = DispatchMessageA;
    translate_message = TranslateMessage;
    for (;;) {
        if (g_nativeIsAppActive != 0) {
            if (peek_message(&msg, NULL, 0, 0, PM_NOREMOVE)) {
                if (!get_message(&msg, NULL, 0, 0)) {
                    return (int)msg.wParam;
                }
                translate_message(&msg);
                dispatch_message(&msg);
            } else {
                if (!Game_ProcessFrame()) {
                    Game_PostClose();
                }
            }
        } else {
            if (!get_message(&msg, NULL, 0, 0)) {
                return (int)msg.wParam;
            }
            translate_message(&msg);
            dispatch_message(&msg);
        }
    }
}

/*
 * @original Game_ProcessFrame (IGN_WIN.EXE @ 0x00412230, platform.c)
 * @fidelity EXACT
 */
int32_t Game_ProcessFrame(void) {
    int32_t stage = g_nativeStage;
    int32_t shutdown_guard;

    if (stage == 0) {
        if (g_nativeInitGuard == 0) {
            g_nativeInitGuard = 1;
            g_nativeLastFrameTime = Game_GetTime();
            Game_InitGame();
            g_nativeStage = 1;
            goto keep_running;
        }
    }
    shutdown_guard = g_nativeShutdownGuard;
    if (stage == 1) {
        if (shutdown_guard == 0) {
            g_nativeLastFrameTime = Game_GetTime();
            Game_StateDispatcher();
            return 1;
        }
    }
    if (stage == 2) {
        if (shutdown_guard == 0) {
            g_nativeLastFrameTime = Game_GetTime();
            Game_ShutdownGame();
            Mem_ShutdownSystem();
            if (g_nativePerfFrequencyAvailable == 0) {
                timeEndPeriod(1);
            }
            g_nativeShutdownGuard = 1;
            return 0;
        }
    }
keep_running:
    return 1;
}

/*
 * @original Game_WindowProc (IGN_WIN.EXE @ 0x004122D0, platform.c)
 * See docs/ports/window-procedure.md for the callback contract and ABI.
 */
LRESULT CALLBACK Game_WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE:
        return 0;

    case WM_DESTROY:
        if (g_nativeIsChangingDisplayMode == 0) {
            Game_ShutdownSubsystems();
            PostQuitMessage(0);
        }
        return 0;

    case WM_MOVE:
    case WM_SIZE:
        if (g_nativeFullscreen != 0) {
            int cy = GetSystemMetrics(SM_CYSCREEN);
            SetRect((LPRECT)&g_nativeWindowRect, 0, 0,
                GetSystemMetrics(SM_CXSCREEN), cy);
        } else {
            GetClientRect(hWnd, (LPRECT)&g_nativeWindowRect);
            ClientToScreen(hWnd, (LPPOINT)&g_nativeWindowRect.left);
            ClientToScreen(hWnd, (LPPOINT)&g_nativeWindowRect.right);
        }
        break;

    case WM_ACTIVATEAPP:
        g_nativeIsAppActive = (int32_t)wParam;
        break;

    case WM_SETCURSOR:
        if (g_nativeFullscreen != 0) {
            SetCursor(NULL);
        } else {
            SetCursor(g_nativeCursor);
        }
        return 1;

    case WM_KEYDOWN:
        return 0;

    case WM_SYSKEYUP:
        if (wParam == VK_RETURN && g_nativeInitialized == 1) {
            g_nativeIsChangingDisplayMode = 1;
            Input_ShutdownNative();
            Gfx_Shutdown();
            DestroyWindow(g_nativeWindow);
            /* CMP value,1 / SBB / NEG: logical NOT, including noncanonical values. */
            g_nativeFullscreen = !g_nativeFullscreen;
            Gfx_Open();
            Input_InitNative();
            g_nativeIsChangingDisplayMode = 0;
        }
        break;

    default:
        break;
    }
    return DefWindowProcA(hWnd, uMsg, wParam, lParam);
}

/*
 * @original Game_GetTime (IGN_WIN.EXE @ 0x00412460, platform.c)
 * @fidelity EXACT
 */
uint32_t Game_GetTime(void) {
    uint32_t now;
    if (g_nativePerfFrequencyAvailable == 1) {
        LONGLONG elapsed;
        QueryPerformanceCounter(&g_nativeCurrentCounter);
        elapsed = g_nativeCurrentCounter.QuadPart - g_nativeStartCounter.QuadPart;
        now = (uint32_t)((elapsed * 1000) / g_nativePerfFrequency.QuadPart);
    } else {
        now = timeGetTime();
    }
    if (g_nativeLastActiveTime == 0) {
        g_nativeLastActiveTime = now;
    }
    if (g_nativeIsAppActive != 0) {
        g_nativeAccumulatedActiveTime += (now - g_nativeLastActiveTime);
    }
    g_nativeLastActiveTime = now;
    return g_nativeAccumulatedActiveTime;
}

/* Binary64 timer operands at VA 0x4799b8 through 0x4799df. */
const struct TimerDeltaFactors {
    double units_per_tick, minimum_sample, units_per_second;
    double milliseconds_per_unit, seconds_per_tick;
} g_timerDeltaFactors = {0.036, 1.0, 36.0, 27.77777777777778, 0.001};
const double g_timerMaximumDelta = 10.799999999999999; /* VA 0x4799f0 */

#include "crt_float_to_integer.h"

/* @original Timer_GetDeltaTime (IGN_WIN.EXE @ 0x00420C00, original source unknown)
 * Preserve the independent tick reads, extended comparison and split stores
 * before _ftol. See windows_timer_get_delta_time.md.
 */
__declspec(naked)
double Timer_GetDeltaTime(void)
{
    enum { ELAPSED = 4, SCALED = 12, LOCAL_BYTES = 16 };
    __asm {
        fild dword ptr [g_nativeLastFrameTime]
        sub esp, LOCAL_BYTES
        fmul qword ptr g_timerDeltaFactors.units_per_tick
        push esi
        mov esi, g_nativeLastFrameTime
        fst qword ptr [esp + SCALED]
        fsub g_timerFrameDeltaAccumulator
        fcom qword ptr g_timerDeltaFactors.minimum_sample
        fstp qword ptr [esp + ELAPSED]
        fnstsw ax
        test ah, 1
        jne return_elapsed
        fld qword ptr g_timerDeltaFactors.units_per_second
        fdiv qword ptr [esp + ELAPSED]
        mov ecx, [esp + SCALED]
        mov eax, [esp + SCALED + 4]
        mov dword ptr [g_timerFrameDeltaAccumulator + 4], eax
        mov dword ptr [g_timerFrameDeltaAccumulator], ecx
        call _ftol
        mov ecx, g_racePaused
        mov g_timerFrameRateEstimate, eax
        add g_frameRateEstimateSum, eax
        inc g_frameRateSampleCount
        cmp ecx, 1
        jne update_race_time
        mov eax, g_MultiplayerMode
        cmp eax, 2
        jne update_race_time
        fild g_racePauseElapsedMilliseconds
        fld qword ptr [esp + ELAPSED]
        fmul qword ptr g_timerDeltaFactors.milliseconds_per_unit
        faddp st(1), st
        call _ftol
        mov g_racePauseElapsedMilliseconds, eax
    update_race_time:
        sub esi, g_racePauseElapsedMilliseconds
        mov eax, [esp + ELAPSED + 4]
        and eax, 7fffffffh
        mov ecx, [esp + ELAPSED]
        or eax, ecx
        mov [esp + SCALED], esi
        fild dword ptr [esp + SCALED]
        fmul qword ptr g_timerDeltaFactors.seconds_per_tick
        fstp g_raceTime553090
        jne check_cap
        /* Low and high binary64 words of the original 0.01 fallback. */
        mov dword ptr [esp + ELAPSED], 047ae147bh
        mov dword ptr [esp + ELAPSED + 4], 03f847ae1h
        fld qword ptr [esp + ELAPSED]
        pop esi
        add esp, LOCAL_BYTES
        ret
    check_cap:
        fld qword ptr [esp + ELAPSED]
        fcomp g_timerMaximumDelta
        fnstsw ax
        test ah, 41h
        jne return_elapsed
        /* Low and high words of the cap, one binary64 step below 10.8. */
        mov dword ptr [esp + ELAPSED], 099999999h
        mov dword ptr [esp + ELAPSED + 4], 040259999h
    return_elapsed:
        fld qword ptr [esp + ELAPSED]
        pop esi
        add esp, LOCAL_BYTES
        ret
    }
}

/*
 * @original Game_InitSubsystems (IGN_WIN.EXE @ 0x00412500, platform.c)
 * @fidelity EXACT
 */
int32_t Game_InitSubsystems(void) {
    Gfx_SelectBackend(0);
    if (Gfx_Open() && Input_InitNative()) {
        g_nativeInitialized = 1;
        return 1;
    }
    return 0;
}

/*
 * @original Game_PostClose (IGN_WIN.EXE @ 0x00412530, original source unknown)
 * @fidelity EXACT
 * Preserve the saved-EBX write before the volatile window read and API arguments.
 * See docs/ghidra/windows_platform_post_close_matching.md for compiler/fault evidence.
 */
void Game_PostClose(void) {
    PostMessageA(g_nativeWindow, WM_CLOSE, 0, 0);
}


/*
 * @original Game_ShutdownSubsystems (IGN_WIN.EXE @ 0x00412550, platform.c)
 * @fidelity EXACT
 */
void Game_ShutdownSubsystems(void) {
    Gfx_Shutdown();
    Input_ShutdownNative();
}

/*
 * @original Game_SetPalette (IGN_WIN.EXE @ 0x00412560, platform.c)
 * @fidelity EXACT
 */
void Game_SetPalette(const void *palette_container) {
    const unsigned char *data = *(const unsigned char * const *)palette_container;
    Gfx_SetPaletteNative(data + 0x10);
}

/*
 * @original Game_InitGame (IGN_WIN.EXE @ 0x00417270, platform.c)
 * @fidelity EXACT
 */
int32_t Game_InitGame(void) {
    g_gameMainState = 2;
    g_gameMenuState = 0;
    g_gameMenuSelected = 0;
    g_gameRaceLoadStage = 0;
    g_gameInRace = 0;
    g_gameFlag563BF4 = 0;
    g_gameGraphicsInitErrorFlag = 0;
    Game_InitResources();
    Game_InitState();
    return 1;
}

/*
 * @original Game_ShutdownGame (IGN_WIN.EXE @ 0x00417E90, platform.c)
 * @fidelity EXACT
 */
int32_t Game_ShutdownGame(void) {
    Game_CleanupResources();
    return 0;
}

typedef struct {
    char line1[50];
    char line2[50];
} CdPromptStringEntry;

#pragma data_seg(".RTEXT$L")
CdPromptStringEntry g_cdPromptStrings[6] = {
    {"PLEASE INSERT THE IGNITION CD", "AND PRESS RETURN."},
    {"BITTE LEGEN SIE DIE BLEIFUSS FUN", "CD EIN UND DRhCKEN SIE RETURN."},
    {"INSERISCI IL CD DI IGNITION", "E PREMI INVIO."},
    {"PLEASE INSERT THE IGNITION CD", "AND PRESS RETURN."},
    {"PLEASE INSERT THE IGNITION CD", "AND PRESS RETURN."},
    {"INSEREZ LE CD-ROM FUN TRACKS ET", "APPUYEZ SUR LA TOUCHE ENTREE."}
};
#pragma data_seg()

#include "menu_extra_text.h"

/* The compiler reserves 56 local bytes; the format destination starts four
 * bytes into them. The saved EDI lies below that local region. */
typedef struct CdPromptFrame {
    uint32_t edi, unused;
    char text[52];
    void *return_address;
} CdPromptFrame;
enum {
    CD_TEXT = offsetof(CdPromptFrame, text),
    CD_ALIGNMENT = offsetof(FontSlot, alignment),
    CD_LOADING_TEXT = offsetof(MenuExtraTextStorage, text) + 0x1168
};
typedef char CdPromptLayout[(CD_TEXT == 8 && offsetof(CdPromptFrame, return_address) == 60 &&
    CD_ALIGNMENT == 4 && sizeof(FontSlot) == 1600 && sizeof(CdPromptStringEntry) == 100 &&
    offsetof(CdPromptStringEntry, line2) == 50 && offsetof(MenuExtraTextStorage, text) == 44 &&
    MenuExtraTextOriginalLowWord - 44 + CD_LOADING_TEXT == 0xd814) ? 1 : -1];

const double g_cdPromptScale[3] = {0.45, 0.5, 0.55};

/* Both format arguments remain on the stack until the first FILD. */
#define CD_DRAW(vertical_offset) \
    __asm fild dword ptr [g_gameHeight563C10]\
    __asm add esp, 8\
    __asm fmul qword ptr [g_cdPromptScale + vertical_offset]\
    __asm call _ftol\
    __asm fild dword ptr [g_gameWidth553000]\
    __asm push eax\
    __asm fmul qword ptr [g_cdPromptScale + 8]\
    __asm call _ftol\
    __asm push eax\
    __asm mov ecx, dword ptr [g_SystemFonts + 24]\
    __asm lea edx, [esp + CD_TEXT + 8]\
    __asm push ecx\
    __asm push edx\
    __asm call Font_DrawText\
    __asm add esp, 16

#define CD_FORMAT_LINE(field_offset) \
    __asm mov eax, dword ptr [g_gameSavedSettings.menu_setting_difficulty]\
    __asm shl eax, 2\
    __asm lea ecx, [eax + eax*4]\
    __asm lea eax, [ecx + ecx*4]\
    __asm lea ecx, [esp + CD_TEXT]\
    __asm add eax, offset g_cdPromptStrings + field_offset\
    __asm push eax\
    __asm push ecx\
    __asm call sprintf

#define CD_RESET_ALIGNMENT \
    __asm mov ecx, dword ptr [g_SystemFonts + 24]\
    __asm lea edx, [ecx + ecx*4]\
    __asm lea eax, [edx + edx*4]\
    __asm shl eax, 6\
    __asm mov dword ptr [g_fonts + eax + CD_ALIGNMENT], 0

/*
 * @original Game_ProcessCDPrompt (IGN_WIN.EXE @ 0x004182D0, platform.c)
 * @fidelity EXACT
 */
/* Live font and language selection, x87 conversion and Escape publication;
 * see windows_results_platform_layout.md for complete C trials. */
__declspec(naked)
void Game_ProcessCDPrompt(void) {
    __asm {
        sub esp, 56
        mov eax, g_pGameColorLookup
        mov ecx, dword ptr [g_SystemFonts + 24]
        mov g_spriteRenderLookup, eax
        push edi
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + CD_ALIGNMENT], 1
    }
    CD_FORMAT_LINE(0)
    CD_DRAW(0)
    CD_FORMAT_LINE(50)
    CD_DRAW(16)
    CD_RESET_ALIGNMENT
    __asm {
        call Race_PresentScreen
        call Input_PollNative
        push 01ch
        call Input_ReadHeldNative
        add esp, 4
        cmp eax, 1
        jne cd_escape
        call Game_InitState
cd_escape:
        push 1
        call Input_ReadHeldNative
        add esp, 4
        cmp eax, 1
        jne cd_read_state
        mov g_nativeStage, 2
        xor eax, eax
        mov g_gameMainState, eax
        jmp cd_publish_state
cd_read_state:
        mov eax, g_gameStateFlag5530DC
cd_publish_state:
        mov g_gameStateFlag5530DC, eax
        cmp eax, 1
        jne cd_done
        mov edx, g_gameWidth553000
        imul edx, g_gameHeight563C10
        test edx, edx
        jle cd_loading
        mov edi, offset g_gameSurfaceBuffer563DB0
        xor eax, eax
        mov ecx, edx
        shr ecx, 2
        rep stosd
        mov ecx, edx
        and ecx, 3
        rep stosb
cd_loading:
        mov eax, dword ptr [g_SystemFonts + 24]
        push offset g_menuExtraTextStorage + CD_LOADING_TEXT
        lea ecx, [eax + eax*4]
        lea eax, [ecx + ecx*4]
        lea ecx, [esp + CD_TEXT + 4]
        shl eax, 6
        push ecx
        mov dword ptr [g_fonts + eax + CD_ALIGNMENT], 1
        call sprintf
    }
    CD_DRAW(8)
    CD_RESET_ALIGNMENT
    __asm {
        call Race_PresentScreen
cd_done:
        pop edi
        add esp, 56
        ret
    }
}
#undef CD_DRAW
#undef CD_FORMAT_LINE
#undef CD_RESET_ALIGNMENT

/*
 * @original Game_InitState (IGN_WIN.EXE @ 0x004184C0, platform.c)
 * @fidelity EXACT
 */
/* Preserve native register/fault order and both CD-table overwrites; see
 * windows_platform_init_state_matching.md for complete-unit C trials. */
int32_t Game_InitState(void) {
    enum {
        INIT_STATE_WORD = sizeof(g_cdTrackLengths[0]),
        INIT_STATE_FIRST = 2 * sizeof(g_cdTrackLengths[0]),
        INIT_STATE_END = sizeof(GameCdLengthStateView)
    };
    int32_t value;
    int32_t offset;
    Audio_CheckCDMediaPresent();
    if (g_cdAudioMediaPresent == 1) Audio_InitCDTracks();
    offset = INIT_STATE_FIRST;
    do {
        value = *(const volatile int32_t *)((const unsigned char *)g_cdTrackLengths + offset);
        offset += INIT_STATE_WORD;
        g_CameraShakeActive = value;
    } while (offset < INIT_STATE_END);
    g_gameStateFlag5530DC = 1;
    g_gameMainState = 1;
    return 1;
}


extern volatile int32_t g_gameSysGfxHandles[4]; /* VA 0x0054F960 */
extern volatile int32_t g_gameMouseCursorHandle; /* VA 0x00552D84 */
extern volatile int32_t g_gameMainPoolId; /* VA 0x005530E8 */

/*
 * @original Game_CleanupResources (IGN_WIN.EXE @ 0x00420B70, platform.c)
 * @fidelity EXACT
 */
int32_t Game_CleanupResources(void) {
    volatile int32_t *cursor;
    int32_t samples;
    int32_t avg_fps;

    Audio_StopCD();
    cursor = g_gameSysGfxHandles;
    Audio_CloseCD();
    Joystick_ShutdownDevices();
    Menu_FreeBackground();

    do {
        int32_t handle = *cursor;
        cursor++;
        Gfx_HandleOpDispatch(NULL, (GfxSpriteHandle *)(uintptr_t)handle);
    } while (cursor < g_gameSysGfxHandles + 4);

    Gfx_HandleOpDispatch(NULL, (GfxSpriteHandle *)(uintptr_t)g_gameMouseCursorHandle);

    samples = g_frameRateSampleCount;
    if (samples == 0) {
        samples = 1;
    }
    avg_fps = g_frameRateEstimateSum;
    /* VC4.2 scheduling barriers; original420bc1..420bcd. See matching evidence. */
    __asm { }
    g_frameRateSampleCount = samples;
    __asm { }
    avg_fps /= samples;
    Log_Printf("Ignition has been shutdown normaly. Average framerate:%d\n", avg_fps);
    Log_Shutdown();

    return Mem_DestroyPool(g_gameMainPoolId);
}

extern char g_graphicsModeErrorText[32]; /* VA 0x004989DC, canonical race owner */
extern volatile int32_t g_gameResolutionMode; /* VA 0x00552FC0 */

/*
 * @original Game_SetDisplayResolution (IGN_WIN.EXE @ 0x00418500, platform.c)
 * @fidelity EXACT
 */
int32_t Game_SetDisplayResolution(void) {
    int32_t mode = g_gameResolutionMode;
    if (mode == 0) {
        g_nativeSurfaceWidth = 320;
        g_nativeSurfaceHeight = 200;
        g_nativeSurfaceBitDepth = 8;
        g_nativeBackbufferCount = 1;
        if (!Gfx_Rebuild()) {
            sprintf(g_gameErrorMessage, g_graphicsModeErrorText);
            g_gameGraphicsInitErrorFlag = 1;
            return 0;
        }
    } else if (mode == 1) {
        g_nativeSurfaceWidth = 640;
        g_nativeSurfaceHeight = 480;
        g_nativeSurfaceBitDepth = 8;
        g_nativeBackbufferCount = 1;
        if (!Gfx_Rebuild()) {
            sprintf(g_gameErrorMessage, g_graphicsModeErrorText);
            g_gameGraphicsInitErrorFlag = 1;
            return 0;
        }
    } else if (mode == 2) {
        g_nativeSurfaceWidth = 800;
        g_nativeSurfaceHeight = 600;
        g_nativeSurfaceBitDepth = 8;
        g_nativeBackbufferCount = 1;
        if (!Gfx_Rebuild()) {
            sprintf(g_gameErrorMessage, g_graphicsModeErrorText);
            g_gameGraphicsInitErrorFlag = 1;
            return 0;
        }
    }
    return 0;
}

/*
 * @original Game_SetDisplayLowRes (IGN_WIN.EXE @ 0x00418610, platform.c)
 * @fidelity EXACT
 */
void Game_SetDisplayLowRes(void) {
    g_gameWidth553000 = 320;
    g_gameHeight563C10 = 200;
    Gfx_ConfigureDispatch(g_gameSurfaceBuffer563DB0, 320, 320, 200, 8);
}

extern uint8_t *g_gameViewGradientTable; /* VA 0x00553080 */

/* The PE32 address calculation adds the column to the live table base first. */
#define GRADIENT_PIXEL(column, offset) \
    (*(uint8_t *)((uintptr_t)(g_gameViewGradientTable + (column)) + (offset)))

/*
 * @original Game_InitViewGradientTable (IGN_WIN.EXE @ 0x004200E0, platform.c)
 * @fidelity EXACT
 */
void Game_InitViewGradientTable(void) {
    int32_t last_col;
    int32_t i;
    int32_t row;
    int32_t row_offset;
    int32_t col;

    g_gameViewGradientTable = (uint8_t *)Mem_Calloc(g_gameMainPoolId, 324000);
    for (i = 0; i < 324000; i++) {
        g_gameViewGradientTable[i] = 20;
    }

    for (row = 0; row < 405; ++row) {
        row_offset = row * 800;
        col = 400 - row;
        last_col = 400 + row;
        for (; col < last_col; col++) {
            if (col >= 0 && col < 800) {
                GRADIENT_PIXEL(col, row_offset) = 5;
            }
        }
        col = 401 - row;
        last_col = 399 + row;
        for (; col < last_col; col++) {
            if (col >= 0 && col < 800) {
                GRADIENT_PIXEL(col, row_offset) = 4;
            }
        }
        col = 402 - row;
        last_col = 398 + row;
        for (; col < last_col; col++) {
            if (col >= 0 && col < 800) {
                GRADIENT_PIXEL(col, row_offset) = 3;
            }
        }
        col = 403 - row;
        last_col = 397 + row;
        for (; col < last_col; col++) {
            if (col >= 0 && col < 800) {
                GRADIENT_PIXEL(col, row_offset) = 2;
            }
        }
        col = 404 - row;
        last_col = 396 + row;
        for (; col < last_col; col++) {
            if (col >= 0 && col < 800) {
                GRADIENT_PIXEL(col, row_offset) = 1;
            }
        }
        col = 405 - row;
        last_col = 395 + row;
        for (; col < last_col; col++) {
            if (col >= 0 && col < 800) {
                GRADIENT_PIXEL(col, row_offset) = 0;
            }
        }
    }
}

#undef GRADIENT_PIXEL

#include "startup_text.h"

extern uint8_t g_gameColorLookupBuffer[131072]; /* VA 0x00619330 */
extern uint8_t * volatile g_pGameColorLookup; /* VA 0x00525E64; shared PE zero region */
extern uint8_t g_gamePaletteBuffer553470[768]; /* VA 0x00553470 */
extern int32_t g_gameWidth553000; /* VA 0x00553000 */
extern int32_t g_gameHeight563C10; /* VA 0x00563C10 */
extern uint8_t g_gameSurfaceBuffer563DB0[480000]; /* VA 0x00563DB0 */
extern const int32_t * volatile g_pSysGfxSpriteTable; /* VA 0x00563C58 */
extern volatile uint32_t g_gameStateArray54F920[10]; /* VA 0x0054F920, shared PE zero region */

/*
 * @original Game_InitResources (IGN_WIN.EXE @ 0x00417EA0, platform.c)
 * @fidelity EXACT
 */
int32_t Game_InitResources(void) {
    int32_t row;
    int32_t row_offset;
    int32_t col;
    int32_t i;
    SpriteDesc desc;

    g_pGameColorLookup = (uint8_t *)(((uintptr_t)g_gameColorLookupBuffer + 0x10000) & (uintptr_t)~0xFFFF);
    for (row_offset = 0, row = 0; row_offset < 65536; row_offset += 256, row++) {
        for (col = 0; col < 256; col++) {
            *(uint8_t *)((uintptr_t)(g_pGameColorLookup + col) + row_offset) = (uint8_t)row;
        }
    }

    g_spriteRenderLookup = g_pGameColorLookup;
    g_gameMainPoolId = Mem_CreatePool(0);

    g_nativeBackbufferCount = 1;
    g_nativeSurfaceWidth = 640;
    g_nativeSurfaceHeight = 480;
    g_nativeSurfaceBitDepth = 8;
    if (!Gfx_Rebuild()) {
        sprintf(g_gameErrorMessage, g_gameStartupText.graphicsError);
        g_gameGraphicsInitErrorFlag = 1;
        exit(0);
    }

    g_nativeSurfaceWidth = 320;
    g_nativeSurfaceHeight = 200;
    g_nativeSurfaceBitDepth = 8;
    g_nativeBackbufferCount = 1;
    if (!Gfx_Rebuild()) {
        sprintf(g_gameErrorMessage, g_gameStartupText.graphicsError);
        g_gameGraphicsInitErrorFlag = 1;
        exit(0);
    }

    memset(g_gamePaletteBuffer553470, 0, sizeof(g_gamePaletteBuffer553470));
    Gfx_SetPaletteNative(g_gamePaletteBuffer553470);
    g_gameWidth553000 = 320;
    g_gameHeight563C10 = 200;
    Gfx_ConfigureDispatch(g_gameSurfaceBuffer563DB0, 320, 320, 200, 8);

    g_pSysGfxSpriteTable = g_sysGfxSpriteTableData;
    Log_Init();
    g_logEchoToStdout = 0;
    g_logWriteToFile = 1;
    Log_Printf(g_gameStartupText.banner, g_gameVersionNumber);

    Game_InitFonts();

    for (i = 0; i < 4; i++) {
        const volatile int32_t *dimensions = g_pSysGfxSpriteTable;
        const volatile int32_t *position;
        uint8_t * volatile *picture = &g_pSysGfxPic;
        uint32_t offset;
        int32_t height;
        int32_t x;
        uint8_t *pixels;

        desc.width = dimensions[2];
        dimensions += 3;
        desc.height = *dimensions;
        desc.stride = 256;
        desc.field_18 = 0;
        desc.field_1c = 0;
        height = *dimensions; /* Native code rereads height before the next pointer snapshot. */
        position = g_pSysGfxSpriteTable;
        offset = (uint32_t)height * i;
        offset += (uint32_t)position[1];
        x = position[0];
        pixels = *picture; /* Keep X live across this separate pointer read. */
        offset = (offset << 8) + (uint32_t)x;
        desc.pixels = (uint8_t *)((uintptr_t)pixels + offset + 0x34e);
        g_gameSysGfxHandles[i] = (int32_t)(uintptr_t)Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&desc, 0);
    }

    desc.field_18 = 0;
    desc.field_1c = 0;
    desc.width = 61;
    desc.height = 58;
    desc.stride = 256;
    desc.pixels = g_pSysGfxPic + 0xc1e7;
    g_gameMouseCursorHandle = (int32_t)(uintptr_t)Gfx_HandleOpDispatch((const GfxSpriteDescriptor *)&desc, 0);

    Menu_InitBackground();
    Game_InitViewGradientTable();
    Game_SetDisplayResolution();

    for (i = 0; i < 10; i++) {
        g_gameStateArray54F920[i] = 0;
    }

    Joystick_InitDevices();
    Audio_OpenCD();
    Audio_SetCDAudioEnabled(0xFF);
    Gfx_SetPaletteNative(g_pSysCol + 8);

    return 1;
}

extern volatile int32_t g_gameNetworkEventCode; /* VA 0x0054F97C */
extern volatile int32_t g_gameHostQuitFlag; /* VA 0x005532AC */
extern volatile int32_t g_gameHostRestartFlag; /* VA 0x00563CE4 */
extern volatile int32_t g_gameQuittingPlayerIndex; /* VA 0x0054F9A8 */
extern volatile int32_t g_gamePlayerQuitFlags[8]; /* VA 0x006036F0 */
extern uint8_t * volatile g_pGamePlayers; /* VA 0x00552FFC */
extern uint8_t * volatile g_pGameRacerStates; /* VA 0x005DAFFC */
extern volatile MenuPersistentSettings g_gameSavedSettings; /* VA 0x006393A0..0x00639936 */

#pragma data_seg(".RTEXT$M")
char g_networkEventMessages[6][3][50] = {
    { "%s HAS QUIT THE GAME", "HOST HAS QUIT THE GAME", "HOST IS RESTARTING GAME" },
    { "%s HAT DAS SPIEL VERLASSEN", "DER HOST HAT DAS SPIEL VERLASSEN", "DER HOST STARTET DAS SPIEL NEU" },
    { "%s HA ABBANDONATO LA PARTITA", "L'HOST HA ABBANDONATO LA PARTITA", "L'HOST STA RIAVVIANDO LA PARTITA" },
    { "%s HA ABANDONADO EL JUEGO", "EL ANFITRION HA ABANDONADO EL JUEGO", "EL ANFITRION ESTA REINICIANDO EL JUEGO" },
    { "%s HAR AVSLUTAT SPELET", "VbRDDATORN HAR AVSLUTAT SPELET", "VbRDDATORN STARTAR OM SPELET" },
    { "%s A QUITTE LA PARTIE", "LE CLIENT A QUITTE LA PARTIE", "LE CLIENT REDEMARRE LA PARTIE" },
};
#pragma data_seg()

enum {
    HOST_EVENT_MESSAGE_SIZE = 100,
    HOST_EVENT_BUFFER = 8,
    HOST_EVENT_LANGUAGE = offsetof(MenuPersistentSettings, menu_setting_difficulty),
    HOST_EVENT_TEXT_SIZE = sizeof(g_networkEventMessages[0][0])
};

/*
 * @original Game_ProcessNetworkHostEvents (IGN_WIN.EXE @ 0x00417D20, platform.c)
 * @fidelity EXACT
 */
__declspec(naked)
void Game_ProcessNetworkHostEvents(void)
{
    __asm {
        sub esp, HOST_EVENT_MESSAGE_SIZE
        mov eax, dword ptr [g_gameNetworkEventCode]
        cmp eax, 0x64
        nop
        push ebx
        push ebp
        jne short check_restart_event
        mov eax, dword ptr [g_gameHostQuitFlag]
        test eax, eax
        jne short check_restart_event
        push -1
        mov eax, dword ptr [g_gameSavedSettings+HOST_EVENT_LANGUAGE]
        lea eax, [eax + eax*4]
        add eax, eax
        push 8
        push 0x50
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_networkEventMessages+HOST_EVENT_TEXT_SIZE
        push eax
        call Race_AddNotification
        mov dword ptr [g_gameHostQuitFlag], 1
        add esp, 0x10
check_restart_event:
        mov eax, dword ptr [g_gameNetworkEventCode]
        cmp eax, 0x65
        jne short check_player_departure
        mov eax, dword ptr [g_gameHostRestartFlag]
        test eax, eax
        jne short check_player_departure
        push -1
        mov eax, dword ptr [g_gameSavedSettings+HOST_EVENT_LANGUAGE]
        lea eax, [eax + eax*4]
        add eax, eax
        push 8
        push 0x50
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_networkEventMessages+2*HOST_EVENT_TEXT_SIZE
        push eax
        call Race_AddNotification
        mov dword ptr [g_gameHostRestartFlag], 1
        add esp, 0x10
check_player_departure:
        mov eax, dword ptr [g_gameNetworkEventCode]
        cmp eax, 0x66
        jne host_events_done
        mov eax, dword ptr [g_gameHostQuitFlag]
        test eax, eax
        jne host_events_done
        mov eax, dword ptr [g_gameQuittingPlayerIndex]
        mov ecx, dword ptr g_gamePlayerQuitFlags[eax*4]
        test ecx, ecx
        jne host_events_done
        lea edx, [eax + eax*8]
        mov ecx, dword ptr [g_pGamePlayers]
        lea eax, [eax + edx*2]
        mov edx, dword ptr [g_gameSavedSettings+HOST_EVENT_LANGUAGE]
        lea eax, [ecx + eax*4]
        add eax, 0x3c
        push eax
        lea eax, [edx + edx*4]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        lea ecx, [esp+HOST_EVENT_BUFFER+4]
        add eax, offset g_networkEventMessages
        push eax
        push ecx
        call sprintf
        lea ecx, [esp+HOST_EVENT_BUFFER+12]
        add esp, 0xc
        push -1
        push 8
        push 0x50
        push ecx
        call Race_AddNotification
        add esp, 0x10
        mov ecx, dword ptr [g_gameQuittingPlayerIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, 1
        mov dword ptr [eax + ebx*4 + 0x528], edx
        mov ecx, dword ptr [g_gameQuittingPlayerIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea ebx, [ecx + ecx*8]
        lea ebp, [eax + ebx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebp*4 + 0x374], 0
        mov ecx, dword ptr [g_gameQuittingPlayerIndex]
        test ecx, ecx
        jne short publish_player_quit
        mov dword ptr [g_gameHostQuitFlag], edx
publish_player_quit:
        mov eax, dword ptr [g_gameQuittingPlayerIndex]
        mov dword ptr g_gamePlayerQuitFlags[eax*4], 1
host_events_done:
        pop ebp
        pop ebx
        add esp, HOST_EVENT_MESSAGE_SIZE
        ret
    }
}
