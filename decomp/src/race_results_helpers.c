/* Complete Windows results prompt and speedometer children; filename unknown. */
#include "race_results_helpers.h"
#include "race.h"
#include "menu.h"
#include "renderer.h"
#include "random.h"
#include "crt_float_to_integer.h"
#include <stdio.h>
extern volatile int32_t g_variable553280;
extern volatile int32_t g_variable5285C8;
extern volatile int32_t g_racePaused;
#pragma data_seg(".RTEXT$F")
char g_resultsTitle[6][30]={
    "TRACK RESULTS",
    "STRECKENERGEBNISSE",
    "RISULTATI",
    "RESULTADO",
    "BANRESULTAT",
    "RESULTATS DU CIRCUIT"
};
#pragma data_seg()
#pragma data_seg(".RTEXT$I")
char g_resultsPlayAgain[6][45]={
    "PLAY TRACK AGAIN? (Y/N)",
    "NOCHMAL FAHREN? (J/N)",
    "VUOI RIGIOCARE SULLA STESSA PISTA? (S/N)",
    "iCOMPETIR OTRA VEZ? (S/N)",
    "SPELA BANAN IGEN? (J/N)",
    "RECOMMENCER LE CIRCUIT? (O/N)"
};
#pragma data_seg()
#pragma data_seg(".RTEXT$J")
char g_resultsWaitingHost[6][30]={
    "WAITING FOR HOST",
    "WARTE AUF HOST",
    "IN ATTESA DI UN HOST",
    "ESPERANDO AL ANFITRION",
    "VbNTAR Pa SERVER",
    "ECHEC DE CONNEXION"
};
#pragma data_seg()
#pragma data_seg(".RTEXT$K")
char g_resultsContinue[6][50]={
    "PRESS RETURN TO CONTINUE",
    "ENTER DRhCKEN",
    "PREMI INVIO PER CONTINUARE",
    "PULSA INTRO PARA CONTINUAR",
    "TRYCK RETURN FcR ATT FORTSbTTA",
    "APPUYEZ SUR ENTREE POUR CONTINUER"
};
#pragma data_seg()
const double g_speedJitterChance=0.5;
const double g_speedJitterPlus=0.04;
const double g_speedJitterMinus=-0.04;
const double g_speedTargetScale=2.7;
const double g_speedSmoothing=0.25;
const double g_speedMaximumAngle=270.0;
const double g_speedFirstAngle=180.0;
const double g_speedRadians=0.017453292519943334;
const double g_speedSecondAngle=90.0;
const double g_speedDisplayScale=3.6;
char g_speedDisplayFormat[]="%.3d";

/* @original sub_0043C3C0 (IGN_WIN.EXE @ 0x0043C3C0, original source unknown)
 * Native frame/access and private x87 exception; see windows_race_results_helpers.md. */
