/* Original cyclic POS keyframe delta preparation; source filename unknown. */
#include "pos_animation.h"
#include <stdint.h>
#include <stddef.h>
#include "log.h"

extern uint32_t * volatile g_pActivePLC; /* VA 0x0054F9CC; race owner. */
extern uint8_t * volatile g_raceTrackPositions553064; /* VA 0x00553064; race owner. */
typedef char Pos_WordSize[(sizeof(uint32_t) == 4) ? 1 : -1];
typedef char Pos_PointerSize[(sizeof(void *) == 4) ? 1 : -1];

/* @original sub_004356D0 (IGN_WIN.EXE @ 0x004356D0, original source unknown)
 * Keep live count reloads and the original order of coordinate reads.
 * See windows_pos_animation_matching.md. */
__declspec(naked)
void sub_004356D0(void)
{
    __asm {
        sub esp, 0x10
        xor ecx, ecx
        mov eax, dword ptr [g_pActivePLC]
        nop
        push ebx
        push esi
        push edi
        mov edx, dword ptr [eax]
        push ebp
        cmp edx, ecx
        jle return_deltas

    prepare_object:
        mov eax, dword ptr [g_raceTrackPositions553064]
        mov eax, dword ptr [eax + ecx*4]
        cmp eax, -1
        je next_object
        add eax, ecx
        mov edx, dword ptr [g_raceTrackPositions553064]
        lea esi, [edx + eax*4]
        mov eax, dword ptr [esi + 8]
        mov ebx, dword ptr [esi + 0xc]
        mov ebp, dword ptr [esi + 0x10]
        lea edx, [esi + 8]
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x18], ebx
        xor ebx, ebx
        mov eax, dword ptr [esi]
        dec eax
        mov dword ptr [esp + 0x1c], ebp
        test eax, eax
        jle short close_cycle
        lea edi, [edx + 0x18]
        mov eax, edx
        mov dword ptr [esp + 0x10], ecx

    difference_adjacent_frames:
        mov ebp, dword ptr [edi]
        mov ecx, dword ptr [eax]
        sub ecx, ebp
        add eax, 0x18
        inc ebx
        add edi, 0x18
        mov dword ptr [eax - 0x18], ecx
        mov ecx, dword ptr [eax - 0x14]
        sub ecx, dword ptr [edi - 0x14]
        mov dword ptr [eax - 0x14], ecx
        mov ecx, dword ptr [eax - 0x10]
        sub ecx, dword ptr [edi - 0x10]
        mov dword ptr [eax - 0x10], ecx
        mov ebp, dword ptr [esi]
        dec ebp
        cmp ebp, ebx
        jg short difference_adjacent_frames
        mov ecx, dword ptr [esp + 0x10]

    close_cycle:
        lea eax, [ebx + ebx*2]
        mov ebx, dword ptr [esp + 0x14]
        mov ebp, dword ptr [edx + eax*8]
        lea edx, [edx + eax*8]
        sub ebp, ebx
        mov eax, dword ptr [esp + 0x18]
        mov ebx, dword ptr [esp + 0x1c]
        mov dword ptr [edx], ebp
        sub dword ptr [edx + 4], eax
        sub dword ptr [edx + 8], ebx

    next_object:
        inc ecx
        mov eax, dword ptr [g_pActivePLC]
        cmp dword ptr [eax], ecx
        jg prepare_object

    return_deltas:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x10
        ret
    }
}


extern LisaObjectDescriptor * volatile g_posAnimatedDescriptors; /* VA 0x0054F908. */
typedef char Pos_DescriptorSize[(sizeof(LisaObjectDescriptor) == 32) ? 1 : -1];
typedef char Pos_DescriptorState[(offsetof(LisaObjectDescriptor, runtime_state) == 28) ? 1 : -1];
typedef char Pos_DescriptorX[(offsetof(LisaObjectDescriptor, position_x) == 4) ? 1 : -1];
typedef char Pos_DescriptorAngle[(offsetof(LisaObjectDescriptor, parameter_x) == 16) ? 1 : -1];

enum { PosDescriptorStride = sizeof(LisaObjectDescriptor) };
char g_posAnimateMoveError[] = "FEL VID LI_MOVEOBJECT ANIM OBJ\n"; /* VA 0x004994AC */

/* @original sub_004357A0 (IGN_WIN.EXE @ 0x004357A0, original source unknown)
 * Retain the per-field descriptor reloads and the spatial-grid call order.
 * See windows_pos_update_matching.md. */
