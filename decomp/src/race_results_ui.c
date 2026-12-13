/* Complete Windows results UI; original source filename unknown. */
#include "race_results_ui.h"
#include "race_results_helpers.h"
#include "race_state_reset.h"
#include "race_ghost_motion.h"
#include "race_player_hud.h"
#include "menu.h"
#include "platform.h"
#include "random.h"
#include "crt_float_to_integer.h"
#include "audio.h"
#include <stdio.h>
extern volatile int32_t g_variable553070, g_variable553280, g_raceTrackStyle563CE8;
extern int32_t g_CurrentTrackIndex;
extern volatile int32_t g_raceTrialLimitFlag563C60, g_raceResultsSelection563D68, g_variable5285C8;
extern char g_logStringFormat[];
#include "race_ghost_scores.h"
extern char g_hudPositionFormat[3];
extern char g_resultsTitle[6][30], g_resultsWaitingHost[6][30];
extern char g_resultsPlayAgain[6][45], g_resultsContinue[6][50];
extern volatile int32_t g_resultsRankedPlayers[];
extern volatile int32_t g_resultsTotalPoints[];
extern volatile uint32_t g_resultsState601664;
const double g_resultsCentiseconds=0.01;
const double g_resultsRejectWaveScale=0.6;
const double g_resultsRejectWaveOrigin=51.0;
const double g_resultsFixedScale=256.0;
const double g_resultsAwardScale=102.4;
const double g_resultsPanelScale=0.04;
const double g_resultsTextScale=0.4;
const double g_resultsTextTop=45.0;
const double g_resultsTextSecond=22.0;
const double g_resultsTextThird=5.0;
const double g_resultsTextFourth=15.0;
const double g_resultsTextFifth=35.0;
const double g_resultsGoldFirst=65.0;
const double g_resultsGoldSecond=80.0;
const double g_resultsNextLeagueLine=75.0;
const double g_resultsParticleRange=90.0;
const double g_resultsParticleFrames=12.0;
#pragma data_seg(".RTEXT$G")
char g_resultsTrackScore[6][30]={"TRACK SCORE", "STRECKENERGEBNIS", "PUNTEGGIO", "PUNTUACION", "BANPObNG", "SCORE DU CIRCUIT"};
#pragma data_seg()
#pragma data_seg(".RTEXT$H")
char g_resultsTotalScore[6][30]={"TOTAL SCORE", "PUNKTE GESAMT", "PUNTEGGIO TOTALE", "PUNTUACIeN TOTAL", "TOTAL PObNG", "SCORE TOTAL"};
#pragma data_seg()
#pragma data_seg(".RTEXT$N")
char g_resultsCompleted[6][100]={"YOU HAVE COMPLETED THIS DIFFICULTY LEVEL! PRESS RETURN", "SEHR GUT! SIE HABEN DIESEN SCHWIERIGKEITSGRAD GEMEISTERT!", "BRAVO! HAI COMPLETATO QUESTO DIFFICILE LIVELLO!", "jBIEN HECHO HAS COMPLETADO ESTE DIFICIL NIVEL! PULSA INTRO", "DU HAR KLARAT DENNA NIVa! TRYCK RETURN", "VOUS AVEZ TERMINE CE NIVEAU DE DIFFICULTE! APPUYEZ SUR ENTREE"};
#pragma data_seg()
#pragma data_seg(".RTEXT$O")
char g_resultsAdvance[6][100]={"WELL DONE! PRESS RETURN TO ADVANCE TO NEXT TRACK", "MIT ENTER GEHT\264S ZUR NbCHSTEN STRECKE", "PREMI INVIO PER ACCEDERE ALLA PISTA SUCCESSIVA", "PULSA INTRO PARA AVANZAR A LA SIGUIENTE PISTA", "BRA GJORT! TRYCK RETURN FcR ATT KOMMA TILL NbSTA BANA", "APPUYEZ SUR ENTREE POUR AVANCER JUSQU'AU CIRCUIT SUIVANT"};
#pragma data_seg()
#pragma data_seg(".RTEXT$P")
char g_resultsRejected[6][2][50]={{"SORRY, YOU MUST REACH THIRD", "PLACE OR BETTER TO PROCEED."}, {"SIE MhSSEN MINDESTENS DEN DRITTEN", "PLATZ ERREICHEN UM WEITERZUKOMMEN."}, {"CI DISPIACE, DEVI ARRIVARE ALMENO", "TERZO PER POTER CONTINUARE."}, {"LO SIENTO, DEBES OBTENER LA TERCERA", "PLAZA O UNA MEJOR PARA CONTINUAR"}, {"TYVbRR, DU MaSTE Na TREDJE PLATS", "ELLER BbTTRE FcR ATT Fa FORTSbTTA"}, {"DESOLE, VOUS DEVEZ ARRIVER AU", "MOINS TROISIEME POUR CONTINUER"}};
#pragma data_seg()
#pragma data_seg(".RTEXT$Q")
char g_resultsLeagues[6][4][30]={{"NOVICE", "AMATEUR", "PRO", "MIRROR MODE"}, {"ANFbNGER", "FORTGESCHRITTENER", "PROFI", "SPIEGELMODUS"}, {"PRINCIPIANTI", "DILETTANTI", "PRO", "SPECCHIO"}, {"NOVATO", "AMATEUR", "PRO", "MODO ESPEJO"}, {"NYBcRJAR", "AMATcR", "PRO", "SPEGEL"}, {"DEBUTANT", "AMATEUR", "PRO", "MODE MIRROIR"}};
#pragma data_seg()
#pragma data_seg(".RTEXT$R")
char g_resultsPointsFormat[6][15]={"%d PTS", "%d PUNKT.", "%d PTS", "%d PTS", "%d PObNG", "%d POINTS"};
#pragma data_seg()
#pragma data_seg(".RTEXT$S")
char g_resultsCongratulations[6][7][35]={{"CONGRATULATIONS!", "YOU HAVE COMPLETED THE", "%s CHAMPIONSHIP", "AT FIRST PLACE WITH", "AT SECOND PLACE WITH", "AT THIRD PLACE WITH", "A SCORE OF %d PTS."}, {"SUPER!", "SIE HABEN DIE", "%s MEISTERSCHAFT", "AUF DEM ERSTEN PLATZ", "AUF DEM ZWEITEN PLATZ", "AUF DEM DRITTEN PLATZ", "MIT %d PUNKTEN GESCHAFFT!"}, {"CONGRATULAZIONI!", "HAI COMPLETATO IL", "CAMPIONATO %s", "PRIMO CLASSIFICATO CON", "SECONDO CLASSIFICATO CON", "TERZO CLASSIFICATO CON", "UN PUNTEGGIO DI %d PUNTI"}, {"jFELICIDADES!", "HAS COMPLETADO EL", "CAMPEONATO %s", "EN PRIMERA POSICION CON", "EN SEGUNDA POSICION CON", "EN TERCERA POSICION CON", "UNA PUNTUACION DE %d PTS."}, {"GRATTIS!", "DU HAR KLARAT", "%s-NIVaN", "Pa FcRSTA PLATS", "Pa ANDRA PLATS", "Pa TREDJE PLATS", "MED %d PObNG."}, {"FELICITATIONS !", "VOUS AVEZ TERMINE LE", "CHAMPIONNAT %s", "A LA PREMIERE PLACE AVEC", "A LA SECONDE PLACE AVEC", "A LA TROISIEME PLACE AVEC", "UN SCORE DE %d POINTS."}};
#pragma data_seg()
#pragma data_seg(".RTEXT$T")
char g_resultsNextLeague[6][40]={"NOW TRY THE %s LEAGUE!", "VERSUCHEN SIE JETZT DIE %s STUFE!", "ORA PROVA IL CAMPIONATO %s!", "AHORA PRUEBA LA LIGA %s!", "NU KAN DU PROVA %s-NIVaN!", "ESSAYEZ LE CHAMPIONNAT %s!"};
#pragma data_seg()
#pragma data_seg(".RTEXT$U")
char g_resultsGoldRequired[6][2][35]={{"YOU MUST ACHIEVE THE", "GOLD STATUE TO ADVANCE."}, {"SIE MhSSEN DEN GOLD-POKAL GEWINNEN", "UM ZUR NbCHSTEN STUFE ZU GELANGEN."}, {"PER POTER AVANZARE DEVI", "OTTENERE LA STATUA D'ORO."}, {"DEBES OBTENER LA ESTATUA", "DE ORO PARA AVANZAR."}, {"DU MaSTE Fa GULDSTATYETTEN", "FcR ATT FORTSbTTA."}, {"VOUS DEVEZ ATTEINDRE LA", "STATUE D'OR POUR AVANCER."}};
#pragma data_seg()

/* @original sub_00438A60 (IGN_WIN.EXE @ 0x00438A60, original source unknown)
 * Complete native frame/access/x87 exception; see windows_race_results_ui.md. */
