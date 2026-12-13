/* Complete Windows viewport/render coordinator; original filename unknown. */
#include "race_viewport.h"
#include "race_player_hud.h"
#include "race_results_ui.h"
#include "race_ghost_save.h"
#include "race_state_reset.h"
#include "menu.h"
#include "platform.h"
#include "crt_float_to_integer.h"
extern volatile uint32_t g_gameStateArray54F920[10];
extern uint8_t * volatile g_pCarNameHandles553788;
extern volatile int32_t g_raceTrialLimitFlag563C60;
extern int32_t g_CurrentTrackIndex;
int32_t sub_00447150(uint8_t *car_name_handle);
extern volatile int32_t g_viewportFrozenPosition[3];
extern volatile int32_t g_viewportFrozenAngles[3];
extern volatile uint32_t g_viewportDebugFlags;
extern volatile int32_t g_viewportDebugMode;
extern volatile double g_viewportTrackingOffsets[3];
extern volatile int32_t g_viewportTrackedRacer;
const double g_viewportWaveStep = 0.1;
const double g_viewportOrbitDistance = -150.0;
const double g_viewportOrbitHeight = 100.0;
const double g_viewportNegativeAngleScale = -572.957795130822;
const double g_viewportQuarterTurn = 900.0;
const double g_viewportAngleZero = 0.0;
const double g_viewportFullTurn = 3600.0;
const double g_viewportAngleMaximum = 3599.0;
const double g_viewportFinishThreshold = 120.0;
const double g_viewportFlybyPhaseScale = 0.05;
const double g_viewportFlybyAmplitude = 8.0;
const float g_viewportFlybyDegrees = 180.0f;
const double g_viewportFlybyAngleScale = 3.1830988618379;
const double g_viewportPositiveAngleScale = 572.957795130822;
const double g_viewportBlinkBegin = 60.0;
const double g_viewportBlinkEnd = 130.0;
const double g_viewportBlinkScale = 0.125;
#pragma data_seg(".RTEXT$W0")
int32_t g_viewportTrackBackground[7] = {189,41,121,103,114,190,229};
#pragma data_seg()

/* @original sub_00436990 (IGN_WIN.EXE @ 0x00436990, original source unknown)
 * Complete native frame/access/private-x87 exception; see windows_race_viewport.md. */
