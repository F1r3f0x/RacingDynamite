/* Windows per-view weather bounds; original source filename unknown. */
#include "race_weather_bounds.h"
#include "race.h"
#include "platform.h"
#include <stddef.h>

extern int32_t g_CurrentTrackIndex; /* Menu-owned VA 0x00552FC4. */

#pragma pack(push, 1)
typedef struct RaceWeatherRacerView {
    uint8_t opaque_000[0x364];
    int32_t track_position;
} RaceWeatherRacerView;
#pragma pack(pop)
typedef char WeatherPosition364[(offsetof(RaceWeatherRacerView, track_position) == 0x364) ? 1 : -1];

enum { WEATHER_TRACK_POSITION=offsetof(RaceWeatherRacerView,track_position) };

/* @original sub_00434580 (IGN_WIN.EXE @ 0x00434580, original source unknown)
 * @fidelity EXACT
 * Native ordered schedule; see windows_race_setup_native_matching.md.
 */
__declspec(naked)
void sub_00434580(void)
{
    __asm {
        push ebx
        mov eax, dword ptr [g_WeatherType]
        cmp eax, 1
        jne weather_type3_test
        mov eax, dword ptr [g_CurrentTrackIndex]
        test eax, eax
        jne short weather_type1_disable_test
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + ebx*4 + WEATHER_TRACK_POSITION]
        cmp eax, 0x2d
        jle short weather_type1_disable_test
        cmp eax, 0x78
        jge short weather_type1_disable_test
        mov eax, dword ptr [g_ActiveVehicleIndex]
        test eax, eax
        jne short weather_type1_secondary
        mov dword ptr [g_WeatherActive], 1
        jmp short weather_type1_disable_test
weather_type1_secondary:
        mov eax, dword ptr [g_ActiveVehicleIndex]
        cmp eax, 1
        jne short weather_type1_disable_test
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne short weather_type1_disable_test
        mov dword ptr [g_WeatherActive + 0x4], 1
weather_type1_disable_test:
        mov eax, dword ptr [g_WeatherType]
        cmp eax, 1
        jne short weather_type3_test
        mov eax, dword ptr [g_CurrentTrackIndex]
        test eax, eax
        jne short weather_type3_test
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + ebx*4 + WEATHER_TRACK_POSITION]
        cmp eax, 0x2d
        jle short weather_type1_disable
        cmp eax, 0x78
        jl short weather_type3_test
weather_type1_disable:
        mov eax, dword ptr [g_ActiveVehicleIndex]
        test eax, eax
        jne short weather_type1_disable_secondary
        mov dword ptr [g_WeatherActive], 0
        jmp short weather_type3_test
weather_type1_disable_secondary:
        mov eax, dword ptr [g_ActiveVehicleIndex]
        cmp eax, 1
        jne short weather_type3_test
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne short weather_type3_test
        mov dword ptr [g_WeatherActive + 0x4], 0
weather_type3_test:
        mov eax, dword ptr [g_WeatherType]
        cmp eax, 3
        jne weather_type2_test
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 1
        jne short weather_type3_disable_test
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + ebx*4 + WEATHER_TRACK_POSITION]
        cdq
        xor eax, edx
        sub eax, edx
        test eax, eax
        jle short weather_type3_disable_test
        cmp eax, 0x1e
        jge short weather_type3_disable_test
        mov eax, dword ptr [g_ActiveVehicleIndex]
        test eax, eax
        jne short weather_type3_secondary
        mov dword ptr [g_WeatherActive], 1
        jmp short weather_type3_disable_test
weather_type3_secondary:
        mov eax, dword ptr [g_ActiveVehicleIndex]
        cmp eax, 1
        jne short weather_type3_disable_test
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne short weather_type3_disable_test
        mov dword ptr [g_WeatherActive + 0x4], 1
weather_type3_disable_test:
        mov eax, dword ptr [g_WeatherType]
        cmp eax, 3
        jne short weather_type2_test
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 1
        jne short weather_type2_test
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + ebx*4 + WEATHER_TRACK_POSITION]
        cdq
        xor eax, edx
        sub eax, edx
        test eax, eax
        jle short weather_type3_disable
        cmp eax, 0x1e
        jl short weather_type2_test
weather_type3_disable:
        mov eax, dword ptr [g_ActiveVehicleIndex]
        test eax, eax
        jne short weather_type3_disable_secondary
        mov dword ptr [g_WeatherActive], 0
        jmp short weather_type2_test
weather_type3_disable_secondary:
        mov eax, dword ptr [g_ActiveVehicleIndex]
        cmp eax, 1
        jne short weather_type2_test
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne short weather_type2_test
        mov dword ptr [g_WeatherActive + 0x4], 0
weather_type2_test:
        mov eax, dword ptr [g_WeatherType]
        cmp eax, 2
        jne weather_bounds_return
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 4
        jne short weather_type2_disable_test
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + ebx*4 + WEATHER_TRACK_POSITION]
        cdq
        xor eax, edx
        sub eax, edx
        cmp eax, 0x1c
        jle short weather_type2_disable_test
        cmp eax, 0x64
        jge short weather_type2_disable_test
        mov eax, dword ptr [g_ActiveVehicleIndex]
        test eax, eax
        jne short weather_type2_secondary
        mov dword ptr [g_WeatherActive], 1
        jmp short weather_type2_disable_test
weather_type2_secondary:
        mov eax, dword ptr [g_ActiveVehicleIndex]
        cmp eax, 1
        jne short weather_type2_disable_test
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne short weather_type2_disable_test
        mov dword ptr [g_WeatherActive + 0x4], 1
weather_type2_disable_test:
        mov eax, dword ptr [g_WeatherType]
        cmp eax, 2
        jne short weather_bounds_return
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 4
        jne short weather_bounds_return
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [eax + ebx*4 + WEATHER_TRACK_POSITION]
        cdq
        xor eax, edx
        sub eax, edx
        cmp eax, 0x1c
        jle short weather_type2_disable
        cmp eax, 0x64
        jl short weather_bounds_return
weather_type2_disable:
        mov eax, dword ptr [g_ActiveVehicleIndex]
        test eax, eax
        jne short weather_type2_disable_secondary
        mov dword ptr [g_WeatherActive], 0
        pop ebx
        ret
weather_type2_disable_secondary:
        mov eax, dword ptr [g_ActiveVehicleIndex]
        cmp eax, 1
        jne short weather_bounds_return
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne short weather_bounds_return
        mov dword ptr [g_WeatherActive + 0x4], 0
weather_bounds_return:
        pop ebx
        ret
    }
}
