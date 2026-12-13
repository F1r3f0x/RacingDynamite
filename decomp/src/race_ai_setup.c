/* Complete original AI model/name/tuning setup; filename unproven. */
#include "race_ai_setup.h"
#include "track_spline_load.h"
#include "platform.h"
#include "race.h"
#include "input_joystick_controls.h"
#include <stdio.h>
extern char g_logStringFormat[];
int32_t g_raceAiPreferredModels[4][10]={
    {1,3,5,0,2,6,9,4,7,8},
    {6,1,4,8,7,3,9,0,5,2},
    {9,6,1,3,5,4,7,0,8,2},
    {9,6,1,3,5,4,7,0,8,2}
};
int32_t g_raceAiRankAdjustments[4][11]={
    {0,-8,-3,-6,-9,-6,-4,-7,-13,-7,-16},
    {0,-1,3,1,-3,-2,5,-3,-5,0,-5},
    {0,6,8,7,7,6,8,5,2,7,0},
    {0,9,10,9,10,8,12,7,7,10,4}
};
int32_t g_raceAiModelRankIndex[11]={8,3,10,5,4,6,2,7,9,1,0};
#pragma data_seg(".RTEXT$U1")
char g_raceAiModelCodes[11][4]={"COO","BAN","VAC","ENF","RED","BUS","MON","BUG","SMO","VEG","IGN"};
#pragma data_seg()
const double g_raceAiTuningStyleStep=0.19; /* VA00479830 */
const double g_raceAiTuningBase=0.4; /* VA00479838 */
typedef char RaceAiCode4[(sizeof(g_raceAiModelCodes[0])==4)?1:-1];

/* Four saves, four scalar locals and the original unchecked eight-slot view. */
typedef struct RaceAiSetupFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t primary, player_offset, loop_index, occupied_count, occupied[8];
    uint32_t return_address;
} RaceAiSetupFrame;
enum { AI_PRIMARY=offsetof(RaceAiSetupFrame,primary),
    AI_PLAYER=offsetof(RaceAiSetupFrame,player_offset), AI_LOOP=offsetof(RaceAiSetupFrame,loop_index),
    AI_COUNT=offsetof(RaceAiSetupFrame,occupied_count), AI_OCCUPIED=offsetof(RaceAiSetupFrame,occupied),
    AI_LOCALS=offsetof(RaceAiSetupFrame,return_address)-AI_PRIMARY };
typedef char AiFrame_saved_ebp[(offsetof(RaceAiSetupFrame,saved_ebp) == 0) ? 1 : -1];
typedef char AiFrame_saved_edi[(offsetof(RaceAiSetupFrame,saved_edi) == 4) ? 1 : -1];
typedef char AiFrame_saved_esi[(offsetof(RaceAiSetupFrame,saved_esi) == 8) ? 1 : -1];
typedef char AiFrame_saved_ebx[(offsetof(RaceAiSetupFrame,saved_ebx) == 12) ? 1 : -1];
typedef char AiFrame_primary[(offsetof(RaceAiSetupFrame,primary) == 16) ? 1 : -1];
typedef char AiFrame_player_offset[(offsetof(RaceAiSetupFrame,player_offset) == 20) ? 1 : -1];
typedef char AiFrame_loop_index[(offsetof(RaceAiSetupFrame,loop_index) == 24) ? 1 : -1];
typedef char AiFrame_occupied_count[(offsetof(RaceAiSetupFrame,occupied_count) == 28) ? 1 : -1];
typedef char AiFrame_occupied[(offsetof(RaceAiSetupFrame,occupied) == 32) ? 1 : -1];
typedef char AiFrameSize[(sizeof(RaceAiSetupFrame)==68 && AI_LOCALS==48 && offsetof(RaceAiSetupFrame,return_address)==64) ? 1 : -1];
typedef char AiOccupiedSize[(sizeof(((RaceAiSetupFrame *)0)->occupied)==32) ? 1 : -1];
typedef char AiTableWidths[(sizeof(g_raceAiPreferredModels)==160 && sizeof(g_raceAiPreferredModels[0])==40 && sizeof(g_raceAiRankAdjustments)==176 && sizeof(g_raceAiRankAdjustments[0])==44 && sizeof(g_raceAiModelRankIndex)==44) ? 1 : -1];

/* @original sub_004196A0 (IGN_WIN.EXE @ 0x004196A0, original source unknown)
 * @fidelity EXACT
 * Native ordered schedule; see windows_race_setup_native_matching.md.
 */