__declspec(naked)
void sub_00436990(double delta_time)
{
    RaceViewportFrame frame; /* Exact132-byte consumed frame, including untouched gap. */
    __asm {
        /* Native132-byte frame and inherited direction flag. Optional wave uses the unrounded extended sum. */
        sub esp, 0x84
        mov eax, dword ptr [g_gameStateArray54F920 + 12]
        cmp eax, 1
        nop
        push ebx
        push esi
        push edi
        push ebp
        jne viewport_4369c1
        fld dword ptr [g_resetWord525E2C]
        fadd qword ptr [g_viewportWaveStep]
        mov eax, dword ptr [g_lisaCamera]
        fst dword ptr [g_resetWord525E2C]
        fsin
        fstp qword ptr [eax + 0x30]
        /* Paused framebuffer clear keeps wrapped signed extent and REP STOSD/STOSB order. */
    viewport_4369c1:
        mov eax, dword ptr [g_racePaused]
        cmp eax, 1
        jne viewport_4369f1
        mov edx, dword ptr [g_gameWidth553000]
        imul edx, dword ptr [g_gameHeight563C10]
        test edx, edx
        jle viewport_4369f1
        mov edi, OFFSET g_gameSurfaceBuffer563DB0
        xor eax, eax
        mov ecx, edx
        shr ecx, 2
        rep stosd
        mov ecx, edx
        and ecx, 3
        rep stosb
        /* Track-specific projection mode intervals; track2 sky strip bypasses projection-mode reset. */
    viewport_4369f1:
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 5
        jne viewport_436a40
        mov ecx, dword ptr [g_leaderVehicle4949A4]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + ebx*4 + 0x364]
        cmp eax, 0x1b
        jle viewport_436c8d
        cmp eax, 0x46
        jge viewport_436c8d
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0xa4], 0x1e
        jmp viewport_436c9c
    viewport_436a40:
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 3
        jne viewport_436ab0
        mov ecx, dword ptr [g_leaderVehicle4949A4]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + ebx*4 + 0x364]
        test eax, eax
        jle viewport_436a86
        cmp eax, 0x1e
        jge viewport_436a86
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0xa4], 0x19
        jmp viewport_436c9c
    viewport_436a86:
        cmp eax, 0xbb
        jle viewport_436c8d
        cmp eax, 0xc5
        jge viewport_436c8d
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0xa4], 0x1e
        jmp viewport_436c9c
    viewport_436ab0:
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 2
        jne viewport_436ba9
        mov ecx, dword ptr [g_leaderVehicle4949A4]
        mov eax, dword ptr [g_pGamePlayers]
        mov esi, 0xc8
        lea edx, [ecx + ecx*8]
        lea ecx, [ecx + edx*2]
        mov edi, dword ptr [eax + ecx*4 + 0x30]
        lea ecx, [eax + ecx*4]
        mov eax, dword ptr [g_gameHeight563C10]
        cdq
        idiv esi
        lea eax, [eax + eax*4]
        lea esi, [eax + eax*4]
        lea edx, [esi + edi]
        cmp edx, edi
        jle viewport_436b26
        mov ebx, dword ptr [g_gameWidth553000]
        imul ebx, edi
    viewport_436af9:
        mov edx, dword ptr [ecx + 0x2c]
        mov eax, dword ptr [ecx + 0x34]
        cmp eax, edx
        jle viewport_436b15
        mov eax, 0x72
    viewport_436b08:
        mov byte ptr [g_gameSurfaceBuffer563DB0 + ebx + edx], al
        inc edx
        cmp dword ptr [ecx + 0x34], edx
        jg viewport_436b08
    viewport_436b15:
        mov eax, dword ptr [g_gameWidth553000]
        inc edi
        add ebx, eax
        mov eax, dword ptr [ecx + 0x30]
        add eax, esi
        cmp eax, edi
        jg viewport_436af9
    viewport_436b26:
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne viewport_436c9c
        mov eax, dword ptr [g_SplitScreenMode]
        test eax, eax
        jne viewport_436c9c
        mov ebx, dword ptr [g_pGamePlayers]
        mov edi, dword ptr [ebx + 0x7c]
        add ebx, 0x7c
        lea eax, [edi + esi]
        cmp eax, edi
        jle viewport_436c9c
        mov ecx, dword ptr [g_gameWidth553000]
        mov ebp, dword ptr [g_pGamePlayers]
        add ebp, 0x78
        mov edx, dword ptr [g_pGamePlayers]
        add edx, 0x80
        mov dword ptr [esp + 0x10], ebx
        imul ecx, edi
    viewport_436b7a:
        mov eax, dword ptr [ebp]
        cmp dword ptr [edx], eax
        jle viewport_436b94
    viewport_436b81:
        mov byte ptr [g_gameSurfaceBuffer563DB0 + ecx + eax], 0x72
        inc eax
        mov ebx, dword ptr [edx]
        cmp ebx, eax
        jg viewport_436b81
        mov ebx, dword ptr [esp + 0x10]
    viewport_436b94:
        mov eax, dword ptr [g_gameWidth553000]
        inc edi
        add ecx, eax
        mov eax, dword ptr [ebx]
        add eax, esi
        cmp eax, edi
        jg viewport_436b7a
        jmp viewport_436c9c
    viewport_436ba9:
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 1
        jne viewport_436bf8
        mov ecx, dword ptr [g_leaderVehicle4949A4]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + ebx*4 + 0x364]
        cmp eax, -0x7c
        jle viewport_436c8d
        cmp eax, -0x71
        jge viewport_436c8d
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0xa4], 0x1e
        jmp viewport_436c9c
    viewport_436bf8:
        mov eax, dword ptr [g_CurrentTrackIndex]
        test eax, eax
        jne viewport_436c49
        mov ecx, dword ptr [g_leaderVehicle4949A4]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + ebx*4 + 0x364]
        cmp eax, 0x24
        jle viewport_436c3b
        cmp eax, 0x2e
        jge viewport_436c3b
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0xa4], 0x1e
        jmp viewport_436c9c
    viewport_436c3b:
        cmp eax, 0x7c
        jle viewport_436c8d
        cmp eax, 0x8c
        jge viewport_436c8d
        jmp viewport_436c7c
    viewport_436c49:
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 4
        jne viewport_436c9c
        mov ecx, dword ptr [g_leaderVehicle4949A4]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + ebx*4 + 0x364]
        cmp eax, 6
        jle viewport_436c8d
        cmp eax, 0xe
        jge viewport_436c8d
    viewport_436c7c:
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0xa4], 0x23
        jmp viewport_436c9c
    viewport_436c8d:
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0xa4], 0
        /* Optional track-palette fill reads live viewport bounds and preserves unchecked indices. */
    viewport_436c9c:
        mov eax, dword ptr [g_gameStateArray54F920 + 20]
        cmp eax, 1
        jne viewport_436d81
        mov edi, dword ptr [g_leaderVehicle4949A4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [edi + edi*8]
        lea edi, [edi + ecx*2]
        mov ecx, dword ptr [eax + edi*4 + 0x30]
        mov edx, dword ptr [eax + edi*4 + 0x38]
        lea edi, [eax + edi*4]
        cmp edx, ecx
        jle viewport_436d06
        mov eax, dword ptr [g_gameWidth553000]
        imul eax, ecx
    viewport_436cd2:
        mov edx, dword ptr [edi + 0x2c]
        mov ebx, dword ptr [edi + 0x34]
        cmp ebx, edx
        jle viewport_436cf6
        mov esi, dword ptr [g_CurrentTrackIndex]
        mov bl, byte ptr [g_viewportTrackBackground + esi*4]
    viewport_436ce9:
        mov byte ptr [g_gameSurfaceBuffer563DB0 + eax + edx], bl
        inc edx
        cmp dword ptr [edi + 0x34], edx
        jg viewport_436ce9
    viewport_436cf6:
        mov edx, dword ptr [g_gameWidth553000]
        inc ecx
        add eax, edx
        mov ebx, dword ptr [edi + 0x38]
        cmp ebx, ecx
        jg viewport_436cd2
    viewport_436d06:
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne viewport_436d81
        mov eax, dword ptr [g_SplitScreenMode]
        test eax, eax
        jne viewport_436d81
        mov eax, dword ptr [g_pGamePlayers]
        mov ecx, dword ptr [eax + 0x84]
        mov edx, dword ptr [eax + 0x7c]
        lea edi, [eax + 0x84]
        cmp ecx, edx
        jle viewport_436d81
        mov esi, dword ptr [g_gameWidth553000]
        add eax, 0x78
        mov ecx, dword ptr [g_pGamePlayers]
        mov dword ptr [esp + 0x10], eax
        imul esi, edx
        add ecx, 0x80
    viewport_436d4d:
        mov ebp, dword ptr [eax]
        mov ebx, dword ptr [ecx]
        cmp ebx, ebp
        jle viewport_436d72
        mov ebx, dword ptr [g_CurrentTrackIndex]
        mov bl, byte ptr [g_viewportTrackBackground + ebx*4]
    viewport_436d62:
        mov byte ptr [g_gameSurfaceBuffer563DB0 + esi + ebp], bl
        inc ebp
        cmp dword ptr [ecx], ebp
        jg viewport_436d62
        mov eax, dword ptr [esp + 0x10]
    viewport_436d72:
        mov ebx, dword ptr [g_gameWidth553000]
        inc edx
        add esi, ebx
        mov ebp, dword ptr [edi]
        cmp ebp, edx
        jg viewport_436d4d
        /* Select primary configuration camera. Alternate coordinates retain the original split-word order. */
    viewport_436d81:
        mov ecx, dword ptr [g_leaderVehicle4949A4]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ecx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [g_leaderVehicle4949A4]
        nop
        mov ebx, dword ptr [eax + ecx*4 + 0x5a4]
        lea ecx, [eax + ecx*4]
        lea eax, [edx + edx*4]
        test ebx, ebx
        mov ebx, dword ptr [g_pVehicleConfigs]
        lea edx, [eax + eax*4]
        lea edx, [ebx + edx*8]
        jne viewport_436e03
        fld qword ptr [edx + 0x38]
        fadd qword ptr [edx]
        mov eax, dword ptr [edx + 0x7c]
        mov ebx, dword ptr [edx + 0x78]
        mov ebp, dword ptr [edx + 0x8c]
        mov dword ptr [esp + 0x2c], eax
        fld qword ptr [edx + 0x48]
        fadd qword ptr [edx + 0x40]
        fxch st(1)
        fstp qword ptr [esp + 0x38]
        fadd qword ptr [edx + 0x30]
        mov eax, dword ptr [edx + 0x88]
        mov dword ptr [esp + 0x28], ebx
        mov ebx, dword ptr [edx + 0x6c]
        mov dword ptr [esp + 0x34], ebp
        mov edx, dword ptr [edx + 0x68]
        mov dword ptr [esp + 0x30], eax
        fstp qword ptr [esp + 0x40]
        mov dword ptr [esp + 0x1c], ebx
        jmp viewport_436e4d
    viewport_436e03:
        fld qword ptr [edx + 0x38]
        fadd qword ptr [edx]
        mov eax, dword ptr [edx + 0x94]
        mov ebx, dword ptr [edx + 0x90]
        mov ebp, dword ptr [edx + 0xa4]
        mov dword ptr [esp + 0x2c], eax
        fld qword ptr [edx + 0x48]
        fadd qword ptr [edx + 0x40]
        fxch st(1)
        fstp qword ptr [esp + 0x38]
        fadd qword ptr [edx + 0x30]
        mov eax, dword ptr [edx + 0xa0]
        mov dword ptr [esp + 0x28], ebx
        mov ebx, dword ptr [edx + 0x74]
        mov dword ptr [esp + 0x34], ebp
        mov edx, dword ptr [edx + 0x70]
        mov dword ptr [esp + 0x30], eax
        fstp qword ptr [esp + 0x40]
        mov dword ptr [esp + 0x1c], ebx
        /* Orbit override retains extended trigonometry and native C0/C3 angle loops. */
    viewport_436e4d:
        mov eax, dword ptr [g_gameStateArray54F920 + 20]
        mov dword ptr [esp + 0x18], edx
        cmp eax, 1
        jne viewport_436f19
        fld qword ptr [ecx + 0xf8]
        fcos
        fmul qword ptr [g_viewportOrbitDistance]
        fld qword ptr [ecx + 8]
        fadd qword ptr [g_viewportOrbitHeight]
        fxch st(1)
        fadd qword ptr [ecx]
        fld qword ptr [ecx + 0xf8]
        fsin
        mov dword ptr [esp + 0x40], 0
        mov dword ptr [esp + 0x44], 0x4062c000
        fmul qword ptr [g_viewportOrbitDistance]
        fxch st(1)
        fstp qword ptr [esp + 0x28]
        fadd qword ptr [ecx + 0x10]
        fxch st(1)
        fstp qword ptr [esp + 0x38]
        fstp qword ptr [esp + 0x30]
        fld qword ptr [ecx + 0xf8]
        fmul qword ptr [g_viewportNegativeAngleScale]
        fadd qword ptr [g_viewportQuarterTurn]
        fcom qword ptr [g_viewportAngleZero]
        fstp qword ptr [esp + 0x18]
        fnstsw ax
        test ah, 1
        je viewport_436eeb
        fld qword ptr [esp + 0x18]
    viewport_436ed2:
        fadd qword ptr [g_viewportFullTurn]
        fld st(0)
        fcomp qword ptr [g_viewportAngleZero]
        fnstsw ax
        test ah, 1
        jne viewport_436ed2
        fstp qword ptr [esp + 0x18]
    viewport_436eeb:
        fld qword ptr [esp + 0x18]
        fcomp qword ptr [g_viewportAngleMaximum]
        fnstsw ax
        test ah, 0x41
        jne viewport_436f19
        fld qword ptr [esp + 0x18]
    viewport_436f00:
        fsub qword ptr [g_viewportFullTurn]
        fld st(0)
        fcomp qword ptr [g_viewportAngleMaximum]
        fnstsw ax
        test ah, 0x41
        je viewport_436f00
        fstp qword ptr [esp + 0x18]
        /* Second viewport configuration and optional orbit override. */
    viewport_436f19:
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne viewport_4370f6
        mov eax, dword ptr [g_SplitScreenMode]
        test eax, eax
        jne viewport_4370f6
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x4df0]
        test ecx, ecx
        jne viewport_436fb0
        mov eax, dword ptr [g_pVehicleConfigs]
        fld qword ptr [eax + 0xc8]
        fadd qword ptr [eax + 0x100]
        mov ecx, dword ptr [eax + 0x144]
        mov edx, dword ptr [eax + 0x140]
        mov dword ptr [esp + 0x4c], ecx
        mov ecx, dword ptr [eax + 0x154]
        fld qword ptr [eax + 0x108]
        fadd qword ptr [eax + 0xf8]
        fxch st(1)
        fstp qword ptr [esp + 0x6c]
        fadd qword ptr [eax + 0x110]
        mov dword ptr [esp + 0x48], edx
        mov dword ptr [esp + 0x54], ecx
        mov edx, dword ptr [eax + 0x150]
        mov ecx, eax
        mov dword ptr [esp + 0x50], edx
        fstp qword ptr [esp + 0x58]
        mov edx, dword ptr [ecx + 0x134]
        mov eax, dword ptr [ecx + 0x130]
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x20], eax
        jmp viewport_43701f
    viewport_436fb0:
        mov ecx, dword ptr [g_pVehicleConfigs]
        fld qword ptr [ecx + 0xc8]
        fadd qword ptr [ecx + 0x100]
        mov eax, dword ptr [ecx + 0x15c]
        mov edx, dword ptr [ecx + 0x158]
        mov dword ptr [esp + 0x4c], eax
        mov eax, ecx
        mov dword ptr [esp + 0x48], edx
        fstp qword ptr [esp + 0x6c]
        mov edx, dword ptr [eax + 0x16c]
        mov ecx, dword ptr [eax + 0x168]
        mov eax, dword ptr [g_pVehicleConfigs]
        mov dword ptr [esp + 0x54], edx
        mov dword ptr [esp + 0x50], ecx
        fld qword ptr [eax + 0x108]
        fadd qword ptr [eax + 0xf8]
        mov ecx, dword ptr [eax + 0x13c]
        mov edx, dword ptr [eax + 0x138]
        mov dword ptr [esp + 0x24], ecx
        fadd qword ptr [eax + 0x110]
        mov dword ptr [esp + 0x20], edx
        fstp qword ptr [esp + 0x58]
    viewport_43701f:
        mov eax, dword ptr [g_gameStateArray54F920 + 20]
        cmp eax, 1
        jne viewport_4370f6
        mov ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [g_pGameRacerStates]
        add ecx, 0x4944
        fld qword ptr [ecx]
        fcos
        fmul qword ptr [g_viewportOrbitDistance]
        fld qword ptr [eax + 0x4854]
        fadd qword ptr [g_viewportOrbitHeight]
        fxch st(1)
        fadd qword ptr [eax + 0x484c]
        fld qword ptr [ecx]
        fsin
        mov dword ptr [esp + 0x58], 0
        mov dword ptr [esp + 0x5c], 0x4062c000
        fmul qword ptr [g_viewportOrbitDistance]
        fxch st(1)
        fstp qword ptr [esp + 0x48]
        fadd qword ptr [eax + 0x485c]
        fxch st(1)
        fstp qword ptr [esp + 0x6c]
        fstp qword ptr [esp + 0x50]
        fld qword ptr [ecx]
        fmul qword ptr [g_viewportNegativeAngleScale]
        fadd qword ptr [g_viewportQuarterTurn]
        fcom qword ptr [g_viewportAngleZero]
        fstp qword ptr [esp + 0x20]
        fnstsw ax
        test ah, 1
        je viewport_4370c8
        fld qword ptr [esp + 0x20]
    viewport_4370af:
        fadd qword ptr [g_viewportFullTurn]
        fld st(0)
        fcomp qword ptr [g_viewportAngleZero]
        fnstsw ax
        test ah, 1
        jne viewport_4370af
        fstp qword ptr [esp + 0x20]
    viewport_4370c8:
        fld qword ptr [esp + 0x20]
        fcomp qword ptr [g_viewportAngleMaximum]
        fnstsw ax
        test ah, 0x41
        jne viewport_4370f6
        fld qword ptr [esp + 0x20]
    viewport_4370dd:
        fsub qword ptr [g_viewportFullTurn]
        fld st(0)
        fcomp qword ptr [g_viewportAngleMaximum]
        fnstsw ax
        test ah, 0x41
        je viewport_4370dd
        fstp qword ptr [esp + 0x20]
        /* Shake counters use the compiler-private extended ST(0) conversion ABI. */
    viewport_4370f6:
        mov eax, dword ptr [g_resetShake527F40]
        test eax, eax
        jl viewport_43711b
        cmp eax, 0x78
        jge viewport_43711b
        fild dword ptr [g_resetShake527F40]
        fadd qword ptr [esp + 0x98]
        call _ftol
        mov dword ptr [g_resetShake527F40], eax
    viewport_43711b:
        mov eax, dword ptr [g_resetShake527F40 + 4]
        test eax, eax
        jl viewport_437140
        cmp eax, 0x78
        jge viewport_437140
        fild dword ptr [g_resetShake527F40 + 4]
        fadd qword ptr [esp + 0x98]
        call _ftol
        mov dword ptr [g_resetShake527F40 + 4], eax
        /* Finish timer, local completion ages and cinematic selection retain all native comparison outcomes. */
    viewport_437140:
        fldz
        fcomp qword ptr [g_RaceTimer]
        fnstsw ax
        test ah, 0x41
        je viewport_437166
        fld qword ptr [g_RaceTimer]
        fcomp qword ptr [g_viewportFinishThreshold]
        fnstsw ax
        test ah, 1
        jne viewport_4374ca
    viewport_437166:
        mov eax, dword ptr [g_PlayerCarChoice]
        cmp eax, 7
        je viewport_4374ca
        fld qword ptr [g_RaceTimer]
        fcomp qword ptr [g_viewportFinishThreshold]
        fnstsw ax
        test ah, 1
        jne viewport_43753f
        mov eax, dword ptr [g_IsSplitScreen]
        test eax, eax
        jne viewport_4371a4
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x528]
        cmp ecx, 1
        je viewport_4371d5
    viewport_4371a4:
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne viewport_43753f
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x528]
        cmp ecx, 1
        jne viewport_43753f
        mov ecx, dword ptr [eax + 0x4d74]
        cmp ecx, 1
        jne viewport_43753f
        /* Flyby camera records use the existing105-float canonical table; secondary vertical phase spills separately. */
    viewport_4371d5:
        mov eax, dword ptr [g_CinematicCameraAngleState]
        cmp eax, 3
        je viewport_4372e8
        mov eax, dword ptr [g_CurrentTrackIndex]
        mov ecx, dword ptr [g_CinematicCameraAngleState]
        lea eax, [eax + eax*2]
        add eax, ecx
        shl eax, 2
        fld dword ptr [g_TrackFlybyCameras + eax + eax*4]
        fld qword ptr [g_raceOrderingElapsedTime5285D8]
        fmul qword ptr [g_viewportFlybyPhaseScale]
        fxch st(1)
        fstp qword ptr [esp + 0x28]
        fsin
        lea eax, [eax + eax*4]
        fmul qword ptr [g_viewportFlybyAmplitude]
        fld dword ptr [g_TrackFlybyCameras + eax + 8]
        fld dword ptr [g_TrackFlybyCameras + eax + 12]
        fmul dword ptr [g_viewportFlybyDegrees]
        fxch st(2)
        fst qword ptr [esp + 0x10]
        fadd dword ptr [g_TrackFlybyCameras + eax + 4]
        fxch st(2)
        fmul qword ptr [g_viewportFlybyAngleScale]
        fxch st(1)
        fstp qword ptr [esp + 0x30]
        fstp qword ptr [esp + 0x40]
        fstp qword ptr [esp + 0x38]
        fld dword ptr [g_TrackFlybyCameras + eax + 16]
        fmul dword ptr [g_viewportFlybyDegrees]
        cmp dword ptr [g_IsSplitScreen], 1
        fmul qword ptr [g_viewportFlybyAngleScale]
        fstp qword ptr [esp + 0x18]
        jne viewport_43753f
        mov eax, dword ptr [g_SplitScreenMode]
        test eax, eax
        jne viewport_43753f
        mov eax, dword ptr [g_CurrentTrackIndex]
        shl eax, 2
        lea ecx, [eax + eax*2]
        fld dword ptr [g_TrackFlybyCameras + ecx + ecx*4]
        fld dword ptr [g_TrackFlybyCameras + ecx + ecx*4 + 4]
        fadd qword ptr [esp + 0x10]
        fld dword ptr [g_TrackFlybyCameras + ecx + ecx*4 + 8]
        fld dword ptr [g_TrackFlybyCameras + ecx + ecx*4 + 12]
        fmul dword ptr [g_viewportFlybyDegrees]
        fxch st(3)
        fstp qword ptr [esp + 0x48]
        fstp qword ptr [esp + 0x50]
        fstp qword ptr [esp + 0x6c]
        fmul qword ptr [g_viewportFlybyAngleScale]
        fld dword ptr [g_TrackFlybyCameras + ecx + ecx*4 + 16]
        fmul dword ptr [g_viewportFlybyDegrees]
        fxch st(1)
        fstp qword ptr [esp + 0x58]
        fmul qword ptr [g_viewportFlybyAngleScale]
        lea eax, [ecx + ecx*4]
        fstp qword ptr [esp + 0x20]
        jmp viewport_43753f
        /* Update focused leader through the real production callee; all-finished selection falls back to flyby0. */
    viewport_4372e8:
        call Race_UpdateLeader
        mov dword ptr [g_resultsState601664], eax
        mov eax, dword ptr [g_NumRacers]
        sub eax, dword ptr [g_resultsState601664]
        cmp eax, -1
        jne viewport_437463
        xor ecx, ecx
        mov eax, dword ptr [g_CurrentTrackIndex]
        shl eax, 2
        mov dword ptr [g_CinematicCameraAngleState], ecx
        mov dword ptr [g_leaderVehicle4949A4], ecx
        lea ebx, [eax + eax*2]
        fld dword ptr [g_TrackFlybyCameras + ebx + ebx*4]
        fld qword ptr [g_raceOrderingElapsedTime5285D8]
        fmul qword ptr [g_viewportFlybyPhaseScale]
        fxch st(1)
        fstp qword ptr [esp + 0x10]
        fsin
        mov eax, dword ptr [esp + 0x14]
        lea edx, [ebx + ebx*4]
        mov dword ptr [esp + 0x2c], eax
        mov ebx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x28], ebx
        fmul qword ptr [g_viewportFlybyAmplitude]
        fld dword ptr [g_TrackFlybyCameras + edx + 8]
        fxch st(1)
        fadd dword ptr [g_TrackFlybyCameras + edx + 4]
        fxch st(1)
        fstp qword ptr [esp + 0x7c]
        fstp qword ptr [esp + 0x74]
        mov ebp, dword ptr [esp + 0x78]
        mov eax, dword ptr [esp + 0x74]
        fld dword ptr [g_TrackFlybyCameras + edx + 12]
        fmul dword ptr [g_viewportFlybyDegrees]
        mov ebx, dword ptr [esp + 0x80]
        mov dword ptr [esp + 0x3c], ebp
        mov ebp, dword ptr [esp + 0x7c]
        mov dword ptr [esp + 0x38], eax
        fmul qword ptr [g_viewportFlybyAngleScale]
        mov dword ptr [esp + 0x34], ebx
        fld dword ptr [g_TrackFlybyCameras + edx + 16]
        fmul dword ptr [g_viewportFlybyDegrees]
        fxch st(1)
        fstp qword ptr [esp + 0x84]
        fmul qword ptr [g_viewportFlybyAngleScale]
        mov eax, dword ptr [esp + 0x88]
        mov ebx, dword ptr [esp + 0x84]
        mov dword ptr [esp + 0x30], ebp
        mov dword ptr [esp + 0x44], eax
        mov esi, dword ptr [g_IsSplitScreen]
        mov dword ptr [esp + 0x40], ebx
        fstp qword ptr [esp + 0x8c]
        mov edx, dword ptr [esp + 0x90]
        mov eax, dword ptr [esp + 0x8c]
        mov dword ptr [esp + 0x1c], edx
        cmp esi, 1
        mov dword ptr [esp + 0x18], eax
        jne viewport_43753f
        mov eax, dword ptr [g_SplitScreenMode]
        cmp eax, ecx
        jne viewport_43753f
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x4c], eax
        mov eax, dword ptr [esp + 0x74]
        mov dword ptr [esp + 0x48], ecx
        mov ecx, dword ptr [esp + 0x80]
        mov dword ptr [esp + 0x70], edx
        mov edx, dword ptr [esp + 0x90]
        mov dword ptr [esp + 0x6c], eax
        mov eax, dword ptr [esp + 0x88]
        mov dword ptr [esp + 0x54], ecx
        mov dword ptr [esp + 0x50], ebp
        mov dword ptr [esp + 0x5c], eax
        mov eax, dword ptr [esp + 0x8c]
        mov dword ptr [esp + 0x58], ebx
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x20], eax
        jmp viewport_43753f
    viewport_437463:
        mov ecx, dword ptr [g_leaderVehicle4949A4]
        mov edx, dword ptr [g_pVehicleConfigs]
        lea eax, [ecx + ecx*4]
        lea ecx, [eax + eax*4]
        fld qword ptr [edx + ecx*8 + 0x38]
        fadd qword ptr [edx + ecx*8]
        mov eax, dword ptr [edx + ecx*8 + 0x94]
        mov ebx, dword ptr [edx + ecx*8 + 0xa4]
        lea ecx, [edx + ecx*8]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x34], ebx
        fstp qword ptr [esp + 0x38]
        fld qword ptr [ecx + 0x48]
        fadd qword ptr [ecx + 0x40]
        mov edx, dword ptr [ecx + 0x90]
        mov eax, dword ptr [ecx + 0xa0]
        mov dword ptr [esp + 0x28], edx
        mov dword ptr [esp + 0x30], eax
        fadd qword ptr [ecx + 0x30]
        mov edx, dword ptr [ecx + 0x74]
        mov ecx, dword ptr [ecx + 0x70]
        mov dword ptr [esp + 0x1c], edx
        mov dword ptr [esp + 0x18], ecx
        fstp qword ptr [esp + 0x40]
        jmp viewport_43753f
        /* Live finish-age increments retain their exact local-player gates. */
    viewport_4374ca:
        fld qword ptr [g_RaceTimer]
        fadd qword ptr [esp + 0x98]
        mov eax, dword ptr [g_pGameRacerStates]
        fstp qword ptr [g_RaceTimer]
        mov ecx, dword ptr [eax + 0x528]
        cmp ecx, 1
        jne viewport_43750e
        lea esi, [eax + 0x5d4]
        mov eax, dword ptr [eax + 0x5d4]
        cmp eax, 0x19
        jge viewport_43750e
        fild dword ptr [esi]
        fadd qword ptr [esp + 0x98]
        call _ftol
        mov dword ptr [esi], eax
    viewport_43750e:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x4d74]
        cmp ecx, 1
        jne viewport_43753f
        lea esi, [eax + 0x4e20]
        mov eax, dword ptr [eax + 0x4e20]
        cmp eax, 0x19
        jge viewport_43753f
        fild dword ptr [esi]
        fadd qword ptr [esp + 0x98]
        call _ftol
        mov dword ptr [esi], eax
        /* Debug override uses canonical shared position and angle cells. */
    viewport_43753f:
        mov eax, dword ptr [g_variable5532B0]
        cmp eax, 1
        jne viewport_4375a5
        mov eax, dword ptr [g_CameraPosX + 4]
        mov ecx, dword ptr [g_CameraPosX]
        mov edx, dword ptr [g_CameraPosY + 4]
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [g_CameraPosY]
        mov dword ptr [esp + 0x28], ecx
        fld qword ptr [g_CameraAngleX]
        fmul qword ptr [g_viewportPositiveAngleScale]
        mov ecx, dword ptr [g_CameraPosZ + 4]
        mov dword ptr [esp + 0x3c], edx
        fld qword ptr [g_CameraAngleY]
        fmul qword ptr [g_viewportPositiveAngleScale]
        fxch st(1)
        fstp qword ptr [esp + 0x40]
        fstp qword ptr [esp + 0x18]
        mov edx, dword ptr [g_CameraPosZ]
        mov dword ptr [esp + 0x38], eax
        mov dword ptr [esp + 0x34], ecx
        mov dword ptr [esp + 0x30], edx
        /* Publish camera through native ordered DWORD writes; clear only the observed option words. */
    viewport_4375a5:
        mov eax, dword ptr [g_lisaCamera]
        xor esi, esi
        mov dword ptr [eax + 0x38], esi
        mov eax, dword ptr [esp + 0x2c]
        mov ecx, dword ptr [g_lisaCamera]
        mov edx, dword ptr [esp + 0x28]
        nop
        mov dword ptr [ecx + 4], eax
        mov eax, dword ptr [esp + 0x3c]
        mov dword ptr [ecx], edx
        mov ecx, dword ptr [g_lisaCamera]
        mov edx, dword ptr [esp + 0x38]
        nop
        mov dword ptr [ecx + 0xc], eax
        mov eax, dword ptr [esp + 0x34]
        mov dword ptr [ecx + 8], edx
        mov ecx, dword ptr [g_lisaCamera]
        mov edx, dword ptr [esp + 0x30]
        nop
        mov dword ptr [ecx + 0x14], eax
        mov eax, dword ptr [esp + 0x44]
        mov dword ptr [ecx + 0x10], edx
        mov ecx, dword ptr [g_lisaCamera]
        mov edx, dword ptr [esp + 0x40]
        nop
        mov dword ptr [ecx + 0x1c], eax
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [ecx + 0x18], edx
        mov ecx, dword ptr [g_lisaCamera]
        mov edx, dword ptr [esp + 0x18]
        mov dword ptr [ecx + 0x24], eax
        mov dword ptr [ecx + 0x20], edx
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x28], esi
        mov dword ptr [eax + 0x2c], esi
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x7c], esi
        mov eax, dword ptr [g_pVehicleConfigs]
        mov ecx, dword ptr [g_leaderVehicle4949A4]
        lea edx, [ecx + ecx*4]
        mov ecx, dword ptr [g_lisaCamera]
        lea ebx, [edx + edx*4]
        mov edx, dword ptr [eax + ebx*8 + 0x58]
        mov dword ptr [ecx + 0x80], edx
        mov ecx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [g_leaderVehicle4949A4]
        lea edx, [eax + eax*4]
        mov eax, dword ptr [g_pVehicleConfigs]
        lea ebx, [edx + edx*4]
        mov edx, dword ptr [eax + ebx*8 + 0x5c]
        mov dword ptr [ecx + 0x84], edx
        mov eax, dword ptr [g_leaderVehicle4949A4]
        lea edx, [eax + eax*4]
        mov eax, dword ptr [g_pVehicleConfigs]
        lea ebx, [edx + edx*4]
        fld qword ptr [eax + ebx*8 + 0x60]
        call _ftol
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [ecx + 0x88], eax
        mov edx, dword ptr [g_IsSplitScreen]
        cmp edx, esi
        jne viewport_4376b6
        lea ebx, [edx*2 + 2]
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        idiv ebx
        mov edx, dword ptr [g_lisaCamera]
        mov dword ptr [edx + 0x9c], eax
        jmp viewport_4376dd
    viewport_4376b6:
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne viewport_4376dd
        mov eax, dword ptr [g_gameWidth553000]
        mov ecx, dword ptr [g_lisaCamera]
        cdq
        and edx, 3
        add eax, edx
        sar eax, 2
        lea eax, [eax + eax*2]
        mov dword ptr [ecx + 0x9c], eax
    viewport_4376dd:
        mov eax, dword ptr [g_SplitScreenMode]
        cmp eax, 1
        jne viewport_4376fd
        mov eax, dword ptr [g_gameWidth553000]
        mov ecx, dword ptr [g_lisaCamera]
        cdq
        sub eax, edx
        sar eax, 1
        mov dword ptr [ecx + 0x9c], eax
        /* Debug tracking/frozen fallback. Preserve repeated first-coordinate and first-angle bugs. */
    viewport_4376fd:
        mov eax, dword ptr [g_variable5532B0]
        cmp eax, 1
        jne viewport_437a09
        mov eax, dword ptr [g_viewportDebugFlags]
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [ecx + 0x7c], eax
        mov edx, dword ptr [g_viewportDebugMode]
        cmp edx, 1
        jne viewport_4377b1
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x38], 1
        mov ecx, dword ptr [g_viewportTrackedRacer]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4]
        call _ftol
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [ecx + 0x70], eax
        mov ecx, dword ptr [g_viewportTrackedRacer]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4 + 8]
        call _ftol
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [ecx + 0x74], eax
        mov ecx, dword ptr [g_viewportTrackedRacer]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4 + 0x10]
        call _ftol
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [ecx + 0x78], eax
    viewport_4377b1:
        mov eax, dword ptr [g_viewportDebugMode]
        cmp eax, 2
        jne viewport_437a09
        mov eax, dword ptr [g_viewportTrackedRacer]
        mov ecx, eax
        shl eax, 8
        add eax, ecx
        lea edx, [eax + eax*8]
        lea eax, [ecx + edx*2]
        mov ecx, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [ecx + eax*4 + 0x354]
        lea eax, [ecx + eax*4]
        test ebx, ebx
        jne viewport_4379aa
        mov ecx, dword ptr [eax + 0x358]
        test ecx, ecx
        jne viewport_4379aa
        mov ecx, dword ptr [eax + 0x35c]
        test ecx, ecx
        jne viewport_4379aa
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x38], 1
        mov ecx, dword ptr [g_viewportTrackedRacer]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        mov ecx, dword ptr [g_lisaCamera]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4]
        fadd qword ptr [g_viewportTrackingOffsets + 8]
        fstp qword ptr [ecx]
        mov ecx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [ecx + 4]
        mov dword ptr [g_CameraPosX + 4], eax
        mov edx, dword ptr [ecx]
        mov ecx, dword ptr [g_viewportTrackedRacer]
        mov eax, ecx
        mov dword ptr [g_CameraPosX], edx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        mov ecx, dword ptr [g_lisaCamera]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4 + 8]
        fadd qword ptr [g_viewportTrackingOffsets]
        fstp qword ptr [ecx + 8]
        mov ecx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [ecx + 0xc]
        mov dword ptr [g_CameraPosY + 4], eax
        mov edx, dword ptr [ecx + 8]
        mov ecx, dword ptr [g_viewportTrackedRacer]
        mov eax, ecx
        mov dword ptr [g_CameraPosY], edx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        mov ecx, dword ptr [g_lisaCamera]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4 + 0x10]
        fadd qword ptr [g_viewportTrackingOffsets + 16]
        fstp qword ptr [ecx + 0x10]
        mov eax, dword ptr [g_lisaCamera]
        mov edx, dword ptr [eax + 0x14]
        mov dword ptr [g_CameraPosZ + 4], edx
        mov ecx, dword ptr [eax + 0x10]
        mov dword ptr [g_CameraPosZ], ecx
        mov ecx, dword ptr [g_viewportTrackedRacer]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4]
        call _ftol
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [ecx + 0x70], eax
        mov ecx, dword ptr [g_viewportTrackedRacer]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4 + 8]
        call _ftol
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [ecx + 0x74], eax
        mov ecx, dword ptr [g_viewportTrackedRacer]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4 + 0x10]
        call _ftol
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [ecx + 0x78], eax
        mov ecx, dword ptr [g_lisaCamera]
        fld qword ptr [ecx]
        call _ftol
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [g_viewportFrozenPosition], eax
        fld qword ptr [ecx + 8]
        call _ftol
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [g_viewportFrozenPosition + 4], eax
        fld qword ptr [ecx + 0x10]
        call _ftol
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [g_viewportFrozenPosition + 8], eax
        mov eax, dword ptr [ecx + 0x70]
        add ecx, 0x70
        mov dword ptr [g_viewportFrozenAngles], eax
        mov eax, dword ptr [ecx]
        mov dword ptr [g_viewportFrozenAngles + 8], eax
        mov eax, dword ptr [ecx]
        mov dword ptr [g_viewportFrozenAngles + 4], eax
        jmp viewport_437a09
    viewport_4379aa:
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x38], 1
        fild dword ptr [g_viewportFrozenPosition]
        mov eax, dword ptr [g_lisaCamera]
        fstp qword ptr [eax]
        fild dword ptr [g_viewportFrozenPosition]
        mov eax, dword ptr [g_lisaCamera]
        fstp qword ptr [eax + 8]
        fild dword ptr [g_viewportFrozenPosition]
        mov eax, dword ptr [g_lisaCamera]
        fstp qword ptr [eax + 0x10]
        mov edx, dword ptr [g_viewportFrozenAngles]
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x70], edx
        mov eax, dword ptr [g_lisaCamera]
        mov ebx, dword ptr [g_viewportFrozenAngles + 8]
        mov dword ptr [eax + 0x74], ebx
        mov eax, dword ptr [g_lisaCamera]
        mov edx, dword ptr [g_viewportFrozenAngles + 4]
        mov dword ptr [eax + 0x78], edx
        /* Blink descriptor0 through real move/visibility callees, then publish full raster context. */
    viewport_437a09:
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_viewportBlinkBegin]
        fnstsw ax
        test ah, 1
        jne viewport_437a6e
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_viewportBlinkEnd]
        fnstsw ax
        test ah, 1
        je viewport_437a6e
        fld qword ptr [g_RaceTimer_P2]
        fmul qword ptr [g_viewportBlinkScale]
        call _ftol
        cdq
        xor eax, edx
        sub eax, edx
        and eax, 1
        xor eax, edx
        sub eax, edx
        jne viewport_437a6e
        mov eax, dword ptr [g_NumRacers]
        mov ecx, dword ptr [g_pCarNameHandles553788]
        shl eax, 5
        add eax, ecx
        mov edx, dword ptr [eax + 0x1c]
        test edx, edx
        jne viewport_437a6e
        push eax
        call Lisa_MoveDynamicObject
        add esp, 4
    viewport_437a6e:
        mov eax, dword ptr [g_lisaDrawCommands]
        mov esi, OFFSET g_gameSurfaceBuffer563DB0
        mov ecx, dword ptr [g_pActiveTAB]
        mov dword ptr [g_menuRasterContext], eax
        mov dword ptr [g_menuRasterContext + 8], esi
        mov dword ptr [g_menuRasterContext + 12], ecx
        mov ecx, dword ptr [g_leaderVehicle4949A4]
        mov ebx, dword ptr [g_pGamePlayers]
        mov dword ptr [g_menuRasterContext + 4], esi
        lea edx, [ecx + ecx*8]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [ebx + ecx*4 + 0x2c]
        lea ecx, [ebx + ecx*4]
        mov dword ptr [g_menuRasterContext + 16], eax
        mov edx, dword ptr [ecx + 0x30]
        mov dword ptr [g_menuRasterContext + 20], edx
        mov eax, dword ptr [ecx + 0x34]
        dec eax
        mov dword ptr [g_menuRasterContext + 24], eax
        mov eax, dword ptr [ecx + 0x38]
        dec eax
        mov ecx, dword ptr [g_leaderVehicle4949A4]
        mov dword ptr [g_menuRasterContext + 28], eax
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + ebx*4 + 0x364]
        test eax, eax
        jl viewport_437aff
        lea eax, [eax + eax*2]
        mov ecx, dword ptr [g_pTrackRoadSequence]
        mov ecx, dword ptr [ecx + eax*8]
        jmp viewport_437b10
    viewport_437aff:
        cdq
        xor eax, edx
        sub eax, edx
        lea ecx, [eax + eax*2]
        mov eax, dword ptr [g_pTrackRoadSequence]
        mov ecx, dword ptr [eax + ecx*8 + 0xc]
    viewport_437b10:
        fld qword ptr [g_RaceTimer]
        fcomp qword ptr [g_viewportFinishThreshold]
        fnstsw ax
        test ah, 1
        je viewport_437b37
        lea eax, [ecx + ecx*2]
        mov ecx, dword ptr [g_TrackSegmentTable]
        mov edx, dword ptr [ecx + eax*4]
        mov dword ptr [g_lisaVisibilityRegion], edx
        jmp viewport_437b41
    viewport_437b37:
        mov dword ptr [g_lisaVisibilityRegion], 0
    viewport_437b41:
        call Lisa_RenderScene
        push OFFSET g_menuRasterContext
        call Race_ExecuteRasterCommands
        add esp, 4
        mov eax, dword ptr [g_NumRacers]
        shl eax, 5
        mov ecx, dword ptr [g_pCarNameHandles553788]
        add eax, ecx
        mov edx, dword ptr [eax + 0x1c]
        cmp edx, 1
        jne viewport_437b74
        push eax
        call sub_00447150
        add esp, 4
    viewport_437b74:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x528]
        test ecx, ecx
        je viewport_437b96
        fld qword ptr [g_RaceTimer]
        fcomp qword ptr [g_viewportFinishThreshold]
        fnstsw ax
        test ah, 0x41
        je viewport_437baf
    viewport_437b96:
        mov eax, dword ptr [g_variable5532B0]
        test eax, eax
        jne viewport_437baf
        push 0
        mov eax, dword ptr [g_leaderVehicle4949A4]
        push eax
        call sub_0043EF30
        add esp, 8
        /* Second viewport has its own visibility rule, camera, blink descriptor and HUD gate. */
    viewport_437baf:
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne viewport_437e14
        xor edi, edi
        mov eax, dword ptr [g_SplitScreenMode]
        cmp eax, edi
        jne viewport_437e14
        mov eax, dword ptr [g_lisaCamera]
        mov edx, dword ptr [esp + 0x4c]
        mov dword ptr [eax + 0x38], edi
        mov eax, dword ptr [esp + 0x48]
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [ecx + 4], edx
        mov edx, dword ptr [esp + 0x70]
        mov dword ptr [ecx], eax
        mov ecx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [esp + 0x6c]
        nop
        mov dword ptr [ecx + 0xc], edx
        mov edx, dword ptr [esp + 0x54]
        mov dword ptr [ecx + 8], eax
        mov ecx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [esp + 0x50]
        nop
        mov dword ptr [ecx + 0x14], edx
        mov edx, dword ptr [esp + 0x5c]
        mov dword ptr [ecx + 0x10], eax
        mov ecx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [esp + 0x58]
        nop
        mov dword ptr [ecx + 0x1c], edx
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [ecx + 0x18], eax
        mov ecx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr [ecx + 0x24], edx
        mov dword ptr [ecx + 0x20], eax
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x28], edi
        mov dword ptr [eax + 0x2c], edi
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x7c], edi
        mov eax, dword ptr [g_lisaCamera]
        mov ecx, dword ptr [g_pVehicleConfigs]
        mov edx, dword ptr [ecx + 0x120]
        mov dword ptr [eax + 0x80], edx
        mov eax, dword ptr [g_lisaCamera]
        mov ecx, dword ptr [g_pVehicleConfigs]
        mov edx, dword ptr [ecx + 0x124]
        mov dword ptr [eax + 0x84], edx
        mov ecx, dword ptr [g_pVehicleConfigs]
        fld qword ptr [ecx + 0x128]
        call _ftol
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [ecx + 0x88], eax
        mov eax, dword ptr [g_gameWidth553000]
        mov edx, dword ptr [g_IsSplitScreen]
        mov ecx, dword ptr [g_lisaCamera]
        lea ebx, [edx*2 + 2]
        cdq
        idiv ebx
        mov dword ptr [ecx + 0x9c], eax
        mov eax, dword ptr [g_lisaDrawCommands]
        mov edx, dword ptr [g_pActiveTAB]
        mov ecx, dword ptr [g_pGamePlayers]
        mov dword ptr [g_menuRasterContext], eax
        mov dword ptr [g_menuRasterContext + 4], esi
        mov dword ptr [g_menuRasterContext + 8], esi
        mov dword ptr [g_menuRasterContext + 12], edx
        mov eax, dword ptr [ecx + 0x78]
        mov dword ptr [g_menuRasterContext + 16], eax
        mov edx, dword ptr [ecx + 0x7c]
        mov dword ptr [g_menuRasterContext + 20], edx
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_viewportBlinkBegin]
        mov eax, dword ptr [ecx + 0x80]
        dec eax
        mov dword ptr [g_menuRasterContext + 24], eax
        mov eax, dword ptr [ecx + 0x84]
        dec eax
        mov dword ptr [g_menuRasterContext + 28], eax
        fnstsw ax
        test ah, 1
        jne viewport_437d70
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_viewportBlinkEnd]
        fnstsw ax
        test ah, 1
        je viewport_437d70
        fld qword ptr [g_RaceTimer_P2]
        fmul qword ptr [g_viewportBlinkScale]
        call _ftol
        cdq
        xor eax, edx
        sub eax, edx
        and eax, 1
        xor eax, edx
        sub eax, edx
        jne viewport_437d70
        mov eax, dword ptr [g_NumRacers]
        mov ecx, dword ptr [g_pCarNameHandles553788]
        shl eax, 5
        add eax, ecx
        cmp dword ptr [eax + 0x3c], edi
        jne viewport_437d70
        add eax, 0x20
        push eax
        call Lisa_MoveDynamicObject
        add esp, 4
    viewport_437d70:
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + 0x4bb0]
        test eax, eax
        jl viewport_437d8d
        lea eax, [eax + eax*2]
        mov ecx, dword ptr [g_pTrackRoadSequence]
        mov eax, dword ptr [ecx + eax*8]
        jmp viewport_437d9f
    viewport_437d8d:
        cdq
        xor eax, edx
        mov ecx, dword ptr [g_pTrackRoadSequence]
        sub eax, edx
        lea eax, [eax + eax*2]
        mov eax, dword ptr [ecx + eax*8 + 0xc]
    viewport_437d9f:
        lea ecx, [eax + eax*2]
        mov eax, dword ptr [g_TrackSegmentTable]
        mov edx, dword ptr [eax + ecx*4]
        mov dword ptr [g_lisaVisibilityRegion], edx
        call Lisa_RenderScene
        push OFFSET g_menuRasterContext
        call Race_ExecuteRasterCommands
        add esp, 4
        mov eax, dword ptr [g_NumRacers]
        shl eax, 5
        mov ecx, dword ptr [g_pCarNameHandles553788]
        add eax, ecx
        mov edx, dword ptr [eax + 0x3c]
        cmp edx, 1
        jne viewport_437de6
        add eax, 0x20
        push eax
        call sub_00447150
        add esp, 4
    viewport_437de6:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x4d74]
        test ecx, ecx
        je viewport_437e08
        fld qword ptr [g_RaceTimer]
        fcomp qword ptr [g_viewportFinishThreshold]
        fnstsw ax
        test ah, 0x41
        je viewport_437e14
    viewport_437e08:
        push 1
        push 1
        call sub_0043EF30
        add esp, 8
        /* Debug overlay, initial transition, results gate and four border dispatches. */
    viewport_437e14:
        call Race_DrawDebugCoords
        fldz
        fcomp qword ptr [g_RaceTimer_P2]
        fnstsw ax
        test ah, 0x41
        je viewport_437e4f
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_viewportOrbitHeight]
        fnstsw ax
        test ah, 1
        je viewport_437e4f
        fld qword ptr [g_RaceTimer_P2]
        call _ftol
        push eax
        call Race_DrawTransitionWave
        add esp, 4
    viewport_437e4f:
        mov eax, dword ptr [g_IsSplitScreen]
        test eax, eax
        jne viewport_437e68
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x528]
        cmp ecx, 1
        je viewport_437e8d
    viewport_437e68:
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne viewport_437eb7
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x528]
        cmp ecx, 1
        jne viewport_437eb7
        mov ecx, dword ptr [eax + 0x4d74]
        cmp ecx, 1
        jne viewport_437eb7
    viewport_437e8d:
        fld qword ptr [g_RaceTimer]
        fcomp qword ptr [g_viewportFinishThreshold]
        fnstsw ax
        test ah, 1
        jne viewport_437eb7
        mov eax, dword ptr [g_raceTrialLimitFlag563C60]
        test eax, eax
        jne viewport_437eb7
        mov eax, dword ptr [g_variable5532B0]
        test eax, eax
        jne viewport_437eb7
        call sub_00438A60
    viewport_437eb7:
        mov eax, dword ptr [g_pGamePlayers]
        mov ecx, dword ptr [g_ScreenSizeSetting]
        test ecx, ecx
        nop
        mov ebx, dword ptr [eax + 0x38]
        mov edi, dword ptr [eax + 0x34]
        jne viewport_437f92
        mov eax, dword ptr [g_IsSplitScreen]
        test eax, eax
        je viewport_437ee8
        mov eax, dword ptr [g_SplitScreenMode]
        cmp eax, 1
        jne viewport_437f92
    viewport_437ee8:
        xor esi, esi
        lea eax, [esp + 0x60]
        push esi
        mov ecx, dword ptr [g_gameSysGfxHandles]
        mov dword ptr [esp + 0x64], esi
        push eax
        mov dword ptr [esp + 0x6c], esi
        push ecx
        call Gfx_DrawDispatch
        add esp, 0xc
        mov eax, edi
        mov ecx, dword ptr [g_pSysGfxSpriteTable]
        nop
        push esi
        nop
        mov edx, dword ptr [ecx + 8]
        mov ecx, dword ptr [g_gameSysGfxHandles + 4]
        sub eax, edx
        mov dword ptr [esp + 0x68], esi
        shl eax, 8
        mov dword ptr [esp + 0x64], eax
        lea eax, [esp + 0x64]
        push eax
        push ecx
        call Gfx_DrawDispatch
        mov dword ptr [esp + 0x6c], esi
        add esp, 0xc
        mov eax, ebx
        mov ecx, dword ptr [g_pSysGfxSpriteTable]
        push esi
        nop
        mov edx, dword ptr [ecx + 0xc]
        lea ecx, [esp + 0x64]
        sub eax, edx
        push ecx
        shl eax, 8
        mov edx, dword ptr [g_gameSysGfxHandles + 8]
        mov dword ptr [esp + 0x6c], eax
        push edx
        call Gfx_DrawDispatch
        add esp, 0xc
        mov ecx, dword ptr [g_pSysGfxSpriteTable]
        sub edi, dword ptr [ecx + 8]
        push esi
        shl edi, 8
        lea esi, [esp + 0x64]
        push esi
        mov eax, dword ptr [g_gameSysGfxHandles + 12]
        mov dword ptr [esp + 0x68], edi
        push eax
        sub ebx, dword ptr [ecx + 0xc]
        shl ebx, 8
        mov dword ptr [esp + 0x70], ebx
        call Gfx_DrawDispatch
        add esp, 0xc
        /* Trial fade subtracts delta through private FTOL; nonpositive volume saves ghost and requests exit2. */
    viewport_437f92:
        mov eax, dword ptr [g_raceTrialLimitFlag563C60]
        cmp eax, 1
        jne viewport_437fd4
        fild dword ptr [g_resetMusicVolume552F4C]
        fsub qword ptr [esp + 0x98]
        call _ftol
        mov dword ptr [g_resetMusicVolume552F4C], eax
        test eax, eax
        jg viewport_437fc6
        call sub_004222B0
        mov dword ptr [g_raceExitFlag563D88], 2
    viewport_437fc6:
        mov eax, dword ptr [g_resetMusicVolume552F4C]
        push eax
        call Race_DrawTransitionWave
        add esp, 4
        /* Vertical split clears exactly the two native center columns, with live width and height reads. */
    viewport_437fd4:
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne viewport_43801d
        mov eax, dword ptr [g_SplitScreenMode]
        test eax, eax
        jne viewport_43801d
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        sar eax, 1
        lea ecx, [eax - 1]
        inc eax
        cmp eax, ecx
        jle viewport_43801d
        xor ebx, ebx
    viewport_437ffb:
        mov edx, dword ptr [g_gameHeight563C10]
        test edx, edx
        jle viewport_438018
        lea esi, [g_gameSurfaceBuffer563DB0 + ecx]
    viewport_43800b:
        mov ebp, dword ptr [g_gameWidth553000]
        mov byte ptr [esi], bl
        add esi, ebp
        dec edx
        jne viewport_43800b
    viewport_438018:
        inc ecx
        cmp eax, ecx
        jg viewport_437ffb
    viewport_43801d:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x84
        ret
    }
}