__declspec(naked)
void sub_0043C3C0(void)
{
    ResultsPromptFrame frame; /* Original44-byte consumed stack frame. */
    __asm {
        /* Native44-byte frame; eight otherwise-unused rank words can overwrite the caller on overflow. */
        sub esp, 0x2c
        xor edx, edx
        cmp dword ptr [g_variable553280], edx
        push ebx
        push esi
        push edi
        push ebp
        jle measure_title
        xor esi, esi
    rank_outer:
        xor ecx, ecx
        mov eax, dword ptr [g_NumRacers]
        cmp ecx, eax
        jge rank_next
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, 0x3a0
    rank_scan:
        mov edi, dword ptr [eax]
        sub edi, edx
        cmp edi, 1
        je rank_result
        add eax, 0x484c
        inc ecx
        cmp ecx, dword ptr [g_NumRacers]
        jl rank_scan
    rank_result:
        mov eax, dword ptr [g_NumRacers]
        cmp ecx, eax
        jge rank_next
        mov dword ptr [esp + edx*4 + 0x1c], ecx
    rank_next:
        inc edx
        mov eax, dword ptr [g_variable553280]
        cmp eax, edx
        jg rank_outer
        /* Title width call is retained even though its result is unused. */
    measure_title:
        mov eax, dword ptr [g_SystemFonts + 4]
        push eax
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsTitle
        push eax
        call Font_GetTextWidth
        add esp, 8
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 8
        push 0x1e0
        push 0x140
        push 0x140
        push ecx
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov ecx, dword ptr [g_pGameColorLookup]
        mov eax, dword ptr [g_raceNetworkState]
        mov dword ptr [g_spriteRenderLookup], ecx
        cmp eax, 4
        jne local_prompt
        /* Waiting prompt: font IDs, language and surface pointers are live, not cached across calls. */
        mov eax, dword ptr [g_SystemFonts + 24]
        mov edi, 1
        lea ecx, [eax + eax*4]
        push 0x19c
        push 0xa0
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_SystemFonts + 24]
        shl eax, 6
        push ecx
        mov dword ptr [g_fonts + eax + 4], edi
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsWaitingHost
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 24]
        xor esi, esi
        nop
        push 8
        lea edx, [ecx + ecx*4]
        push 0xf0
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        lea eax, [edx + edx*4]
        push 0x280
        shl eax, 6
        push 0x280
        push ecx
        nop
        mov dword ptr [g_fonts + eax + 4], esi
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov eax, dword ptr [g_SystemFonts + 28]
        lea ecx, [eax + eax*4]
        push 0xd3
        push 0x140
        nop
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_SystemFonts + 28]
        shl eax, 6
        push ecx
        mov dword ptr [g_fonts + eax + 4], edi
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsWaitingHost
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 28]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], esi
        jmp restore_prompt_size
        /* Local play-again/continue branches retain original partial flag publications. */
    local_prompt:
        xor edi, edi
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, edi
        mov eax, dword ptr [g_SystemFonts + 24]
        je continue_prompt
        lea ecx, [eax + eax*4]
        mov esi, 1
        push 0x19c
        push 0xa0
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_SystemFonts + 24]
        shl eax, 6
        push ecx
        mov dword ptr [g_fonts + eax + 4], esi
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        lea edx, [eax + eax*4]
        lea eax, [edx + edx*8]
        add eax, offset g_resultsPlayAgain
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 24]
        lea edx, [ecx + ecx*4]
        push 8
        push 0xf0
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        lea eax, [edx + edx*4]
        push 0x280
        shl eax, 6
        push 0x280
        push ecx
        nop
        mov dword ptr [g_fonts + eax + 4], edi
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov ecx, dword ptr [g_SystemFonts + 28]
        lea edx, [ecx + ecx*4]
        push 0xd3
        lea eax, [edx + edx*4]
        mov edx, dword ptr [g_gameSavedSettings + 0x593]
        shl eax, 6
        push 0x140
        push ecx
        mov dword ptr [g_fonts + eax + 4], esi
        lea eax, [edx + edx*4]
        lea eax, [eax + eax*8]
        add eax, offset g_resultsPlayAgain
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 28]
        lea edx, [ecx + ecx*4]
        push 8
        push 0x1e0
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        lea eax, [edx + edx*4]
        push 0x140
        shl eax, 6
        push 0x140
        push ecx
        nop
        mov dword ptr [g_fonts + eax + 4], edi
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov dword ptr [g_variable5285C8], esi
        jmp begin_result_rows
    continue_prompt:
        push eax
        mov ecx, dword ptr [g_gameSavedSettings + 0x593]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        lea ecx, [g_resultsContinue + eax*2]
        push ecx
        call Font_GetTextWidth
        add esp, 8
        mov ecx, dword ptr [g_SystemFonts + 24]
        mov esi, 1
        nop
        push 0x19c
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        push 0xa0
        push ecx
        mov dword ptr [g_fonts + eax + 4], esi
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        lea edx, [eax + eax*4]
        lea ecx, [edx + edx*4]
        lea eax, [g_resultsContinue + ecx*2]
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 24]
        xor edi, edi
        nop
        push 8
        lea edx, [ecx + ecx*4]
        push 0xf0
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        lea eax, [edx + edx*4]
        push 0x280
        shl eax, 6
        push 0x280
        push ecx
        nop
        mov dword ptr [g_fonts + eax + 4], edi
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov eax, dword ptr [g_SystemFonts + 28]
        lea ecx, [eax + eax*4]
        push 0xd3
        push 0x140
        mov edx, dword ptr [g_gameSavedSettings + 0x593]
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_SystemFonts + 28]
        shl eax, 6
        push ecx
        mov dword ptr [g_fonts + eax + 4], esi
        lea eax, [edx + edx*4]
        lea ecx, [eax + eax*4]
        lea edx, [g_resultsContinue + ecx*2]
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 28]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], edi
    restore_prompt_size:
        push 8
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x1e0
        push 0x140
        push 0x140
        push ecx
        call Gfx_ConfigureDispatch
        add esp, 0x14
        /* Result handles intentionally traverse the original adjacent HUD arrays without a new bound. */
    begin_result_rows:
        xor ebp, ebp
        mov eax, dword ptr [g_NumRacers]
        cmp eax, ebp
        jle restore_game_surface
        mov ebx, 0x28
        mov edi, offset g_raceHudResultHandles
        mov esi, 0x3000
    result_row:
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 3
        je mode_three_row
        lea eax, [esp + 0x10]
        push 0
        push eax
        mov ecx, dword ptr [edi]
        mov dword ptr [esp + 0x1c], esi
        push ecx
        mov dword ptr [esp + 0x1c], 0x3400
        call Gfx_DrawDispatch
        add esp, 0xc
        push 0
        push ebx
        push 0x28
        push 0
        push 0x4f
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        push 0
        push ebx
        push 0x5f
        push 0
        push 0x92
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        mov ecx, dword ptr [g_raceOrderingModeFlag553068]
        cmp ecx, 1
        jne next_result_row
        lea eax, [esi + 0x3c00]
        push 0
        lea ecx, [esp + 0x14]
        mov edx, dword ptr [edi + 4]
        mov dword ptr [esp + 0x18], eax
        push ecx
        mov dword ptr [esp + 0x18], 0x3400
        push edx
        call Gfx_DrawDispatch
        add esp, 0xc
        lea ecx, [ebx + 0x3c]
        push 0
        push ecx
        push 0x28
        push 0
        push 0x4f
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        push 0
        lea ecx, [ebx + 0x3c]
        push ecx
        push 0x5f
        push 0
        push 0x92
        jmp last_background
    mode_three_row:
        lea eax, [esp + 0x10]
        push 0
        push eax
        mov ecx, dword ptr [edi]
        mov dword ptr [esp + 0x1c], esi
        push ecx
        mov dword ptr [esp + 0x1c], 0x7000
        call Gfx_DrawDispatch
        add esp, 0xc
        push 0
        push ebx
        push 0x28
        push 0
        push 0x8b
    last_background:
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
    next_result_row:
        add ebx, 0x3c
        add edi, 4
        add esi, 0x3c00
        inc ebp
        cmp dword ptr [g_NumRacers], ebp
        jg result_row
        /* Restore game dimensions and shade pointer only at the native terminal stage. */
    restore_game_surface:
        push 8
        mov eax, dword ptr [g_gameHeight563C10]
        push eax
        mov ecx, dword ptr [g_gameWidth553000]
        push ecx
        push ecx
        push offset g_gameSurfaceBuffer563DB0
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        mov dword ptr [g_spriteRenderLookup], ecx
        nop
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x2c
        ret
    }
}

