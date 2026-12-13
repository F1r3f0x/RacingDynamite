/* Complete Windows player HUD; original source filename unknown. */
#include "race_player_hud.h"
#include "race_results_helpers.h"
#include "race_state_reset.h"
#include "menu.h"
#include "platform.h"
extern uint8_t * volatile g_pGamePlayers;
extern volatile double g_raceDeltaTime563D80;
#include "random.h"
#include "crt_float_to_integer.h"
#include <stdio.h>
#include <math.h>
extern volatile int32_t g_raceTrackStyle563CE8;
extern volatile int32_t g_hudFinishX[];
extern volatile int32_t g_hudFinishY[];
extern volatile GfxSpriteTransform g_hudFinishTransform;
const double g_hudHalf=0.5;
const double g_hudJitterPlus=0.04;
const double g_hudJitterMinus=-0.04;
const double g_hudNoCountdown=-1.0;
const double g_hudDecrease=-0.5;
const double g_hudLowPower=20.0;
const double g_hudCountdown100=100.0;
const double g_hudProgressDelay=250.0;
const double g_hudFinishedFrames=10.0;
const double g_hudCountdown50=50.0;
const double g_hudCountdown150=150.0;
const double g_hudCountdown200=200.0;
const double g_hudJitterRange=90.0;
const double g_hudJitterCenter=45.0;
const double g_hudFinishFrameRange=12.0;
char g_hudPositionFormat[3]="%d";
char g_hudWarningFrench[32]="ATTENTION, VOUS ETES DERNIER!";
char g_hudWarningSwedish[28]="VARNING, DU LIGGER SIST!";
char g_hudWarningSpanish[24]="AVISO, ERES EL ULTIMO";
char g_hudWarningItalian[24]="ATTENZIONE, SEI ULTIMO";
char g_hudWarningGerman[20]="SIE SIND LETZTER!";
char g_hudWarningEnglish[24]="WARNING, YOU'RE LAST!";
char g_hudPositionTotalFormat[8]="%d/%d";
char g_hudUnknownTime[12]="--:--:--";

#pragma data_seg(".RTEXT$V5")
int32_t g_raceHudAssetCoordinateWide[28] = {
    66, 12, -110, -56, -146, -176, -138,
    -125, -87, -110, -72, 6, 52, -46,
    -260, -46, -304, -38, -156, -10, 28,
    -202, 28, -50, 96, 60, -352, 2,
};
/* VA00497D78; root3EF30 indexes from this array minus one word.
 * Keep immediately after the canonical wide coordinate record. */
int32_t g_hudRoadIcons[80] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
    10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
    10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
    10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
    1, 0, 3, 2, 5, 4, 7, 6, 8, 9,
    11, 10, 12, 13, 14, 15, 16, 17, 18, 19,
};
#pragma data_seg()

/* @original sub_0043EF30 (IGN_WIN.EXE @ 0x0043EF30, original source unknown)
 * Native frame/access and retained x87 exception; see windows_race_player_hud.md. */
