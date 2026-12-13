/* Original Windows race-state reset; source filename unknown. */
#include "race_state_reset.h"
#include "race.h"
#include "race_countdown.h"
#include "platform.h"
#include "joystick.h"
#include "mem.h"
#include <stddef.h>

extern volatile int32_t g_variable553280, g_variable553070, g_variable5530B8;
extern volatile int32_t g_variable5532C8;
extern volatile double g_subTickAccumulator54F9A0;
extern volatile double g_cameraTickAccumulator563BD0;
extern volatile double g_cameraTickTimeElapsed563D48;
extern int32_t g_CurrentTrackIndex, g_NumRacers;

/* Native DWORD stores retain the original interleaved double publications. */
typedef char Reset_Dword[(sizeof(uint32_t) == 4) ? 1 : -1];
typedef char Reset_Double[(sizeof(double) == 8) ? 1 : -1];
typedef char Reset_JoystickStride[(sizeof(JoystickDeviceState) == 68) ? 1 : -1];
typedef char Reset_JoystickEnable[(offsetof(JoystickDeviceState, enabled) == 4) ? 1 : -1];

extern volatile uint32_t g_resetShake527F40[2]; /* VA 0x00527F40. */
extern volatile uint32_t g_resetTrack619310; /* VA 0x00619310. */
extern volatile uint32_t g_resetBeep563C38; /* VA 0x00563C38. */
extern volatile uint32_t g_resetWord5285D0; /* VA 0x005285D0. */
extern volatile uint32_t g_resetWords54F948[2]; /* VA 0x0054F948. */
extern volatile uint32_t g_resetWord5DB03C; /* VA 0x005DB03C. */
extern volatile uint32_t g_resetHudPhase552F68[2]; /* VA 0x00552F68. */
extern volatile uint32_t g_resetWord563CE0; /* VA 0x00563CE0. */
extern volatile uint32_t g_resetWord5531B8; /* VA 0x005531B8. */
extern volatile uint32_t g_resetWord54F988; /* VA 0x0054F988. */
extern volatile uint32_t g_resetWord525E2C; /* VA 0x00525E2C. */
extern volatile uint32_t g_resetFinish5531C0[2]; /* VA 0x005531C0. */
extern volatile uint32_t g_resetWord563C64; /* VA 0x00563C64. */
extern volatile uint32_t g_resetMusicVolume552F4C; /* VA 0x00552F4C. */
extern volatile uint32_t g_resetWord54F978; /* VA 0x0054F978. */
extern volatile uint32_t g_resetSavedPositions563D00[8]; /* VA 0x00563D00. */
extern volatile uint32_t g_resetPlayerWords553010[8]; /* VA 0x00553010. */
extern volatile uint32_t g_resetWord563D44; /* VA 0x00563D44. */
extern uint32_t g_resetEliminationCount527F24; /* VA 0x00527F24. */
extern volatile uint32_t g_resetRacePosition54F9D0; /* VA 0x0054F9D0. */
extern volatile uint32_t g_resetTurbo5DB038; /* VA 0x005DB038. */
extern volatile uint32_t g_resetHudTimers6192A0[20]; /* VA 0x006192A0. */


/* @original sub_0041FE60 (IGN_WIN.EXE @ 0x0041FE60, original source unknown)
 * @fidelity EXACT
 * Native ordered schedule; see windows_race_setup_native_matching.md.
 */