/* @original sub_00440840 (IGN_WIN.EXE @ 0x00440840, original source unknown)
 * Native frame/access and private x87 exception; see windows_race_results_helpers.md. */
__declspec(naked)
void sub_00440840(int32_t player_index)
{
    ResultsSpeedFrame frame; /* Original44-byte consumed stack frame. */
    __asm {
        /* Read config low DWORD before high DWORD: guarded C candidate read high first. */
        sub esp, 0x2c
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x38]
        push edi
        push ebp
        lea eax, [esi + esi*4]
        lea ecx, [eax + eax*4]
        mov eax, dword ptr [g_pVehicleConfigs]
        mov edx, dword ptr [eax + ecx*8 + 0x38]
        lea edi, [ecx*8]
        mov ecx, dword ptr [eax + ecx*8 + 0x3c]
        and ecx, 0x7fffffff
        or ecx, edx
        je fixed_origin
        mov eax, dword ptr [g_racePaused]
        cmp eax, 1
        je fixed_origin
        call Random_GetUnitFloat
        fcomp qword ptr [g_speedJitterChance]
        fnstsw ax
        test ah, 1
        mov eax, dword ptr [g_pVehicleConfigs]
        fld qword ptr [eax + edi + 0x38]
        jne negative_jitter
        fmul qword ptr [g_speedJitterPlus]
        lea ecx, [esi + esi*8]
        mov ebx, dword ptr [g_pGamePlayers]
        lea edx, [esi + ecx*2]
        lea edi, [edx*4]
        add ebx, edi
        fild dword ptr [ebx + 0x34]
        fadd st(0), st(1)
        call _ftol
        fild dword ptr [ebx + 0x38]
        faddp st(1), st(0)
        mov dword ptr [esp + 0x14], eax
        call _ftol
        mov ebx, eax
        jmp speed_background
    negative_jitter:
        fmul qword ptr [g_speedJitterMinus]
        lea ecx, [esi + esi*8]
        mov ebx, dword ptr [g_pGamePlayers]
        lea edx, [esi + ecx*2]
        lea edi, [edx*4]
        add ebx, edi
        fild dword ptr [ebx + 0x34]
        fadd st(0), st(1)
        call _ftol
        fild dword ptr [ebx + 0x38]
        faddp st(1), st(0)
        mov dword ptr [esp + 0x14], eax
        call _ftol
        mov ebx, eax
        jmp speed_background
    fixed_origin:
        lea eax, [esi + esi*8]
        lea ecx, [esi + eax*2]
        lea edi, [ecx*4]
        mov ecx, dword ptr [g_pGamePlayers]
        add ecx, edi
        mov edx, dword ptr [ecx + 0x34]
        mov ebx, dword ptr [ecx + 0x38]
        mov dword ptr [esp + 0x14], edx
        /* Both jitter sums share one retained extended drift operand across private conversions. */
    speed_background:
        mov eax, dword ptr [g_raceHudCoordinateTable]
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [g_raceHudCoordinateTable]
        mov eax, dword ptr [eax + 0x14]
        add eax, ecx
        push 0
        shl eax, 8
        lea ecx, [esp + 0x1c]
        mov dword ptr [esp + 0x1c], eax
        push ecx
        mov eax, dword ptr [edx + 0x18]
        mov edx, dword ptr [g_raceHudAssetHandles + 12]
        add eax, ebx
        push edx
        shl eax, 8
        mov dword ptr [esp + 0x28], eax
        call Gfx_DrawDispatch
        add esp, 0xc
        mov eax, esi
        shl eax, 8
        add eax, esi
        lea ecx, [eax + eax*8]
        mov eax, dword ptr [g_pGameRacerStates]
        lea edx, [esi + ecx*2]
        lea ecx, [edx*4]
        add eax, ecx
        fld qword ptr [eax + 0x288]
        fmul qword ptr [g_speedTargetScale]
        fsub qword ptr [eax + 0x290]
        fmul qword ptr [g_speedSmoothing]
        fadd qword ptr [eax + 0x290]
        fstp qword ptr [eax + 0x290]
        mov ebp, dword ptr [g_pGameRacerStates]
        fld qword ptr [ebp + ecx + 0x290]
        fcomp qword ptr [g_speedMaximumAngle]
        lea edx, [ebp + ecx + 0x290]
        fnstsw ax
        test ah, 0x41
        jne dial_triangle
        mov dword ptr [edx], 0
        mov dword ptr [edx + 4], 0x4070e000
        /* Retain extended radii, center sums and trig operands across all six conversions. */
    dial_triangle:
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ecx + 0x290]
        fadd qword ptr [g_speedFirstAngle]
        lea ebp, [eax + ecx + 0x290]
        mov edx, dword ptr [esp + 0x14]
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        fmul qword ptr [g_speedRadians]
        fild dword ptr [ecx + 0x2c]
        mov eax, dword ptr [ecx + 0x24]
        fld st(1)
        fcos
        add eax, edx
        mov dword ptr [esp + 0x10], eax
        fmul st(0), st(1)
        fild dword ptr [esp + 0x10]
        fadd st(1), st(0)
        fxch st(1)
        call _ftol
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        mov dword ptr [esp + 0x24], eax
        fxch st(2)
        fsin
        mov eax, dword ptr [ecx + 0x28]
        add eax, ebx
        mov dword ptr [esp + 0x10], eax
        fmul st(0), st(1)
        fild dword ptr [esp + 0x10]
        fadd st(1), st(0)
        fxch st(1)
        call _ftol
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        mov dword ptr [esp + 0x28], eax
        fld qword ptr [ebp]
        fadd qword ptr [g_speedSecondAngle]
        fild dword ptr [ecx + 0x30]
        fxch st(1)
        fmul qword ptr [g_speedRadians]
        fld st(0)
        fcos
        fmul st(0), st(2)
        fadd st(0), st(5)
        call _ftol
        fsin
        mov dword ptr [esp + 0x10], eax
        fmulp st(1), st(0)
        fadd st(0), st(1)
        call _ftol
        mov dword ptr [esp + 0x2c], eax
        fld qword ptr [ebp]
        fmul qword ptr [g_speedRadians]
        fld st(0)
        fcos
        fmul st(0), st(3)
        fadd st(0), st(4)
        call _ftol
        fsin
        mov ebp, eax
        fmul st(0), st(2)
        fadd st(0), st(1)
        call _ftol
        /* Publish raster context and48-byte packet in the original interleaved order. */
        mov ecx, dword ptr [g_lisaDrawCommands]
        mov edx, dword ptr [g_pShadeTable5DFE64]
        mov dword ptr [g_menuRasterContext], ecx
        mov dword ptr [g_menuRasterContext + 12], edx
        mov ecx, offset g_gameSurfaceBuffer563DB0
        mov dword ptr [g_menuRasterContext + 4], ecx
        mov dword ptr [g_menuRasterContext + 8], ecx
        mov ecx, dword ptr [g_pGamePlayers]
        add ecx, edi
        mov edx, dword ptr [ecx + 0x2c]
        mov dword ptr [g_menuRasterContext + 16], edx
        mov edx, dword ptr [ecx + 0x30]
        mov dword ptr [g_menuRasterContext + 20], edx
        mov edx, dword ptr [ecx + 0x34]
        dec edx
        mov dword ptr [g_menuRasterContext + 24], edx
        mov edx, dword ptr [g_lisaDrawCommands]
        mov ecx, dword ptr [ecx + 0x38]
        dec ecx
        mov dword ptr [g_menuRasterContext + 28], ecx
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [edx], ecx
        mov edx, dword ptr [g_lisaDrawCommands]
        mov dword ptr [edx + 4], 0
        mov ecx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [ecx], 0xf
        mov ecx, dword ptr [esp + 0x24]
        shl ecx, 8
        mov edx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [edx + 4], ecx
        mov ecx, dword ptr [esp + 0x28]
        shl ecx, 8
        mov edx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [edx + 8], ecx
        mov edx, dword ptr [g_lisaRasterPacketStorage]
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [edx + 0xc], 0
        shl ecx, 8
        mov edx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [edx + 0x10], ecx
        mov ecx, dword ptr [esp + 0x2c]
        shl ecx, 8
        mov edx, dword ptr [g_lisaRasterPacketStorage]
        shl eax, 8
        mov dword ptr [edx + 0x14], ecx
        mov edx, dword ptr [g_lisaRasterPacketStorage]
        shl ebp, 8
        mov dword ptr [edx + 0x18], 0
        mov edx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [edx + 0x1c], ebp
        mov edx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [edx + 0x20], eax
        mov edx, dword ptr [g_lisaRasterPacketStorage]
        fxch st(2)
        fstp st(0)
        fstp st(0)
        fstp st(0)
        mov dword ptr [edx + 0x24], 0
        mov edx, dword ptr [g_lisaRasterPacketStorage]
        push offset g_menuRasterContext
        mov dword ptr [edx + 0x28], 0xc4
        mov edx, dword ptr [g_lisaRasterPacketStorage]
        mov dword ptr [edx + 0x2c], 0
        call Race_ExecuteRasterCommands
        mov ecx, dword ptr [g_raceHudCoordinateTable]
        mov edx, dword ptr [esp + 0x18]
        add esp, 4
        mov eax, dword ptr [ecx + 0x1c]
        add eax, edx
        push 0
        shl eax, 8
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [ecx + 0x20]
        add eax, ebx
        lea ecx, [esp + 0x1c]
        shl eax, 8
        push ecx
        mov edx, dword ptr [g_raceHudAssetHandles + 16]
        mov dword ptr [esp + 0x24], eax
        push edx
        call Gfx_DrawDispatch
        add esp, 0xc
        /* Camera-derived signed speed, low32 absolute including INT_MIN, then %.3d formatting. */
        lea ecx, [esi*8]
        sub ecx, esi
        mov eax, dword ptr [g_pVehicleCameraStates]
        lea ecx, [esi + ecx*4]
        shl ecx, 4
        fld qword ptr [ecx + eax + 0x98]
        fmul qword ptr [g_speedDisplayScale]
        call _ftol
        cdq
        xor eax, edx
        lea ecx, [esp + 0x30]
        sub eax, edx
        push eax
        push offset g_speedDisplayFormat
        push ecx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_pGamePlayers]
        add ecx, edi
        mov eax, dword ptr [g_SpeedoPosition]
        mov edx, dword ptr [g_SpeedoPosition]
        nop
        mov ebx, dword ptr [ecx + 0x38]
        mov eax, dword ptr [eax + 0x1c]
        add eax, ebx
        mov esi, dword ptr [ecx + 0x34]
        push eax
        mov ecx, dword ptr [g_ActiveFontColor]
        mov eax, dword ptr [edx + 0x18]
        lea edx, [esp + 0x34]
        add eax, esi
        push eax
        mov eax, dword ptr [g_raceHudAssetHandles + ecx*4 + 104]
        push eax
        push edx
        call Font_DrawText
        add esp, 0x10
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x2c
        ret
    }
}
