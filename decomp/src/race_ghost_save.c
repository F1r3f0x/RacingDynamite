/* Windows ghost-file completion and championship state; filename unknown. */
#include "race_ghost_save.h"
#include "race.h"
#include "race_ghost_motion.h"
#include "race_state_reset.h"
#include "race_teardown.h"
#include "platform.h"
#include "mem.h"
#include "file.h"
#include "log.h"
#include "crt_exit.h"
#include "crt_float_to_integer.h"
#include <stdio.h>
extern int32_t g_CurrentTrackIndex;
extern char g_raceTrackDisplayName5532A0[12];
extern char g_logStringFormat[];
const double g_ghostSaveSecondsPerCentisecond=0.01; /* VA00479A40 */
const double g_ghostSaveCentisecondsPerSecond=100.0; /* VA00479A48 */
char g_ghostSaveError[]="Error while saving ghostcar!\n"; /* VA004991B0 */
/* Nine authenticated DWORDs at492A24, a consumed physical view, not an
 * inferred allocation bound. Rank0 reads the preceding1.3 high DWORD;
 * ranks7/8 read the following3/7 cells. No new index guard is installed. */
RaceGhostStyleScores g_raceGhostStyleScores={{1.0,1.15,1.3,1.3},{10,7,5,3,2,1,3,7}};
char g_ghostSaveFilenameFormat[]="GHOSTS\\%s.GST"; /* VA00499164, shared loader/saver owner. */

/* @original sub_004222B0 (IGN_WIN.EXE @ 0x004222B0, original source unknown)
 * Native ordered WORD publication and fault/frame schedule. Complete C trials
 * and twelve guarded CPU-context witnesses: windows_race_ghost_save.md.
 */