__declspec(naked)
void sub_0041FE60(void)
{
    __asm {
        push ebx
        xor eax, eax
        push esi
        mov dword ptr [g_variable553280], eax
        push edi
        mov dword ptr [g_variable553070], eax
        mov ecx, 0xffffffff
        mov dword ptr [g_PlayerCarChoice], eax
        mov dword ptr [g_raceTrialLimitFlag563C60], eax
        mov dword ptr [g_RaceTimer], eax
        mov dword ptr [g_resetShake527F40], ecx
        mov dword ptr [g_resetShake527F40 + 0x4], ecx
        mov edx, dword ptr [g_CurrentTrackIndex]
        mov dword ptr [g_raceOrderingElapsedTime5285D8], eax
        mov dword ptr [g_raceOrderingElapsedTime5285D8 + 0x4], eax
        mov dword ptr [g_resetTrack619310], edx
        mov dword ptr [g_resetBeep563C38], eax
        mov dword ptr [g_resetWord5285D0], eax
        mov dword ptr [g_resetWords54F948], eax
        mov dword ptr [g_subTickAccumulator54F9A0], eax
        mov dword ptr [g_resetWords54F948 + 0x4], eax
        mov dword ptr [g_subTickAccumulator54F9A0 + 0x4], eax
        mov dword ptr [g_resetWord5DB03C], eax
        mov dword ptr [g_leaderVehicle4949A4], eax
        mov dword ptr [g_raceOrderingResetState5530E0], eax
        mov dword ptr [g_racePaused], eax
        mov dword ptr [g_pauseMenuSelection], eax
        mov dword ptr [g_SplitScreenMode], eax
        mov dword ptr [g_resetHudPhase552F68], eax
        mov dword ptr [g_gameNetworkEventCode], eax
        mov dword ptr [g_resetHudPhase552F68 + 0x4], eax
        mov dword ptr [g_resetWord563CE0], eax
        mov dword ptr [g_resetWord5531B8], eax
        mov dword ptr [g_resetWord54F988], eax
        mov dword ptr [g_TimeTrialActive], eax
        mov dword ptr [g_IsAttractDemoMode], eax
        mov dword ptr [g_resetWord525E2C], eax
        mov dword ptr [g_ConfirmationPromptType], eax
        mov dword ptr [g_resetFinish5531C0], eax
        mov dword ptr [g_resetFinish5531C0 + 0x4], eax
        mov dword ptr [g_cameraTickAccumulator563BD0], eax
        mov dword ptr [g_cameraTickTimeElapsed563D48], eax
        mov dword ptr [g_cameraTickAccumulator563BD0 + 0x4], eax
        mov dword ptr [g_cameraTickTimeElapsed563D48 + 0x4], eax
        mov dword ptr [g_variable5532C8], eax
        mov dword ptr [g_resetWord563C64], ecx
        mov dword ptr [g_resetMusicVolume552F4C], 0x64
        mov dword ptr [g_RaceTimer + 0x4], 0xbff00000
        mov dword ptr [g_resetWord54F978], 1
        cmp dword ptr [g_gameMode527F6C], eax
        jne short reset_clear_players
        mov ecx, dword ptr [g_gameSavedSettings + 0xf3]
        cmp ecx, eax
        jne short reset_clear_players
        mov ecx, dword ptr [g_NumRacers]
        cmp ecx, eax
        jle short reset_clear_players
        mov edi, offset g_resetSavedPositions563D00
        rep stosd
reset_clear_players:
        mov edi, offset g_gamePlayerQuitFlags
        xor eax, eax
        mov ecx, 8
        rep stosd
        mov edi, offset g_resetPlayerWords553010
        mov ecx, 8
        rep stosd
        xor esi, esi
        mov eax, dword ptr [g_NumRacers]
        mov ecx, dword ptr [g_gameMode527F6C]
        mov dword ptr [g_resetWord563D44], esi
        mov dword ptr [g_resetEliminationCount527F24], eax
        cmp ecx, 2
        jne short reset_finish_mode
        push 0x49d40
        mov eax, dword ptr [g_variable55307C]
        push eax
        mov dword ptr [g_variable5530B8], esi
        mov dword ptr [g_raceOrderingTrackIndex552F54], esi
        call Mem_Calloc
        add esp, 8
        mov dword ptr [g_pRaceOrderingTrackRecords563D7C], eax
        mov eax, dword ptr [g_variable494980]
        mov ecx, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        add eax, 0x49d40
        cmp ecx, esi
        mov dword ptr [g_variable494980], eax
        jne short reset_finish_mode
        call Mem_FatalOutOfMemory
reset_finish_mode:
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 3
        je short reset_elimination
        xor eax, eax
        mov dword ptr [g_resetRacePosition54F9D0], eax
        mov dword ptr [g_resetTurbo5DB038], eax
        jmp short reset_hud_timers
reset_elimination:
        mov dword ptr [g_resetTurbo5DB038], 0
        mov eax, dword ptr [g_NumRacers]
        dec eax
        mov dword ptr [g_resetRacePosition54F9D0], eax
reset_hud_timers:
        mov eax, offset g_resetHudTimers6192A0
        mov ecx, 0x64
reset_timer_pair:
        mov dword ptr [eax], ecx
        add eax, 4
        cmp eax, offset g_resetHudTimers6192A0 + 0x28
        nop
        mov dword ptr [eax + 0x24], ecx
        jb short reset_timer_pair
        mov eax, dword ptr [g_pGamePlayers]
        mov eax, dword ptr [eax + 8]
        cmp eax, 1
        je short reset_second_device
        cmp eax, 3
        jne short reset_one_joystick
reset_second_device:
        mov eax, dword ptr [g_pGamePlayers]
        mov eax, dword ptr [eax + 0x54]
        cmp eax, 1
        je short reset_two_joysticks
        cmp eax, 3
        je short reset_two_joysticks
reset_one_joystick:
        mov dword ptr [g_joystickDevices + 0x4], 1
        mov dword ptr [g_joystickDevices + 0x48], 0
        pop edi
        pop esi
        pop ebx
        ret
reset_two_joysticks:
        mov eax, 1
        pop edi
        pop esi
        mov dword ptr [g_joystickDevices + 0x4], eax
        pop ebx
        mov dword ptr [g_joystickDevices + 0x48], eax
        ret
    }
}