__declspec(naked)
void sub_004196A0(void)
{
    __asm {
        sub esp, AI_LOCALS
        xor ecx, ecx
        mov eax, dword ptr [g_NumRacers]
        cmp eax, ecx
        push ebx
        push esi
        push edi
        push ebp
        jle short ai_choose_models
        mov edx, dword ptr [g_pGamePlayers]
        lea edi, [esp + AI_OCCUPIED]
        add edx, 4
        mov esi, eax
ai_collect_player:
        mov eax, dword ptr [edx]
        test eax, eax
        je short ai_record_occupied
        cmp eax, 2
        jne short ai_next_occupied
ai_record_occupied:
        mov eax, dword ptr [edx - 4]
        add edi, 4
        inc ecx
        mov dword ptr [edi - 4], eax
ai_next_occupied:
        add edx, 0x4c
        dec esi
        jne short ai_collect_player
ai_choose_models:
        xor eax, eax
        mov edx, 5
        mov ebx, dword ptr [g_NumRacers]
        mov dword ptr [esp + AI_PRIMARY], eax
        mov dword ptr [esp + AI_LOOP], eax
        cmp ebx, eax
        jle ai_begin_names
        mov dword ptr [esp + AI_PLAYER], eax
        mov dword ptr [esp + AI_COUNT], ecx
ai_visit_model:
        mov esi, dword ptr [g_pGamePlayers]
        add esi, dword ptr [esp + AI_PLAYER]
        mov ebx, dword ptr [esi + 4]
        cmp ebx, 1
        jne ai_next_model
        mov edi, 1
        test ecx, ecx
        jle short ai_choose_slot
        lea ebp, [esp + AI_OCCUPIED]
        mov eax, dword ptr [g_raceTrackStyle563CE8]
        mov ebx, dword ptr [esp + AI_PRIMARY]
        lea eax, [eax + eax*4]
        lea eax, [ebx + eax*2]
        mov ebx, dword ptr [g_raceAiPreferredModels + eax*4]
        mov eax, ecx
ai_scan_primary:
        mov ecx, dword ptr [ebp]
        cmp ecx, ebx
        jne short ai_next_primary
        xor edi, edi
ai_next_primary:
        add ebp, 4
        dec eax
        jne short ai_scan_primary
        mov ecx, dword ptr [esp + AI_COUNT]
ai_choose_slot:
        test edi, edi
        jne short ai_store_primary
        xor ebx, ebx
        test ecx, ecx
        jle short ai_store_alternate
        mov eax, dword ptr [g_raceTrackStyle563CE8]
        lea ebp, [eax + eax*4]
        lea edi, [edx + ebp*2]
        lea eax, [g_raceAiPreferredModels + edi*4]
ai_scan_alternate:
        mov edi, dword ptr [eax]
        mov ebp, dword ptr [esp + ebx*4 + AI_OCCUPIED]
        cmp ebp, edi
        jne short ai_next_alternate
        add eax, 4
        inc edx
        mov ebx, 0xffffffff
ai_next_alternate:
        inc ebx
        cmp ebx, ecx
        jl short ai_scan_alternate
ai_store_alternate:
        mov eax, dword ptr [g_raceTrackStyle563CE8]
        inc edx
        lea ebx, [eax + eax*4]
        lea ebp, [edx + ebx*2 - 1]
        mov eax, dword ptr [g_raceAiPreferredModels + ebp*4]
        mov dword ptr [esi], eax
        jmp short ai_advance_primary
ai_store_primary:
        mov eax, dword ptr [g_raceTrackStyle563CE8]
        mov ebx, dword ptr [esp + AI_PRIMARY]
        lea ebp, [eax + eax*4]
        lea eax, [ebx + ebp*2]
        mov ebp, dword ptr [g_raceAiPreferredModels + eax*4]
        mov dword ptr [esi], ebp
ai_advance_primary:
        inc dword ptr [esp + AI_PRIMARY]
ai_next_model:
        mov eax, dword ptr [esp + AI_PLAYER]
        mov ebx, dword ptr [esp + AI_LOOP]
        add eax, 0x4c
        inc ebx
        mov ebp, dword ptr [g_NumRacers]
        mov dword ptr [esp + AI_PLAYER], eax
        mov dword ptr [esp + AI_LOOP], ebx
        cmp ebp, ebx
        jg ai_visit_model
ai_begin_names:
        xor edi, edi
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edi
        jle short ai_begin_tuning
        xor esi, esi
        mov ebx, 1
ai_name_player:
        mov eax, dword ptr [g_pGamePlayers]
        add eax, esi
        cmp dword ptr [eax + 4], ebx
        jne short ai_next_name
        mov ecx, dword ptr [eax]
        add eax, 0x3c
        lea edx, [g_raceAiModelCodes + ecx*4]
        push edx
        push offset g_logStringFormat
        push eax
        call sprintf
        add esp, 0xc
ai_next_name:
        add esi, 0x4c
        inc edi
        cmp dword ptr [g_NumRacers], edi
        jg short ai_name_player
ai_begin_tuning:
        xor edi, edi
        xor edx, edx
        cmp dword ptr [g_NumRacers], edx
        jle ai_return
        xor esi, esi
        xor ecx, ecx
ai_tune_player:
        mov eax, dword ptr [g_pGamePlayers]
        add eax, ecx
        mov ebx, dword ptr [eax + 4]
        cmp ebx, 1
        jne short ai_clear_rank
        mov eax, dword ptr [eax]
        mov ebx, dword ptr [g_raceTrackStyle563CE8]
        mov ebp, ebx
        nop
        lea ebx, [ebx + ebx*4]
        mov eax, dword ptr [g_raceAiModelRankIndex + eax*4]
        lea ebp, [ebp + ebx*2]
        mov ebx, dword ptr [g_pGameRacerStates]
        add eax, ebp
        mov ebp, dword ptr [g_raceAiRankAdjustments + eax*4]
        mov dword ptr [ebx + esi + 0x524], ebp
        mov ebp, dword ptr [g_pGamePlayers]
        fild dword ptr [g_raceTrackStyle563CE8]
        mov eax, dword ptr [ebp + ecx]
        shl eax, 3
        fmul qword ptr [g_raceAiTuningStyleStep]
        fadd qword ptr [g_raceAiTuningBase]
        fstp qword ptr [g_trackSplineModelTuning + 0x28 + eax + eax*8]
        jmp short ai_next_tuning
ai_clear_rank:
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + esi + 0x524], edi
ai_next_tuning:
        add esi, 0x484c
        add ecx, 0x4c
        inc edx
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edx
        jg ai_tune_player
ai_return:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, AI_LOCALS
        ret
    }
}
