/* Original spatial-bucket visibility removal; source filename unknown. */
#include "lisa_object_visibility.h"
#include "lisa3d.h"
#include <stddef.h>

typedef char Lisa_HideDescriptorSize[(sizeof(LisaObjectDescriptor) == 32) ? 1 : -1];
typedef char Lisa_HideObjectSize[(sizeof(LisaSpatialObject) == 42) ? 1 : -1];
typedef char Lisa_HideStateOffset[(offsetof(LisaObjectDescriptor, runtime_state) == 28) ? 1 : -1];
typedef char Lisa_HideXOffset[(offsetof(LisaSpatialObject, position_x) == 12) ? 1 : -1];
typedef char Lisa_HideZOffset[(offsetof(LisaSpatialObject, position_z) == 20) ? 1 : -1];
typedef char Lisa_HideLinkOffset[(offsetof(LisaSpatialObject, spatial_link) == 38) ? 1 : -1];

typedef struct LisaHideEntryFrame {
    void *return_address;
    uint8_t *handle;
} LisaHideEntryFrame;

enum {
    HIDE_ARGUMENT = offsetof(LisaHideEntryFrame, handle),
    HIDE_STATE = offsetof(LisaObjectDescriptor, runtime_state),
    HIDE_OBJECT = offsetof(LisaObjectDescriptor, object),
    HIDE_X = offsetof(LisaSpatialObject, position_x),
    HIDE_Z = offsetof(LisaSpatialObject, position_z),
    HIDE_LINK = offsetof(LisaSpatialObject, spatial_link),
    HIDE_CELL_BYTES = sizeof(LisaSpatialObject *)
};
typedef char Lisa_HideCellWidth[(HIDE_CELL_BYTES == 4 && HIDE_OBJECT == 0 &&
    sizeof(LisaHideEntryFrame) == 8 && HIDE_ARGUMENT == 4) ? 1 : -1];

/* @original sub_00447150 (IGN_WIN.EXE @ 0x00447150, original source unknown)
 * Register/read-order exception after complete-unit C schedule trials. Preserve
 * signed division toward zero, wrapping cell index, repeated predecessor reads
 * and link-before-state publication. See windows_lisa_visibility_schedule.md.
 */
__declspec(naked)
int32_t sub_00447150(uint8_t *handle)
{
    __asm {
        mov ecx, dword ptr [esp + HIDE_ARGUMENT]
        push esi
        push edi
        mov eax, dword ptr [ecx + HIDE_STATE]
        cmp eax, 1
        jne hide_return
        mov esi, dword ptr [ecx + HIDE_OBJECT]
        mov eax, dword ptr [esi + HIDE_Z]
        cdq
        and edx, 255
        add eax, edx
        sar eax, 8
        mov edi, eax
        mov eax, dword ptr [esi + HIDE_X]
        cdq
        imul edi, dword ptr [g_lisaGridColumns]
        and edx, 255
        add eax, edx
        sar eax, 8
        add edi, eax
        mov eax, dword ptr [g_lisaGridCells]
        mov edx, dword ptr [eax + edi * HIDE_CELL_BYTES]
        lea eax, [eax + edi * HIDE_CELL_BYTES]
        cmp esi, edx
        jne hide_predecessor
        mov edx, dword ptr [esi + HIDE_LINK]
        mov dword ptr [eax], edx
        jmp hide_clear_state
hide_predecessor:
        mov eax, dword ptr [edx + HIDE_LINK]
        cmp eax, esi
        je hide_unlink
hide_next_predecessor:
        mov edx, dword ptr [edx + HIDE_LINK]
        cmp dword ptr [edx + HIDE_LINK], esi
        jne hide_next_predecessor
hide_unlink:
        mov eax, dword ptr [esi + HIDE_LINK]
        mov dword ptr [edx + HIDE_LINK], eax
hide_clear_state:
        mov dword ptr [ecx + HIDE_STATE], 0
hide_return:
        xor eax, eax
        pop edi
        pop esi
        ret
    }
}
