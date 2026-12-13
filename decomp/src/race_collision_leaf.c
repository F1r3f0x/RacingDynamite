/* Complete collision triangle leaf; original source filename unknown. */
#include "race_collision_leaf.h"
#include "crt_float_to_integer.h"
const double g_raceCollisionLeafCameraHeight = 500.0;

/* @original sub_00428730 (IGN_WIN.EXE @ 0x00428730, original source unknown)
 * @fidelity EXACT
 * Native frame/access exception after complete C candidates and protected-frame counterexamples.
 * See windows_race_collision_leaf.md. */
__declspec(naked)
const volatile RaceGroundCandidate *__cdecl sub_00428730(int32_t x,int32_t y,int32_t z,int32_t racer_index)
{
    RaceCollisionLeafFrame frame;
    enum {
        CL_OBJECT = offsetof(RaceCollisionLeafFrame,object),
        CL_TRIANGLE = offsetof(RaceCollisionLeafFrame,triangle),
        CL_EDGE_INDEX = offsetof(RaceCollisionLeafFrame,edge_index),
        CL_TRIANGLE_INDEX = offsetof(RaceCollisionLeafFrame,triangle_index),
        CL_OBJECT_X = offsetof(RaceCollisionLeafFrame,object_x),
        CL_OBJECT_Y = offsetof(RaceCollisionLeafFrame,object_y),
        CL_OBJECT_Z = offsetof(RaceCollisionLeafFrame,object_z),
        CL_VISIBLE_CURSOR = offsetof(RaceCollisionLeafFrame,visible_cursor),
        CL_OBJECT_INDEX = offsetof(RaceCollisionLeafFrame,object_index),
        CL_RADIUS = offsetof(RaceCollisionLeafFrame,radius),
        CL_NEAR_HEIGHT = offsetof(RaceCollisionLeafFrame,near_height),
        CL_VISIBLE_COUNT = offsetof(RaceCollisionLeafFrame,visible_count),
        CL_ANY_HIT = offsetof(RaceCollisionLeafFrame,any_hit),
        CL_MESH = offsetof(RaceCollisionLeafFrame,mesh),
        CL_ENTRY_X = offsetof(RaceCollisionLeafEntry,x),
        CL_ENTRY_Y = offsetof(RaceCollisionLeafEntry,y),
        CL_ENTRY_Z = offsetof(RaceCollisionLeafEntry,z),
        CL_ENTRY_RACER_INDEX = offsetof(RaceCollisionLeafEntry,racer_index)
    };
    __asm {
        /* Native56-byte consumed frame. Initialize result/height flags only; preserve all other frame words. */
        sub esp, 0x38
        push ebx
        push esi
        push edi
        xor esi, esi
        mov ecx, dword ptr [esp + CL_ENTRY_RACER_INDEX + 68]
        push ebp
        mov eax, ecx
        mov dword ptr [esp + CL_ANY_HIT + 16], esi
        shl eax, 8
        mov dword ptr [esp + CL_NEAR_HEIGHT + 16], esi
        add eax, ecx
        lea edx, [eax + eax*8]
        mov eax, dword ptr [g_pGameRacerStates]
        lea ebx, [ecx + edx*2]
        mov ebp, dword ptr [eax + ebx*4 + 0x274]
        lea edx, [ebx*4]
        cmp ebp, 1
        sbb eax, eax
        and eax, 0xfffffed4
        add eax, 0x384
        mov dword ptr [esp + CL_RADIUS + 16], eax
        /* Native camera publication retains half-double and pointer-load order before orthographic culling. */
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x38], esi
        mov eax, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [g_lisaCamera]
        mov edi, dword ptr [eax + edx + 4]
        mov dword ptr [ebx + 4], edi
        mov eax, dword ptr [eax + edx]
        mov dword ptr [ebx], eax
        mov ebx, dword ptr [g_pGameRacerStates]
        mov ebp, dword ptr [g_lisaCamera]
        fld qword ptr [ebx + edx + 8]
        fadd qword ptr [g_raceCollisionLeafCameraHeight]
        fstp qword ptr [ebp + 8]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [g_lisaCamera]
        mov edi, dword ptr [eax + edx + 0x14]
        mov dword ptr [ebx + 0x14], edi
        mov eax, dword ptr [eax + edx + 0x10]
        mov dword ptr [ebx + 0x10], eax
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x18], esi
        mov dword ptr [eax + 0x1c], 0x408a9000
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x20], esi
        lea ecx, [ecx + ecx*4]
        mov dword ptr [eax + 0x24], esi
        mov eax, dword ptr [g_lisaCamera]
        lea edx, [ecx + ecx*4]
        mov dword ptr [eax + 0x28], esi
        mov dword ptr [eax + 0x2c], esi
        lea ecx, [edx*8]
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x7c], esi
        mov eax, dword ptr [g_pVehicleConfigs]
        mov ebp, dword ptr [g_lisaCamera]
        mov ebx, dword ptr [eax + ecx + 0x58]
        mov dword ptr [ebp + 0x80], ebx
        mov eax, dword ptr [g_pVehicleConfigs]
        mov ebx, dword ptr [eax + ecx + 0x5c]
        mov ebp, dword ptr [g_lisaCamera]
        mov dword ptr [ebp + 0x84], ebx
        mov eax, dword ptr [g_pVehicleConfigs]
        fld qword ptr [eax + ecx + 0x60]
        call _ftol
        mov ebp, dword ptr [g_lisaCamera]
        mov dword ptr [ebp + 0x88], eax
        call sub_00448C30
        /* Cache the produced count address and visible-list cursor; loop count remains live. */
        mov ebp, dword ptr [g_lisaCamera]
        mov dword ptr [esp + CL_OBJECT_INDEX + 16], esi
        add ebp, 0x60
        mov dword ptr [esp + CL_VISIBLE_COUNT + 16], ebp
        mov eax, dword ptr [ebp]
        cmp eax, esi
        jle collision_leaf_428b63
        mov eax, dword ptr [g_lisaVisibleObjects]
        mov ecx, dword ptr [esp + CL_ENTRY_Z + 72]
        mov dword ptr [esp + CL_VISIBLE_CURSOR + 16], eax
        /* Only signed16 object kinds300..349 qualify. Translate caller X/Y argument slots and register Z. */
    collision_leaf_428875:
        mov eax, dword ptr [esp + CL_VISIBLE_CURSOR + 16]
        mov edx, dword ptr [eax]
        mov ax, word ptr [edx + 0x1e]
        mov dword ptr [esp + CL_OBJECT + 16], edx
        cmp ax, 0x12c
        jl collision_leaf_428b41
        cmp ax, 0x15e
        jge collision_leaf_428b41
        mov edx, dword ptr [edx + 0xc]
        mov eax, dword ptr [esp + CL_OBJECT + 16]
        mov dword ptr [esp + CL_OBJECT_X + 16], edx
        nop
        mov edx, dword ptr [eax + 0x14]
        mov ebx, dword ptr [eax + 0x10]
        mov esi, dword ptr [eax + 4]
        mov dword ptr [esp + CL_OBJECT_Y + 16], ebx
        mov ebp, dword ptr [esp + CL_ENTRY_X + 72]
        mov dword ptr [esp + CL_OBJECT_Z + 16], edx
        mov edx, dword ptr [esi]
        lea eax, [edx + edx*2]
        mov edx, dword ptr [esp + CL_OBJECT_X + 16]
        sub ebp, edx
        mov edi, dword ptr [esp + CL_ENTRY_Y + 72]
        lea ebx, [esi + eax*4 + 8]
        mov dword ptr [esp + CL_ENTRY_X + 72], ebp
        mov eax, dword ptr [esp + CL_OBJECT_Y + 16]
        mov dword ptr [esp + CL_TRIANGLE + 16], ebx
        sub edi, eax
        mov eax, dword ptr [esp + CL_OBJECT_Z + 16]
        sub ecx, eax
        mov dword ptr [esp + CL_ENTRY_Y + 72], edi
        /* Near-height flag is sticky across qualifying objects, including rejected or empty meshes. */
        mov eax, edi
        cdq
        xor eax, edx
        sub eax, edx
        cmp eax, 0xbe
        jge collision_leaf_4288f9
        mov dword ptr [esp + CL_NEAR_HEIGHT + 16], 1
    collision_leaf_4288f9:
        mov eax, dword ptr [esp + CL_ENTRY_X + 72]
        cdq
        xor eax, edx
        sub eax, edx
        mov edx, dword ptr [esp + CL_RADIUS + 16]
        cmp eax, edx
        jge collision_leaf_428b1f
        mov eax, ecx
        cdq
        xor eax, edx
        sub eax, edx
        mov edx, dword ptr [esp + CL_RADIUS + 16]
        cmp eax, edx
        jge collision_leaf_428b1f
        mov eax, dword ptr [esp + CL_NEAR_HEIGHT + 16]
        cmp eax, 1
        jne collision_leaf_428b1f
        /* Walk complete44-byte triangle records and publish the three scratch vertex lanes in native order. */
        mov dword ptr [esp + CL_TRIANGLE_INDEX + 16], 0
        mov eax, dword ptr [esi + 4]
        test eax, eax
        jle collision_leaf_428b1f
        mov dword ptr [esp + CL_MESH + 16], esi
    collision_leaf_428945:
        mov eax, dword ptr [esp + CL_TRIANGLE + 16]
        mov edx, dword ptr [eax + 4]
        mov ebx, dword ptr [eax + 8]
        mov ebp, dword ptr [eax + 0xc]
        nop
        lea edi, [edx + edx*2]
        lea edx, [ebx + ebx*2]
        lea ebx, [ebp + ebp*2]
        mov eax, dword ptr [esi + edi*4 + 8]
        mov dword ptr [g_raceCollisionLeafState + 64], eax
        mov ebp, dword ptr [esi + edx*4 + 8]
        mov dword ptr [g_raceCollisionLeafState + 68], ebp
        mov eax, dword ptr [esi + ebx*4 + 8]
        mov dword ptr [g_raceCollisionLeafState + 72], eax
        mov ebp, dword ptr [esi + edi*4 + 0x10]
        mov dword ptr [g_raceCollisionLeafState + 784], ebp
        mov eax, dword ptr [esi + edx*4 + 0x10]
        mov dword ptr [g_raceCollisionLeafState + 788], eax
        mov ebp, dword ptr [esi + ebx*4 + 0x10]
        mov dword ptr [g_raceCollisionLeafState + 792], ebp
        mov edi, dword ptr [esi + edi*4 + 0xc]
        mov dword ptr [g_raceCollisionLeafState + 104], edi
        xor edi, edi
        mov eax, dword ptr [esi + edx*4 + 0xc]
        mov dword ptr [esp + CL_EDGE_INDEX + 16], edi
        mov dword ptr [g_raceCollisionLeafState + 108], eax
        mov edx, dword ptr [esi + ebx*4 + 0xc]
        xor ebx, ebx
        mov dword ptr [g_raceCollisionLeafState + 112], edx
        /* X/Z edge parity keeps wrapped numerator/denominator and native signed IDIV overflow faults. */
        mov edx, 2
    collision_leaf_4289c0:
        mov eax, dword ptr [g_raceCollisionLeafState + ebx + 784]
        cmp eax, ecx
        jg collision_leaf_4289d5
        mov eax, dword ptr [g_raceCollisionLeafState + edx*4 + 784]
        cmp eax, ecx
        jg collision_leaf_4289ea
    collision_leaf_4289d5:
        mov eax, dword ptr [g_raceCollisionLeafState + edx*4 + 784]
        cmp eax, ecx
        jg collision_leaf_428a29
        mov eax, dword ptr [g_raceCollisionLeafState + ebx + 784]
        cmp eax, ecx
        jle collision_leaf_428a29
    collision_leaf_4289ea:
        mov eax, dword ptr [g_raceCollisionLeafState + edx*4 + 64]
        mov ebp, dword ptr [g_raceCollisionLeafState + ebx + 64]
        sub eax, ebp
        mov esi, dword ptr [g_raceCollisionLeafState + ebx + 784]
        mov ebp, ecx
        sub ebp, esi
        imul eax, ebp
        mov ebp, dword ptr [g_raceCollisionLeafState + edx*4 + 784]
        cdq
        sub ebp, esi
        mov esi, dword ptr [esp + CL_ENTRY_X + 72]
        idiv ebp
        mov edx, dword ptr [g_raceCollisionLeafState + ebx + 64]
        add edx, eax
        cmp edx, esi
        jle collision_leaf_428a29
        cmp edi, 1
        sbb edi, edi
        neg edi
    collision_leaf_428a29:
        mov edx, dword ptr [esp + CL_EDGE_INDEX + 16]
        add ebx, 4
        cmp ebx, 0xc
        lea esi, [edx + 1]
        mov dword ptr [esp + CL_EDGE_INDEX + 16], esi
        jl collision_leaf_4289c0
        mov esi, dword ptr [esp + CL_MESH + 16]
        test edi, edi
        jne collision_leaf_428a68
        mov eax, dword ptr [esp + CL_TRIANGLE + 16]
        mov edx, dword ptr [esp + CL_TRIANGLE_INDEX + 16]
        add eax, 0x2c
        inc edx
        mov ebx, dword ptr [esi + 4]
        mov dword ptr [esp + CL_TRIANGLE + 16], eax
        mov dword ptr [esp + CL_TRIANGLE_INDEX + 16], edx
        cmp ebx, edx
        jg collision_leaf_428945
        jmp collision_leaf_428b1f
        /* First hit per object publishes all16 words in native order; later objects may replace the packet. */
    collision_leaf_428a68:
        mov eax, dword ptr [esp + CL_OBJECT + 16]
        mov ebx, dword ptr [esp + CL_OBJECT_X + 16]
        mov dword ptr [esp + CL_ANY_HIT + 16], 1
        movsx edx, word ptr [eax + 0x1e]
        mov eax, dword ptr [esp + CL_OBJECT_Y + 16]
        mov dword ptr [g_raceCollisionLeafState], edx
        mov edx, dword ptr [esp + CL_OBJECT_Z + 16]
        mov dword ptr [g_raceCollisionLeafState + 4], ebx
        mov ebx, dword ptr [g_raceCollisionLeafState + 64]
        mov dword ptr [g_raceCollisionLeafState + 8], eax
        mov eax, dword ptr [g_raceCollisionLeafState + 104]
        mov dword ptr [g_raceCollisionLeafState + 12], edx
        mov edx, dword ptr [g_raceCollisionLeafState + 784]
        mov dword ptr [g_raceCollisionLeafState + 16], ebx
        mov ebx, dword ptr [g_raceCollisionLeafState + 68]
        mov dword ptr [g_raceCollisionLeafState + 20], eax
        mov eax, dword ptr [g_raceCollisionLeafState + 108]
        mov dword ptr [g_raceCollisionLeafState + 24], edx
        mov edx, dword ptr [g_raceCollisionLeafState + 788]
        mov dword ptr [g_raceCollisionLeafState + 28], ebx
        mov ebx, dword ptr [g_raceCollisionLeafState + 72]
        mov dword ptr [g_raceCollisionLeafState + 32], eax
        mov eax, dword ptr [g_raceCollisionLeafState + 112]
        mov dword ptr [g_raceCollisionLeafState + 36], edx
        mov edx, dword ptr [g_raceCollisionLeafState + 792]
        mov dword ptr [g_raceCollisionLeafState + 40], ebx
        mov ebx, dword ptr [esp + CL_OBJECT + 16]
        mov dword ptr [g_raceCollisionLeafState + 44], eax
        mov dword ptr [g_raceCollisionLeafState + 48], edx
        mov eax, dword ptr [ebx]
        mov dword ptr [g_raceCollisionLeafState + 52], eax
        movsx edx, word ptr [ebx + 0x20]
        mov dword ptr [g_raceCollisionLeafState + 56], edx
        movsx eax, word ptr [ebx + 0x1e]
        mov dword ptr [g_raceCollisionLeafState + 60], eax
        /* Restore translated argument slots and Z with wrapped native additions. */
    collision_leaf_428b1f:
        mov eax, dword ptr [esp + CL_OBJECT_X + 16]
        mov edx, dword ptr [esp + CL_ENTRY_X + 72]
        add edx, eax
        mov ebx, dword ptr [esp + CL_OBJECT_Y + 16]
        mov ebp, dword ptr [esp + CL_ENTRY_Y + 72]
        mov esi, dword ptr [esp + CL_OBJECT_Z + 16]
        add ebp, ebx
        add ecx, esi
        mov dword ptr [esp + CL_ENTRY_X + 72], edx
        mov dword ptr [esp + CL_ENTRY_Y + 72], ebp
    collision_leaf_428b41:
        mov eax, dword ptr [esp + CL_VISIBLE_CURSOR + 16]
        mov edx, dword ptr [esp + CL_OBJECT_INDEX + 16]
        add eax, 4
        inc edx
        mov ebx, dword ptr [esp + CL_VISIBLE_COUNT + 16]
        mov dword ptr [esp + CL_VISIBLE_CURSOR + 16], eax
        mov dword ptr [esp + CL_OBJECT_INDEX + 16], edx
        mov ebp, dword ptr [ebx]
        cmp ebp, edx
        jg collision_leaf_428875
        /* An overall miss changes only the first result word; the packet tail remains stale. */
    collision_leaf_428b63:
        mov eax, dword ptr [esp + CL_ANY_HIT + 16]
        test eax, eax
        jne collision_leaf_428b75
        mov dword ptr [g_raceCollisionLeafState], 0xffffffff
    collision_leaf_428b75:
        mov eax, OFFSET g_raceCollisionLeafState
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x38
        ret
    }
}
