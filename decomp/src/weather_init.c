#include "crt_float_to_integer.h"
/* Original Windows weather initialization; original source filename unknown. */
#include "weather_init.h"
#include "race.h"
#include "mem.h"
#include "log.h"
#include "crt_exit.h"
#include <stddef.h>

extern int32_t g_CurrentTrackIndex;

extern volatile uint32_t g_weatherTick563CF4; /* VA 0x00563CF4. */
extern int32_t * volatile g_weatherMesh563C30; /* VA 0x00563C30. */
extern volatile LisaObjectDescriptor * volatile g_weatherDescriptors553030; /* VA 0x00553030. */
extern volatile uint32_t g_weatherWords563D28[2]; /* VA 0x00563D28. */
extern volatile uint32_t g_weatherWords563D38[2]; /* VA 0x00563D38. */
extern volatile uint32_t g_weatherWords525E30[4]; /* VA 0x00525E30. */
extern volatile int32_t g_weatherVoices525E50[2]; /* VA 0x00525E50; observed two-viewport view. */

typedef char Weather_DescriptorSize[(sizeof(LisaObjectDescriptor) == 32) ? 1 : -1];
typedef char Weather_PositionOffset[(offsetof(LisaObjectDescriptor, position_x) == 4) ? 1 : -1];

/* Original writable text at498F78; the final three bytes are opaque zeros. */
typedef struct WeatherErrorText {
    char unsupported_cameras[48];
    char create_failure[33];
    uint8_t opaque_zero[3];
} WeatherErrorText;
WeatherErrorText g_weatherErrorText = {
    "Error, does not support more than 2 cameras!!!\n",
    "Error while creating the weather", {0,0,0}
};
enum { WEATHER_TEXT_CREATE=offsetof(WeatherErrorText,create_failure),
    WEATHER_OBJECT_BYTES=sizeof(LisaObjectDescriptor),
    WEATHER_X=offsetof(LisaObjectDescriptor,position_x),
    WEATHER_Y=offsetof(LisaObjectDescriptor,position_y), WEATHER_Z=offsetof(LisaObjectDescriptor,position_z),
    WEATHER_PX=offsetof(LisaObjectDescriptor,parameter_x), WEATHER_PY=offsetof(LisaObjectDescriptor,parameter_y),
    WEATHER_PZ=offsetof(LisaObjectDescriptor,parameter_z) };
typedef char WeatherTextSize[(sizeof(WeatherErrorText)==84) ? 1 : -1];
typedef char WeatherTextUnsupported[(offsetof(WeatherErrorText,unsupported_cameras)==0 && sizeof(((WeatherErrorText *)0)->unsupported_cameras)==48) ? 1 : -1];
typedef char WeatherTextCreate[(WEATHER_TEXT_CREATE==48 && sizeof(((WeatherErrorText *)0)->create_failure)==33) ? 1 : -1];
typedef char WeatherTextOpaque[(offsetof(WeatherErrorText,opaque_zero)==81 && sizeof(((WeatherErrorText *)0)->opaque_zero)==3) ? 1 : -1];
typedef char WeatherPositions[(WEATHER_X==4 && WEATHER_Y==8 && WEATHER_Z==12) ? 1 : -1];
typedef char WeatherParameters[(WEATHER_PX==16 && WEATHER_PY==20 && WEATHER_PZ==24) ? 1 : -1];

/* @original sub_0041CEA0 (IGN_WIN.EXE @ 0x0041CEA0, original source unknown)
 * @fidelity EXACT
 * Native ordered schedule; see windows_race_setup_native_matching.md.
 */