__declspec(naked)
void sub_0043EF30(int32_t player_index, uint32_t forwarded_word)
{
    RacePlayerHudFrame frame; /* Explicit original132-byte consumed frame. */
    __asm {
        /* Native132-byte frame and live player clipping; the second argument remains available for forwarding. */
        mov ecx, dword ptr [esp + 4]
        sub esp, 0x84
        push ebx
        lea eax, [ecx + ecx*8]
        push esi
        push edi
        push ebp
        lea eax, [ecx + eax*2]
        shl eax, 2
        mov ecx, dword ptr [g_pGamePlayers]
        add ecx, eax
        mov dword ptr [esp + 0x2c], eax
        mov edx, dword ptr [ecx + 0x38]
        mov eax, dword ptr [ecx + 0x34]
        push edx
        mov ebx, dword ptr [ecx + 0x30]
        push eax
        mov ecx, dword ptr [ecx + 0x2c]
        push ebx
        push ecx
        call Gfx_SetClipDispatch
        mov ecx, dword ptr [esp + 0xa8]
        add esp, 0x10
        lea eax, [ecx + ecx*4]
        lea edx, [eax + eax*4]
        mov eax, dword ptr [g_pVehicleConfigs]
        mov ecx, dword ptr [eax + edx*8 + 0x3c]
        mov ebp, dword ptr [eax + edx*8 + 0x38]
        lea esi, [edx*8]
        and ecx, 0x7fffffff
        or ecx, ebp
        je hud_43f092
        mov eax, dword ptr [g_racePaused]
        cmp eax, 1
        je hud_43f092
        /* One extended jitter operand survives four private conversions. AH bit1 includes unordered. */
        call Random_GetUnitFloat
        fcomp qword ptr [g_hudHalf]
        fnstsw ax
        test ah, 1
        mov eax, dword ptr [g_pVehicleConfigs]
        fld qword ptr [eax + esi + 0x38]
        jne hud_43f02c
        fmul qword ptr [g_hudJitterPlus]
        mov ebx, dword ptr [g_pGamePlayers]
        add ebx, dword ptr [esp + 0x2c]
        mov eax, dword ptr [ebx + 0x2c]
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        fadd st(0), st(1)
        call _ftol
        mov edi, eax
        mov eax, dword ptr [ebx + 0x30]
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        fadd st(0), st(1)
        call _ftol
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [ebx + 0x34]
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        fadd st(0), st(1)
        call _ftol
        mov esi, eax
        mov eax, dword ptr [ebx + 0x38]
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x28], eax
        jmp hud_43f0b0
    hud_43f02c:
        fmul qword ptr [g_hudJitterMinus]
        mov ebx, dword ptr [g_pGamePlayers]
        add ebx, dword ptr [esp + 0x2c]
        mov eax, dword ptr [ebx + 0x2c]
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        fadd st(0), st(1)
        call _ftol
        mov edi, eax
        mov eax, dword ptr [ebx + 0x30]
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        fadd st(0), st(1)
        call _ftol
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [ebx + 0x34]
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        fadd st(0), st(1)
        call _ftol
        mov esi, eax
        mov eax, dword ptr [ebx + 0x38]
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [esp + 0x28], eax
        jmp hud_43f0b0
        /* Only signed-zero config or exact pause1 suppresses jitter. */
    hud_43f092:
        mov ecx, dword ptr [g_pGamePlayers]
        add ecx, dword ptr [esp + 0x2c]
        mov edi, dword ptr [ecx + 0x2c]
        mov eax, dword ptr [ecx + 0x30]
        mov esi, dword ptr [ecx + 0x34]
        mov dword ptr [esp + 0x20], eax
        mov ecx, dword ptr [ecx + 0x38]
        mov dword ptr [esp + 0x28], ecx
        /* Lap-clock panels snapshot font/coordinates before each formatter call. */
    hud_43f0b0:
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 3
        je hud_43f3a7
        lea ebp, [edi + 7]
        mov eax, dword ptr [esp + 0x20]
        mov ebx, ebp
        add eax, 7
        shl ebx, 8
        push 0
        shl eax, 8
        lea ecx, [esp + 0x18]
        push ecx
        mov edx, dword ptr [g_raceHudAssetHandles + 0]
        mov dword ptr [esp + 0x1c], ebx
        push edx
        mov dword ptr [esp + 0x24], eax
        call Gfx_DrawDispatch
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_hudNoCountdown]
        add esp, 0xc
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        mov dword ptr [g_spriteRenderLookup], ecx
        fnstsw ax
        test ah, 0x40
        je hud_43f162
        mov edx, dword ptr [esp + 0x98]
        mov eax, dword ptr [esp + 0x98]
        shl edx, 8
        mov ecx, dword ptr [g_SpeedoPosition]
        add edx, eax
        lea edx, [edx + edx*8]
        lea edx, [eax + edx*2]
        mov eax, dword ptr [ecx]
        add eax, dword ptr [esp + 0x20]
        push eax
        push ebp
        mov eax, dword ptr [g_ActiveFontColor]
        mov ecx, dword ptr [g_raceHudAssetHandles + eax*4 + 68]
        mov eax, dword ptr [g_pGameRacerStates]
        push ecx
        nop
        mov ecx, dword ptr [eax + edx*4 + 0x3a8]
        mov edx, dword ptr [eax + edx*4 + 0x3a4]
        push ecx
        push edx
        call Race_FormatLapTime
        add esp, 8
        push eax
        jmp hud_43f184
    hud_43f162:
        mov eax, dword ptr [g_SpeedoPosition]
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [g_ActiveFontColor]
        mov eax, dword ptr [eax]
        add eax, ecx
        push eax
        push ebp
        mov eax, dword ptr [g_raceHudAssetHandles + edx*4 + 68]
        push eax
        push offset g_hudUnknownTime
    hud_43f184:
        call Font_DrawText
        mov ecx, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x24], ebx
        add esp, 0x10
        mov eax, dword ptr [g_raceHudCoordinateTable]
        mov eax, dword ptr [eax]
        push 0
        add eax, ecx
        lea ebx, [esp + 0x18]
        shl eax, 8
        push ebx
        mov ecx, dword ptr [g_raceHudAssetHandles + 4]
        mov dword ptr [esp + 0x20], eax
        push ecx
        call Gfx_DrawDispatch
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_hudNoCountdown]
        add esp, 0xc
        fnstsw ax
        test ah, 0x40
        je hud_43f260
        mov edx, dword ptr [esp + 0x98]
        mov eax, dword ptr [esp + 0x98]
        shl edx, 8
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov ebx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ebx + edx*4 + 0x374]
        lea ecx, [ebx + edx*4]
        mov edx, dword ptr [esp + 0x20]
        test eax, eax
        mov eax, dword ptr [g_SpeedoPosition]
        mov eax, dword ptr [eax + 4]
        jne hud_43f235
        add eax, edx
        mov ebx, dword ptr [g_ActiveFontColor]
        push eax
        mov edx, dword ptr [ecx + 0x3b0]
        push ebp
        mov eax, dword ptr [g_raceHudAssetHandles + ebx*4 + 68]
        push eax
        mov ecx, dword ptr [ecx + 0x3ac]
        push edx
        push ecx
        call Race_FormatLapTime
        add esp, 8
        push eax
        jmp hud_43f283
    hud_43f235:
        add eax, edx
        mov ebx, dword ptr [g_ActiveFontColor]
        push eax
        mov edx, dword ptr [ecx + 0x3c0]
        push ebp
        mov eax, dword ptr [g_raceHudAssetHandles + ebx*4 + 68]
        push eax
        mov ecx, dword ptr [ecx + 0x3bc]
        push edx
        push ecx
        call Race_FormatLapTime
        add esp, 8
        push eax
        jmp hud_43f283
    hud_43f260:
        mov eax, dword ptr [g_SpeedoPosition]
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [g_ActiveFontColor]
        mov eax, dword ptr [eax + 4]
        add eax, ecx
        push eax
        push ebp
        mov eax, dword ptr [g_raceHudAssetHandles + edx*4 + 68]
        push eax
        push offset g_hudUnknownTime
    hud_43f283:
        call Font_DrawText
        mov eax, dword ptr [esp + 0xa8]
        mov ecx, dword ptr [esp + 0xa8]
        shl eax, 8
        add esp, 0x10
        add eax, ecx
        lea edx, [eax + eax*8]
        lea eax, [ecx + edx*2]
        mov ecx, dword ptr [g_pGameRacerStates]
        lea ebx, [eax*4]
        add ecx, ebx
        mov eax, dword ptr [ecx + 0x374]
        cmp eax, 1
        jne hud_43f2ea
        mov eax, dword ptr [g_SpeedoPosition]
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [eax + 8]
        add eax, edx
        push eax
        push ebp
        mov eax, dword ptr [g_ActiveFontColor]
        mov edx, dword ptr [g_raceHudAssetHandles + eax*4 + 68]
        mov eax, dword ptr [ecx + 0x3b0]
        push edx
        mov ecx, dword ptr [ecx + 0x3ac]
        push eax
        jmp hud_43f316
    hud_43f2ea:
        jle hud_43f328
        mov eax, dword ptr [g_SpeedoPosition]
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [eax + 8]
        add eax, edx
        push eax
        push ebp
        mov eax, dword ptr [g_ActiveFontColor]
        mov edx, dword ptr [g_raceHudAssetHandles + eax*4 + 68]
        mov eax, dword ptr [ecx + 0x3c8]
        push edx
        mov ecx, dword ptr [ecx + 0x3c4]
        push eax
    hud_43f316:
        push ecx
        call Race_FormatLapTime
        add esp, 8
        push eax
        call Font_DrawText
        add esp, 0x10
    hud_43f328:
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, ebx
        mov eax, dword ptr [ecx + 0x374]
        cmp eax, 2
        jne hud_43f368
        mov eax, dword ptr [g_SpeedoPosition]
        mov edx, dword ptr [esp + 0x20]
        mov ebx, dword ptr [g_ActiveFontColor]
        mov eax, dword ptr [eax + 0xc]
        add eax, edx
        mov edx, dword ptr [ecx + 0x3b0]
        push eax
        mov ecx, dword ptr [ecx + 0x3ac]
        push ebp
        mov eax, dword ptr [g_raceHudAssetHandles + ebx*4 + 68]
        push eax
        push edx
        jmp hud_43f395
    hud_43f368:
        jle hud_43f3a7
        mov eax, dword ptr [g_SpeedoPosition]
        mov edx, dword ptr [esp + 0x20]
        mov ebx, dword ptr [g_ActiveFontColor]
        mov eax, dword ptr [eax + 0xc]
        add eax, edx
        mov edx, dword ptr [ecx + 0x3d0]
        push eax
        mov ecx, dword ptr [ecx + 0x3cc]
        push ebp
        mov eax, dword ptr [g_raceHudAssetHandles + ebx*4 + 68]
        push eax
        push edx
    hud_43f395:
        push ecx
        call Race_FormatLapTime
        add esp, 8
        push eax
        call Font_DrawText
        add esp, 0x10
        /* Live standings branch; mode3 displays current/total and retains original finished-rank behavior. */
    hud_43f3a7:
        mov eax, dword ptr [g_NumRacers]
        cmp eax, 1
        jg hud_43f3bf
        mov eax, dword ptr [g_raceOrderingModeFlag553068]
        cmp eax, 1
        jne hud_43f4e4
    hud_43f3bf:
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 3
        je hud_43f443
        mov eax, dword ptr [g_raceHudCoordinateTable]
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        mov edx, dword ptr [esp + 0x28]
        mov eax, dword ptr [eax + 4]
        add eax, edi
        push 0
        shl eax, 8
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [ecx + 8]
        add eax, edx
        lea ecx, [esp + 0x18]
        shl eax, 8
        push ecx
        mov edx, dword ptr [g_raceHudAssetHandles + 8]
        mov dword ptr [esp + 0x20], eax
        push edx
        call Gfx_DrawDispatch
        mov edx, dword ptr [esp + 0xa4]
        mov eax, dword ptr [esp + 0xa4]
        shl edx, 8
        add esp, 0xc
        add edx, eax
        mov ecx, dword ptr [g_pGameRacerStates]
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov ebp, dword ptr [ecx + edx*4 + 0x528]
        lea eax, [ecx + edx*4]
        test ebp, ebp
        jne hud_43f43b
        mov eax, dword ptr [eax + 0x39c]
        jmp hud_43f498
    hud_43f43b:
        mov eax, dword ptr [eax + 0x3a0]
        jmp hud_43f498
    hud_43f443:
        mov edx, dword ptr [esp + 0x98]
        mov eax, dword ptr [esp + 0x98]
        shl edx, 8
        mov ecx, dword ptr [g_pGameRacerStates]
        add edx, eax
        lea ebx, [edx + edx*8]
        lea edx, [eax + ebx*2]
        mov ebp, dword ptr [ecx + edx*4 + 0x528]
        lea eax, [ecx + edx*4]
        test ebp, ebp
        jne hud_43f492
        mov ecx, dword ptr [g_resetEliminationCount527F24]
        mov eax, dword ptr [eax + 0x39c]
        lea edx, [esp + 0x74]
        push ecx
        push eax
        push offset g_hudPositionTotalFormat
        push edx
        call sprintf
        add esp, 0x10
        jmp hud_43f4ab
    hud_43f492:
        mov eax, dword ptr [eax + 0x39c]
    hud_43f498:
        lea ecx, [esp + 0x74]
        push eax
        push offset g_hudPositionFormat
        push ecx
        call sprintf
        add esp, 0xc
    hud_43f4ab:
        mov eax, dword ptr [g_SpeedoPosition]
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [g_SpeedoPosition]
        mov eax, dword ptr [eax + 0x14]
        add eax, ecx
        mov ecx, dword ptr [g_ActiveFontColor]
        push eax
        mov eax, dword ptr [edx + 0x10]
        add eax, edi
        mov edx, dword ptr [g_raceHudAssetHandles + ecx*4 + 92]
        push eax
        push edx
        lea eax, [esp + 0x80]
        push eax
        call Font_DrawText
        add esp, 0x10
        /* Forward both caller words;40840 consumes only the first. */
    hud_43f4e4:
        mov eax, dword ptr [esp + 0x9c]
        mov ecx, dword ptr [esp + 0x98]
        push eax
        push ecx
        call sub_00440840
        mov eax, dword ptr [esp + 0xa0]
        mov ecx, dword ptr [esp + 0xa0]
        shl eax, 8
        add esp, 8
        add eax, ecx
        lea edx, [eax + eax*8]
        lea eax, [ecx + edx*2]
        mov ecx, dword ptr [g_pGameRacerStates]
        shl eax, 2
        add ecx, eax
        mov dword ptr [esp + 0x10], eax
        /* Power-level smoothing, sequential increase/decrease comparisons and original split DWORD clamps. */
        mov eax, dword ptr [ecx + 0x27c]
        shl eax, 2
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        fcomp qword ptr [ecx + 0x280]
        fnstsw ax
        test ah, 0x41
        jne hud_43f59a
        fld qword ptr [g_raceDeltaTime563D80]
        fmul qword ptr [g_hudHalf]
        fadd qword ptr [ecx + 0x280]
        fstp qword ptr [ecx + 0x280]
        mov ecx, dword ptr [esp + 0x10]
        add ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ecx + 0x27c]
        shl eax, 2
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        fcom qword ptr [ecx + 0x280]
        fstp qword ptr [esp + 0x34]
        fnstsw ax
        test ah, 1
        je hud_43f59a
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [ecx + 0x284], eax
        mov edx, dword ptr [esp + 0x34]
        mov dword ptr [ecx + 0x280], edx
    hud_43f59a:
        mov ecx, dword ptr [esp + 0x10]
        add ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ecx + 0x27c]
        shl eax, 2
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        fcomp qword ptr [ecx + 0x280]
        fnstsw ax
        test ah, 1
        je hud_43f61a
        fld qword ptr [g_raceDeltaTime563D80]
        fmul qword ptr [g_hudDecrease]
        fadd qword ptr [ecx + 0x280]
        fstp qword ptr [ecx + 0x280]
        mov ecx, dword ptr [esp + 0x10]
        add ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ecx + 0x27c]
        shl eax, 2
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        fcom qword ptr [ecx + 0x280]
        fstp qword ptr [esp + 0x34]
        fnstsw ax
        test ah, 0x41
        jne hud_43f61a
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [ecx + 0x284], eax
        mov edx, dword ptr [esp + 0x34]
        mov dword ptr [ecx + 0x280], edx
    hud_43f61a:
        mov eax, dword ptr [g_raceHudCoordinateTable]
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        mov edx, dword ptr [esp + 0x28]
        mov eax, dword ptr [eax + 0xc]
        add eax, esi
        push 0
        shl eax, 8
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [ecx + 0x10]
        add eax, edx
        lea ecx, [esp + 0x18]
        shl eax, 8
        push ecx
        mov edx, dword ptr [g_pGameRacerStates]
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [esp + 0x18]
        fld qword ptr [edx + eax + 0x280]
        call _ftol
        mov ecx, dword ptr [g_raceHudAssetHandles + eax*4 + 20]
        push ecx
        call Gfx_DrawDispatch
        add esp, 0xc
        /* Font-specific divisor overlays scratch/progress[0]; unsupported colors retain the previous words. */
        mov ecx, dword ptr [g_ActiveFontColor]
        test ecx, ecx
        jne hud_43f688
        mov dword ptr [esp + 0x34], 0xcccccccd
        mov dword ptr [esp + 0x38], 0x4010cccc
    hud_43f688:
        mov eax, dword ptr [g_ActiveFontColor]
        cmp eax, 1
        jne hud_43f6a2
        mov dword ptr [esp + 0x34], 0xcccccccd
        mov dword ptr [esp + 0x38], 0x4000cccc
    hud_43f6a2:
        mov eax, dword ptr [g_ActiveFontColor]
        cmp eax, 2
        jne hud_43f6bc
        mov dword ptr [esp + 0x34], 0
        mov dword ptr [esp + 0x38], 0x3ff00000
        /* Publish two48-byte power triangles. Every live pointer read and interleaved write remains ordered. */
    hud_43f6bc:
        mov eax, dword ptr [g_lisaRasterPacketStorage]
        mov ecx, dword ptr [g_lisaDrawCommands]
        mov dword ptr [ecx], eax
        mov eax, dword ptr [g_lisaRasterPacketStorage]
        add eax, 0x30
        mov ecx, dword ptr [g_lisaDrawCommands]
        xor edi, edi
        nop
        mov dword ptr [ecx + 4], eax
        mov ecx, dword ptr [g_lisaDrawCommands]
        mov dword ptr [ecx + 8], edi
        mov eax, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [eax], 0xf
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        mov eax, dword ptr [ecx + 0x44]
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        add eax, esi
        mov ebx, dword ptr [esp + 0x28]
        shl eax, 8
        mov dword ptr [ecx + 4], eax
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov edx, dword ptr [g_raceHudCoordinateTable]
        mov eax, dword ptr [edx + 0x48]
        add eax, ebx
        shl eax, 8
        mov dword ptr [ecx + 8], eax
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [ecx + 0xc], edi
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov edx, dword ptr [g_raceHudCoordinateTable]
        mov eax, dword ptr [edx + 0x44]
        add eax, esi
        shl eax, 8
        mov dword ptr [ecx + 0x10], eax
        mov eax, dword ptr [esp + 0x10]
        mov edx, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        fld qword ptr [edx + eax + 0x534]
        fdiv qword ptr [esp + 0x34]
        mov eax, dword ptr [ecx + 0x48]
        add eax, ebx
        mov dword ptr [esp + 0x24], eax
        fild dword ptr [esp + 0x24]
        fsubrp st(1), st(0)
        call _ftol
        shl eax, 8
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [ecx + 0x14], eax
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [ecx + 0x18], edi
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov eax, dword ptr [g_raceHudCoordinateTable]
        mov eax, dword ptr [eax + 0x4c]
        add eax, esi
        shl eax, 8
        mov dword ptr [ecx + 0x1c], eax
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov edx, dword ptr [g_raceHudCoordinateTable]
        mov eax, dword ptr [edx + 0x48]
        add eax, ebx
        shl eax, 8
        mov dword ptr [ecx + 0x20], eax
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov ebx, 0xd7
        mov dword ptr [ecx + 0x24], edi
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [ecx + 0x28], ebx
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [ecx + 0x2c], edi
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [ecx + 0x30], 0xf
        mov edx, dword ptr [g_raceHudCoordinateTable]
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov ebp, dword ptr [esp + 0x28]
        mov eax, dword ptr [edx + 0x4c]
        add eax, esi
        shl eax, 8
        mov dword ptr [ecx + 0x34], eax
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov edx, dword ptr [g_raceHudCoordinateTable]
        mov eax, dword ptr [edx + 0x48]
        add eax, ebp
        shl eax, 8
        mov dword ptr [ecx + 0x38], eax
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [ecx + 0x3c], edi
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov edx, dword ptr [g_raceHudCoordinateTable]
        mov eax, dword ptr [edx + 0x44]
        add eax, esi
        shl eax, 8
        mov dword ptr [ecx + 0x40], eax
        mov eax, dword ptr [esp + 0x10]
        mov edx, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        fld qword ptr [edx + eax + 0x534]
        fdiv qword ptr [esp + 0x34]
        mov eax, dword ptr [ecx + 0x48]
        add eax, ebp
        mov dword ptr [esp + 0x24], eax
        fild dword ptr [esp + 0x24]
        fsubrp st(1), st(0)
        call _ftol
        shl eax, 8
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [ecx + 0x44], eax
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [ecx + 0x48], edi
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov eax, dword ptr [g_raceHudCoordinateTable]
        mov eax, dword ptr [eax + 0x4c]
        add eax, esi
        shl eax, 8
        mov dword ptr [ecx + 0x4c], eax
        mov eax, dword ptr [esp + 0x10]
        mov edx, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        fld qword ptr [edx + eax + 0x534]
        fdiv qword ptr [esp + 0x34]
        mov eax, dword ptr [ecx + 0x48]
        add eax, ebp
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        fsubrp st(1), st(0)
        call _ftol
        shl eax, 8
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [ecx + 0x50], eax
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [ecx + 0x54], edi
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        push offset g_menuRasterContext
        nop
        mov dword ptr [ecx + 0x58], ebx
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [ecx + 0x5c], edi
        call Race_ExecuteRasterCommands
        add esp, 4
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        mov eax, dword ptr [ecx + 0x34]
        mov ebx, dword ptr [esp + 0x28]
        add eax, esi
        push edi
        shl eax, 8
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [ecx + 0x38]
        add eax, ebx
        lea ecx, [esp + 0x18]
        shl eax, 8
        push ecx
        mov edx, dword ptr [g_raceHudAssetHandles + 56]
        mov dword ptr [esp + 0x20], eax
        push edx
        call Gfx_DrawDispatch
        add esp, 0xc
        /* Warning animation uses raw C0 comparisons, including unordered, and pause/network conjunction. */
        mov edx, dword ptr [g_pGameRacerStates]
        add edx, dword ptr [esp + 0x10]
        mov ecx, dword ptr [edx + 0x53c]
        test ecx, ecx
        jne hud_43fa83
        fld qword ptr [edx + 0x534]
        fcomp qword ptr [g_hudLowPower]
        fnstsw ax
        test ah, 1
        jne hud_43f99f
        fld qword ptr [edx + 0x534]
        fcomp qword ptr [g_hudCountdown100]
        fnstsw ax
        test ah, 1
        je hud_43f99f
        mov eax, dword ptr [g_raceHudCoordinateTable]
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        mov edx, dword ptr [esp + 0x28]
        mov eax, dword ptr [eax + 0x3c]
        add eax, esi
        push edi
        shl eax, 8
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [ecx + 0x40]
        add eax, edx
        lea ecx, [esp + 0x18]
        shl eax, 8
        push ecx
        mov edx, dword ptr [g_raceHudAssetHandles + 60]
        mov dword ptr [esp + 0x20], eax
        push edx
        jmp hud_43fb28
    hud_43f99f:
        test ecx, ecx
        jne hud_43fa85
        fld qword ptr [edx + 0x534]
        fcomp qword ptr [g_hudCountdown100]
        fnstsw ax
        test ah, 1
        jne hud_43fa83
        mov eax, dword ptr [g_racePaused]
        test eax, eax
        je hud_43f9d1
        mov eax, dword ptr [g_raceNetworkState]
        cmp eax, 2
        je hud_43fa01
    hud_43f9d1:
        mov eax, dword ptr [edx + 0x540]
        mov ecx, dword ptr [esp + 0x10]
        inc eax
        mov dword ptr [edx + 0x540], eax
        mov edx, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [edx + ecx + 0x540]
        lea eax, [edx + ecx + 0x540]
        cmp ebx, 0xe
        jle hud_43fa01
        mov dword ptr [eax], 0
    hud_43fa01:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [eax + ecx + 0x540]
        mov eax, dword ptr [g_raceHudCoordinateTable]
        cmp edx, 7
        nop
        mov eax, dword ptr [eax + 0x3c]
        jge hud_43fa51
        add eax, esi
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        shl eax, 8
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x14], eax
        push 0
        mov eax, dword ptr [ecx + 0x40]
        lea ecx, [esp + 0x18]
        add eax, edx
        push ecx
        shl eax, 8
        mov edx, dword ptr [g_raceHudAssetHandles + 64]
        mov dword ptr [esp + 0x20], eax
        push edx
        jmp hud_43fb28
    hud_43fa51:
        add eax, esi
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        shl eax, 8
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x14], eax
        push 0
        mov eax, dword ptr [ecx + 0x40]
        lea ecx, [esp + 0x18]
        add eax, edx
        push ecx
        shl eax, 8
        mov edx, dword ptr [g_raceHudAssetHandles + 60]
        mov dword ptr [esp + 0x20], eax
        push edx
        jmp hud_43fb28
    hud_43fa83:
        test ecx, ecx
    hud_43fa85:
        jg hud_43fa9e
        fld qword ptr [edx + 0x534]
        fcomp qword ptr [g_hudLowPower]
        fnstsw ax
        test ah, 1
        je hud_43fb30
    hud_43fa9e:
        mov eax, dword ptr [g_racePaused]
        test eax, eax
        je hud_43fab1
        mov eax, dword ptr [g_raceNetworkState]
        cmp eax, 2
        je hud_43fae1
    hud_43fab1:
        mov eax, dword ptr [edx + 0x540]
        mov ecx, dword ptr [esp + 0x10]
        inc eax
        mov dword ptr [edx + 0x540], eax
        mov edx, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [edx + ecx + 0x540]
        lea eax, [edx + ecx + 0x540]
        cmp ebx, 1
        jle hud_43fae1
        mov dword ptr [eax], 0
    hud_43fae1:
        mov eax, dword ptr [g_raceHudCoordinateTable]
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        mov edx, dword ptr [esp + 0x28]
        mov eax, dword ptr [eax + 0x3c]
        add eax, esi
        push 0
        shl eax, 8
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [ecx + 0x40]
        add eax, edx
        lea ecx, [esp + 0x18]
        shl eax, 8
        push ecx
        mov edx, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [edx + ebx + 0x540]
        mov ecx, dword ptr [g_raceHudAssetHandles + eax*4 + 60]
        push ecx
    hud_43fb28:
        call Gfx_DrawDispatch
        add esp, 0xc
        /* Signed road direction and flash counter; negative direction uses the alternate12-byte record half. */
    hud_43fb30:
        mov ecx, dword ptr [esp + 0x10]
        add ecx, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [ecx + 0x528]
        test edx, edx
        jne hud_43fcef
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_hudNoCountdown]
        fnstsw ax
        test ah, 0x40
        je hud_43fcef
        mov esi, dword ptr [ecx + 0x364]
        test esi, esi
        jl hud_43fb77
        lea eax, [esi + esi*2]
        mov edx, dword ptr [g_pTrackRoadSequence]
        mov eax, dword ptr [edx + eax*8]
        jmp hud_43fb8b
    hud_43fb77:
        mov eax, esi
        cdq
        xor eax, edx
        sub eax, edx
        mov edx, dword ptr [g_pTrackRoadSequence]
        lea eax, [eax + eax*2]
        mov eax, dword ptr [edx + eax*8 + 0xc]
    hud_43fb8b:
        mov edx, dword ptr [ecx + 0x580]
        cmp edx, 0x19
        jle hud_43fc05
        mov edx, dword ptr [ecx + 0x368]
        cmp edx, esi
        jle hud_43fc05
        mov eax, dword ptr [esp + 0x2c]
        add eax, dword ptr [g_pGamePlayers]
        mov esi, dword ptr [eax + 0x2c]
        mov eax, dword ptr [eax + 0x34]
        sub eax, esi
        cdq
        sub eax, edx
        mov edx, dword ptr [g_raceHudAssetTable]
        sar eax, 1
        mov ecx, eax
        mov eax, dword ptr [edx + 0x228]
        cdq
        sub eax, edx
        sar eax, 1
        mov ebx, dword ptr [esp + 0x20]
        sub ecx, eax
        mov eax, dword ptr [g_raceHudCoordinateTable]
        add ecx, esi
        push 0
        shl ecx, 8
        mov dword ptr [esp + 0x18], ecx
        lea ecx, [esp + 0x18]
        mov eax, dword ptr [eax + 0x6c]
        push ecx
        add eax, ebx
        mov edx, dword ptr [g_raceHudAssetHandles + 192]
        shl eax, 8
        push edx
        mov dword ptr [esp + 0x24], eax
        call Gfx_DrawDispatch
        add esp, 0xc
        jmp hud_43fcef
    hud_43fc05:
        lea eax, [eax + eax*2]
        mov edx, dword ptr [g_TrackSegmentTable]
        mov ebx, dword ptr [edx + eax*4 + 8]
        lea esi, [eax*4]
        test ebx, ebx
        jle hud_43fce5
        inc dword ptr [ecx + 0x5f8]
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [edx + ecx + 0x5f8]
        mov eax, ecx
        cdq
        and edx, 3
        add eax, edx
        sar eax, 2
        cdq
        xor eax, edx
        sub eax, edx
        and eax, 1
        xor eax, edx
        sub eax, edx
        je hud_43fc5a
        cmp ecx, 0x18
        jl hud_43fcef
    hud_43fc5a:
        mov eax, dword ptr [esp + 0x2c]
        add eax, dword ptr [g_pGamePlayers]
        mov edi, dword ptr [eax + 0x2c]
        mov eax, dword ptr [eax + 0x34]
        sub eax, edi
        cdq
        sub eax, edx
        mov edx, dword ptr [g_raceHudAssetTable]
        sar eax, 1
        mov ecx, eax
        mov eax, dword ptr [edx + 0x228]
        cdq
        sub eax, edx
        sar eax, 1
        mov ebx, dword ptr [esp + 0x20]
        sub ecx, eax
        mov eax, dword ptr [g_raceHudCoordinateTable]
        add ecx, edi
        mov edx, dword ptr [g_TrackSegmentTable]
        shl ecx, 8
        mov dword ptr [esp + 0x14], ecx
        mov eax, dword ptr [eax + 0x6c]
        add eax, ebx
        shl eax, 8
        mov dword ptr [esp + 0x18], eax
        mov ecx, dword ptr [edx + esi + 8]
        cmp ecx, 0x10
        jle hud_43fcb8
        mov ecx, 0x10
    hud_43fcb8:
        lea eax, [esp + 0x14]
        push 0
        push eax
        mov eax, dword ptr [g_raceTrackStyle563CE8]
        /* Road-icon lookup begins one DWORD before its canonical initialized table. */
        shl eax, 2
        lea eax, [eax + eax*4]
        add eax, ecx
        mov ecx, dword ptr [g_hudRoadIcons - 4 + eax*4]
        mov edx, dword ptr [g_raceHudAssetHandles + ecx*4 + 132]
        push edx
        call Gfx_DrawDispatch
        add esp, 0xc
        jmp hud_43fcef
    hud_43fce5:
        mov dword ptr [ecx + 0x5f8], 0
        /* Last-place language warning; unsupported language reuses existing stack text. */
    hud_43fcef:
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 3
        jne hud_440149
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [g_resetEliminationCount527F24]
        add eax, dword ptr [esp + 0x10]
        cmp dword ptr [eax + 0x39c], edx
        jne hud_43fe07
        mov ecx, dword ptr [eax + 0x528]
        test ecx, ecx
        jne hud_43fe07
        mov eax, dword ptr [g_racePaused]
        test eax, eax
        je hud_43fd3d
        mov eax, dword ptr [g_raceNetworkState]
        cmp eax, 2
        je hud_43fe07
    hud_43fd3d:
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        test eax, eax
        jne hud_43fd4d
        push offset g_hudWarningEnglish
        jmp hud_43fda0
    hud_43fd4d:
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        cmp eax, 1
        jne hud_43fd5e
        push offset g_hudWarningGerman
        jmp hud_43fda0
    hud_43fd5e:
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        cmp eax, 2
        jne hud_43fd6f
        push offset g_hudWarningItalian
        jmp hud_43fda0
    hud_43fd6f:
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        cmp eax, 3
        jne hud_43fd80
        push offset g_hudWarningSpanish
        jmp hud_43fda0
    hud_43fd80:
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        cmp eax, 4
        jne hud_43fd91
        push offset g_hudWarningSwedish
        jmp hud_43fda0
    hud_43fd91:
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        cmp eax, 5
        jne hud_43fdad
        push offset g_hudWarningFrench
    hud_43fda0:
        lea eax, [esp + 0x78]
        push eax
        call sprintf
        add esp, 8
    hud_43fdad:
        mov eax, dword ptr [esp + 0x98]
        test eax, eax
        jne hud_43fdde
        mov eax, dword ptr [g_IsSplitScreen]
        test eax, eax
        jne hud_43fdc5
        push -1
        jmp hud_43fdf6
    hud_43fdc5:
        mov eax, dword ptr [esp + 0x98]
        test eax, eax
        jne hud_43fdde
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne hud_43fdde
        push 0
        jmp hud_43fdf6
    hud_43fdde:
        mov eax, dword ptr [esp + 0x98]
        cmp eax, 1
        jne hud_43fe07
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne hud_43fe07
        push 1
    hud_43fdf6:
        lea eax, [esp + 0x78]
        push 1
        push 0
        push eax
        call Race_AddNotification
        add esp, 0x10
        /* Elimination progress: eight scratch doubles remain unchecked and can overwrite text or the caller. */
    hud_43fe07:
        mov eax, dword ptr [g_gameResolutionMode]
        test eax, eax
        mov eax, dword ptr [esp + 0x2c]
        jne hud_43fe43
        add eax, dword ptr [g_pGamePlayers]
        mov ecx, dword ptr [eax + 0x2c]
        add ecx, 8
        push 0
        shl ecx, 8
        mov dword ptr [esp + 0x18], ecx
        lea ecx, [esp + 0x18]
        mov eax, dword ptr [eax + 0x30]
        push ecx
        add eax, 8
        mov edx, dword ptr [g_raceHudTallHandle]
        shl eax, 8
        mov dword ptr [esp + 0x20], eax
        jmp hud_43fe70
    hud_43fe43:
        add eax, dword ptr [g_pGamePlayers]
        mov ecx, dword ptr [eax + 0x2c]
        add ecx, 8
        push 0
        shl ecx, 8
        mov dword ptr [esp + 0x18], ecx
        lea ecx, [esp + 0x18]
        mov eax, dword ptr [eax + 0x30]
        push ecx
        add eax, 8
        mov edx, dword ptr [g_raceHudWideTallHandle]
        shl eax, 8
        mov dword ptr [esp + 0x20], eax
    hud_43fe70:
        push edx
        call Gfx_DrawDispatch
        add esp, 0xc
        mov eax, dword ptr [g_gameResolutionMode]
        mov ecx, dword ptr [g_NumRacers]
        cmp eax, 1
        sbb eax, eax
        and eax, 0xffffff4c
        add eax, 0x12c
        dec ecx
        mov dword ptr [esp + 0x30], eax
        js hud_43ffde
        lea eax, [ecx + ecx*8]
        lea edx, [ecx + eax*2]
        mov eax, ecx
        shl eax, 8
        lea esi, [esp + ecx*8 + 0x34]
        lea ebp, [edx*4]
        add eax, ecx
        lea edx, [eax + eax*8]
        lea ebx, [ecx + edx*2]
        lea edi, [ebx*4]
    hud_43fec3:
        fld qword ptr [g_raceOrderingElapsedTime5285D8]
        fcomp qword ptr [g_hudProgressDelay]
        fnstsw ax
        test ah, 1
        jne hud_43fef0
        fild dword ptr [g_TrackSplineCount]
        mov eax, dword ptr [g_pGameRacerStates]
        fild dword ptr [eax + edi + 0x364]
        fabs
        fdivrp st(1), st(0)
        fstp qword ptr [esi]
        jmp hud_43fefd
    hud_43fef0:
        mov dword ptr [esi], 0
        mov dword ptr [esi + 4], 0
    hud_43fefd:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + edi + 0x528]
        test ecx, ecx
        jne hud_43ffc6
        fild dword ptr [esp + 0x30]
        mov ebx, dword ptr [g_pGamePlayers]
        add ebx, dword ptr [esp + 0x2c]
        mov eax, dword ptr [ebx + 0x2c]
        add eax, 5
        shl eax, 8
        mov dword ptr [esp + 0x14], eax
        fmul qword ptr [esi]
        call _ftol
        mov edx, dword ptr [esp + 0x30]
        push 0
        mov dword ptr [esp + 0x28], eax
        mov eax, dword ptr [ebx + 0x30]
        sub eax, dword ptr [esp + 0x28]
        lea ecx, [esp + 0x18]
        add eax, edx
        push ecx
        add eax, 5
        mov edx, dword ptr [g_pGamePlayers]
        shl eax, 8
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [edx + ebp]
        mov ecx, dword ptr [g_raceHudAssetGridHandles + eax*4]
        push ecx
        call Gfx_DrawDispatch
        add esp, 0xc
        mov ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ecx + edi + 0x39c]
        cmp eax, 1
        jne hud_43ffc6
        mov eax, dword ptr [esp + 0x2c]
        mov edx, dword ptr [esp + 0x24]
        add eax, dword ptr [g_pGamePlayers]
        mov ebx, dword ptr [esp + 0x30]
        push 0
        mov ecx, dword ptr [eax + 0x2c]
        add ecx, 0x13
        shl ecx, 8
        mov dword ptr [esp + 0x18], ecx
        lea ecx, [esp + 0x18]
        mov eax, dword ptr [eax + 0x30]
        push ecx
        sub eax, edx
        mov edx, dword ptr [g_raceHudMarkerHandle]
        add eax, ebx
        push edx
        add eax, 8
        shl eax, 8
        mov dword ptr [esp + 0x24], eax
        call Gfx_DrawDispatch
        add esp, 0xc
    hud_43ffc6:
        sub ebp, 0x4c
        sub edi, 0x484c
        sub esi, 8
        lea eax, [esp + 0x34]
        cmp esi, eax
        jae hud_43fec3
        /* Finished racer overlays reuse the same unchecked progress slots. */
    hud_43ffde:
        mov eax, dword ptr [g_NumRacers]
        dec eax
        js hud_440095
        lea ebx, [esp + eax*8 + 0x34]
        mov ecx, eax
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea eax, [eax + edx*2]
        lea esi, [eax*4]
    hud_440002:
        mov edi, dword ptr [g_pGameRacerStates]
        add edi, esi
        mov ecx, dword ptr [edi + 0x528]
        cmp ecx, 1
        jne hud_440086
        fld qword ptr [edi + 0x60c]
        fcomp qword ptr [g_hudFinishedFrames]
        fnstsw ax
        test ah, 1
        je hud_440086
        mov eax, dword ptr [edi + 0x3a0]
        cmp eax, 1
        je hud_440086
        fild dword ptr [esp + 0x30]
        mov eax, dword ptr [esp + 0x2c]
        add eax, dword ptr [g_pGamePlayers]
        mov ecx, dword ptr [eax + 0x2c]
        shl ecx, 8
        mov dword ptr [esp + 0x14], ecx
        fmul qword ptr [ebx]
        mov ebp, dword ptr [eax + 0x30]
        call _ftol
        sub ebp, eax
        push 0
        mov eax, dword ptr [esp + 0x34]
        lea ecx, [esp + 0x18]
        add ebp, eax
        push ecx
        shl ebp, 8
        mov dword ptr [esp + 0x20], ebp
        fld qword ptr [edi + 0x60c]
        call _ftol
        mov eax, dword ptr [g_raceHudSmallGridHandles + eax*4]
        push eax
        call Gfx_DrawDispatch
        add esp, 0xc
    hud_440086:
        sub ebx, 8
        sub esi, 0x484c
        jns hud_440002
        /* Player1 gets the original extra live progress publication. */
    hud_440095:
        mov eax, dword ptr [esp + 0x98]
        cmp eax, 1
        jne hud_440149
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x4d74]
        test ecx, ecx
        jne hud_440149
        fld qword ptr [g_raceOrderingElapsedTime5285D8]
        fcomp qword ptr [g_hudProgressDelay]
        fnstsw ax
        test ah, 1
        jne hud_4400e6
        fild dword ptr [g_TrackSplineCount]
        mov eax, dword ptr [g_pGameRacerStates]
        fild dword ptr [eax + 0x4bb0]
        fabs
        fdivrp st(1), st(0)
        fstp qword ptr [esp + 0x3c]
        jmp hud_4400f0
    hud_4400e6:
        xor eax, eax
        mov dword ptr [esp + 0x3c], eax
        mov dword ptr [esp + 0x40], eax
    hud_4400f0:
        mov eax, dword ptr [esp + 0x2c]
        fild dword ptr [esp + 0x30]
        add eax, dword ptr [g_pGamePlayers]
        mov ecx, dword ptr [eax + 0x2c]
        add ecx, 5
        shl ecx, 8
        mov dword ptr [esp + 0x14], ecx
        fmul qword ptr [esp + 0x3c]
        mov esi, dword ptr [eax + 0x30]
        call _ftol
        sub esi, eax
        push 0
        mov eax, dword ptr [esp + 0x34]
        mov ecx, dword ptr [g_pGamePlayers]
        add esi, eax
        lea eax, [esp + 0x18]
        add esi, 5
        push eax
        shl esi, 8
        mov dword ptr [esp + 0x20], esi
        mov edx, dword ptr [ecx + 0x4c]
        mov eax, dword ptr [g_raceHudAssetGridHandles + edx*4]
        push eax
        call Gfx_DrawDispatch
        add esp, 0xc
        /* Countdown panels and once-per-phase spatial sounds retain FTOL then binary32 integer conversion. */
    hud_440149:
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_hudCountdown50]
        fnstsw ax
        test ah, 1
        jne hud_4401c9
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_hudCountdown100]
        fnstsw ax
        test ah, 1
        je hud_4401c9
        mov eax, dword ptr [esp + 0x2c]
        add eax, dword ptr [g_pGamePlayers]
        mov esi, dword ptr [eax + 0x2c]
        mov eax, dword ptr [eax + 0x34]
        sub eax, esi
        cdq
        sub eax, edx
        mov edx, dword ptr [g_raceHudCoordinateTable]
        sar eax, 1
        mov ecx, eax
        mov eax, dword ptr [edx + 0x60]
        cdq
        sub eax, edx
        mov edx, dword ptr [g_raceHudCoordinateTable]
        sar eax, 1
        mov ebx, dword ptr [esp + 0x20]
        sub ecx, eax
        add ecx, esi
        push 0
        shl ecx, 8
        mov dword ptr [esp + 0x18], ecx
        lea ecx, [esp + 0x18]
        mov eax, dword ptr [edx + 0x64]
        push ecx
        add eax, ebx
        mov edx, dword ptr [g_raceHudAssetHandles + 116]
        shl eax, 8
        mov dword ptr [esp + 0x20], eax
        jmp hud_440490
    hud_4401c9:
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_hudCountdown100]
        fnstsw ax
        test ah, 1
        jne hud_4402b7
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_hudCountdown150]
        fnstsw ax
        test ah, 1
        je hud_4402b7
        mov eax, dword ptr [g_resetBeep563C38]
        test eax, eax
        jne hud_44025d
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, dword ptr [esp + 0x10]
        fld qword ptr [esi + 0x50]
        call _ftol
        mov dword ptr [esp + 0x34], eax
        sub esp, 4
        fld qword ptr [esi + 0x48]
        fild dword ptr [esp + 0x38]
        fstp dword ptr [esp]
        call _ftol
        mov dword ptr [esp + 0x38], eax
        sub esp, 4
        fild dword ptr [esp + 0x3c]
        push 0
        push 0x55f0
        push 0x10000
        push 0
        push 0
        push 4
        fstp dword ptr [esp + 0x18]
        push 0
        call Race_PlaySpatialSound
        mov dword ptr [g_resetBeep563C38], 1
        add esp, 0x24
    hud_44025d:
        mov eax, dword ptr [esp + 0x2c]
        add eax, dword ptr [g_pGamePlayers]
        mov esi, dword ptr [eax + 0x2c]
        mov eax, dword ptr [eax + 0x34]
        sub eax, esi
        cdq
        sub eax, edx
        mov edx, dword ptr [g_raceHudCoordinateTable]
        sar eax, 1
        mov ecx, eax
        mov eax, dword ptr [edx + 0x60]
        cdq
        sub eax, edx
        mov edx, dword ptr [g_raceHudCoordinateTable]
        sar eax, 1
        mov ebx, dword ptr [esp + 0x20]
        sub ecx, eax
        add ecx, esi
        push 0
        shl ecx, 8
        mov dword ptr [esp + 0x18], ecx
        lea ecx, [esp + 0x18]
        mov eax, dword ptr [edx + 0x64]
        push ecx
        add eax, ebx
        mov edx, dword ptr [g_raceHudAssetHandles + 120]
        shl eax, 8
        mov dword ptr [esp + 0x20], eax
        jmp hud_440490
    hud_4402b7:
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_hudCountdown150]
        fnstsw ax
        test ah, 1
        jne hud_4403a6
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_hudCountdown200]
        fnstsw ax
        test ah, 1
        je hud_4403a6
        mov eax, dword ptr [g_resetBeep563C38]
        cmp eax, 1
        jne hud_44034c
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, dword ptr [esp + 0x10]
        fld qword ptr [esi + 0x50]
        call _ftol
        mov dword ptr [esp + 0x34], eax
        sub esp, 4
        fld qword ptr [esi + 0x48]
        fild dword ptr [esp + 0x38]
        fstp dword ptr [esp]
        call _ftol
        mov dword ptr [esp + 0x38], eax
        sub esp, 4
        fild dword ptr [esp + 0x3c]
        push 0
        push 0x55f0
        push 0x10000
        push 0
        push 0
        push 4
        fstp dword ptr [esp + 0x18]
        push 0
        call Race_PlaySpatialSound
        mov dword ptr [g_resetBeep563C38], 2
        add esp, 0x24
    hud_44034c:
        mov eax, dword ptr [esp + 0x2c]
        add eax, dword ptr [g_pGamePlayers]
        mov esi, dword ptr [eax + 0x2c]
        mov eax, dword ptr [eax + 0x34]
        sub eax, esi
        cdq
        sub eax, edx
        mov edx, dword ptr [g_raceHudCoordinateTable]
        sar eax, 1
        mov ecx, eax
        mov eax, dword ptr [edx + 0x60]
        cdq
        sub eax, edx
        mov edx, dword ptr [g_raceHudCoordinateTable]
        sar eax, 1
        mov ebx, dword ptr [esp + 0x20]
        sub ecx, eax
        add ecx, esi
        push 0
        shl ecx, 8
        mov dword ptr [esp + 0x18], ecx
        lea ecx, [esp + 0x18]
        mov eax, dword ptr [edx + 0x64]
        push ecx
        add eax, ebx
        mov edx, dword ptr [g_raceHudAssetHandles + 124]
        shl eax, 8
        mov dword ptr [esp + 0x20], eax
        jmp hud_440490
    hud_4403a6:
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_hudNoCountdown]
        fnstsw ax
        test ah, 0x40
        je hud_440499
        fld qword ptr [g_raceOrderingElapsedTime5285D8]
        fcomp qword ptr [g_hudProgressDelay]
        fnstsw ax
        test ah, 1
        je hud_440499
        mov eax, dword ptr [g_resetBeep563C38]
        cmp eax, 2
        jne hud_44043b
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, dword ptr [esp + 0x10]
        fld qword ptr [esi + 0x50]
        call _ftol
        mov dword ptr [esp + 0x34], eax
        sub esp, 4
        fld qword ptr [esi + 0x48]
        fild dword ptr [esp + 0x38]
        fstp dword ptr [esp]
        call _ftol
        mov dword ptr [esp + 0x38], eax
        sub esp, 4
        fild dword ptr [esp + 0x3c]
        push 0
        push 0x55f0
        push 0x10000
        push 0
        push 1
        push 4
        fstp dword ptr [esp + 0x18]
        push 0
        call Race_PlaySpatialSound
        mov dword ptr [g_resetBeep563C38], 3
        add esp, 0x24
    hud_44043b:
        mov eax, dword ptr [esp + 0x2c]
        add eax, dword ptr [g_pGamePlayers]
        mov esi, dword ptr [eax + 0x2c]
        mov eax, dword ptr [eax + 0x34]
        sub eax, esi
        cdq
        sub eax, edx
        mov edx, dword ptr [g_raceHudCoordinateTable]
        sar eax, 1
        mov ecx, eax
        mov eax, dword ptr [edx + 0x60]
        cdq
        sub eax, edx
        mov edx, dword ptr [g_raceHudCoordinateTable]
        sar eax, 1
        mov ebx, dword ptr [esp + 0x20]
        sub ecx, eax
        add ecx, esi
        push 0
        shl ecx, 8
        mov dword ptr [esp + 0x18], ecx
        lea ecx, [esp + 0x18]
        mov eax, dword ptr [edx + 0x64]
        push ecx
        add eax, ebx
        mov edx, dword ptr [g_raceHudAssetHandles + 128]
        shl eax, 8
        mov dword ptr [esp + 0x20], eax
    hud_440490:
        push edx
        call Gfx_DrawDispatch
        add esp, 0xc
        /* Finish gating preserves unordered timer behavior and raw signed timer/rank tests. */
    hud_440499:
        fldz
        fcomp qword ptr [g_RaceTimer]
        fnstsw ax
        test ah, 0x41
        je hud_4407ac
        mov ecx, dword ptr [esp + 0x98]
        mov eax, dword ptr [g_resetShake527F40 + ecx*4]
        cmp eax, 0x78
        jge hud_4407ac
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 2
        jne hud_4404db
        mov eax, dword ptr [g_NumRacers]
        cmp eax, 1
        jle hud_4407ac
    hud_4404db:
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 3
        je hud_440508
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [eax + ecx + 0x3a0]
        cmp edx, 4
        jl hud_440521
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 3
        jne hud_4407ac
    hud_440508:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [eax + ecx + 0x3a0]
        cmp edx, 2
        jge hud_4407ac
    hud_440521:
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, dword ptr [esp + 0x10]
        mov edx, dword ptr [esi + 0x528]
        cmp edx, 1
        jne hud_4407ac
        mov eax, dword ptr [esi + 0x5d4]
        test eax, eax
        jle hud_440680
        mov eax, dword ptr [esi + 0x3a0]
        lea ecx, [esi + 0x3a0]
        cmp eax, 4
        jge hud_440680
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 2
        jne hud_440575
        mov eax, dword ptr [g_NumRacers]
        cmp eax, 1
        jle hud_440680
        /* Finish panel transform is shared with all six later RNG particles; no new per-player copy. */
    hud_440575:
        mov eax, dword ptr [esp + 0x2c]
        add eax, dword ptr [g_pGamePlayers]
        mov edi, dword ptr [eax + 0x2c]
        mov eax, dword ptr [eax + 0x34]
        sub eax, edi
        cdq
        sub eax, edx
        mov ebx, dword ptr [esp + 0x20]
        sar eax, 1
        add eax, edi
        shl eax, 8
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esp + 0x28]
        sub eax, ebx
        cdq
        sub eax, edx
        sar eax, 1
        shl eax, 8
        mov dword ptr [esp + 0x18], eax
        mov edx, dword ptr [esi + 0x5d4]
        mov dword ptr [g_hudFinishTransform + 4], 0
        mov dword ptr [esp + 0x34], edx
        fild dword ptr [esp + 0x34]
        fmul qword ptr [g_hudJitterPlus]
        fstp dword ptr [g_hudFinishTransform]
        mov edx, dword ptr [esi + 0x5d4]
        cmp edx, 0x19
        jge hud_4405e1
        push offset g_hudFinishTransform
        jmp hud_4405e3
    hud_4405e1:
        push 0
    hud_4405e3:
        lea eax, [esp + 0x18]
        mov ecx, dword ptr [ecx]
        push eax
        mov edx, dword ptr [g_raceHudPanelHandle + ecx*4]
        push edx
        call Gfx_DrawDispatch
        mov ecx, dword ptr [esp + 0xa4]
        add esp, 0xc
        lea eax, [ecx + ecx*4]
        mov edx, dword ptr [g_resetHudTimers6192A0 + eax*8]
        cmp edx, 0x64
        jl hud_440680
        mov eax, dword ptr [g_resetFinish5531C0 + ecx*4]
        test eax, eax
        jne hud_440680
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, dword ptr [esp + 0x10]
        fld qword ptr [esi + 0x50]
        call _ftol
        mov dword ptr [esp + 0x34], eax
        sub esp, 4
        fld qword ptr [esi + 0x48]
        fild dword ptr [esp + 0x38]
        fstp dword ptr [esp]
        call _ftol
        mov dword ptr [esp + 0x38], eax
        sub esp, 4
        fild dword ptr [esp + 0x3c]
        push 0
        push 0x55f0
        push 0x10000
        push 0
        push 5
        push 4
        fstp dword ptr [esp + 0x18]
        push 0
        call Race_PlaySpatialSound
        mov ecx, dword ptr [esp + 0xbc]
        add esp, 0x24
        mov dword ptr [g_resetFinish5531C0 + ecx*4], 1
        /* Six timer slots at a40-byte player stride; retained point writes have no added draw call. */
    hud_440680:
        mov ecx, dword ptr [esp + 0x98]
        mov edi, 6
        lea eax, [ecx + ecx*4]
        lea esi, [eax*8]
    hud_440696:
        mov eax, dword ptr [g_resetHudTimers6192A0 + esi]
        cmp eax, 0xc
        jle hud_440769
        mov ecx, dword ptr [esp + 0x98]
        mov eax, dword ptr [g_resetShake527F40 + ecx*4]
        cmp eax, 0x28
        jge hud_440769
        mov ebp, dword ptr [g_pGamePlayers]
        add ebp, dword ptr [esp + 0x2c]
        mov ebx, dword ptr [ebp + 0x2c]
        call Random_GetUnitFloat
        fmul qword ptr [g_hudJitterRange]
        mov eax, dword ptr [ebp + 0x34]
        sub eax, ebx
        fsub qword ptr [g_hudJitterCenter]
        cdq
        fmul dword ptr [g_hudFinishTransform]
        sub eax, edx
        sar eax, 1
        add eax, ebx
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [g_hudFinishX + esi], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_hudJitterRange]
        mov eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [esp + 0x20]
        sub eax, ecx
        fsub qword ptr [g_hudJitterCenter]
        cdq
        fmul dword ptr [g_hudFinishTransform]
        sub eax, edx
        sar eax, 1
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        faddp st(1), st(0)
        call _ftol
        mov ecx, dword ptr [g_resetHudTimers6192A0 + esi]
        mov dword ptr [g_hudFinishY + esi], eax
        cmp ecx, 0x64
        jl hud_44075f
        call Random_GetUnitFloat
        fmul qword ptr [g_hudFinishFrameRange]
        call _ftol
        mov dword ptr [g_resetHudTimers6192A0 + esi], eax
        jmp hud_440769
    hud_44075f:
        mov dword ptr [g_resetHudTimers6192A0 + esi], 0
    hud_440769:
        mov eax, dword ptr [g_resetHudTimers6192A0 + esi]
        cmp eax, 0xd
        jge hud_4407a2
        mov dword ptr [g_hudFinishTransform], 0x3f000000
        mov dword ptr [g_hudFinishTransform + 4], 0
        mov eax, dword ptr [g_hudFinishX + esi]
        shl eax, 8
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [g_hudFinishY + esi]
        shl eax, 8
        mov dword ptr [esp + 0x18], eax
    hud_4407a2:
        add esi, 4
        dec edi
        jne hud_440696
        /* Notifications run on every nonfaulting exit. */
    hud_4407ac:
        call Race_DrawNotifications
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x84
        ret
    }
}