__declspec(naked)
int32_t sub_00438A60(void)
{
    RaceResultsUiFrame frame; /* Explicit original220-byte consumed frame. */
    __asm {
        /* Native220-byte frame; optional resolution reset precedes the live active-human early-return gate. */
        sub esp, 0xdc
        mov eax, dword ptr [g_ScreenSizeSetting]
        test eax, eax
        nop
        push ebx
        push esi
        push edi
        push ebp
        je results_438a83
        mov dword ptr [g_ScreenSizeSetting], 0
        call Race_ConfigureScreenResolution
    results_438a83:
        xor eax, eax
        mov ecx, dword ptr [g_NumRacers]
        cmp ecx, eax
        jle results_438ac8
        mov ecx, dword ptr [g_pGamePlayers]
        mov edx, dword ptr [g_pGameRacerStates]
        add ecx, 4
        add edx, 0x528
    results_438aa4:
        mov ebx, dword ptr [edx]
        test ebx, ebx
        jne results_438ab4
        mov ebx, dword ptr [ecx]
        test ebx, ebx
        je results_438cfb
    results_438ab4:
        add ecx, 0x4c
        add edx, 0x484c
        inc eax
        mov ebx, dword ptr [g_NumRacers]
        cmp ebx, eax
        jg results_438aa4
        /* Initialize exactly eight rank words with inherited DF. All other native frame bytes remain untouched. */
    results_438ac8:
        lea edi, [esp + 0x20]
        mov eax, 0x64
        mov ecx, 8
        rep stosd
        mov eax, dword ptr [g_gameHeight563C10]
        mov ecx, dword ptr [g_gameWidth553000]
        push eax
        xor esi, esi
        push ecx
        push esi
        push esi
        call Gfx_SetClipDispatch
        add esp, 0x10
        /* Page0 becomes1: capture rank order and build the track-results surface. */
        mov eax, dword ptr [g_PlayerCarChoice]
        cmp eax, esi
        jne results_4390b9
        mov dword ptr [g_PlayerCarChoice], 1
        cmp dword ptr [g_variable553280], esi
        jle results_438b55
        xor ecx, ecx
    results_438b12:
        xor edx, edx
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edx
        jle results_438b4b
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, 0x3a0
    results_438b27:
        mov edi, dword ptr [eax]
        sub edi, esi
        cmp edi, 1
        je results_438b3e
        add eax, 0x484c
        inc edx
        cmp dword ptr [g_NumRacers], edx
        jg results_438b27
    results_438b3e:
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edx
        jle results_438b4b
        mov dword ptr [esp + esi*4 + 0x20], edx
    results_438b4b:
        inc esi
        mov eax, dword ptr [g_variable553280]
        cmp eax, esi
        jg results_438b12
    results_438b55:
        mov eax, dword ptr [g_SystemFonts + 0x4]
        push eax
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsTitle
        push eax
        call Font_GetTextWidth
        add esp, 8
        mov edi, eax
        xor eax, eax
    results_438b7a:
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        inc eax
        cmp eax, 0x25800
        mov byte ptr [ecx + eax - 1], 0
        jl results_438b7a
        push 8
        mov eax, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x1e0
        push 0x140
        push 0x140
        xor esi, esi
        push eax
        mov ebx, 1
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov eax, dword ptr [g_pGameColorLookup]
        mov ecx, 0x93
        mov dword ptr [g_spriteRenderLookup], eax
        push esi
        mov eax, edi
        cdq
        push ebx
        sub eax, edx
        sar eax, 1
        push edi
        push esi
        sub ecx, eax
        push ecx
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        push 0xd
        lea edx, [ecx + ecx*4]
        push 0xa0
        push ecx
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], ebx
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsTitle
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        /* Network4 waiting prompt precedes mode-specific local prompts; font alignment is live state. */
        mov ebp, dword ptr [g_raceNetworkState]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        cmp ebp, 4
        mov dword ptr [g_fonts + eax + 4], esi
        jne results_438d08
        mov eax, dword ptr [g_SystemFonts + 0x18]
        push 0x19c
        push 0xa0
        lea ecx, [eax + eax*4]
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_SystemFonts + 0x18]
        shl eax, 6
        push ecx
        mov dword ptr [g_fonts + eax + 4], ebx
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsWaitingHost
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x18]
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
        mov dword ptr [g_fonts + eax + 4], esi
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        lea edx, [ecx + ecx*4]
        push 0xd3
        lea eax, [edx + edx*4]
        shl eax, 6
        push 0x140
        push ecx
        mov dword ptr [g_fonts + eax + 4], ebx
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsWaitingHost
        push eax
        jmp results_438edb
        /* Native active-human exit returns integer zero without a new publication. */
    results_438cfb:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0xdc
        ret
    results_438d08:
        xor edi, edi
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, edi
        mov eax, dword ptr [g_SystemFonts + 0x18]
        je results_438e0b
        lea ecx, [eax + eax*4]
        mov esi, 1
        push 0x19c
        push 0xa0
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_SystemFonts + 0x18]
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
        mov ecx, dword ptr [g_SystemFonts + 0x18]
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
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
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
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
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
        jmp results_438f19
    results_438e0b:
        push eax
        mov ecx, dword ptr [g_gameSavedSettings + 0x593]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        lea ecx, [g_resultsContinue + eax*2]
        push ecx
        call Font_GetTextWidth
        add esp, 8
        mov ecx, dword ptr [g_SystemFonts + 0x18]
        mov edi, 1
        nop
        push 0x19c
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        push 0xa0
        push ecx
        mov dword ptr [g_fonts + eax + 4], edi
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        lea edx, [eax + eax*4]
        lea ecx, [edx + edx*4]
        lea eax, [g_resultsContinue + ecx*2]
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x18]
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
        mov eax, dword ptr [g_SystemFonts + 0x1c]
        lea ecx, [eax + eax*4]
        push 0xd3
        push 0x140
        mov edx, dword ptr [g_gameSavedSettings + 0x593]
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        shl eax, 6
        push ecx
        mov dword ptr [g_fonts + eax + 4], edi
        lea eax, [edx + edx*4]
        lea ecx, [eax + eax*4]
        lea edx, [g_resultsContinue + ecx*2]
        push edx
    results_438edb:
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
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
        mov dword ptr [g_fonts + eax + 4], esi
        call Gfx_ConfigureDispatch
        add esp, 0x14
    results_438f19:
        xor edi, edi
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edi
        jle results_439090
        mov ebp, 0x28
        /* Result handles and row backgrounds intentionally traverse canonical adjacent arrays. */
        mov esi, offset g_raceHudResultHandles
        mov ebx, 0x3000
    results_438f37:
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 3
        je results_43902c
        lea eax, [esp + 0x10]
        push 0
        push eax
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x1c], ebx
        push ecx
        mov dword ptr [esp + 0x1c], 0x3400
        call Gfx_DrawDispatch
        add esp, 0xc
        push 0
        push ebp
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
        push ebp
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
        jne results_439077
        lea eax, [ebx + 0x3c00]
        push 0
        lea ecx, [esp + 0x14]
        mov edx, dword ptr [esi + 4]
        mov dword ptr [esp + 0x18], eax
        push ecx
        mov dword ptr [esp + 0x18], 0x3400
        push edx
        call Gfx_DrawDispatch
        add esp, 0xc
        lea ecx, [ebp + 0x3c]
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
        lea ecx, [ebp + 0x3c]
        push ecx
        push 0x5f
        push 0
        push 0x92
        jmp results_439056
    results_43902c:
        lea eax, [esp + 0x10]
        push 0
        push eax
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x1c], ebx
        push ecx
        mov dword ptr [esp + 0x1c], 0x7000
        call Gfx_DrawDispatch
        add esp, 0xc
        push 0
        push ebp
        push 0x28
        push 0
        push 0x8b
    results_439056:
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
    results_439077:
        add ebp, 0x3c
        add esi, 4
        add ebx, 0x3c00
        inc edi
        cmp dword ptr [g_NumRacers], edi
        jg results_438f37
    results_439090:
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
        /* Page2 becomes3: track-score header and rows share the original backing surface. */
    results_4390b9:
        mov eax, dword ptr [g_PlayerCarChoice]
        cmp eax, 2
        jne results_4393ec
        xor eax, eax
        mov ecx, dword ptr [g_variable553280]
        mov dword ptr [g_PlayerCarChoice], 3
        cmp ecx, eax
        jle results_439128
        xor ecx, ecx
    results_4390df:
        xor edx, edx
        mov ebx, dword ptr [g_NumRacers]
        cmp ebx, edx
        jle results_43911d
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, 0x3a0
    results_4390f7:
        mov edi, dword ptr [esi]
        sub edi, eax
        cmp edi, 1
        je results_43910f
        add esi, 0x484c
        inc edx
        cmp dword ptr [g_NumRacers], edx
        jg results_4390f7
    results_43910f:
        mov ebx, dword ptr [g_NumRacers]
        cmp ebx, edx
        jle results_43911d
        mov dword ptr [esp + eax*4 + 0x20], edx
    results_43911d:
        inc eax
        mov edx, dword ptr [g_variable553280]
        cmp edx, eax
        jg results_4390df
    results_439128:
        mov eax, dword ptr [g_SystemFonts + 0x4]
        push eax
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsTrackScore
        push eax
        call Font_GetTextWidth
        add esp, 8
        mov edi, eax
        xor eax, eax
    results_43914d:
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        inc eax
        cmp eax, 0x25800
        mov byte ptr [ecx + eax - 1], 0
        jl results_43914d
        push 8
        mov eax, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x1e0
        push 0x140
        push 0x140
        xor esi, esi
        push eax
        mov ebx, 1
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov eax, dword ptr [g_pGameColorLookup]
        mov ecx, 0x93
        mov dword ptr [g_spriteRenderLookup], eax
        push esi
        mov eax, edi
        cdq
        push ebx
        sub eax, edx
        sar eax, 1
        push edi
        push esi
        sub ecx, eax
        push ecx
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        push 0xd
        lea edx, [ecx + ecx*4]
        push 0xa0
        push ecx
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], ebx
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsTrackScore
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        mov ecx, dword ptr [g_SystemFonts + 0x18]
        lea eax, [edx + edx*4]
        mov edx, dword ptr [g_gameSavedSettings + 0x593]
        shl eax, 6
        push ecx
        nop
        mov dword ptr [g_fonts + eax + 4], esi
        lea eax, [edx + edx*4]
        lea ecx, [eax + eax*4]
        lea edx, [g_resultsContinue + ecx*2]
        push edx
        call Font_GetTextWidth
        add esp, 8
        mov ecx, dword ptr [g_SystemFonts + 0x18]
        push 0x19c
        lea edx, [ecx + ecx*4]
        push 0xa0
        push ecx
        lea eax, [edx + edx*4]
        mov edx, dword ptr [g_gameSavedSettings + 0x593]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], ebx
        lea eax, [edx + edx*4]
        lea ecx, [eax + eax*4]
        lea edx, [g_resultsContinue + ecx*2]
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x18]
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
        mov dword ptr [g_fonts + eax + 4], esi
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        lea edx, [ecx + ecx*4]
        push 0xd3
        lea eax, [edx + edx*4]
        mov edx, dword ptr [g_gameSavedSettings + 0x593]
        shl eax, 6
        push 0x140
        push ecx
        mov dword ptr [g_fonts + eax + 4], ebx
        lea eax, [edx + edx*4]
        lea ecx, [eax + eax*4]
        lea edx, [g_resultsContinue + ecx*2]
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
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
        mov dword ptr [g_fonts + eax + 4], esi
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov eax, dword ptr [g_NumRacers]
        cmp eax, esi
        jle results_4393c3
        mov ebp, 0x28
        mov ebx, offset g_raceHudResultHandles
        mov edi, 0x3000
    results_439335:
        mov ecx, dword ptr [ebx]
        push 0
        lea eax, [esp + 0x14]
        add ebx, 4
        push eax
        inc esi
        mov dword ptr [esp + 0x1c], edi
        push ecx
        mov dword ptr [esp + 0x1c], 0x5600
        add edi, 0x3c00
        call Gfx_DrawDispatch
        add esp, 0xc
        push 0
        push ebp
        push 0x28
        push 0
        push 0x73
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        push 0
        push ebp
        push 0x16
        add ebp, 0x3c
        push 0
        push 0xb7
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        cmp dword ptr [g_NumRacers], esi
        jg results_439335
    results_4393c3:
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
        /* Page4 becomes5: total-score page chooses advance/completion/failure from live local-player ranks. */
    results_4393ec:
        mov eax, dword ptr [g_PlayerCarChoice]
        cmp eax, 4
        jne results_4399dd
        xor eax, eax
        mov ecx, dword ptr [g_variable553280]
        mov dword ptr [g_PlayerCarChoice], 5
        cmp ecx, eax
        jle results_43945b
        xor edx, edx
    results_439412:
        xor esi, esi
        mov ecx, dword ptr [g_NumRacers]
        cmp ecx, esi
        jle results_439450
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, 0x3a0
    results_43942a:
        mov edi, dword ptr [ecx]
        sub edi, eax
        cmp edi, 1
        je results_439442
        add ecx, 0x484c
        inc esi
        cmp dword ptr [g_NumRacers], esi
        jg results_43942a
    results_439442:
        mov ecx, dword ptr [g_NumRacers]
        cmp ecx, esi
        jle results_439450
        mov dword ptr [esp + eax*4 + 0x20], esi
    results_439450:
        inc eax
        mov ecx, dword ptr [g_variable553280]
        cmp ecx, eax
        jg results_439412
    results_43945b:
        mov eax, dword ptr [g_SystemFonts + 0x4]
        push eax
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsTotalScore
        push eax
        call Font_GetTextWidth
        add esp, 8
        mov esi, eax
        xor eax, eax
    results_439480:
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        inc eax
        cmp eax, 0x25800
        mov byte ptr [ecx + eax - 1], 0
        jl results_439480
        push 8
        mov eax, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x1e0
        push 0x140
        push 0x140
        xor ebx, ebx
        push eax
        mov edi, 1
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov eax, dword ptr [g_pGameColorLookup]
        mov ecx, 0x93
        mov dword ptr [g_spriteRenderLookup], eax
        push ebx
        mov eax, esi
        cdq
        push edi
        sub eax, edx
        sar eax, 1
        push esi
        push ebx
        sub ecx, eax
        push ecx
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        push 0xd
        lea edx, [ecx + ecx*4]
        push 0xa0
        push ecx
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], edi
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsTotalScore
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        mov ebp, dword ptr [g_NumRacers]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        cmp ebp, ebx
        mov dword ptr [g_fonts + eax + 4], ebx
        jle results_439581
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, 4
        mov edx, dword ptr [eax + 0x3a0]
        mov eax, ebp
    results_439560:
        cmp edx, ecx
        jl results_43957c
        mov esi, dword ptr [g_pGameRacerStates]
        cmp dword ptr [esi + 0x4bec], ecx
        jge results_43957e
        mov ebp, dword ptr [g_IsSplitScreen]
        cmp ebp, edi
        jne results_43957e
    results_43957c:
        mov ebx, edi
    results_43957e:
        dec eax
        jne results_439560
    results_439581:
        cmp ebx, 1
        jne results_4397f5
        mov eax, dword ptr [g_gameSavedSettings + 0xf3]
        cmp eax, 4
        jne results_43959d
        mov eax, dword ptr [g_gameSavedSettings + 0xc]
        test eax, eax
        je results_4395e5
    results_43959d:
        mov eax, dword ptr [g_gameSavedSettings + 0xf3]
        cmp eax, 5
        jne results_4395b1
        mov eax, dword ptr [g_gameSavedSettings + 0xc]
        cmp eax, 1
        je results_4395e5
    results_4395b1:
        mov eax, dword ptr [g_gameSavedSettings + 0xf3]
        cmp eax, 6
        jne results_4396e7
        mov eax, dword ptr [g_gameSavedSettings + 0xc]
        cmp eax, 2
        je results_4395e5
        mov eax, dword ptr [g_gameSavedSettings + 0xf3]
        cmp eax, 6
        jne results_4396e7
        mov eax, dword ptr [g_gameSavedSettings + 0xc]
        cmp eax, 3
        jne results_4396e7
    results_4395e5:
        mov eax, dword ptr [g_SystemFonts + 0x18]
        mov edi, 1
        lea ecx, [eax + eax*4]
        push 0x19c
        push 0xa0
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_SystemFonts + 0x18]
        shl eax, 6
        push ecx
        mov dword ptr [g_fonts + eax + 4], edi
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        shl eax, 2
        lea ecx, [eax + eax*4]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsCompleted
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x18]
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
        mov eax, dword ptr [g_SystemFonts + 0x1c]
        lea ecx, [eax + eax*4]
        push 0xd3
        push 0x140
        nop
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        shl eax, 6
        push ecx
        mov dword ptr [g_fonts + eax + 4], edi
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        shl eax, 2
        lea ecx, [eax + eax*4]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsCompleted
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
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
        mov dword ptr [g_fonts + eax + 4], esi
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov dword ptr [g_raceResultsSelection563D68], esi
        jmp results_439908
    results_4396e7:
        mov eax, dword ptr [g_SystemFonts + 0x18]
        mov esi, 1
        lea ecx, [eax + eax*4]
        push 0x19c
        push 0xa0
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_SystemFonts + 0x18]
        shl eax, 6
        push ecx
        mov dword ptr [g_fonts + eax + 4], esi
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        shl eax, 2
        lea ecx, [eax + eax*4]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsAdvance
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x18]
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
        mov eax, dword ptr [g_SystemFonts + 0x1c]
        lea ecx, [eax + eax*4]
        push 0xd3
        push 0x140
        nop
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        shl eax, 6
        push ecx
        mov dword ptr [g_fonts + eax + 4], esi
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        shl eax, 2
        lea ecx, [eax + eax*4]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsAdvance
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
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
        mov eax, dword ptr [g_CurrentTrackIndex]
        add eax, esi
        mov dword ptr [g_raceResultsSelection563D68], esi
        mov dword ptr [g_resetTrack619310], eax
        jmp results_439908
    results_4397f5:
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        lea ecx, [eax + eax*4]
        lea edx, [ecx + ecx*4]
        lea ecx, [esp + 0x48]
        lea eax, [g_resultsContinue + edx*2]
        push eax
        push ecx
        call sprintf
        lea edx, [esp + 0x50]
        add esp, 8
        mov ecx, dword ptr [g_SystemFonts + 0x18]
        push ecx
        push edx
        mov edi, 1
        call Font_GetTextWidth
        add esp, 8
        mov ecx, dword ptr [g_SystemFonts + 0x18]
        lea edx, [ecx + ecx*4]
        push 0x19c
        lea eax, [edx + edx*4]
        shl eax, 6
        push 0xa0
        push ecx
        mov dword ptr [g_fonts + eax + 4], edi
        lea eax, [esp + 0x54]
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x18]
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
        mov eax, dword ptr [g_SystemFonts + 0x1c]
        lea ecx, [eax + eax*4]
        push 0xd3
        lea edx, [esp + 0x4c]
        push 0x140
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        shl eax, 6
        push ecx
        push edx
        nop
        mov dword ptr [g_fonts + eax + 4], edi
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], esi
        push 8
        push 0x1e0
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push 0x140
        push ecx
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov dword ptr [g_raceResultsSelection563D68], esi
        mov dword ptr [g_variable5285C8], esi
    results_439908:
        xor esi, esi
        mov eax, dword ptr [g_NumRacers]
        cmp eax, esi
        jle results_4399b4
        mov edi, 0x28
        mov ebx, offset g_raceHudResultHandles
        mov ebp, 0x3000
    results_439926:
        mov ecx, dword ptr [ebx]
        push 0
        lea eax, [esp + 0x14]
        add ebx, 4
        push eax
        inc esi
        mov dword ptr [esp + 0x1c], ebp
        push ecx
        mov dword ptr [esp + 0x1c], 0x5600
        add ebp, 0x3c00
        call Gfx_DrawDispatch
        add esp, 0xc
        push 0
        push edi
        push 0x28
        push 0
        push 0x73
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        push 0
        push edi
        push 0x16
        add edi, 0x3c
        push 0
        push 0xb7
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        cmp dword ptr [g_NumRacers], esi
        jg results_439926
    results_4399b4:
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
        /* Page6 becomes7: successful championship finalization resets timers, saves score order and unlocks difficulty. */
    results_4399dd:
        mov eax, dword ptr [g_PlayerCarChoice]
        cmp eax, 6
        jne results_439c38
        xor eax, eax
    results_4399ed:
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        inc eax
        cmp eax, 0x25800
        mov byte ptr [ecx + eax - 1], 0
        jl results_4399ed
        xor edi, edi
        mov ebx, 1
        mov eax, dword ptr [g_NumRacers]
        mov dword ptr [g_raceResultsSelection563D68], ebx
        mov dword ptr [g_PlayerCarChoice], 7
        cmp eax, edi
        jle results_439a56
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, 4
        mov ecx, dword ptr [eax + 0x3a0]
        mov eax, dword ptr [g_NumRacers]
    results_439a35:
        cmp ecx, edx
        jl results_439a51
        mov esi, dword ptr [g_pGameRacerStates]
        cmp dword ptr [esi + 0x4bec], edx
        jge results_439a53
        mov ebp, dword ptr [g_IsSplitScreen]
        cmp ebp, ebx
        jne results_439a53
    results_439a51:
        mov edi, ebx
    results_439a53:
        dec eax
        jne results_439a35
    results_439a56:
        mov edx, 1
        cmp edi, edx
        jne results_439c38
        mov eax, dword ptr [g_pGameRacerStates]
        xor ecx, ecx
        mov dword ptr [eax + 0x5d4], ecx
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + 0x4e20], ecx
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [g_raceResultsSelection563D68], ecx
        mov dword ptr [g_resultsState601664], ecx
        mov dword ptr [g_leaderVehicle4949A4], ecx
        mov dword ptr [eax + 0x604], edx
        cmp dword ptr [g_IsSplitScreen], edx
        jne results_439aab
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + 0x4e50], edx
        /* Reset six timer words per player, retaining the intervening four-word gaps. */
    results_439aab:
        mov eax, offset g_resetHudTimers6192A0
        mov ecx, 0x64
    results_439ab5:
        mov dword ptr [eax], ecx
        add eax, 4
        cmp eax, offset g_resetHudTimers6192A0 + 24
        nop
        mov dword ptr [eax + 0x24], ecx
        jb results_439ab5
        xor esi, esi
        xor ecx, ecx
        cmp dword ptr [g_NumRacers], ecx
        jle results_439b0e
        mov edx, dword ptr [g_pGameRacerStates]
        add edx, 0x3a0
    results_439add:
        mov eax, dword ptr [edx]
        mov ebx, dword ptr [g_resetSavedPositions563D00 + esi]
        /* Totals combine the original points word table and saved positions with32-bit wrapping. */
        mov dword ptr [g_resultsRankedPlayers + esi], ecx
        add esi, 4
        mov eax, dword ptr [g_raceGhostStyleScores + RACE_GHOST_SCORE_WORD_OFFSET + eax*4]
        add edx, 0x484c
        add eax, ebx
        inc ecx
        mov ebp, dword ptr [g_NumRacers]
        mov dword ptr [g_resultsTotalPoints - 4 + esi], eax
        cmp ebp, ecx
        jg results_439add
    results_439b0e:
        mov ebp, dword ptr [g_NumRacers]
        test ebp, ebp
        jl results_439b6b
        mov edi, 1
    results_439b1d:
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edi
        jle results_439b68
        mov edx, 4
        lea esi, [eax - 1]
    results_439b2e:
        mov ebx, dword ptr [g_resultsTotalPoints - 4 + edx]
        mov ecx, dword ptr [g_resultsTotalPoints + edx]
        cmp ebx, ecx
        jge results_439b62
        mov eax, dword ptr [g_resultsRankedPlayers + edx]
        mov dword ptr [g_resultsTotalPoints + edx], ebx
        mov ebx, dword ptr [g_resultsRankedPlayers - 4 + edx]
        mov dword ptr [g_resultsTotalPoints - 4 + edx], ecx
        mov dword ptr [g_resultsRankedPlayers + edx], ebx
        mov dword ptr [g_resultsRankedPlayers - 4 + edx], eax
    results_439b62:
        add edx, 4
        dec esi
        jne results_439b2e
    results_439b68:
        dec ebp
        jns results_439b1d
    results_439b6b:
        mov eax, dword ptr [g_resultsRankedPlayers]
        test eax, eax
        jne results_439c38
        mov eax, dword ptr [g_IsSplitScreen]
        test eax, eax
        jne results_439c38
        mov eax, dword ptr [g_gameSavedSettings + 0xf3]
        cmp eax, 6
        jne results_439bd5
        mov eax, dword ptr [g_gameSavedSettings + 0xc]
        cmp eax, 3
        jne results_439ba3
        mov dword ptr [g_gameSavedSettings + 0x58b], 1
    results_439ba3:
        mov eax, dword ptr [g_gameSavedSettings + 0xf3]
        cmp eax, 6
        jne results_439bd5
        mov eax, dword ptr [g_gameSavedSettings + 0xc]
        cmp eax, 2
        jg results_439bd5
        mov eax, dword ptr [g_gameSavedSettings + 0x587]
        cmp eax, 3
        jge results_439bcb
        mov dword ptr [g_gameSavedSettings + 0x587], 3
    results_439bcb:
        mov dword ptr [g_gameSavedSettings + 0xc], 3
    results_439bd5:
        mov eax, dword ptr [g_gameSavedSettings + 0xf3]
        cmp eax, 5
        jne results_439c07
        mov eax, dword ptr [g_gameSavedSettings + 0xc]
        cmp eax, 1
        jg results_439c07
        mov eax, dword ptr [g_gameSavedSettings + 0x587]
        cmp eax, 2
        jge results_439bfd
        mov dword ptr [g_gameSavedSettings + 0x587], 2
    results_439bfd:
        mov dword ptr [g_gameSavedSettings + 0xc], 2
    results_439c07:
        mov eax, dword ptr [g_gameSavedSettings + 0xf3]
        cmp eax, 4
        jne results_439c38
        mov eax, dword ptr [g_gameSavedSettings + 0xc]
        test eax, eax
        jne results_439c38
        mov eax, dword ptr [g_gameSavedSettings + 0x587]
        cmp eax, 1
        jge results_439c2e
        mov dword ptr [g_gameSavedSettings + 0x587], 1
    results_439c2e:
        mov dword ptr [g_gameSavedSettings + 0xc], 1
        /* Refresh changed standings only when the native cached-finish count lags. */
    results_439c38:
        xor esi, esi
        mov eax, dword ptr [g_PlayerCarChoice]
        cmp eax, esi
        jle results_43a4f9
        mov eax, dword ptr [g_variable553070]
        mov ecx, dword ptr [g_variable553280]
        cmp ecx, eax
        jle results_43a4f9
        xor edx, edx
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edx
        jle results_439c9e
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, 0x3a0
    results_439c71:
        mov eax, dword ptr [ecx]
        mov ebx, dword ptr [g_resetSavedPositions563D00 + esi]
        add esi, 4
        add ecx, 0x484c
        mov eax, dword ptr [g_raceGhostStyleScores + RACE_GHOST_SCORE_WORD_OFFSET + eax*4]
        mov ebp, dword ptr [g_NumRacers]
        add eax, ebx
        mov dword ptr [esp + esi + 0x78], eax
        mov dword ptr [esp + esi + 0x1c], edx
        inc edx
        cmp ebp, edx
        jg results_439c71
    results_439c9e:
        mov eax, dword ptr [g_variable553070]
        mov ecx, dword ptr [g_variable553280]
        cmp ecx, eax
        jle results_439d08
        /* Page5 sorts temporary totals and rank words in place, including cross-view overflow. */
        mov eax, dword ptr [g_PlayerCarChoice]
        cmp eax, 5
        jne results_439d08
        mov ebx, dword ptr [g_NumRacers]
        test ebx, ebx
        jl results_439d08
        mov edi, 1
    results_439cc6:
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edi
        jle results_439d05
        mov eax, 4
        mov ecx, dword ptr [g_NumRacers]
        dec ecx
    results_439cdb:
        mov ebp, dword ptr [esp + eax + 0x78]
        mov esi, dword ptr [esp + eax + 0x7c]
        cmp ebp, esi
        jge results_439cff
        mov edx, dword ptr [esp + eax + 0x20]
        mov dword ptr [esp + eax + 0x7c], ebp
        mov ebp, dword ptr [esp + eax + 0x1c]
        mov dword ptr [esp + eax + 0x20], ebp
        mov dword ptr [esp + eax + 0x78], esi
        mov dword ptr [esp + eax + 0x1c], edx
    results_439cff:
        add eax, 4
        dec ecx
        jne results_439cdb
    results_439d05:
        dec ebx
        jns results_439cc6
    results_439d08:
        xor esi, esi
        xor ebx, ebx
        cmp dword ptr [g_NumRacers], ebx
        jle results_43a4ef
    results_439d18:
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 3
        je results_43a383
        xor edi, edi
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edi
        jle results_439d5b
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, 0x3a0
    results_439d3b:
        mov ecx, dword ptr [eax]
        sub ecx, ebx
        cmp ecx, 1
        je results_439d52
        add eax, 0x484c
        inc edi
        cmp dword ptr [g_NumRacers], edi
        jg results_439d3b
    results_439d52:
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edi
        jg results_439d69
    results_439d5b:
        mov eax, dword ptr [g_raceOrderingModeFlag553068]
        cmp eax, 1
        jne results_43a4e1
    results_439d69:
        push 8
        mov eax, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x1e0
        push 0x140
        push 0x140
        push eax
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov eax, dword ptr [g_pGameColorLookup]
        /* Page1 names/times, page3 points and page5 total-points text retain original argument capture order. */
        mov ecx, dword ptr [g_PlayerCarChoice]
        mov dword ptr [g_spriteRenderLookup], eax
        cmp ecx, 1
        jne results_43a145
        mov eax, dword ptr [g_raceOrderingModeFlag553068]
        test eax, eax
        jne results_439ecd
        test bl, 1
        mov dword ptr [esp + 0x10], 0x100
        je results_439dc3
        mov dword ptr [esp + 0x10], 0x10d00
    results_439dc3:
        lea eax, [ebx + ebx*2]
        lea ecx, [edi + edi*8]
        push esi
        nop
        lea edx, [edi + ecx*2]
        lea eax, [eax + eax*4]
        shl eax, 0xa
        mov ecx, dword ptr [g_pGamePlayers]
        add eax, 0x2500
        lea ebp, [edx*4]
        mov dword ptr [esp + 0x18], eax
        lea eax, [esp + 0x14]
        push eax
        mov edx, dword ptr [ecx + ebp]
        mov eax, dword ptr [g_raceHudSystemGridHandles + edx*4]
        push eax
        call Gfx_DrawDispatch
        lea ecx, [esp + 0x54]
        add esp, 0xc
        mov eax, dword ptr [g_pGamePlayers]
        add eax, ebp
        add eax, 0x3c
        push eax
        push offset g_logStringFormat
        push ecx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea ecx, [ebx*4]
        lea eax, [edx + edx*4]
        lea edx, [ecx + ecx*2]
        shl eax, 6
        lea ecx, [esp + 0x48]
        lea ebp, [edx + edx*4 + 0x34]
        mov dword ptr [g_fonts + eax + 4], 1
        push ebp
        mov eax, dword ptr [g_SystemFonts + 0x4]
        push 0x71
        push eax
        push ecx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        mov edx, edi
        shl eax, 6
        shl edx, 8
        add edx, edi
        mov dword ptr [g_fonts + eax + 4], esi
        lea eax, [edx + edx*8]
        lea edx, [edi + eax*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + edx*4 + 0x3a8]
        mov edx, dword ptr [eax + edx*4 + 0x3a4]
        push ecx
        push edx
        call Race_FormatLapTime
        add esp, 8
        push eax
        push offset g_logStringFormat
        lea ecx, [esp + 0x50]
        push ecx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        push ebp
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 1
        jmp results_43a108
    results_439ecd:
        fild dword ptr [g_ghostBestTime525E44]
        mov ecx, dword ptr [g_pGameRacerStates]
        mov ebx, 0
        fmul qword ptr [g_resultsCentiseconds]
        fcomp qword ptr [ecx + 0x3a4]
        fnstsw ax
        test ah, 0x41
        je results_439ef6
        mov ebx, 1
    results_439ef6:
        test bl, 1
        mov dword ptr [esp + 0x10], 0x100
        je results_439f0b
        mov dword ptr [esp + 0x10], 0x10d00
    results_439f0b:
        lea eax, [ebx + ebx*2]
        push esi
        lea ecx, [esp + 0x14]
        mov edx, dword ptr [g_pGamePlayers]
        lea eax, [eax + eax*4]
        push ecx
        shl eax, 0xa
        add eax, 0x2500
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [edx]
        mov ecx, dword ptr [g_raceHudSystemGridHandles + eax*4]
        push ecx
        call Gfx_DrawDispatch
        lea ecx, [esp + 0x54]
        add esp, 0xc
        mov eax, dword ptr [g_pGamePlayers]
        add eax, 0x3c
        push eax
        push offset g_logStringFormat
        push ecx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea ecx, [ebx*4]
        lea eax, [edx + edx*4]
        lea edx, [ecx + ecx*2]
        shl eax, 6
        lea ecx, [esp + 0x48]
        lea edi, [edx + edx*4 + 0x34]
        mov dword ptr [g_fonts + eax + 4], 1
        push edi
        mov eax, dword ptr [g_SystemFonts + 0x4]
        push 0x71
        push eax
        push ecx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        mov ecx, dword ptr [g_pGameRacerStates]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], esi
        mov eax, dword ptr [ecx + 0x3a4]
        mov edx, dword ptr [ecx + 0x3a8]
        push edx
        push eax
        call Race_FormatLapTime
        lea ecx, [esp + 0x50]
        add esp, 8
        push eax
        push offset g_logStringFormat
        push ecx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 1
        lea edx, [esp + 0x48]
        push edi
        push 0xce
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        xor ebx, 1
        lea edx, [ecx + ecx*4]
        mov dword ptr [esp + 0x10], 0x100
        lea eax, [edx + edx*4]
        shl eax, 6
        test bl, 1
        mov dword ptr [g_fonts + eax + 4], esi
        je results_43a031
        mov dword ptr [esp + 0x10], 0x10d00
    results_43a031:
        lea eax, [ebx + ebx*2]
        push esi
        lea ecx, [esp + 0x14]
        mov edx, dword ptr [g_raceHudSystemGridHandles + 44]
        lea eax, [eax + eax*4]
        push ecx
        shl eax, 0xa
        push edx
        add eax, 0x2500
        mov dword ptr [esp + 0x20], eax
        call Gfx_DrawDispatch
        lea ecx, [esp + 0x54]
        add esp, 0xc
        push offset g_ghostDisplayName601680
        push offset g_logStringFormat
        push ecx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea ecx, [ebx*4]
        lea eax, [edx + edx*4]
        lea edx, [ecx + ecx*2]
        shl eax, 6
        lea ecx, [esp + 0x48]
        lea edi, [edx + edx*4 + 0x34]
        mov dword ptr [g_fonts + eax + 4], 1
        push edi
        mov eax, dword ptr [g_SystemFonts + 0x4]
        push 0x71
        push eax
        push ecx
        call Font_DrawText
        fild dword ptr [g_ghostBestTime525E44]
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        fmul qword ptr [g_resultsCentiseconds]
        lea edx, [ecx + ecx*4]
        sub esp, 8
        lea eax, [edx + edx*4]
        fstp qword ptr [esp]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], esi
        call Race_FormatLapTime
        lea ecx, [esp + 0x50]
        add esp, 8
        push eax
        push offset g_logStringFormat
        push ecx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        push edi
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 1
    results_43a108:
        lea edx, [esp + 0x4c]
        push 0xce
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        push 8
        mov ecx, dword ptr [g_gameWidth553000]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], esi
        mov eax, dword ptr [g_gameHeight563C10]
        push eax
        push ecx
        push ecx
        jmp results_43a4c8
    results_43a145:
        mov eax, dword ptr [g_PlayerCarChoice]
        cmp eax, 3
        jne results_43a271
        test bl, 1
        mov dword ptr [esp + 0x10], 0x2200
        je results_43a168
        mov dword ptr [esp + 0x10], 0xeb00
    results_43a168:
        lea eax, [ebx + ebx*2]
        lea ecx, [edi + edi*8]
        push esi
        nop
        lea edx, [edi + ecx*2]
        lea eax, [eax + eax*4]
        shl eax, 0xa
        mov ecx, dword ptr [g_pGamePlayers]
        add eax, 0x2500
        lea ebp, [edx*4]
        mov dword ptr [esp + 0x18], eax
        lea eax, [esp + 0x14]
        push eax
        mov edx, dword ptr [ecx + ebp]
        mov eax, dword ptr [g_raceHudSystemGridHandles + edx*4]
        push eax
        call Gfx_DrawDispatch
        lea ecx, [esp + 0x54]
        add esp, 0xc
        mov eax, dword ptr [g_pGamePlayers]
        add eax, ebp
        add eax, 0x3c
        push eax
        push offset g_logStringFormat
        push ecx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea ecx, [ebx*4]
        lea eax, [edx + edx*4]
        lea edx, [ecx + ecx*2]
        shl eax, 6
        lea ecx, [esp + 0x48]
        lea ebp, [edx + edx*4 + 0x34]
        mov dword ptr [g_fonts + eax + 4], 1
        push ebp
        mov eax, dword ptr [g_SystemFonts + 0x4]
        push 0x93
        push eax
        push ecx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        mov ecx, edi
        shl ecx, 8
        add ecx, edi
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], esi
        lea eax, [ecx + ecx*8]
        mov ecx, dword ptr [g_pGameRacerStates]
        lea edx, [edi + eax*2]
        mov eax, dword ptr [ecx + edx*4 + 0x3a0]
        lea ecx, [esp + 0x48]
        mov edx, dword ptr [g_raceGhostStyleScores + RACE_GHOST_SCORE_WORD_OFFSET + eax*4]
        push edx
        push offset g_hudPositionFormat
        push ecx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        push ebp
        push 0xcf
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 1
        jmp results_43a494
    results_43a271:
        mov eax, dword ptr [g_PlayerCarChoice]
        cmp eax, 5
        jne results_43a4e1
        test bl, 1
        mov dword ptr [esp + 0x10], 0x2200
        je results_43a294
        mov dword ptr [esp + 0x10], 0xeb00
    results_43a294:
        lea eax, [ebx + ebx*2]
        lea eax, [eax + eax*4]
        shl eax, 0xa
        push esi
        add eax, 0x2500
        mov ecx, dword ptr [esp + ebx*4 + 0x24]
        mov dword ptr [esp + 0x18], eax
        lea eax, [ecx + ecx*8]
        lea ecx, [ecx + eax*2]
        lea eax, [esp + 0x14]
        lea edi, [ecx*4]
        mov ecx, dword ptr [g_pGamePlayers]
        push eax
        mov edx, dword ptr [ecx + edi]
        mov eax, dword ptr [g_raceHudSystemGridHandles + edx*4]
        push eax
        call Gfx_DrawDispatch
        lea ecx, [esp + 0x54]
        add esp, 0xc
        mov eax, dword ptr [g_pGamePlayers]
        add eax, edi
        add eax, 0x3c
        push eax
        push offset g_logStringFormat
        push ecx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea ecx, [ebx*4]
        lea eax, [edx + edx*4]
        lea edx, [ecx + ecx*2]
        shl eax, 6
        lea ecx, [esp + 0x48]
        lea edi, [edx + edx*4 + 0x34]
        mov dword ptr [g_fonts + eax + 4], 1
        push edi
        mov eax, dword ptr [g_SystemFonts + 0x4]
        push 0x93
        push eax
        push ecx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        lea edx, [esp + 0x48]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], esi
        mov ecx, dword ptr [esp + ebx*4 + 0x7c]
        push ecx
        push offset g_hudPositionFormat
        push edx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 1
        push edi
        push 0xcf
        jmp results_43a494
    results_43a383:
        xor edi, edi
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edi
        jle results_43a4e1
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, 0x3a0
    results_43a39c:
        mov ecx, dword ptr [eax]
        add ecx, ebx
        cmp ecx, 6
        je results_43a3b3
        add eax, 0x484c
        inc edi
        cmp dword ptr [g_NumRacers], edi
        jg results_43a39c
    results_43a3b3:
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edi
        jle results_43a4e1
        push 8
        mov eax, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x1e0
        push 0x140
        push 0x140
        push eax
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov eax, dword ptr [g_pGameColorLookup]
        test bl, 1
        mov dword ptr [esp + 0x10], 0x3b00
        mov dword ptr [g_spriteRenderLookup], eax
        jne results_43a3fe
        mov dword ptr [esp + 0x10], 0xd300
    results_43a3fe:
        lea eax, [ebx + ebx*2]
        lea ecx, [edi + edi*8]
        lea eax, [eax + eax*4]
        lea edx, [edi + ecx*2]
        shl eax, 0xa
        push esi
        lea edi, [edx*4]
        mov ecx, dword ptr [g_pGamePlayers]
        neg eax
        add eax, 0x15100
        mov dword ptr [esp + 0x18], eax
        lea eax, [esp + 0x14]
        push eax
        mov edx, dword ptr [ecx + edi]
        mov eax, dword ptr [g_raceHudSystemGridHandles + edx*4]
        push eax
        call Gfx_DrawDispatch
        lea ecx, [esp + 0x54]
        add esp, 0xc
        mov eax, dword ptr [g_pGamePlayers]
        add eax, edi
        add eax, 0x3c
        push eax
        push offset g_logStringFormat
        push ecx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea ecx, [ebx*4]
        lea eax, [edx + edx*4]
        lea edx, [ecx + ecx*2]
        shl eax, 6
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        mov dword ptr [g_fonts + eax + 4], 1
        lea eax, [edx + edx*4]
        neg eax
        add eax, 0x160
        push eax
        push 0xad
    results_43a494:
        lea edx, [esp + 0x50]
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        push 8
        mov ecx, dword ptr [g_gameHeight563C10]
        push ecx
        lea eax, [edx + edx*4]
        shl eax, 6
        mov edx, dword ptr [g_gameWidth553000]
        push edx
        push edx
        mov dword ptr [g_fonts + eax + 4], esi
    results_43a4c8:
        push offset g_gameSurfaceBuffer563DB0
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        mov dword ptr [g_spriteRenderLookup], ecx
    results_43a4e1:
        inc ebx
        mov eax, dword ptr [g_NumRacers]
        cmp eax, ebx
        jg results_439d18
    results_43a4ef:
        mov eax, dword ptr [g_variable553280]
        mov dword ptr [g_variable553070], eax
        /* Packed game-settings record publication: unaligned binary64 splits and overlapping sprintf name swaps. */
    results_43a4f9:
        mov dword ptr [esp + 0x7c], 0
        mov eax, dword ptr [g_NumRacers]
        test eax, eax
        jle results_43ab6c
        mov edi, offset g_gameSavedSettings + 0x6c
        mov ebx, offset g_resetPlayerWords553010
        xor esi, esi
    results_43a51a:
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, esi
        mov edx, dword ptr [ecx + 0x528]
        cmp edx, 1
        jne results_43ab49
        mov eax, dword ptr [ebx]
        test eax, eax
        jne results_43ab49
        mov eax, dword ptr [g_pGamePlayers]
        mov edx, dword ptr [eax + 4]
        test edx, edx
        jne results_43ab49
        test esi, esi
        je results_43a569
        cmp esi, 0x484c
        jne results_43ab49
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne results_43ab49
    results_43a569:
        mov eax, dword ptr [g_CurrentTrackIndex]
        mov dword ptr [ebx], 1
        fld qword ptr [ecx + 0x3a4]
        shl eax, 3
        lea ebp, [eax + eax*2]
        fcomp qword ptr [g_gameSavedSettings + ebp + ebp*4 + 0x1f3]
        lea edx, [ebp + ebp*4]
        fnstsw ax
        test ah, 1
        je results_43a6e1
        mov eax, dword ptr [ecx + 0x3a8]
        push edi
        push offset g_logStringFormat
        mov dword ptr [g_gameSavedSettings + edx + 0x1f7], eax
        mov ecx, dword ptr [ecx + 0x3a4]
        mov ebp, 4
        mov dword ptr [g_gameSavedSettings + edx + 0x1f3], ecx
        add edx, offset g_gameSavedSettings + 0x1cf
        push edx
        call sprintf
        add esp, 0xc
    results_43a5c8:
        mov eax, dword ptr [g_CurrentTrackIndex]
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        fld qword ptr [g_gameSavedSettings + eax*8 + 0x1d3]
        fcomp qword ptr [g_gameSavedSettings + eax*8 + 0x1cb]
        lea ecx, [eax*8]
        fnstsw ax
        test ah, 1
        je results_43a6da
        mov eax, dword ptr [g_gameSavedSettings + ecx + 0x1cf]
        lea edx, [esp + 0x40]
        mov dword ptr [esp + 0x24], eax
        mov ecx, dword ptr [g_gameSavedSettings + ecx + 0x1cb]
        mov dword ptr [esp + 0x20], ecx
        mov eax, dword ptr [g_CurrentTrackIndex]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        lea ecx, [g_gameSavedSettings + eax*4 + 0x1bb]
        push ecx
        push offset g_logStringFormat
        push edx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_CurrentTrackIndex]
        lea edx, [ecx + ecx*2]
        lea eax, [edx + edx*4]
        add eax, ebp
        mov edx, dword ptr [g_gameSavedSettings + eax*8 + 0x1d7]
        lea ecx, [eax*8]
        mov dword ptr [g_gameSavedSettings + eax*8 + 0x1cf], edx
        mov eax, dword ptr [g_gameSavedSettings + ecx + 0x1d3]
        mov dword ptr [g_gameSavedSettings + ecx + 0x1cb], eax
        mov eax, dword ptr [g_CurrentTrackIndex]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        shl eax, 2
        lea ecx, [g_gameSavedSettings + eax + 0x1bf]
        add eax, offset g_gameSavedSettings + 0x1bb
        push ecx
        push offset g_logStringFormat
        push eax
        call sprintf
        mov ecx, dword ptr [g_CurrentTrackIndex]
        mov eax, dword ptr [esp + 0x30]
        add esp, 0xc
        lea edx, [ecx + ecx*2]
        lea ecx, [edx + edx*4]
        add ecx, ebp
        mov dword ptr [g_gameSavedSettings + ecx*8 + 0x1d7], eax
        mov eax, dword ptr [g_CurrentTrackIndex]
        mov edx, dword ptr [esp + 0x20]
        add eax, eax
        mov dword ptr [g_gameSavedSettings + ecx*8 + 0x1d3], edx
        lea ecx, [esp + 0x40]
        push ecx
        push offset g_logStringFormat
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        lea ecx, [g_gameSavedSettings + eax*4 + 0x1bf]
        push ecx
        call sprintf
        add esp, 0xc
    results_43a6da:
        dec ebp
        jne results_43a5c8
    results_43a6e1:
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + esi + 0x3bc]
        lea ecx, [eax + esi + 0x3bc]
        mov eax, dword ptr [g_CurrentTrackIndex]
        shl eax, 3
        lea ebp, [eax + eax*2]
        fcomp qword ptr [g_gameSavedSettings + ebp + ebp*4 + 0x22f]
        lea edx, [ebp + ebp*4]
        fnstsw ax
        test ah, 1
        je results_43a859
        mov eax, dword ptr [ecx + 4]
        push edi
        push offset g_logStringFormat
        mov dword ptr [g_gameSavedSettings + edx + 0x233], eax
        mov ecx, dword ptr [ecx]
        mov ebp, 4
        mov dword ptr [g_gameSavedSettings + edx + 0x22f], ecx
        add edx, offset g_gameSavedSettings + 0x20b
        push edx
        call sprintf
        add esp, 0xc
    results_43a740:
        mov eax, dword ptr [g_CurrentTrackIndex]
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        fld qword ptr [g_gameSavedSettings + eax*8 + 0x20f]
        fcomp qword ptr [g_gameSavedSettings + eax*8 + 0x207]
        lea ecx, [eax*8]
        fnstsw ax
        test ah, 1
        je results_43a852
        mov eax, dword ptr [g_gameSavedSettings + ecx + 0x20b]
        lea edx, [esp + 0x40]
        mov dword ptr [esp + 0x24], eax
        mov ecx, dword ptr [g_gameSavedSettings + ecx + 0x207]
        mov dword ptr [esp + 0x20], ecx
        mov eax, dword ptr [g_CurrentTrackIndex]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        lea ecx, [g_gameSavedSettings + eax*4 + 0x1f7]
        push ecx
        push offset g_logStringFormat
        push edx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_CurrentTrackIndex]
        lea edx, [ecx + ecx*2]
        lea eax, [edx + edx*4]
        add eax, ebp
        mov edx, dword ptr [g_gameSavedSettings + eax*8 + 0x213]
        lea ecx, [eax*8]
        mov dword ptr [g_gameSavedSettings + eax*8 + 0x20b], edx
        mov eax, dword ptr [g_gameSavedSettings + ecx + 0x20f]
        mov dword ptr [g_gameSavedSettings + ecx + 0x207], eax
        mov eax, dword ptr [g_CurrentTrackIndex]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        shl eax, 2
        lea ecx, [g_gameSavedSettings + eax + 0x1fb]
        add eax, offset g_gameSavedSettings + 0x1f7
        push ecx
        push offset g_logStringFormat
        push eax
        call sprintf
        mov ecx, dword ptr [g_CurrentTrackIndex]
        mov eax, dword ptr [esp + 0x30]
        add esp, 0xc
        lea edx, [ecx + ecx*2]
        lea ecx, [edx + edx*4]
        add ecx, ebp
        mov dword ptr [g_gameSavedSettings + ecx*8 + 0x213], eax
        mov eax, dword ptr [g_CurrentTrackIndex]
        mov edx, dword ptr [esp + 0x20]
        add eax, eax
        mov dword ptr [g_gameSavedSettings + ecx*8 + 0x20f], edx
        lea ecx, [esp + 0x40]
        push ecx
        push offset g_logStringFormat
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        lea ecx, [g_gameSavedSettings + eax*4 + 0x1fb]
        push ecx
        call sprintf
        add esp, 0xc
    results_43a852:
        dec ebp
        jne results_43a740
    results_43a859:
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + esi + 0x3c4]
        lea edx, [eax + esi + 0x3c4]
        mov eax, dword ptr [g_CurrentTrackIndex]
        shl eax, 3
        lea ebp, [eax + eax*2]
        fcomp qword ptr [g_gameSavedSettings + ebp + ebp*4 + 0x22f]
        lea ecx, [ebp + ebp*4]
        fnstsw ax
        test ah, 1
        je results_43a9d1
        mov eax, dword ptr [edx + 4]
        push edi
        push offset g_logStringFormat
        mov dword ptr [g_gameSavedSettings + ecx + 0x233], eax
        mov edx, dword ptr [edx]
        mov ebp, 4
        mov dword ptr [g_gameSavedSettings + ecx + 0x22f], edx
        add ecx, offset g_gameSavedSettings + 0x20b
        push ecx
        call sprintf
        add esp, 0xc
    results_43a8b8:
        mov eax, dword ptr [g_CurrentTrackIndex]
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        fld qword ptr [g_gameSavedSettings + eax*8 + 0x20f]
        fcomp qword ptr [g_gameSavedSettings + eax*8 + 0x207]
        lea ecx, [eax*8]
        fnstsw ax
        test ah, 1
        je results_43a9ca
        mov eax, dword ptr [g_gameSavedSettings + ecx + 0x20b]
        lea edx, [esp + 0x40]
        mov dword ptr [esp + 0x24], eax
        mov ecx, dword ptr [g_gameSavedSettings + ecx + 0x207]
        mov dword ptr [esp + 0x20], ecx
        mov eax, dword ptr [g_CurrentTrackIndex]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        lea ecx, [g_gameSavedSettings + eax*4 + 0x1f7]
        push ecx
        push offset g_logStringFormat
        push edx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_CurrentTrackIndex]
        lea edx, [ecx + ecx*2]
        lea eax, [edx + edx*4]
        add eax, ebp
        mov edx, dword ptr [g_gameSavedSettings + eax*8 + 0x213]
        lea ecx, [eax*8]
        mov dword ptr [g_gameSavedSettings + eax*8 + 0x20b], edx
        mov eax, dword ptr [g_gameSavedSettings + ecx + 0x20f]
        mov dword ptr [g_gameSavedSettings + ecx + 0x207], eax
        mov eax, dword ptr [g_CurrentTrackIndex]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        shl eax, 2
        lea ecx, [g_gameSavedSettings + eax + 0x1fb]
        add eax, offset g_gameSavedSettings + 0x1f7
        push ecx
        push offset g_logStringFormat
        push eax
        call sprintf
        mov ecx, dword ptr [g_CurrentTrackIndex]
        mov eax, dword ptr [esp + 0x30]
        add esp, 0xc
        lea edx, [ecx + ecx*2]
        lea ecx, [edx + edx*4]
        add ecx, ebp
        mov dword ptr [g_gameSavedSettings + ecx*8 + 0x213], eax
        mov eax, dword ptr [g_CurrentTrackIndex]
        mov edx, dword ptr [esp + 0x20]
        add eax, eax
        mov dword ptr [g_gameSavedSettings + ecx*8 + 0x20f], edx
        lea ecx, [esp + 0x40]
        push ecx
        push offset g_logStringFormat
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        lea ecx, [g_gameSavedSettings + eax*4 + 0x1fb]
        push ecx
        call sprintf
        add esp, 0xc
    results_43a9ca:
        dec ebp
        jne results_43a8b8
    results_43a9d1:
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + esi + 0x3cc]
        lea ecx, [eax + esi + 0x3cc]
        mov eax, dword ptr [g_CurrentTrackIndex]
        shl eax, 3
        lea ebp, [eax + eax*2]
        fcomp qword ptr [g_gameSavedSettings + ebp + ebp*4 + 0x22f]
        lea edx, [ebp + ebp*4]
        fnstsw ax
        test ah, 1
        je results_43ab49
        mov eax, dword ptr [ecx + 4]
        push edi
        push offset g_logStringFormat
        mov dword ptr [g_gameSavedSettings + edx + 0x233], eax
        mov ecx, dword ptr [ecx]
        mov ebp, 4
        mov dword ptr [g_gameSavedSettings + edx + 0x22f], ecx
        add edx, offset g_gameSavedSettings + 0x20b
        push edx
        call sprintf
        add esp, 0xc
    results_43aa30:
        mov eax, dword ptr [g_CurrentTrackIndex]
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        fld qword ptr [g_gameSavedSettings + eax*8 + 0x20f]
        fcomp qword ptr [g_gameSavedSettings + eax*8 + 0x207]
        lea ecx, [eax*8]
        fnstsw ax
        test ah, 1
        je results_43ab42
        mov eax, dword ptr [g_gameSavedSettings + ecx + 0x20b]
        lea edx, [esp + 0x40]
        mov dword ptr [esp + 0x24], eax
        mov ecx, dword ptr [g_gameSavedSettings + ecx + 0x207]
        mov dword ptr [esp + 0x20], ecx
        mov eax, dword ptr [g_CurrentTrackIndex]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        lea ecx, [g_gameSavedSettings + eax*4 + 0x1f7]
        push ecx
        push offset g_logStringFormat
        push edx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_CurrentTrackIndex]
        lea edx, [ecx + ecx*2]
        lea eax, [edx + edx*4]
        add eax, ebp
        mov edx, dword ptr [g_gameSavedSettings + eax*8 + 0x213]
        lea ecx, [eax*8]
        mov dword ptr [g_gameSavedSettings + eax*8 + 0x20b], edx
        mov eax, dword ptr [g_gameSavedSettings + ecx + 0x20f]
        mov dword ptr [g_gameSavedSettings + ecx + 0x207], eax
        mov eax, dword ptr [g_CurrentTrackIndex]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        shl eax, 2
        lea ecx, [g_gameSavedSettings + eax + 0x1fb]
        add eax, offset g_gameSavedSettings + 0x1f7
        push ecx
        push offset g_logStringFormat
        push eax
        call sprintf
        mov ecx, dword ptr [g_CurrentTrackIndex]
        mov eax, dword ptr [esp + 0x30]
        add esp, 0xc
        lea edx, [ecx + ecx*2]
        lea ecx, [edx + edx*4]
        add ecx, ebp
        mov dword ptr [g_gameSavedSettings + ecx*8 + 0x213], eax
        mov eax, dword ptr [g_CurrentTrackIndex]
        mov edx, dword ptr [esp + 0x20]
        add eax, eax
        mov dword ptr [g_gameSavedSettings + ecx*8 + 0x20f], edx
        lea ecx, [esp + 0x40]
        push ecx
        push offset g_logStringFormat
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, ebp
        lea ecx, [g_gameSavedSettings + eax*4 + 0x1fb]
        push ecx
        call sprintf
        add esp, 0xc
    results_43ab42:
        dec ebp
        jne results_43aa30
    results_43ab49:
        add edi, 0xf
        add ebx, 4
        add esi, 0x484c
        mov eax, dword ptr [esp + 0x7c]
        inc eax
        mov ecx, dword ptr [g_NumRacers]
        mov dword ptr [esp + 0x7c], eax
        cmp ecx, eax
        jg results_43a51a
        /* Resolution-dependent row geometry and shade blits preserve signed halving. */
    results_43ab6c:
        mov eax, dword ptr [g_gameResolutionMode]
        test eax, eax
        jne results_43ab84
        mov dword ptr [esp + 0x7c], 0x19
        mov esi, 0x2d
        jmp results_43ab91
    results_43ab84:
        mov dword ptr [esp + 0x7c], 0x28
        mov esi, 0x50
    results_43ab91:
        mov eax, dword ptr [g_PlayerCarChoice]
        test eax, eax
        jle results_43c014
        cmp eax, 6
        jge results_43ac88
        mov eax, dword ptr [g_resetWord54F978]
        cmp eax, 1
        jne results_43ac88
        mov eax, dword ptr [g_gameWidth553000]
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        cdq
        push eax
        push 0x140
        push ecx
        sub eax, edx
        sar eax, 1
        push 0
        sub eax, 0xa0
        mov edx, dword ptr [g_pGameSurfaceBuffer563D40]
        push eax
        push offset g_gameSurfaceBuffer563DB0
        push 0x25
        push 0x140
        push 8
        push 0
        push edx
        call Race_ShadeBlit
        add esp, 0x2c
        mov ecx, dword ptr [g_gameResolutionMode]
        mov eax, dword ptr [g_gameWidth553000]
        test ecx, ecx
        push eax
        jne results_43ac3e
        push 0x140
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        push ecx
        mov eax, dword ptr [g_gameHeight563C10]
        sub eax, 8
        push eax
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        sar eax, 1
        sub eax, 0xa0
        push eax
        push offset g_gameSurfaceBuffer563DB0
        push 0x1a4
        push 0x140
        push 0x19c
        jmp results_43ac77
    results_43ac3e:
        push 0x280
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        push ecx
        mov eax, dword ptr [g_gameHeight563C10]
        sub eax, 0x10
        push eax
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        sar eax, 1
        sub eax, 0x140
        push eax
        push offset g_gameSurfaceBuffer563DB0
        push 0xe3
        push 0x280
        push 0xd3
    results_43ac77:
        push 0
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push ecx
        call Race_ShadeBlit
        add esp, 0x2c
        /* Pages6/7 animate award or rejection using canonical transform and native private conversions. */
    results_43ac88:
        mov eax, dword ptr [g_PlayerCarChoice]
        cmp eax, 5
        jle results_43b7d3
        cmp eax, 8
        jge results_43b7d3
        xor eax, eax
        mov ecx, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [ecx + 0x3a0]
        cmp edx, 4
        jge results_43acb7
        mov eax, 1
    results_43acb7:
        test eax, eax
        jne results_43b01a
        mov eax, dword ptr [g_ChampionshipCredits]
        test eax, eax
        jg results_43ad34
        mov eax, dword ptr [g_raceTrialLimitFlag563C60]
        test eax, eax
        jne results_43ad34
        mov eax, dword ptr [g_TimeTrialActive]
        test eax, eax
        jne results_43ad34
        mov eax, dword ptr [g_gameWidth553000]
        /* Hardware FSIN and extended multiplication order feed FTOL without a binary64 temporary. */
        fld qword ptr [g_resetHudPhase552F68]
        fsin
        cdq
        sub eax, edx
        sar eax, 1
        sub eax, 0x4c
        shl eax, 8
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [g_gameHeight563C10]
        fmulp st(1), st(0)
        fmul qword ptr [g_resultsRejectWaveScale]
        fsub qword ptr [g_resultsRejectWaveOrigin]
        fmul qword ptr [g_resultsFixedScale]
        call _ftol
        lea ecx, [esp + 0x10]
        push 0
        push ecx
        mov edx, dword ptr [g_raceHudPanelHandle]
        mov dword ptr [esp + 0x1c], eax
        push edx
        call Gfx_DrawDispatch
        add esp, 0xc
        jmp results_43b7d3
        /* Rejection clears only the original surface rectangle, then draws localized retry/quit and credit sprites. */
    results_43ad34:
        mov eax, 0x2580
    results_43ad39:
        xor ecx, ecx
    results_43ad3b:
        mov edx, dword ptr [g_pGameSurfaceBuffer563D40]
        add edx, ecx
        inc ecx
        cmp ecx, 0x140
        nop
        mov byte ptr [edx + eax], 0
        jl results_43ad3b
        add eax, 0x140
        cmp eax, 0xaf00
        jl results_43ad39
        push 8
        mov eax, dword ptr [g_gameHeight563C10]
        push eax
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push 0x140
        push ecx
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov ecx, dword ptr [g_pGameColorLookup]
        mov edx, dword ptr [g_SystemFonts + 0x1c]
        mov dword ptr [g_spriteRenderLookup], ecx
        lea eax, [edx + edx*4]
        lea eax, [eax + eax*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 1
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        shl eax, 2
        lea ecx, [eax + eax*4]
        lea eax, [ecx + ecx*4]
        lea ecx, [esp + 0x48]
        add eax, offset g_resultsRejected
        push eax
        push ecx
        call sprintf
        lea edx, [esp + 0x50]
        add esp, 8
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        nop
        push 0x28
        push 0xa0
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        shl eax, 2
        lea ecx, [eax + eax*4]
        lea eax, [ecx + ecx*4]
        lea ecx, [esp + 0x48]
        add eax, offset g_resultsRejected + 50
        push eax
        push ecx
        call sprintf
        lea edx, [esp + 0x50]
        add esp, 8
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        nop
        push 0x37
        push 0xa0
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 0
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        lea edx, [eax + eax*4]
        lea eax, [eax + edx*4]
        lea edx, [eax + eax*4]
        lea ecx, [g_pauseMenuStrings + edx*2 + 120]
        lea eax, [esp + 0x9c]
        push ecx
        push eax
        call sprintf
        lea edx, [esp + 0xa4]
        add esp, 8
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        push ecx
        push edx
        call Font_GetTextWidth
        add esp, 8
        push 0
        push 0x50
        push eax
        push 0
        push 0x32
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        lea edx, [eax + eax*4]
        lea eax, [eax + edx*4]
        lea edx, [eax + eax*4]
        lea eax, [esp + 0xc4]
        lea ecx, [g_pauseMenuStrings + edx*2 + 60]
        push ecx
        push eax
        call sprintf
        lea edx, [esp + 0xcc]
        add esp, 8
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        push ecx
        push edx
        call Font_GetTextWidth
        add esp, 8
        push 0
        push 0x50
        push eax
        push 1
        push 0x32
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        mov ecx, dword ptr [g_resetWord54F988]
        push 0x5c
        push 0x40
        test ecx, ecx
        jne results_43af00
        mov eax, dword ptr [g_SystemFonts + 0x4]
        jmp results_43af05
    results_43af00:
        mov eax, dword ptr [g_SystemFonts]
    results_43af05:
        lea ecx, [esp + 0xa4]
        push eax
        push ecx
        call Font_DrawText
        add esp, 0x10
        mov eax, dword ptr [g_resetWord54F988]
        cmp eax, 1
        nop
        push 0x6f
        push 0x40
        jne results_43af2c
        mov eax, dword ptr [g_SystemFonts + 0x4]
        jmp results_43af31
    results_43af2c:
        mov eax, dword ptr [g_SystemFonts]
    results_43af31:
        lea ecx, [esp + 0xcc]
        push eax
        push ecx
        call Font_DrawText
        lea ecx, [esp + 0xac]
        add esp, 0x10
        mov eax, dword ptr [g_SystemFonts + 0x4]
        xor ebp, ebp
        push eax
        push ecx
        call Font_GetTextWidth
        add esp, 8
        mov ecx, dword ptr [g_ChampionshipCredits]
        cmp ecx, ebp
        jle results_43af9d
        lea ebx, [eax + 0x5a]
        mov edi, 0x5800
        shl ebx, 8
    results_43af6f:
        lea eax, [esp + 0x10]
        push 0
        push eax
        mov ecx, dword ptr [g_pCreditIconSprite]
        push ecx
        inc ebp
        mov dword ptr [esp + 0x1c], ebx
        mov dword ptr [esp + 0x20], edi
        add ebx, 0x1900
        call Gfx_DrawDispatch
        add esp, 0xc
        mov eax, dword ptr [g_ChampionshipCredits]
        cmp ebp, eax
        jl results_43af6f
    results_43af9d:
        mov eax, dword ptr [g_pShadeTable5DFE64]
        push 8
        mov ecx, dword ptr [g_gameHeight563C10]
        mov edx, dword ptr [g_gameWidth553000]
        push ecx
        mov dword ptr [g_spriteRenderLookup], eax
        push edx
        push edx
        push offset g_gameSurfaceBuffer563DB0
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov ecx, dword ptr [g_gameWidth553000]
        mov edx, dword ptr [g_pShadeTable5DFE64]
        mov eax, dword ptr [g_gameHeight563C10]
        push ecx
        push 0x140
        push edx
        cdq
        sub eax, edx
        sar eax, 1
        sub eax, 0x46
        push eax
        mov eax, ecx
        cdq
        sub eax, edx
        sar eax, 1
        sub eax, 0xa0
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push eax
        push offset g_gameSurfaceBuffer563DB0
        push 0x8c
        push 0x13f
        push 0x1e
        push 0
        push ecx
        call Race_ShadeBlit
        add esp, 0x2c
        jmp results_43b7d3
    results_43b01a:
        cmp eax, 1
        jne results_43b7d3
        mov eax, dword ptr [g_gameWidth553000]
        fild dword ptr [g_gameHeight563C10]
        cdq
        fmul qword ptr [g_resultsAwardScale]
        sub eax, edx
        sar eax, 1
        sub eax, 0x6c
        shl eax, 8
        mov dword ptr [esp + 0x10], eax
        call _ftol
        mov ecx, dword ptr [g_pGameRacerStates]
        mov dword ptr [esp + 0x14], eax
        mov edx, dword ptr [ecx + 0x5d4]
        /* Shared binary32 award scale and zero angle; music phase publishes only after the native call. */
        mov dword ptr [g_hudFinishTransform + 4], 0
        mov dword ptr [esp + 0x20], edx
        fild dword ptr [esp + 0x20]
        fmul qword ptr [g_resultsPanelScale]
        fstp dword ptr [g_hudFinishTransform]
        mov ebx, dword ptr [g_resetWord563CE0]
        test ebx, ebx
        jne results_43b094
        push 8
        call Audio_PlayCDTrack
        mov dword ptr [g_resetWord563CE0], 1
        add esp, 4
    results_43b094:
        mov eax, dword ptr [g_resultsRankedPlayers]
        test eax, eax
        je results_43b179
        cmp eax, 1
        jne results_43b0b4
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        je results_43b179
    results_43b0b4:
        mov eax, dword ptr [g_resultsRankedPlayers + 0x4]
        test eax, eax
        je results_43b134
        cmp eax, 1
        jne results_43b0cc
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        je results_43b134
    results_43b0cc:
        mov eax, dword ptr [g_resultsRankedPlayers + 0x8]
        test eax, eax
        je results_43b0ec
        cmp eax, 1
        jne results_43b1b0
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne results_43b1b0
    results_43b0ec:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x5d4]
        cmp ecx, 0x19
        jge results_43b11b
        lea eax, [esp + 0x10]
        push offset g_hudFinishTransform
        push eax
        mov ecx, dword ptr [g_raceTrackStyle563CE8]
        lea edx, [ecx + ecx*2]
        mov eax, dword ptr [g_raceHudAlternateHandles + edx*4 + 0x8]
        jmp results_43b1a7
    results_43b11b:
        lea eax, [esp + 0x10]
        push 0
        push eax
        mov ecx, dword ptr [g_raceTrackStyle563CE8]
        lea edx, [ecx + ecx*2]
        mov eax, dword ptr [g_raceHudAlternateHandles + edx*4 + 0x8]
        jmp results_43b1a7
    results_43b134:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x5d4]
        cmp ecx, 0x19
        jge results_43b160
        lea eax, [esp + 0x10]
        push offset g_hudFinishTransform
        push eax
        mov ecx, dword ptr [g_raceTrackStyle563CE8]
        lea edx, [ecx + ecx*2]
        mov eax, dword ptr [g_raceHudAlternateHandles + edx*4 + 0x4]
        jmp results_43b1a7
    results_43b160:
        lea eax, [esp + 0x10]
        push 0
        push eax
        mov ecx, dword ptr [g_raceTrackStyle563CE8]
        lea edx, [ecx + ecx*2]
        mov eax, dword ptr [g_raceHudAlternateHandles + edx*4 + 0x4]
        jmp results_43b1a7
    results_43b179:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x5d4]
        cmp ecx, 0x19
        jge results_43b190
        push offset g_hudFinishTransform
        jmp results_43b192
    results_43b190:
        push 0
    results_43b192:
        lea eax, [esp + 0x14]
        mov ecx, dword ptr [g_raceTrackStyle563CE8]
        push eax
        lea edx, [ecx + ecx*2]
        mov eax, dword ptr [g_raceHudAlternateHandles + edx*4]
    results_43b1a7:
        push eax
        call Gfx_DrawDispatch
        add esp, 0xc
        /* Championship congratulation lines retain native integer-to-extended coordinate conversions. */
    results_43b1b0:
        mov ecx, dword ptr [g_gameSavedSettings + 0x593]
        mov eax, ecx
        shl ecx, 2
        lea edx, [ecx + ecx*2]
        lea eax, [eax + edx*4]
        lea ecx, [eax + eax*4]
        lea eax, [esp + 0x48]
        add ecx, offset g_resultsCongratulations + 0
        push ecx
        push eax
        call sprintf
        fild dword ptr [g_gameHeight563C10]
        add esp, 8
        fmul qword ptr [g_resultsTextScale]
        fsub qword ptr [g_resultsTextTop]
        call _ftol
        push eax
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        sar eax, 1
        lea edx, [esp + 0x4c]
        sub eax, 0x44
        push eax
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        mov ecx, eax
        shl eax, 2
        lea edx, [eax + eax*2]
        lea ecx, [ecx + edx*4]
        lea eax, [ecx + ecx*4]
        lea ecx, [esp + 0x48]
        add eax, offset g_resultsCongratulations + 35
        push eax
        push ecx
        call sprintf
        fild dword ptr [g_gameHeight563C10]
        add esp, 8
        fmul qword ptr [g_resultsTextScale]
        fsub qword ptr [g_resultsTextSecond]
        call _ftol
        push eax
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        sar eax, 1
        lea edx, [esp + 0x4c]
        sub eax, 0x44
        push eax
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        mov ecx, dword ptr [g_raceTrackStyle563CE8]
        lea eax, [ecx + eax*4]
        add eax, eax
        mov ecx, dword ptr [g_gameSavedSettings + 0x593]
        lea edx, [eax + eax*2]
        lea eax, [edx + edx*4]
        mov edx, ecx
        shl ecx, 2
        add eax, offset g_resultsLeagues
        push eax
        lea eax, [ecx + ecx*2]
        lea edx, [edx + eax*4]
        lea eax, [esp + 0x4c]
        lea ecx, [edx + edx*4]
        add ecx, offset g_resultsCongratulations + 70
        push ecx
        push eax
        call sprintf
        fild dword ptr [g_gameHeight563C10]
        add esp, 0xc
        fmul qword ptr [g_resultsTextScale]
        fsub qword ptr [g_resultsTextThird]
        call _ftol
        push eax
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        sar eax, 1
        lea edx, [esp + 0x4c]
        sub eax, 0x44
        push eax
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_resultsRankedPlayers]
        test ecx, ecx
        jne results_43b32f
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [g_resetSavedPositions563D00]
        mov ecx, dword ptr [eax + 0x3a0]
        mov eax, dword ptr [g_raceGhostStyleScores + RACE_GHOST_SCORE_WORD_OFFSET + ecx*4]
        add eax, edx
        push eax
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        mov ecx, eax
        shl eax, 2
        lea edx, [eax + eax*2]
        lea ecx, [ecx + edx*4]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsCongratulations + 105
        jmp results_43b3a9
    results_43b32f:
        mov eax, dword ptr [g_resultsRankedPlayers + 0x4]
        test eax, eax
        jne results_43b36d
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [g_resetSavedPositions563D00]
        mov ecx, dword ptr [eax + 0x3a0]
        mov eax, dword ptr [g_raceGhostStyleScores + RACE_GHOST_SCORE_WORD_OFFSET + ecx*4]
        add eax, edx
        push eax
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        mov ecx, eax
        shl eax, 2
        lea edx, [eax + eax*2]
        lea ecx, [ecx + edx*4]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsCongratulations + 140
        jmp results_43b3a9
    results_43b36d:
        mov eax, dword ptr [g_resultsRankedPlayers + 0x8]
        test eax, eax
        jne results_43b3b7
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [g_resetSavedPositions563D00]
        mov ecx, dword ptr [eax + 0x3a0]
        mov eax, dword ptr [g_raceGhostStyleScores + RACE_GHOST_SCORE_WORD_OFFSET + ecx*4]
        add eax, edx
        push eax
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        mov ecx, eax
        shl eax, 2
        lea edx, [eax + eax*2]
        lea ecx, [ecx + edx*4]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsCongratulations + 175
    results_43b3a9:
        lea ecx, [esp + 0x4c]
        push eax
        push ecx
        call sprintf
        add esp, 0xc
    results_43b3b7:
        fild dword ptr [g_gameHeight563C10]
        fmul qword ptr [g_resultsTextScale]
        fadd qword ptr [g_resultsTextFourth]
        call _ftol
        push eax
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        sar eax, 1
        lea edx, [esp + 0x4c]
        sub eax, 0x44
        push eax
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [ecx + 0x3a0]
        mov ecx, dword ptr [g_gameSavedSettings + 0x593]
        mov ebx, dword ptr [g_resetSavedPositions563D00]
        mov eax, dword ptr [g_raceGhostStyleScores + RACE_GHOST_SCORE_WORD_OFFSET + edx*4]
        add eax, ebx
        push eax
        mov eax, ecx
        shl ecx, 2
        lea edx, [ecx + ecx*2]
        lea eax, [eax + edx*4]
        lea ecx, [eax + eax*4]
        lea eax, [esp + 0x4c]
        add ecx, offset g_resultsCongratulations + 210
        push ecx
        push eax
        call sprintf
        fild dword ptr [g_gameHeight563C10]
        add esp, 0xc
        fmul qword ptr [g_resultsTextScale]
        fadd qword ptr [g_resultsTextFifth]
        call _ftol
        push eax
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        sar eax, 1
        lea edx, [esp + 0x4c]
        sub eax, 0x44
        push eax
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_IsSplitScreen]
        test ecx, ecx
        jne results_43b5f5
        mov eax, dword ptr [g_resultsRankedPlayers]
        test eax, eax
        je results_43b544
        cmp eax, 1
        jne results_43b498
        cmp ecx, 1
        je results_43b544
    results_43b498:
        mov eax, dword ptr [g_SystemFonts + 0x1c]
        lea ecx, [eax + eax*4]
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_gameSavedSettings + 0x593]
        shl eax, 6
        mov edx, ecx
        shl ecx, 3
        sub ecx, edx
        mov dword ptr [g_fonts + eax + 4], 1
        lea eax, [ecx + ecx*4]
        lea ecx, [esp + 0x48]
        lea edx, [g_resultsGoldRequired + eax*2]
        push edx
        push ecx
        call sprintf
        fild dword ptr [g_gameHeight563C10]
        add esp, 8
        fmul qword ptr [g_resultsTextScale]
        fadd qword ptr [g_resultsGoldFirst]
        call _ftol
        push eax
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        lea edx, [esp + 0x4c]
        sar eax, 1
        push eax
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        mov ecx, eax
        shl eax, 3
        sub eax, ecx
        lea ecx, [eax + eax*4]
        lea eax, [esp + 0x48]
        lea edx, [g_resultsGoldRequired + ecx*2 + 35]
        push edx
        push eax
        call sprintf
        fild dword ptr [g_gameHeight563C10]
        add esp, 8
        fmul qword ptr [g_resultsTextScale]
        fadd qword ptr [g_resultsGoldSecond]
        jmp results_43b5b7
    results_43b544:
        mov eax, dword ptr [g_raceTrackStyle563CE8]
        cmp eax, 3
        jge results_43b5f5
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        mov ecx, dword ptr [g_raceTrackStyle563CE8]
        lea eax, [ecx + eax*4]
        mov ecx, dword ptr [g_gameSavedSettings + 0x593]
        add eax, eax
        lea edx, [eax + eax*2]
        lea eax, [edx + edx*4]
        lea edx, [ecx + ecx*4]
        add eax, offset g_resultsLeagues + 30
        lea ecx, [esp + 0x48]
        push eax
        lea eax, [g_resultsNextLeague + edx*8]
        push eax
        push ecx
        call sprintf
        fild dword ptr [g_gameHeight563C10]
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        fmul qword ptr [g_resultsTextScale]
        lea edx, [ecx + ecx*4]
        fadd qword ptr [g_resultsNextLeagueLine]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 1
    results_43b5b7:
        call _ftol
        push eax
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        lea edx, [esp + 0x4c]
        sar eax, 1
        push eax
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 0
        /* Continue text and six finish RNG slots; no new draw after the final retained position assignments. */
    results_43b5f5:
        mov eax, dword ptr [g_gameResolutionMode]
        test eax, eax
        jne results_43b655
        mov eax, dword ptr [g_SystemFonts + 0x18]
        lea ecx, [eax + eax*4]
        lea eax, [ecx + ecx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 1
        mov eax, dword ptr [g_gameHeight563C10]
        sub eax, 0xa
        mov ecx, dword ptr [g_SystemFonts + 0x18]
        push eax
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        mov edx, dword ptr [g_gameSavedSettings + 0x593]
        sar eax, 1
        push eax
        push ecx
        lea eax, [edx + edx*4]
        lea ecx, [eax + eax*4]
        lea edx, [g_resultsContinue + ecx*2]
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x18]
        jmp results_43b6aa
    results_43b655:
        mov eax, dword ptr [g_SystemFonts + 0x1c]
        lea ecx, [eax + eax*4]
        lea eax, [ecx + ecx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 1
        mov eax, dword ptr [g_gameHeight563C10]
        sub eax, 0x14
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        push eax
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        mov edx, dword ptr [g_gameSavedSettings + 0x593]
        sar eax, 1
        push eax
        push ecx
        lea eax, [edx + edx*4]
        lea ecx, [eax + eax*4]
        lea edx, [g_resultsContinue + ecx*2]
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
    results_43b6aa:
        lea edx, [ecx + ecx*4]
        xor ebx, ebx
        xor edi, edi
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 0
    results_43b6c1:
        mov eax, dword ptr [g_resetHudTimers6192A0 + ebx]
        cmp eax, 0xc
        jle results_43b792
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + 0x5d4]
        cmp ecx, 0x14
        jge results_43b792
        mov eax, dword ptr [g_pGamePlayers]
        mov ebp, dword ptr [eax + 0x2c]
        call Random_GetUnitFloat
        fmul qword ptr [g_resultsParticleRange]
        mov ecx, dword ptr [g_pGamePlayers]
        fsub qword ptr [g_resultsTextTop]
        mov eax, dword ptr [ecx + 0x34]
        sub eax, ebp
        fmul dword ptr [g_hudFinishTransform]
        cdq
        sub eax, edx
        sar eax, 1
        add eax, ebp
        mov dword ptr [esp + 0x20], eax
        fild dword ptr [esp + 0x20]
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [g_hudFinishX + ebx], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_resultsParticleRange]
        mov ecx, dword ptr [g_pGamePlayers]
        fsub qword ptr [g_resultsTextTop]
        mov eax, dword ptr [ecx + 0x38]
        mov edx, dword ptr [ecx + 0x30]
        sub eax, edx
        fmul dword ptr [g_hudFinishTransform]
        cdq
        sub eax, edx
        sar eax, 1
        mov dword ptr [esp + 0x20], eax
        fild dword ptr [esp + 0x20]
        faddp st(1), st(0)
        call _ftol
        mov ecx, dword ptr [g_resetHudTimers6192A0 + ebx]
        mov dword ptr [g_hudFinishY + ebx], eax
        cmp ecx, 0x64
        jl results_43b78c
        call Random_GetUnitFloat
        fmul qword ptr [g_resultsParticleFrames]
        call _ftol
        mov dword ptr [g_resetHudTimers6192A0 + ebx], eax
        jmp results_43b792
    results_43b78c:
        mov dword ptr [g_resetHudTimers6192A0 + ebx], edi
    results_43b792:
        mov eax, dword ptr [g_resetHudTimers6192A0 + ebx]
        cmp eax, 0xd
        jge results_43b7c7
        mov eax, dword ptr [g_hudFinishX + ebx]
        mov dword ptr [g_hudFinishTransform + 4], edi
        mov dword ptr [g_hudFinishTransform], 0x3f000000
        shl eax, 8
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [g_hudFinishY + ebx]
        shl eax, 8
        mov dword ptr [esp + 0x14], eax
    results_43b7c7:
        add ebx, 4
        cmp ebx, 0x18
        jl results_43b6c1
        /* Page8 builds the two-player totals screen using unbounded shared rank/point views. */
    results_43b7d3:
        mov eax, dword ptr [g_PlayerCarChoice]
        cmp eax, 8
        jne results_43c014
        xor eax, eax
    results_43b7e3:
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        inc eax
        cmp eax, 0x25800
        mov byte ptr [ecx + eax - 1], 0
        jl results_43b7e3
        push 8
        mov eax, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x1e0
        push 0x140
        push 0x140
        push eax
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov eax, dword ptr [g_pGameColorLookup]
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        mov dword ptr [g_spriteRenderLookup], eax
        push ecx
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        add eax, eax
        xor edi, edi
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsTotalScore
        push eax
        call Font_GetTextWidth
        add esp, 8
        mov ecx, 0x93
        cdq
        push edi
        push 1
        push eax
        push edi
        sub eax, edx
        sar eax, 1
        sub ecx, eax
        push ecx
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        push 0xd
        lea edx, [ecx + ecx*4]
        push 0xa0
        push ecx
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 1
        mov eax, dword ptr [g_gameSavedSettings + 0x593]
        add eax, eax
        lea ecx, [eax + eax*2]
        lea eax, [ecx + ecx*4]
        add eax, offset g_resultsTotalScore
        push eax
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], edi
        xor ecx, ecx
        cmp dword ptr [g_NumRacers], ecx
        jle results_43b90e
        mov edx, dword ptr [g_pGameRacerStates]
        add edx, 0x3a0
    results_43b8dd:
        mov eax, dword ptr [edx]
        mov ebx, dword ptr [g_resetSavedPositions563D00 + edi]
        mov dword ptr [g_resultsRankedPlayers + edi], ecx
        add edi, 4
        mov eax, dword ptr [g_raceGhostStyleScores + RACE_GHOST_SCORE_WORD_OFFSET + eax*4]
        add edx, 0x484c
        add eax, ebx
        inc ecx
        mov ebp, dword ptr [g_NumRacers]
        mov dword ptr [g_resultsTotalPoints - 4 + edi], eax
        cmp ebp, ecx
        jg results_43b8dd
    results_43b90e:
        mov ebx, dword ptr [g_NumRacers]
        test ebx, ebx
        jl results_43b965
    results_43b918:
        mov eax, dword ptr [g_NumRacers]
        cmp eax, 1
        jle results_43b962
        mov ebp, 4
        dec eax
    results_43b928:
        mov ecx, dword ptr [g_resultsTotalPoints - 4 + ebp]
        mov edi, dword ptr [g_resultsTotalPoints + ebp]
        cmp ecx, edi
        jge results_43b95c
        mov edx, dword ptr [g_resultsRankedPlayers + ebp]
        mov dword ptr [g_resultsTotalPoints + ebp], ecx
        mov ecx, dword ptr [g_resultsRankedPlayers - 4 + ebp]
        mov dword ptr [g_resultsTotalPoints - 4 + ebp], edi
        mov dword ptr [g_resultsRankedPlayers + ebp], ecx
        mov dword ptr [g_resultsRankedPlayers - 4 + ebp], edx
    results_43b95c:
        add ebp, 4
        dec eax
        jne results_43b928
    results_43b962:
        dec ebx
        jns results_43b918
    results_43b965:
        mov eax, dword ptr [g_gameHeight563C10]
        cdq
        sub eax, edx
        sar eax, 1
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [g_gameHeight563C10]
        cdq
        and edx, 7
        mov ebx, dword ptr [g_resetSavedPositions563D00 + 4]
        add eax, edx
        sar eax, 3
        mov dword ptr [esp + 0x44], eax
        mov eax, dword ptr [g_pGameRacerStates]
        mov ebp, dword ptr [g_resetSavedPositions563D00]
        mov edx, dword ptr [eax + 0x4bec]
        mov ecx, dword ptr [g_raceGhostStyleScores + RACE_GHOST_SCORE_WORD_OFFSET + edx*4]
        mov edx, dword ptr [eax + 0x3a0]
        add ecx, ebx
        mov eax, dword ptr [g_raceGhostStyleScores + RACE_GHOST_SCORE_WORD_OFFSET + edx*4]
        add eax, ebp
        cmp ecx, eax
        jg results_43b9c1
        xor edi, edi
        mov ebx, 1
        jmp results_43b9c8
    results_43b9c1:
        mov edi, 1
        xor ebx, ebx
    results_43b9c8:
        mov eax, dword ptr [g_resultsRankedPlayers]
        cmp eax, edi
        jne results_43b9d5
        xor ebp, ebp
        jmp results_43ba27
    results_43b9d5:
        mov eax, dword ptr [g_resultsRankedPlayers + 0x4]
        cmp eax, edi
        jne results_43b9e5
        mov ebp, 1
        jmp results_43ba27
    results_43b9e5:
        mov eax, dword ptr [g_resultsRankedPlayers + 0x8]
        cmp eax, edi
        jne results_43b9f5
        mov ebp, 2
        jmp results_43ba27
    results_43b9f5:
        mov eax, dword ptr [g_resultsRankedPlayers + 0xc]
        cmp eax, edi
        jne results_43ba05
        mov ebp, 3
        jmp results_43ba27
    results_43ba05:
        mov eax, dword ptr [g_resultsRankedPlayers + 0x10]
        cmp eax, edi
        jne results_43ba15
        mov ebp, 4
        jmp results_43ba27
    results_43ba15:
        mov eax, dword ptr [g_resultsRankedPlayers + 0x14]
        mov ebp, 5
        cmp eax, edi
        je results_43ba27
        mov ebp, dword ptr [esp + 0x48]
    results_43ba27:
        mov eax, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esp + 0x44]
        sub eax, ecx
        mov edx, dword ptr [g_gameResolutionMode]
        mov dword ptr [esp + 0x10], 0x2800
        mov dword ptr [g_hudFinishTransform], 0x3f000000
        mov dword ptr [esp + 0x20], eax
        sub eax, 0xd
        shl eax, 8
        test edx, edx
        mov dword ptr [esp + 0x14], eax
        je results_43ba65
        mov dword ptr [g_hudFinishTransform], 0x3f800000
    results_43ba65:
        mov dword ptr [g_hudFinishTransform + 4], 0
        cmp ebp, 3
        jge results_43ba99
        lea eax, [esp + 0x10]
        push offset g_hudFinishTransform
        push eax
        mov ecx, dword ptr [g_raceTrackStyle563CE8]
        lea eax, [ecx + ecx*2]
        add eax, ebp
        mov ecx, dword ptr [g_raceHudAlternateHandles + eax*4]
        push ecx
        call Gfx_DrawDispatch
        add esp, 0xc
    results_43ba99:
        lea ecx, [esp + 0x10]
        push 0
        push ecx
        mov edx, dword ptr [g_raceHudResultHandles + ebp*4]
        mov dword ptr [esp + 0x18], 0x4600
        mov eax, dword ptr [esp + 0x28]
        push edx
        sub eax, 0xf
        shl eax, 8
        mov dword ptr [esp + 0x20], eax
        call Gfx_DrawDispatch
        mov eax, dword ptr [esp + 0x2c]
        add esp, 0xc
        sub eax, 0x17
        nop
        push 0
        push eax
        push 0x2d
        push 0
        push 0x64
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        lea ecx, [edi + edi*8]
        mov edx, dword ptr [g_pGamePlayers]
        lea eax, [edi + ecx*2]
        lea ecx, [esp + 0x48]
        lea eax, [edx + eax*4]
        add eax, 0x3c
        push eax
        push offset g_logStringFormat
        push ecx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        lea edx, [esp + 0x48]
        mov dword ptr [g_fonts + eax + 4], 1
        mov eax, dword ptr [esp + 0x20]
        sub eax, 0xb
        push eax
        push 0x87
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 0
        mov eax, edi
        shl eax, 8
        add eax, edi
        lea ecx, [eax + eax*8]
        lea edx, [edi + ecx*2]
        mov ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ecx + edx*4 + 0x3a0]
        mov ecx, dword ptr [g_resetSavedPositions563D00 + edi*4]
        mov edx, dword ptr [g_gameSavedSettings + 0x593]
        mov eax, dword ptr [g_raceGhostStyleScores + RACE_GHOST_SCORE_WORD_OFFSET + eax*4]
        add eax, ecx
        lea ecx, [esp + 0x48]
        push eax
        lea eax, [edx + edx*2]
        lea eax, [eax + eax*4]
        add eax, offset g_resultsPointsFormat
        push eax
        push ecx
        call sprintf
        lea edx, [esp + 0x54]
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        push ecx
        push edx
        call Font_GetTextWidth
        add esp, 8
        mov edi, eax
        mov eax, dword ptr [esp + 0x20]
        push 0
        sub eax, 0x17
        push eax
        push edi
        push 0
        push 0xaf
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 1
        mov eax, dword ptr [esp + 0x20]
        sub eax, 0xb
        push eax
        mov eax, edi
        cdq
        sub eax, edx
        lea edx, [esp + 0x4c]
        sar eax, 1
        add eax, 0xbc
        push eax
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 0
        cmp dword ptr [g_resultsRankedPlayers], ebx
        jne results_43bc5e
        xor ebp, ebp
        jmp results_43bcac
    results_43bc5e:
        mov eax, dword ptr [g_resultsRankedPlayers + 0x4]
        cmp eax, ebx
        jne results_43bc6e
        mov ebp, 1
        jmp results_43bcac
    results_43bc6e:
        mov eax, dword ptr [g_resultsRankedPlayers + 0x8]
        cmp eax, ebx
        jne results_43bc7e
        mov ebp, 2
        jmp results_43bcac
    results_43bc7e:
        mov eax, dword ptr [g_resultsRankedPlayers + 0xc]
        cmp eax, ebx
        jne results_43bc8e
        mov ebp, 3
        jmp results_43bcac
    results_43bc8e:
        mov eax, dword ptr [g_resultsRankedPlayers + 0x10]
        cmp eax, ebx
        jne results_43bc9e
        mov ebp, 4
        jmp results_43bcac
    results_43bc9e:
        mov eax, dword ptr [g_resultsRankedPlayers + 0x14]
        cmp eax, ebx
        jne results_43bcac
        mov ebp, 5
    results_43bcac:
        mov ecx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x10], 0x2800
        lea eax, [eax + ecx + 0x19]
        mov edx, dword ptr [g_gameResolutionMode]
        mov dword ptr [g_hudFinishTransform], 0x3f000000
        shl eax, 8
        test edx, edx
        mov dword ptr [esp + 0x14], eax
        je results_43bce5
        mov dword ptr [g_hudFinishTransform], 0x3f800000
    results_43bce5:
        mov dword ptr [g_hudFinishTransform + 4], 0
        cmp ebp, 3
        jge results_43bd19
        lea eax, [esp + 0x10]
        push offset g_hudFinishTransform
        push eax
        mov ecx, dword ptr [g_raceTrackStyle563CE8]
        lea eax, [ecx + ecx*2]
        add eax, ebp
        mov ecx, dword ptr [g_raceHudAlternateHandles + eax*4]
        push ecx
        call Gfx_DrawDispatch
        add esp, 0xc
    results_43bd19:
        mov ecx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x10], 0x4600
        lea eax, [eax + ecx + 0xf]
        xor edi, edi
        shl eax, 8
        push edi
        lea ecx, [esp + 0x14]
        mov dword ptr [esp + 0x18], eax
        push ecx
        mov eax, dword ptr [g_raceHudResultHandles + ebp*4]
        push eax
        call Gfx_DrawDispatch
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [esp + 0x50]
        add esp, 0xc
        lea eax, [edx + ecx + 7]
        mov dword ptr [esp + 0x20], eax
        push edi
        push eax
        push 0x2d
        push edi
        push 0x64
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push ecx
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        lea ecx, [ebx + ebx*8]
        mov edx, dword ptr [g_pGamePlayers]
        lea eax, [ebx + ecx*2]
        lea ecx, [esp + 0x48]
        lea eax, [edx + eax*4]
        add eax, 0x3c
        push eax
        push offset g_logStringFormat
        push ecx
        call sprintf
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        mov ecx, dword ptr [esp + 0x1c]
        lea eax, [edx + edx*4]
        mov edx, dword ptr [esp + 0x44]
        shl eax, 6
        nop
        lea ebp, [edx + ecx + 0x13]
        lea ecx, [esp + 0x48]
        mov dword ptr [g_fonts + eax + 4], 1
        push ebp
        mov eax, dword ptr [g_SystemFonts + 0x4]
        push 0x87
        push eax
        push ecx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], edi
        mov eax, ebx
        shl eax, 8
        add eax, ebx
        lea ecx, [eax + eax*8]
        lea edx, [ebx + ecx*2]
        mov ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ecx + edx*4 + 0x3a0]
        mov ecx, dword ptr [g_resetSavedPositions563D00 + ebx*4]
        mov edx, dword ptr [g_gameSavedSettings + 0x593]
        mov eax, dword ptr [g_raceGhostStyleScores + RACE_GHOST_SCORE_WORD_OFFSET + eax*4]
        add eax, ecx
        lea ecx, [esp + 0x48]
        push eax
        lea eax, [edx + edx*2]
        lea eax, [eax + eax*4]
        add eax, offset g_resultsPointsFormat
        push eax
        push ecx
        call sprintf
        lea edx, [esp + 0x54]
        add esp, 0xc
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        push ecx
        push edx
        call Font_GetTextWidth
        mov ecx, dword ptr [esp + 0x28]
        add esp, 8
        mov ebx, eax
        nop
        push edi
        push ecx
        push ebx
        push edi
        push 0xaf
        call Menu_AddBackgroundNode
        add esp, 0x14
        mov eax, dword ptr [g_pGameSurfaceBuffer563D40]
        push 0x140
        push eax
        call Menu_DrawBackground
        add esp, 8
        call Menu_ClearBackgroundNodes
        mov eax, dword ptr [g_SystemFonts + 0x4]
        push ebp
        lea ecx, [eax + eax*4]
        lea eax, [ecx + ecx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 1
        mov eax, ebx
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        cdq
        sub eax, edx
        lea edx, [esp + 0x4c]
        sar eax, 1
        add eax, 0xbc
        push eax
        push ecx
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x4]
        push 8
        lea edx, [ecx + ecx*4]
        mov ecx, dword ptr [g_gameHeight563C10]
        push ecx
        nop
        lea eax, [edx + edx*4]
        mov edx, dword ptr [g_gameWidth553000]
        shl eax, 6
        push edx
        push edx
        push offset g_gameSurfaceBuffer563DB0
        mov dword ptr [g_fonts + eax + 4], edi
        call Gfx_ConfigureDispatch
        add esp, 0x14
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        mov edx, dword ptr [g_gameWidth553000]
        mov dword ptr [g_spriteRenderLookup], ecx
        push edx
        mov eax, edx
        cdq
        push 0x140
        sub eax, edx
        sar eax, 1
        push ecx
        push edi
        sub eax, 0xa0
        push eax
        mov edx, dword ptr [g_gameHeight563C10]
        push offset g_gameSurfaceBuffer563DB0
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push edx
        push 0x140
        push edi
        push edi
        push ecx
        call Race_ShadeBlit
        add esp, 0x2c
        mov ecx, dword ptr [g_gameResolutionMode]
        cmp ecx, edi
        jne results_43bfac
        mov eax, dword ptr [g_SystemFonts + 0x18]
        lea ecx, [eax + eax*4]
        lea eax, [ecx + ecx*4]
        mov ecx, dword ptr [g_SystemFonts + 0x18]
        shl eax, 6
        mov edx, dword ptr [g_gameSavedSettings + 0x593]
        mov dword ptr [g_fonts + eax + 4], 1
        mov eax, dword ptr [g_gameHeight563C10]
        sub eax, 0xa
        push eax
        push 0xa0
        push ecx
        lea eax, [edx + edx*4]
        lea ecx, [eax + eax*4]
        lea edx, [g_resultsContinue + ecx*2]
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x18]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], edi
        jmp results_43c014
    results_43bfac:
        mov eax, dword ptr [g_SystemFonts + 0x1c]
        lea ecx, [eax + eax*4]
        lea eax, [ecx + ecx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 1
        mov eax, dword ptr [g_gameHeight563C10]
        sub eax, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        push eax
        mov eax, dword ptr [g_gameWidth553000]
        cdq
        sub eax, edx
        mov edx, dword ptr [g_gameSavedSettings + 0x593]
        sar eax, 1
        push eax
        push ecx
        lea eax, [edx + edx*4]
        lea ecx, [eax + eax*4]
        lea edx, [g_resultsContinue + ecx*2]
        push edx
        call Font_DrawText
        add esp, 0x10
        mov ecx, dword ptr [g_SystemFonts + 0x1c]
        lea edx, [ecx + ecx*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        mov dword ptr [g_fonts + eax + 4], 0
        /* Result rows include the original ghost row once the centisecond limit is reached. */
    results_43c014:
        mov ebp, dword ptr [g_NumRacers]
        mov eax, dword ptr [g_raceOrderingModeFlag553068]
        cmp eax, 1
        jne results_43c047
        mov ecx, 0x64
        mov eax, dword ptr [g_ghostBestTime525E44]
        cdq
        idiv ecx
        mov dword ptr [esp + 0x20], eax
        fild dword ptr [esp + 0x20]
        fcomp qword ptr [g_raceTime553090]
        fnstsw ax
        test ah, 0x41
        je results_43c047
        inc ebp
    results_43c047:
        xor ebx, ebx
        test ebp, ebp
        jle results_43c35f
        mov edi, 0x57
        sub esi, 0x1a
    results_43c059:
        xor eax, eax
        mov ecx, dword ptr [g_NumRacers]
        cmp ecx, eax
        jle results_43c089
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, 0x3a0
    results_43c071:
        mov edx, dword ptr [ecx]
        sub edx, ebx
        cmp edx, 1
        je results_43c089
        add ecx, 0x484c
        inc eax
        cmp dword ptr [g_NumRacers], eax
        jg results_43c071
    results_43c089:
        mov ecx, dword ptr [g_raceOrderingModeFlag553068]
        cmp ecx, 1
        jne results_43c0a0
        mov ecx, dword ptr [g_NumRacers]
        cmp ecx, eax
        jne results_43c0a6
        xor eax, eax
    results_43c0a0:
        cmp dword ptr [g_NumRacers], eax
    results_43c0a6:
        jle results_43c34d
        mov eax, dword ptr [g_PlayerCarChoice]
        test eax, eax
        jle results_43c34d
        cmp eax, 6
        jge results_43c34d
        mov eax, dword ptr [g_resetWord54F978]
        cmp eax, 1
        jne results_43c34d
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 3
        mov eax, dword ptr [g_resetRacePosition54F9D0]
        je results_43c270
        cmp eax, ebx
        jne results_43c11d
        mov eax, dword ptr [g_gameWidth553000]
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        cdq
        push eax
        push 0x140
        push ecx
        sub eax, edx
        sar eax, 1
        push esi
        sub eax, 0xa0
        mov edx, dword ptr [g_resetTurbo5DB038]
        push eax
        lea ecx, [edi - 0x36]
        push offset g_gameSurfaceBuffer563DB0
        push edi
        push edx
        push ecx
        push 0
        jmp results_43c33f
    results_43c11d:
        jle results_43c34d
        mov eax, dword ptr [g_PlayerCarChoice]
        cmp eax, 1
        jne results_43c1c7
        mov eax, dword ptr [g_gameWidth553000]
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        cdq
        test bl, 1
        push eax
        push 0x140
        push ecx
        push esi
        jne results_43c164
        sub eax, edx
        lea edx, [edi - 0x36]
        sar eax, 1
        sub eax, 0xa0
        push eax
        push offset g_gameSurfaceBuffer563DB0
        push edi
        push 0x32
        push edx
        push 0
        jmp results_43c180
    results_43c164:
        sub eax, edx
        lea edx, [edi - 0x36]
        sar eax, 1
        add eax, 0x6e
        push eax
        push offset g_gameSurfaceBuffer563DB0
        push edi
        push 0x140
        push edx
        push 0x10e
    results_43c180:
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push ecx
        call Race_ShadeBlit
        add esp, 0x2c
        mov eax, dword ptr [g_gameWidth553000]
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        lea edx, [esi + 0xf]
        push eax
        push 0x140
        push ecx
        push edx
        cdq
        sub eax, edx
        lea ecx, [edi - 0xf]
        sar eax, 1
        lea edx, [edi - 0x27]
        sub eax, 0x6e
        push eax
        push offset g_gameSurfaceBuffer563DB0
        push ecx
        push 0x10e
        push edx
        push 0x32
        jmp results_43c33f
    results_43c1c7:
        mov eax, dword ptr [g_PlayerCarChoice]
        cmp eax, 3
        je results_43c1da
        cmp eax, 5
        jne results_43c34d
    results_43c1da:
        mov eax, dword ptr [g_gameWidth553000]
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        cdq
        test bl, 1
        push eax
        push 0x140
        push ecx
        push esi
        jne results_43c20d
        sub eax, edx
        lea edx, [edi - 0x36]
        sar eax, 1
        sub eax, 0x82
        push eax
        push offset g_gameSurfaceBuffer563DB0
        push edi
        push 0x50
        push edx
        push 0x1e
        jmp results_43c229
    results_43c20d:
        sub eax, edx
        lea edx, [edi - 0x36]
        sar eax, 1
        add eax, 0x4d
        push eax
        push offset g_gameSurfaceBuffer563DB0
        push edi
        push 0x122
        push edx
        push 0xed
    results_43c229:
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push ecx
        call Race_ShadeBlit
        add esp, 0x2c
        mov eax, dword ptr [g_gameWidth553000]
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        lea edx, [esi + 0xf]
        push eax
        push 0x140
        push ecx
        push edx
        cdq
        sub eax, edx
        lea ecx, [edi - 0xf]
        sar eax, 1
        lea edx, [edi - 0x27]
        sub eax, 0x50
        push eax
        push offset g_gameSurfaceBuffer563DB0
        push ecx
        push 0xed
        push edx
        push 0x50
        jmp results_43c33f
    results_43c270:
        cmp eax, ebx
        jne results_43c2aa
        mov eax, dword ptr [g_gameWidth553000]
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        cdq
        push eax
        push 0x140
        push ecx
        sub eax, edx
        sar eax, 1
        push esi
        sub eax, 0xa0
        mov edx, dword ptr [g_resetTurbo5DB038]
        push eax
        lea ecx, [edi - 0x36]
        push offset g_gameSurfaceBuffer563DB0
        push edi
        push edx
        push ecx
        push 0
        jmp results_43c33f
    results_43c2aa:
        jge results_43c34d
        mov eax, dword ptr [g_gameWidth553000]
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        cdq
        test bl, 1
        push eax
        push 0x140
        push ecx
        push esi
        jne results_43c2e1
        sub eax, edx
        lea edx, [edi - 0x36]
        sar eax, 1
        sub eax, 0x69
        push eax
        push offset g_gameSurfaceBuffer563DB0
        push edi
        push 0x73
        push edx
        push 0x37
        jmp results_43c2fd
    results_43c2e1:
        sub eax, edx
        lea edx, [edi - 0x36]
        sar eax, 1
        add eax, 0x2d
        push eax
        push offset g_gameSurfaceBuffer563DB0
        push edi
        push 0x109
        push edx
        push 0xcd
    results_43c2fd:
        mov ecx, dword ptr [g_pGameSurfaceBuffer563D40]
        push ecx
        call Race_ShadeBlit
        add esp, 0x2c
        mov eax, dword ptr [g_gameWidth553000]
        mov ecx, dword ptr [g_pShadeTable5DFE64]
        lea edx, [esi + 0xf]
        push eax
        push 0x140
        push ecx
        push edx
        cdq
        sub eax, edx
        lea ecx, [edi - 0xf]
        sar eax, 1
        lea edx, [edi - 0x27]
        sub eax, 0x37
        push eax
        push offset g_gameSurfaceBuffer563DB0
        push ecx
        push 0xd7
        push edx
        push 0x69
    results_43c33f:
        mov eax, dword ptr [g_pGameSurfaceBuffer563D40]
        push eax
        call Race_ShadeBlit
        add esp, 0x2c
    results_43c34d:
        add edi, 0x3c
        mov eax, dword ptr [esp + 0x7c]
        add esi, eax
        inc ebx
        cmp ebp, ebx
        jg results_43c059
        /* Network2 suppresses prompt child; other states call the actual complete3C3C0 source. */
    results_43c35f:
        mov eax, dword ptr [g_raceNetworkState]
        cmp eax, 2
        je results_43c36e
        call sub_0043C3C0
        /* Restore all eight raster-context fields. Native return is height-1, not a new Boolean. */
    results_43c36e:
        mov eax, dword ptr [g_lisaDrawCommands]
        mov ecx, dword ptr [g_pActiveTAB]
        mov dword ptr [g_menuRasterContext], eax
        mov dword ptr [g_menuRasterContext + 0xc], ecx
        mov eax, offset g_gameSurfaceBuffer563DB0
        mov dword ptr [g_menuRasterContext + 0x4], eax
        mov dword ptr [g_menuRasterContext + 0x8], eax
        xor eax, eax
        mov dword ptr [g_menuRasterContext + 0x10], eax
        mov dword ptr [g_menuRasterContext + 0x14], eax
        mov eax, dword ptr [g_gameWidth553000]
        pop ebp
        dec eax
        pop edi
        pop esi
        mov dword ptr [g_menuRasterContext + 0x18], eax
        mov eax, dword ptr [g_gameHeight563C10]
        pop ebx
        dec eax
        add esp, 0xdc
        mov dword ptr [g_menuRasterContext + 0x1c], eax
        ret
    }
}