__declspec(naked)
void sub_004222B0(void)
{
    char filename[52]; /* Existing ESP frame; assembly uses original byte offsets. */
    __asm {
        /* Retain the 52-byte filename frame and four saved registers, including native fault state. */
        sub esp, 0x34
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 2
        nop
        push ebx
        push esi
        push edi
        push ebp
        jne championship_gate
        mov eax, dword ptr [g_variable5530B8]
        test eax, eax
        jne championship_gate
        /* Compare signed stored centiseconds * binary64 0.01 in extended precision; unordered skips. */
        fild dword ptr [g_ghostBestTime525E44]
        mov ecx, dword ptr [g_pGameRacerStates]
        fmul qword ptr [g_ghostSaveSecondsPerCentisecond]
        fcomp qword ptr [ecx + 0x3a4]
        fnstsw ax
        test ah, 0x41
        jne championship_gate
        mov eax, dword ptr [g_raceOrderingTrackIndex552F54]
        cmp eax, 0x5460
        jge allocate_image
        mov ecx, eax
        shl eax, 3
        sub eax, ecx
        lea ecx, [eax*2]
        /* Only six WORDs are filled; the seventh progress WORD remains unchanged. */
    fill_unrecorded_tail:
        mov edx, dword ptr [g_raceOrderingTrackIndex552F54]
        add ecx, 0xe
        mov eax, edx
        shl edx, 3
        sub edx, eax
        mov eax, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov ax, word ptr [eax + edx*2 - 0xe]
        mov edx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov word ptr [edx + ecx - 0xe], ax
        mov edx, dword ptr [g_raceOrderingTrackIndex552F54]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        mov eax, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov ax, word ptr [eax + edx*2 - 0xc]
        mov edx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov word ptr [edx + ecx - 0xc], ax
        mov edx, dword ptr [g_raceOrderingTrackIndex552F54]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        mov eax, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov ax, word ptr [eax + edx*2 - 0xa]
        mov edx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov word ptr [edx + ecx - 0xa], ax
        mov edx, dword ptr [g_raceOrderingTrackIndex552F54]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        mov eax, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov ax, word ptr [eax + edx*2 - 8]
        mov edx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov word ptr [edx + ecx - 8], ax
        mov edx, dword ptr [g_raceOrderingTrackIndex552F54]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        mov eax, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov ax, word ptr [eax + edx*2 - 6]
        mov edx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov word ptr [edx + ecx - 6], ax
        mov edx, dword ptr [g_raceOrderingTrackIndex552F54]
        mov eax, edx
        shl edx, 3
        sub edx, eax
        mov eax, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov ax, word ptr [eax + edx*2 - 4]
        cmp ecx, 0x49d40
        mov edx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov word ptr [edx + ecx - 4], ax
        jl fill_unrecorded_tail
        /* No new pool/allocation guard: original failure behavior is retained. */
    allocate_image:
        push 0
        call Mem_CreatePool
        add esp, 4
        mov esi, eax
        push 0x49d4c
        push esi
        call Mem_Calloc
        add esp, 8
        mov edi, eax
        mov eax, dword ptr [g_pGamePlayers]
        mov ecx, dword ptr [eax]
        mov word ptr [edi], cx
        mov edx, dword ptr [g_CurrentTrackIndex]
        mov word ptr [edi + 2], dx
        mov eax, dword ptr [g_pGameRacerStates]
        /* Original live racer time, private conversion and low WORD publication. */
        fld qword ptr [eax + 0x3a4]
        fmul qword ptr [g_ghostSaveCentisecondsPerSecond]
        call _ftol
        mov word ptr [edi + 4], ax
        lea ecx, [edi + 6]
        mov eax, dword ptr [g_pGamePlayers]
        add eax, 0x3c
        push eax
        push offset g_logStringFormat
        push ecx
        call sprintf
        add esp, 0xc
        lea edx, [edi + 0xa]
        xor ecx, ecx
        /* Serialize all seven WORDs, reloading the shared base before each source read. */
    serialize_record:
        mov eax, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        add edx, 0xe
        mov ax, word ptr [eax + ecx]
        add ecx, 0xe
        mov word ptr [edx - 0xe], ax
        cmp ecx, 0x49d40
        mov ebx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov bp, word ptr [ebx + ecx - 0xc]
        mov word ptr [edx - 0xc], bp
        mov ebx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov ax, word ptr [ebx + ecx - 0xa]
        mov word ptr [edx - 0xa], ax
        mov ebx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov bp, word ptr [ebx + ecx - 8]
        mov word ptr [edx - 8], bp
        mov ebx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov ax, word ptr [ebx + ecx - 6]
        mov word ptr [edx - 6], ax
        mov ebx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov bp, word ptr [ebx + ecx - 4]
        mov word ptr [edx - 4], bp
        mov ebx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        mov ax, word ptr [ebx + ecx - 2]
        mov word ptr [edx - 2], ax
        jl serialize_record
        /* Unbounded filename formatting and the complete 302412-byte image, including zero tail. */
        lea eax, [esp + 0x10]
        push offset g_raceTrackDisplayName5532A0
        push offset g_ghostSaveFilenameFormat
        push eax
        call sprintf
        lea eax, [esp + 0x1c]
        add esp, 0xc
        push 0x49d4c
        push edi
        push eax
        call File_Write
        add esp, 0xc
        test eax, eax
        jne release_pool
        push offset g_ghostSaveError
        call Log_Printf
        add esp, 4
        push 1
        call exit
        add esp, 4
    release_pool:
        push esi
        call Mem_DestroyPool
        add esp, 4
        /* Progress increment wraps at 32 bits before the signed clamp; shared packed settings. */
    championship_gate:
        mov eax, dword ptr [g_gameMode527F6C]
        test eax, eax
        jne save_settings
        mov eax, dword ptr [g_CurrentTrackIndex]
        mov ecx, dword ptr [g_resetTrack619310]
        cmp ecx, eax
        jle save_settings
        mov eax, dword ptr [g_gameSavedSettings + 0xf3]
        inc eax
        mov dword ptr [g_gameSavedSettings + 0xf3], eax
        cmp eax, 6
        jle championship_scores
        mov dword ptr [g_gameSavedSettings + 0xf3], 6
    championship_scores:
        mov eax, dword ptr [g_NumRacers]
        test eax, eax
        jle save_settings
        mov esi, dword ptr [g_pGameRacerStates]
        mov edx, offset g_resetSavedPositions563D00
        add esi, 0x3a0
        mov ecx, eax
        /* Live position reads index the original unguarded physical score view. */
    accumulate_score:
        mov eax, dword ptr [esi]
        mov ebp, dword ptr [edx]
        add esi, 0x484c
        add edx, 4
        add ebp, dword ptr [g_raceGhostStyleScores + RACE_GHOST_SCORE_WORD_OFFSET + eax*4]
        dec ecx
        mov dword ptr [edx - 4], ebp
        jne accumulate_score
        mov eax, dword ptr [g_NumRacers]
        test eax, eax
        jle save_settings
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, offset g_gameSavedSettings + 0x133
        add eax, 0x3a0
        mov ecx, dword ptr [g_NumRacers]
    save_place:
        mov ebx, dword ptr [eax]
        mov esi, 6
        sub esi, ebx
        add eax, 0x484c
        mov dword ptr [edx], esi
        add edx, 4
        dec ecx
        jne save_place
        /* Settings persistence is unconditional unless the fatal save path does not return. */
    save_settings:
        call sub_004225D0
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x34
        ret
    }
}