__declspec(naked)
void sub_004357A0(void)
{
    __asm {
        push ebx
        mov eax, dword ptr [g_pActivePLC]
        push esi
        push edi
        push ebp
        xor esi, esi
        xor edi, edi
        mov ecx, dword ptr [eax]
        cmp ecx, esi
        jle return_animation
        xor ebx, ebx

    advance_object:
        mov eax, dword ptr [g_raceTrackPositions553064]
        mov eax, dword ptr [eax + esi]
        cmp eax, -1
        je next_object
        mov ecx, dword ptr [g_posAnimatedDescriptors]
        mov edx, dword ptr [ecx + ebx]LisaObjectDescriptor.runtime_state
        cmp edx, 1
        jne next_object
        add eax, edi
        mov ecx, dword ptr [g_raceTrackPositions553064]
        mov edx, dword ptr [ecx + eax*4 + 4]
        lea ebp, [ecx + eax*4]
        cmp edx, dword ptr [ecx + eax*4]
        jne short apply_current_keyframe
        mov dword ptr [ebp + 4], 0

    apply_current_keyframe:
        mov eax, dword ptr [ebp + 4]
        lea edx, [eax + eax*2]
        mov eax, dword ptr [g_posAnimatedDescriptors]
        lea ecx, [ebp + edx*8 + 8]
        mov edx, dword ptr [ebp + edx*8 + 8]
        sub dword ptr [eax + ebx]LisaObjectDescriptor.position_x, edx
        mov eax, dword ptr [g_posAnimatedDescriptors]
        mov edx, dword ptr [ecx + 4]
        sub dword ptr [eax + ebx]LisaObjectDescriptor.position_y, edx
        mov eax, dword ptr [g_posAnimatedDescriptors]
        mov edx, dword ptr [ecx + 8]
        sub dword ptr [eax + ebx]LisaObjectDescriptor.position_z, edx
        mov eax, dword ptr [ecx + 0xc]
        mov edx, dword ptr [g_posAnimatedDescriptors]
        mov dword ptr [edx + ebx]LisaObjectDescriptor.parameter_x, eax
        mov eax, dword ptr [ecx + 0x10]
        mov edx, dword ptr [g_posAnimatedDescriptors]
        mov dword ptr [edx + ebx]LisaObjectDescriptor.parameter_y, eax
        mov eax, dword ptr [ecx + 0x14]
        mov edx, dword ptr [g_posAnimatedDescriptors]
        mov dword ptr [edx + ebx]LisaObjectDescriptor.parameter_z, eax
        mov edx, dword ptr [g_posAnimatedDescriptors]
        mov eax, dword ptr [edx + ebx]LisaObjectDescriptor.parameter_x
        lea ecx, [edx + ebx]LisaObjectDescriptor.parameter_x
        cmp eax, 0xe10
        jl short wrap_y
        sub eax, 0xe10
        mov dword ptr [ecx], eax

    wrap_y:
        mov eax, dword ptr [g_posAnimatedDescriptors]
        lea ecx, [eax + ebx]LisaObjectDescriptor.parameter_y
        mov eax, dword ptr [eax + ebx]LisaObjectDescriptor.parameter_y
        cmp eax, 0xe10
        jl short wrap_z
        sub eax, 0xe10
        mov dword ptr [ecx], eax

    wrap_z:
        mov eax, dword ptr [g_posAnimatedDescriptors]
        lea ecx, [eax + ebx]LisaObjectDescriptor.parameter_z
        mov eax, dword ptr [eax + ebx]LisaObjectDescriptor.parameter_z
        cmp eax, 0xe10
        jl short reindex_object
        sub eax, 0xe10
        mov dword ptr [ecx], eax

    reindex_object:
        mov eax, dword ptr [g_posAnimatedDescriptors]
        add eax, ebx
        push eax
        call Lisa_UpdateObjectSpatialGrid
        add esp, 4
        test eax, eax
        je short advance_keyframe
        push offset g_posAnimateMoveError
        call Log_Printf
        add esp, 4

    advance_keyframe:
        inc dword ptr [ebp + 4]

    next_object:
        inc edi
        mov eax, dword ptr [g_pActivePLC]
        add ebx, PosDescriptorStride
        add esi, 4
        cmp dword ptr [eax], edi
        jg advance_object

    return_animation:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}