__declspec(naked)
void sub_0041CEA0(void)
{
    __asm {
        push ebx
        xor eax, eax
        push esi
        mov ecx, dword ptr [g_CurrentTrackIndex]
        push edi
        mov dword ptr [g_weatherTick563CF4], eax
        push ebp
        mov dword ptr [g_WeatherType], eax
        cmp ecx, eax
        jne short weather_select_type2
        mov dword ptr [g_WeatherType], 1
weather_select_type2:
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 4
        jne short weather_select_type3
        mov dword ptr [g_WeatherType], 2
weather_select_type3:
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 1
        jne short weather_test_meshes
        mov dword ptr [g_WeatherType], 3
weather_test_meshes:
        mov eax, dword ptr [g_WeatherType]
        cmp eax, 1
        je short weather_allocate_meshes
        cmp eax, 2
        jne weather_test_sound
weather_allocate_meshes:
        push 0x9c40
        mov eax, dword ptr [g_variable55307C]
        push eax
        call Mem_Calloc
        add esp, 8
        mov dword ptr [g_pRainMesh_P2], eax
        mov eax, dword ptr [g_variable55307C]
        nop
        push 0x9c40
        push eax
        call Mem_Calloc
        add esp, 8
        xor ecx, ecx
        mov edx, dword ptr [g_WeatherViewportCount]
        mov dword ptr [g_weatherMesh563C30], eax
        cmp edx, ecx
        jle short weather_allocate_descriptors
        xor edx, edx
weather_clear_mesh:
        test ecx, ecx
        jne short weather_other_mesh
        mov eax, dword ptr [g_pRainMesh_P2]
        jmp short weather_mesh_zero
weather_other_mesh:
        mov eax, dword ptr [g_weatherMesh563C30]
weather_mesh_zero:
        inc ecx
        mov dword ptr [eax], edx
        mov dword ptr [eax + 4], edx
        mov eax, dword ptr [g_WeatherViewportCount]
        cmp eax, ecx
        jg short weather_clear_mesh
weather_allocate_descriptors:
        mov eax, dword ptr [g_WeatherViewportCount]
        mov ecx, dword ptr [g_variable55307C]
        lea eax, [eax + eax*8]
        shl eax, 5
        push eax
        push ecx
        call Mem_Calloc
        add esp, 8
        mov ecx, dword ptr [g_WeatherViewportCount]
        mov edx, dword ptr [g_variable494980]
        mov dword ptr [g_weatherDescriptors553030], eax
        lea eax, [ecx + ecx*8]
        mov ebx, dword ptr [g_weatherDescriptors553030]
        shl eax, 5
        add edx, eax
        test ebx, ebx
        mov dword ptr [g_variable494980], edx
        jne short weather_begin_viewports
        call Mem_FatalOutOfMemory
weather_begin_viewports:
        xor ebx, ebx
        mov eax, dword ptr [g_WeatherViewportCount]
        cmp eax, ebx
        jle weather_clear_runtime
        xor edi, edi
weather_begin_objects:
        mov esi, 9
        xor ebp, ebp
weather_create_object:
        test ebx, ebx
        jne short weather_create_secondary
        push ebp
        mov eax, dword ptr [g_pRainMesh_P2]
        push 0x3e8
        push ebp
        push 0xc8
        push 2
        push eax
        mov eax, dword ptr [g_weatherDescriptors553030]
        add eax, edi
        push eax
        call Lisa_CreateDynamicObject
        add esp, 0x1c
        cmp eax, -1
        jne short weather_place_object
        push offset g_weatherErrorText + WEATHER_TEXT_CREATE
        jmp short weather_fatal_error
weather_create_secondary:
        cmp ebx, 1
        jne short weather_unsupported_viewport
        push ebp
        mov eax, dword ptr [g_weatherMesh563C30]
        push 0x3e8
        push ebp
        push 0xc8
        push 2
        push eax
        mov eax, dword ptr [g_weatherDescriptors553030]
        add eax, edi
        push eax
        call Lisa_CreateDynamicObject
        add esp, 0x1c
        cmp eax, -1
        jne short weather_place_object
        push offset g_weatherErrorText + WEATHER_TEXT_CREATE
        jmp short weather_fatal_error
weather_unsupported_viewport:
        push offset g_weatherErrorText
weather_fatal_error:
        call Log_Printf
        add esp, 4
        push 1
        call exit
        add esp, 4
weather_place_object:
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax]
        call _ftol
        mov ecx, dword ptr [g_weatherDescriptors553030]
        mov dword ptr [ecx + edi + WEATHER_X], eax
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + 8]
        call _ftol
        mov ecx, dword ptr [g_weatherDescriptors553030]
        mov dword ptr [ecx + edi + WEATHER_Y], eax
        mov edx, dword ptr [g_pGameRacerStates]
        fld qword ptr [edx + 0x10]
        call _ftol
        mov ecx, dword ptr [g_weatherDescriptors553030]
        mov dword ptr [ecx + edi + WEATHER_Z], eax
        mov ecx, dword ptr [g_weatherDescriptors553030]
        mov dword ptr [ecx + edi + WEATHER_PX], ebp
        mov ecx, dword ptr [g_weatherDescriptors553030]
        mov dword ptr [ecx + edi + WEATHER_PY], ebp
        mov ecx, dword ptr [g_weatherDescriptors553030]
        mov dword ptr [ecx + edi + WEATHER_PZ], ebp
        mov eax, dword ptr [g_weatherDescriptors553030]
        add eax, edi
        add edi, WEATHER_OBJECT_BYTES
        push eax
        call Lisa_MoveDynamicObject
        add esp, 4
        dec esi
        jne weather_create_object
        inc ebx
        mov eax, dword ptr [g_WeatherViewportCount]
        cmp eax, ebx
        jg weather_begin_objects
weather_clear_runtime:
        xor eax, eax
        mov dword ptr [g_weatherWords563D28], eax
        mov dword ptr [g_weatherWords563D28 + 0x4], eax
        mov dword ptr [g_weatherWords563D38], eax
        mov dword ptr [g_weatherWords563D38 + 0x4], eax
        mov dword ptr [g_WeatherActive], eax
        mov dword ptr [g_WeatherActive + 0x4], eax
        mov dword ptr [g_weatherWords525E30], eax
        mov dword ptr [g_weatherWords525E30 + 0x8], eax
        mov dword ptr [g_weatherWords525E30 + 0x4], eax
        mov dword ptr [g_weatherWords525E30 + 0xc], eax
weather_test_sound:
        mov eax, dword ptr [g_WeatherType]
        cmp eax, 1
        je short weather_begin_voices
        cmp eax, 2
        je short weather_begin_voices
        cmp eax, 3
        jne short weather_init_return
weather_begin_voices:
        xor edi, edi
        mov eax, dword ptr [g_WeatherViewportCount]
        cmp eax, edi
        jle short weather_init_return
        mov esi, offset g_weatherVoices525E50
        mov ebx, 1
        mov ebp, 3
weather_voice_for_viewport:
        mov eax, dword ptr [g_WeatherType]
        cmp eax, ebx
        jne short weather_type3_voice
        push 0
        push 0
        push 0
        push 0
        push 0
        push -1
        push 0
        push 0
        push ebx
        call Race_PlaySpatialSound
        add esp, 0x24
        mov dword ptr [esi], eax
weather_type3_voice:
        mov eax, dword ptr [g_WeatherType]
        cmp eax, ebp
        jne short weather_next_voice
        push 0
        push 0
        push 0
        push 0
        push 0
        push -1
        push 2
        push 0
        push ebx
        call Race_PlaySpatialSound
        add esp, 0x24
        mov dword ptr [esi], eax
weather_next_voice:
        add esi, 4
        inc edi
        cmp dword ptr [g_WeatherViewportCount], edi
        jg short weather_voice_for_viewport
weather_init_return:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}
