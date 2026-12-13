/* Windows road construction; original source filename unknown. */
#include "race_road_sequence.h"
#include "race.h"
#include "menu.h"
#include "mem.h"

extern volatile RaceRoadPlacementIndex * volatile g_roadPlacementLookup553784;
extern volatile int32_t g_roadCandidateCount553074;
const volatile double g_roadAngleZero = 0.0; /* VA004797A0 */
const volatile double g_roadAngleTurn = 6.2831853071796; /* VA004797A8 */

#pragma pack(push, 4)
typedef struct RoadPlacement {
    uint32_t mesh_word;
    int32_t type;
    int32_t x, y, z;
} RoadPlacement;
typedef struct RoadSequence {
    int32_t forward_node;
    RaceRoadAngle forward_angle;
    int32_t reverse_node;
    RaceRoadAngle reverse_angle;
} RoadSequence;
typedef union RoadVisited {
    uint32_t words[375];
    uint8_t bytes[1500];
} RoadVisited;
#pragma pack(pop)
typedef char RoadPlacement20[(sizeof(RoadPlacement) == 20) ? 1 : -1];
typedef char RoadPlacementType4[(offsetof(RoadPlacement, type) == 4) ? 1 : -1];
typedef char RoadPlacementX8[(offsetof(RoadPlacement, x) == 8) ? 1 : -1];
typedef char RoadPlacementY12[(offsetof(RoadPlacement, y) == 12) ? 1 : -1];
typedef char RoadPlacementZ16[(offsetof(RoadPlacement, z) == 16) ? 1 : -1];
typedef char RoadSequence24[(sizeof(RoadSequence) == 24) ? 1 : -1];
typedef char RoadSequenceAngle4[(offsetof(RoadSequence, forward_angle) == 4) ? 1 : -1];
typedef char RoadSequenceReverse12[(offsetof(RoadSequence, reverse_node) == 12) ? 1 : -1];
typedef char RoadSequenceReverseAngle16[(offsetof(RoadSequence, reverse_angle) == 16) ? 1 : -1];
typedef char RoadVisited1500[(sizeof(RoadVisited) == 1500) ? 1 : -1];
typedef char RoadDouble8[(sizeof(double) == 8) ? 1 : -1];
typedef char RoadPointer4[(sizeof(void *) == 4) ? 1 : -1];

enum {
    ROAD_FRAME_PREFIX = 0x38,
    ROAD_FRAME_BYTES = ROAD_FRAME_PREFIX + sizeof(RoadVisited),
    ROAD_VISITED_HOME = ROAD_FRAME_PREFIX + 4 * sizeof(uint32_t),
    ROAD_VISITED_WORDS = sizeof(RoadVisited) / sizeof(uint32_t)
};

/* @original sub_00416250 (IGN_WIN.EXE @ 0x00416250, original source unknown)
 * Native road builder, including unchecked graph searches and original faults.
 * See windows_race_road_sequence_matching.md for scope and hardware exceptions.
 */
#pragma optimize("", on)
#pragma optimize("s", on)
__declspec(naked)
int32_t sub_00416250(void)
{
    __asm {
        sub esp, ROAD_FRAME_BYTES
        xor ecx, ecx
        mov eax, dword ptr [g_pActivePLC]
        nop
        mov dword ptr [esp + 0x2c], ecx
        push ebx
        push esi
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x18], ecx
        push edi
        push ebp
        cmp edx, ecx
        jle loc_17a
    loc_024:
        mov eax, dword ptr [g_pActivePLC]
        add eax, ecx
        mov edx, dword ptr [eax + 8]
        cmp edx, 0x12c
        jne loc_15e
        mov esi, dword ptr [g_pActiveMSH]
        xor edx, edx
        mov eax, dword ptr [eax + 4]
        cmp dword ptr [esi + eax*4], edx
        jle short loc_0af
        xor esi, esi
    loc_04c:
        mov eax, dword ptr [g_pActivePLC]
        mov edi, dword ptr [g_pActiveMSH]
        add eax, ecx
        inc edx
        mov ebx, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 0xc]
        add ebx, esi
        add dword ptr [edi + ebx*4 + 8], eax
        mov ebx, dword ptr [g_pActiveMSH]
        mov eax, dword ptr [g_pActivePLC]
        add eax, ecx
        mov edi, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 0x10]
        add edi, esi
        sub dword ptr [ebx + edi*4 + 0xc], eax
        mov edi, dword ptr [g_pActiveMSH]
        mov eax, dword ptr [g_pActivePLC]
        add eax, ecx
        mov ebx, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 0x14]
        add ebx, esi
        add esi, 3
        add dword ptr [edi + ebx*4 + 0x10], eax
        mov edi, dword ptr [g_pActiveMSH]
        mov eax, dword ptr [g_pActivePLC]
        mov ebx, dword ptr [eax + ecx + 4]
        cmp dword ptr [edi + ebx*4], edx
        jg short loc_04c
    loc_0af:
        xor edx, edx
        mov eax, dword ptr [g_pActivePLC]
        mov ebp, dword ptr [g_pActiveMSH]
        mov ebx, dword ptr [eax + ecx + 4]
        xor edi, edi
        xor esi, esi
        mov eax, dword ptr [ebp + ebx*4]
        lea ebx, [ebp + ebx*4]
        cmp eax, edx
        jle short loc_0f1
        lea eax, [ebx + 8]
        mov ebp, dword ptr [ebx]
        mov dword ptr [esp + ROAD_VISITED_HOME], ecx
    loc_0d9:
        mov ecx, dword ptr [eax]
        add eax, 0xc
        add edi, ecx
        mov ecx, dword ptr [eax - 8]
        sub esi, ecx
        mov ecx, dword ptr [eax - 4]
        add edx, ecx
        dec ebp
        jne short loc_0d9
        mov ecx, dword ptr [esp + ROAD_VISITED_HOME]
    loc_0f1:
        xor edx, edx
        mov eax, dword ptr [ebx]
        cmp eax, edx
        jle short loc_15e
        xor esi, esi
    loc_0fb:
        mov eax, dword ptr [g_pActivePLC]
        mov edi, dword ptr [g_pActiveMSH]
        add eax, ecx
        inc edx
        mov ebx, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 0xc]
        add ebx, esi
        sub dword ptr [edi + ebx*4 + 8], eax
        mov ebx, dword ptr [g_pActiveMSH]
        mov eax, dword ptr [g_pActivePLC]
        add eax, ecx
        mov edi, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 0x10]
        add edi, esi
        add dword ptr [ebx + edi*4 + 0xc], eax
        mov edi, dword ptr [g_pActiveMSH]
        mov eax, dword ptr [g_pActivePLC]
        add eax, ecx
        mov ebx, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 0x14]
        add ebx, esi
        add esi, 3
        sub dword ptr [edi + ebx*4 + 0x10], eax
        mov ebx, dword ptr [g_pActiveMSH]
        mov eax, dword ptr [g_pActivePLC]
        mov edi, dword ptr [eax + ecx + 4]
        cmp dword ptr [ebx + edi*4], edx
        jg short loc_0fb
    loc_15e:
        add ecx, 0x14
        mov eax, dword ptr [esp + 0x20]
        inc eax
        mov edx, dword ptr [g_pActivePLC]
        mov dword ptr [esp + 0x20], eax
        mov ebx, dword ptr [edx]
        cmp ebx, eax
        jg loc_024
    loc_17a:
        push 0x4650
        mov eax, dword ptr [g_variable55307C]
        push eax
        call Mem_Calloc
        add esp, 8
        mov dword ptr [g_roadPlacementLookup553784], eax
        mov eax, dword ptr [g_variable55307C]
        nop
        push 0x8ca0
        push eax
        call Mem_Calloc
        add esp, 8
        xor ecx, ecx
        mov dword ptr [g_pTrackRoadSequence], eax
        mov eax, dword ptr [g_pActivePLC]
        mov dword ptr [esp + 0x20], ecx
        mov edx, dword ptr [eax]
        cmp edx, ecx
        jle clear_visited_nodes
    recenter_next_placement:
        mov eax, dword ptr [g_pActivePLC]
        add eax, ecx
        mov edx, dword ptr [eax + 8]
        cmp edx, 0x32
        jg loc_59b
        xor edx, edx
        mov esi, dword ptr [eax + 4]
        mov eax, dword ptr [g_pActiveMSH]
        cmp dword ptr [eax + esi*4], edx
        jle short loc_247
        xor esi, esi
    loc_1e4:
        mov eax, dword ptr [g_pActivePLC]
        mov ebx, dword ptr [g_pActiveMSH]
        add eax, ecx
        inc edx
        mov edi, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 0xc]
        add edi, esi
        add dword ptr [ebx + edi*4 + 8], eax
        mov ebx, dword ptr [g_pActiveMSH]
        mov eax, dword ptr [g_pActivePLC]
        add eax, ecx
        mov edi, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 0x10]
        add edi, esi
        sub dword ptr [ebx + edi*4 + 0xc], eax
        mov ebx, dword ptr [g_pActiveMSH]
        mov eax, dword ptr [g_pActivePLC]
        add eax, ecx
        mov edi, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 0x14]
        add edi, esi
        add esi, 3
        add dword ptr [ebx + edi*4 + 0x10], eax
        mov edi, dword ptr [g_pActiveMSH]
        mov eax, dword ptr [g_pActivePLC]
        mov ebx, dword ptr [eax + ecx + 4]
        cmp dword ptr [edi + ebx*4], edx
        jg short loc_1e4
    loc_247:
        mov eax, dword ptr [g_pActivePLC]
        mov esi, dword ptr [g_pActiveMSH]
        add eax, ecx
        mov dword ptr [esp + 0x38], eax
        mov ebx, dword ptr [eax + 4]
        mov ebp, ebx
        mov dword ptr [esp + 0x2c], ebx
        mov eax, dword ptr [esp + 0x2c]
        nop
        mov edx, dword ptr [esi + ebp*4]
        lea ebp, [esi + ebp*4]
        lea ebx, [edx + edx*2]
        xor esi, esi
        xor edi, edi
        lea edx, [ebx + eax + 2]
        xor ebx, ebx
        mov eax, dword ptr [ebp + 4]
        mov dword ptr [esp + 0x30], edx
        mov dword ptr [esp + 0x1c], ebx
        mov dword ptr [esp + 0x24], eax
        test eax, eax
        jle loc_348
        mov eax, dword ptr [g_pActiveMSH]
        lea ebp, [eax + edx*4 + 4]
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x10], eax
    loc_2a1:
        mov eax, dword ptr [ebp - 4]
        shr eax, 0x10
        cmp eax, 0x28
        jge short loc_2bb
        cdq
        mov dword ptr [esp + ROAD_VISITED_HOME], 0xa
        idiv dword ptr [esp + ROAD_VISITED_HOME]
        mov eax, edx
    loc_2bb:
        cmp eax, 5
        jl short loc_2c5
        cmp eax, 6
        jne short loc_336
    loc_2c5:
        mov eax, dword ptr [ebp]
        mov edx, dword ptr [esp + 0x2c]
        lea eax, [eax + eax*2]
        add eax, edx
        mov edx, dword ptr [g_pActiveMSH]
        lea eax, [edx + eax*4]
        add ebx, dword ptr [eax + 8]
        mov edx, dword ptr [eax + 0xc]
        add esi, edx
        mov edx, dword ptr [eax + 0x10]
        add edi, edx
        mov eax, dword ptr [ebp + 4]
        mov edx, dword ptr [esp + 0x2c]
        lea eax, [eax + eax*2]
        add eax, edx
        mov edx, dword ptr [g_pActiveMSH]
        lea eax, [edx + eax*4]
        add ebx, dword ptr [eax + 8]
        mov edx, dword ptr [eax + 0xc]
        add esi, edx
        mov edx, dword ptr [eax + 0x10]
        add edi, edx
        mov eax, dword ptr [ebp + 8]
        mov edx, dword ptr [esp + 0x2c]
        lea eax, [eax + eax*2]
        add eax, edx
        mov edx, dword ptr [g_pActiveMSH]
        lea eax, [edx + eax*4]
        add ebx, dword ptr [eax + 8]
        mov edx, dword ptr [eax + 0xc]
        add esi, edx
        mov edx, dword ptr [eax + 0x10]
        add edi, edx
        mov eax, dword ptr [esp + 0x1c]
        add eax, 3
        mov dword ptr [esp + 0x1c], eax
    loc_336:
        add ebp, 0x2c
        mov eax, dword ptr [esp + 0x10]
        dec eax
        mov dword ptr [esp + 0x10], eax
        jne loc_2a1
    loc_348:
        xor eax, eax
        mov edx, dword ptr [esp + 0x1c]
        cmp edx, eax
        jne loc_40a
        xor ebx, ebx
        xor esi, esi
        xor edi, edi
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x1c], eax
        cmp edx, eax
        jle loc_40a
        mov eax, dword ptr [g_pActiveMSH]
        mov edx, dword ptr [esp + 0x30]
        mov ebp, dword ptr [esp + 0x24]
        mov dword ptr [esp + ROAD_VISITED_HOME], ecx
        lea edx, [eax + edx*4 + 4]
    loc_381:
        mov eax, dword ptr [edx - 4]
        shr eax, 0x10
        cmp eax, 0x28
        jge short loc_3fc
        mov eax, dword ptr [edx]
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, [eax + eax*2]
        add eax, ecx
        mov ecx, dword ptr [g_pActiveMSH]
        lea eax, [ecx + eax*4]
        add ebx, dword ptr [eax + 8]
        mov ecx, dword ptr [eax + 0xc]
        add esi, ecx
        mov ecx, dword ptr [eax + 0x10]
        add edi, ecx
        mov eax, dword ptr [edx + 4]
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, [eax + eax*2]
        add eax, ecx
        mov ecx, dword ptr [g_pActiveMSH]
        lea eax, [ecx + eax*4]
        add ebx, dword ptr [eax + 8]
        mov ecx, dword ptr [eax + 0xc]
        add esi, ecx
        mov ecx, dword ptr [eax + 0x10]
        add edi, ecx
        mov eax, dword ptr [edx + 8]
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, [eax + eax*2]
        add eax, ecx
        mov ecx, dword ptr [g_pActiveMSH]
        lea eax, [ecx + eax*4]
        add ebx, dword ptr [eax + 8]
        mov ecx, dword ptr [eax + 0xc]
        add esi, ecx
        mov ecx, dword ptr [eax + 0x10]
        add edi, ecx
        mov eax, dword ptr [esp + 0x1c]
        add eax, 3
        mov dword ptr [esp + 0x1c], eax
    loc_3fc:
        add edx, 0x2c
        dec ebp
        jne loc_381
        mov ecx, dword ptr [esp + ROAD_VISITED_HOME]
    loc_40a:
        mov eax, dword ptr [esp + 0x1c]
        test eax, eax
        je short loc_438
        mov eax, ebx
        cdq
        idiv dword ptr [esp + 0x1c]
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [edx + 0xc], eax
        mov eax, esi
        cdq
        mov ebx, dword ptr [g_pActivePLC]
        idiv dword ptr [esp + 0x1c]
        mov dword ptr [ebx + ecx + 0x10], eax
        mov eax, edi
        jmp loc_4fa
    loc_438:
        xor eax, eax
        xor edi, edi
        xor esi, esi
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x1c], eax
        cmp edx, eax
        jle loc_4db
        mov ebx, dword ptr [g_pActiveMSH]
        mov edx, dword ptr [esp + 0x30]
        mov ebp, dword ptr [esp + 0x24]
        mov dword ptr [esp + ROAD_VISITED_HOME], ecx
        lea edx, [ebx + edx*4 + 4]
        lea ebx, [ebp + ebp*2]
        mov dword ptr [esp + 0x1c], ebx
    loc_46c:
        mov ebx, dword ptr [edx]
        mov ecx, dword ptr [esp + 0x2c]
        add edx, 0x2c
        lea ebx, [ebx + ebx*2]
        add ebx, ecx
        mov ecx, dword ptr [g_pActiveMSH]
        lea ebx, [ecx + ebx*4]
        add eax, dword ptr [ebx + 8]
        mov ecx, dword ptr [ebx + 0xc]
        add edi, ecx
        mov ecx, dword ptr [ebx + 0x10]
        add esi, ecx
        mov ebx, dword ptr [edx - 0x28]
        mov ecx, dword ptr [esp + 0x2c]
        lea ebx, [ebx + ebx*2]
        add ebx, ecx
        mov ecx, dword ptr [g_pActiveMSH]
        lea ebx, [ecx + ebx*4]
        add eax, dword ptr [ebx + 8]
        mov ecx, dword ptr [ebx + 0xc]
        add edi, ecx
        mov ecx, dword ptr [ebx + 0x10]
        add esi, ecx
        mov ebx, dword ptr [edx - 0x24]
        mov ecx, dword ptr [esp + 0x2c]
        lea ebx, [ebx + ebx*2]
        add ebx, ecx
        mov ecx, dword ptr [g_pActiveMSH]
        lea ebx, [ecx + ebx*4]
        add eax, dword ptr [ebx + 8]
        mov ecx, dword ptr [ebx + 0xc]
        add edi, ecx
        mov ecx, dword ptr [ebx + 0x10]
        add esi, ecx
        dec ebp
        jne short loc_46c
        mov ecx, dword ptr [esp + ROAD_VISITED_HOME]
    loc_4db:
        cdq
        idiv dword ptr [esp + 0x1c]
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [edx + 0xc], eax
        mov eax, edi
        cdq
        mov ebx, dword ptr [g_pActivePLC]
        idiv dword ptr [esp + 0x1c]
        mov dword ptr [ebx + ecx + 0x10], eax
        mov eax, esi
    loc_4fa:
        mov ebx, dword ptr [g_pActivePLC]
        xor esi, esi
        cdq
        idiv dword ptr [esp + 0x1c]
        xor edx, edx
        mov dword ptr [ebx + ecx + 0x14], eax
        mov eax, dword ptr [g_pActivePLC]
        mov edi, dword ptr [g_pActiveMSH]
        mov ebx, dword ptr [eax + ecx + 4]
        cmp dword ptr [edi + ebx*4], edx
        jle short loc_584
    loc_521:
        mov eax, dword ptr [g_pActivePLC]
        mov edi, dword ptr [g_pActiveMSH]
        add eax, ecx
        inc edx
        mov ebx, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 0xc]
        add ebx, esi
        sub dword ptr [edi + ebx*4 + 8], eax
        mov ebx, dword ptr [g_pActiveMSH]
        mov eax, dword ptr [g_pActivePLC]
        add eax, ecx
        mov edi, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 0x10]
        add edi, esi
        add dword ptr [ebx + edi*4 + 0xc], eax
        mov edi, dword ptr [g_pActiveMSH]
        mov eax, dword ptr [g_pActivePLC]
        add eax, ecx
        mov ebx, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 0x14]
        add ebx, esi
        add esi, 3
        sub dword ptr [edi + ebx*4 + 0x10], eax
        mov edi, dword ptr [g_pActiveMSH]
        mov eax, dword ptr [g_pActivePLC]
        mov ebx, dword ptr [eax + ecx + 4]
        cmp dword ptr [edi + ebx*4], edx
        jg short loc_521
    loc_584:
        mov eax, dword ptr [g_pActivePLC]
        mov eax, dword ptr [eax + ecx + 8]
        cmp eax, 0x32
        jge short loc_59b
        cmp eax, 8
        je short loc_59b
        inc dword ptr [esp + 0x3c]
    loc_59b:
        add ecx, 0x14
        mov eax, dword ptr [esp + 0x20]
        inc eax
        mov edx, dword ptr [g_pActivePLC]
        mov dword ptr [esp + 0x20], eax
        mov ebx, dword ptr [edx]
        cmp ebx, eax
        jg recenter_next_placement
    clear_visited_nodes:
        lea edi, [esp + ROAD_VISITED_HOME]
        xor eax, eax
        mov ecx, ROAD_VISITED_WORDS
        rep stosd
    initialize_lookup_sections:
        mov ecx, dword ptr [g_roadPlacementLookup553784]
        add eax, 0xc
        cmp eax, 0x4650
        mov dword ptr [ecx + eax - 0xc], 0x2710
        jl short initialize_lookup_sections
        xor edx, edx
        xor ecx, ecx
        mov esi, dword ptr [g_pActivePLC]
        mov edi, dword ptr [esi + 8]
        add esi, 8
        test edi, edi
        je short loc_5fd
        mov eax, esi
    find_type_zero:
        mov ebx, dword ptr [eax + 0x14]
        add eax, 0x14
        inc edx
        test ebx, ebx
        jne short find_type_zero
    loc_5fd:
        cmp edi, 1
        je short calculate_initial_angle
    find_type_one:
        mov eax, dword ptr [esi + 0x14]
        add esi, 0x14
        inc ecx
        cmp eax, 1
        jne short find_type_one
    calculate_initial_angle:
        lea eax, [edx*4]
        mov ebx, dword ptr [g_pActivePLC]
        lea edi, [ecx*4]
        lea eax, [eax + eax*4]
        add eax, ebx
        lea edi, [edi + edi*4]
        add edi, ebx
        nop
        mov esi, dword ptr [eax + 0xc]
        mov eax, dword ptr [eax + 0x14]
        mov ebp, dword ptr [edi + 0xc]
        mov ebx, dword ptr [edi + 0x14]
        sub esi, ebp
        sub eax, ebx
        mov dword ptr [esp + 0x10], esi
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fpatan
        fchs
        fcom qword ptr [g_roadAngleZero]
        fstp qword ptr [esp + 0x10]
        fnstsw ax
        test ah, 1
        je short loc_670
        fld qword ptr [esp + 0x10]
        fadd qword ptr [g_roadAngleTurn]
        fstp qword ptr [esp + 0x10]
    loc_670:
        fld qword ptr [esp + 0x10]
        fcomp qword ptr [g_roadAngleTurn]
        fnstsw ax
        test ah, 1
        jne short publish_initial_sequence_entry
        fld qword ptr [esp + 0x10]
        fsub qword ptr [g_roadAngleTurn]
        fstp qword ptr [esp + 0x10]
    publish_initial_sequence_entry:
        lea eax, [edx + edx*2]
        mov ebx, dword ptr [g_roadPlacementLookup553784]
        lea edi, [eax*4]
        mov eax, dword ptr [esp + 0x14]
        mov byte ptr [esp + edx + ROAD_VISITED_HOME], 1
        mov dword ptr [ebx + edi], 0
        mov ebx, dword ptr [esp + 0x10]
        mov esi, dword ptr [g_roadPlacementLookup553784]
        mov dword ptr [esi + edi + 8], eax
        mov dword ptr [esi + edi + 4], ebx
        mov ebp, dword ptr [g_pTrackRoadSequence]
        mov dword ptr [ebp], edx
        mov edx, dword ptr [g_pTrackRoadSequence]
        mov dword ptr [edx + 8], eax
        mov dword ptr [edx + 4], ebx
        mov edx, dword ptr [g_pTrackRoadSequence]
        mov dword ptr [esp + 0x20], 0
        mov dword ptr [edx + 0xc], 0xffffffff
        mov eax, dword ptr [g_pTrackRoadSequence]
        mov dword ptr [esp + 0x18], 1
        mov dword ptr [eax + 0x10], 0
        mov dword ptr [eax + 0x14], 0xbff00000
        mov eax, dword ptr [esp + 0x3c]
        sub eax, 3
        mov dword ptr [esp + 0x44], eax
        test eax, eax
        jle loc_ecf
    loc_719:
        xor esi, esi
        mov eax, dword ptr [g_pActivePLC]
        mov dword ptr [esp + 0x30], 0xfc000000
        mov dword ptr [esp + 0x34], 0x4197d783
        mov edx, dword ptr [eax]
        cmp edx, esi
        jle loc_7e8
        lea edi, [eax + 8]
    loc_73d:
        cmp esi, ecx
        je loc_7dc
        mov al, byte ptr [esp + esi + ROAD_VISITED_HOME]
        test al, al
        jne loc_7dc
        mov eax, dword ptr [edi]
        cmp eax, 2
        je short loc_767
        cmp eax, 3
        je short loc_767
        cmp eax, 7
        je short loc_767
        cmp eax, 9
        jne short loc_7dc
    loc_767:
        lea eax, [ecx*4]
        mov ebx, dword ptr [g_pActivePLC]
        mov ebp, dword ptr [edi + 4]
        lea eax, [eax + eax*4]
        add eax, ebx
        mov ebx, dword ptr [eax + 0xc]
        sub ebx, ebp
        mov ebp, dword ptr [eax + 0x10]
        sub ebp, dword ptr [edi + 8]
        mov eax, dword ptr [eax + 0x14]
        add ebp, ebp
        sub eax, dword ptr [edi + 0xc]
        mov dword ptr [esp + 0x10], ebx
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], ebp
        fild dword ptr [esp + 0x10]
        fxch st(1)
        fmul st(0), st(0)
        fxch st(1)
        fmul st(0), st(0)
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fxch st(1)
        faddp st(2), st(0)
        fmul st(0), st(0)
        faddp st(1), st(0)
        fsqrt
        fcom qword ptr [esp + 0x30]
        fstp qword ptr [esp + 0x10]
        fnstsw ax
        test ah, 1
        je short loc_7dc
        mov eax, dword ptr [esp + 0x14]
        mov ebx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x28], esi
        mov dword ptr [esp + 0x30], ebx
    loc_7dc:
        add edi, 0x14
        inc esi
        cmp esi, edx
        jl loc_73d
    loc_7e8:
        lea edi, [ecx*4]
        mov eax, dword ptr [g_pActivePLC]
        mov esi, dword ptr [g_pActivePLC]
        lea edi, [edi + edi*4]
        add edi, eax
        mov eax, dword ptr [esp + 0x28]
        shl eax, 2
        lea edx, [eax + eax*4]
        mov eax, dword ptr [edi + 0xc]
        add esi, edx
        mov ebp, dword ptr [esi + 0xc]
        mov ebx, dword ptr [esi + 0x14]
        sub eax, ebp
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [edi + 0x14]
        fild dword ptr [esp + 0x10]
        sub eax, ebx
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fpatan
        fchs
        fcom qword ptr [g_roadAngleZero]
        fstp qword ptr [esp + 0x10]
        fnstsw ax
        test ah, 1
        je short loc_84e
        fld qword ptr [esp + 0x10]
        fadd qword ptr [g_roadAngleTurn]
        fstp qword ptr [esp + 0x10]
    loc_84e:
        fld qword ptr [esp + 0x10]
        fcomp qword ptr [g_roadAngleTurn]
        fnstsw ax
        test ah, 1
        jne short loc_86d
        fld qword ptr [esp + 0x10]
        fsub qword ptr [g_roadAngleTurn]
        fstp qword ptr [esp + 0x10]
    loc_86d:
        lea eax, [ecx + ecx*2]
        mov ebx, dword ptr [g_roadPlacementLookup553784]
        mov byte ptr [esp + ecx + ROAD_VISITED_HOME], 1
        lea esi, [eax*4]
        mov edi, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x14]
        nop
        mov dword ptr [ebx + esi], edi
        mov edi, dword ptr [g_roadPlacementLookup553784]
        mov ebx, dword ptr [esp + 0x10]
        mov dword ptr [edi + esi + 8], eax
        mov dword ptr [edi + esi + 4], ebx
        mov edi, dword ptr [esp + 0x18]
        mov ebx, dword ptr [g_pTrackRoadSequence]
        lea eax, [edi + edi*2]
        mov dword ptr [ebx + eax*8], ecx
        lea esi, [eax*8]
        mov ecx, dword ptr [g_pTrackRoadSequence]
        mov eax, dword ptr [esp + 0x14]
        mov ebx, dword ptr [esp + 0x10]
        nop
        mov dword ptr [ecx + esi + 8], eax
        inc edi
        mov dword ptr [ecx + esi + 4], ebx
        mov dword ptr [esp + 0x18], edi
        mov ecx, dword ptr [g_pTrackRoadSequence]
        mov dword ptr [ecx + esi + 0xc], 0xffffffff
        mov eax, dword ptr [g_pTrackRoadSequence]
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [eax + esi + 0x10], 0
        mov dword ptr [eax + esi + 0x14], 0xbff00000
        mov eax, dword ptr [g_pActivePLC]
        mov ebp, dword ptr [eax + edx + 8]
        cmp ebp, 3
        jne loc_d06
        lea eax, [edi + edi*2]
        mov dword ptr [esp + 0x24], ecx
        shl eax, 3
        mov dword ptr [esp + 0x2c], edi
        mov edx, eax
        mov dword ptr [esp + 0x40], eax
    loc_920:
        xor esi, esi
        mov eax, dword ptr [g_pActivePLC]
        mov dword ptr [esp + 0x30], 0xfc000000
        mov dword ptr [esp + 0x34], 0x4197d783
        mov ebx, dword ptr [eax]
        mov dword ptr [esp + 0x1c], ebx
        test ebx, ebx
        jle loc_9f7
        lea edi, [eax + 8]
        mov dword ptr [esp + 0x38], edx
    loc_94c:
        cmp esi, ecx
        je loc_9e5
        mov eax, dword ptr [edi]
        cmp eax, 4
        je short loc_964
        cmp eax, 6
        jne loc_9e5
    loc_964:
        mov al, byte ptr [esp + esi + ROAD_VISITED_HOME]
        test al, al
        jne short loc_9e5
        lea eax, [ecx*4]
        mov ebx, dword ptr [g_pActivePLC]
        lea eax, [eax + eax*4]
        add eax, ebx
        mov ebp, dword ptr [edi + 4]
        mov edx, dword ptr [edi + 8]
        mov ebx, dword ptr [eax + 0xc]
        sub ebx, ebp
        mov ebp, dword ptr [eax + 0x10]
        sub ebp, edx
        mov eax, dword ptr [eax + 0x14]
        add ebp, ebp
        mov edx, dword ptr [edi + 0xc]
        sub eax, edx
        mov dword ptr [esp + 0x10], ebx
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], ebp
        fild dword ptr [esp + 0x10]
        fxch st(1)
        fmul st(0), st(0)
        fxch st(1)
        fmul st(0), st(0)
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fxch st(1)
        faddp st(2), st(0)
        fmul st(0), st(0)
        faddp st(1), st(0)
        fsqrt
        fcom qword ptr [esp + 0x30]
        fstp qword ptr [esp + 0x10]
        fnstsw ax
        test ah, 1
        je short loc_9e5
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x28], esi
        mov dword ptr [esp + 0x30], edx
    loc_9e5:
        add edi, 0x14
        inc esi
        cmp esi, dword ptr [esp + 0x1c]
        jl loc_94c
        mov edx, dword ptr [esp + 0x38]
    loc_9f7:
        lea edi, [ecx*4]
        mov eax, dword ptr [g_pActivePLC]
        mov ebp, dword ptr [g_pActivePLC]
        lea edi, [edi + edi*4]
        add edi, eax
        mov eax, dword ptr [esp + 0x28]
        shl eax, 2
        lea esi, [eax + eax*4]
        mov eax, dword ptr [edi + 0xc]
        lea ebx, [ebp + esi]
        mov ebp, dword ptr [ebp + esi + 0xc]
        sub eax, ebp
        mov dword ptr [esp + 0x10], eax
        mov ebp, dword ptr [ebx + 0x14]
        fild dword ptr [esp + 0x10]
        mov eax, dword ptr [edi + 0x14]
        sub eax, ebp
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fpatan
        fchs
        fcom qword ptr [g_roadAngleZero]
        fstp qword ptr [esp + 0x10]
        fnstsw ax
        test ah, 1
        je short loc_a60
        fld qword ptr [esp + 0x10]
        fadd qword ptr [g_roadAngleTurn]
        fstp qword ptr [esp + 0x10]
    loc_a60:
        fld qword ptr [esp + 0x10]
        fcomp qword ptr [g_roadAngleTurn]
        fnstsw ax
        test ah, 1
        jne short loc_a7f
        fld qword ptr [esp + 0x10]
        fsub qword ptr [g_roadAngleTurn]
        fstp qword ptr [esp + 0x10]
    loc_a7f:
        lea eax, [ecx + ecx*2]
        mov ebp, dword ptr [g_roadPlacementLookup553784]
        mov byte ptr [esp + ecx + ROAD_VISITED_HOME], 1
        lea ebx, [eax*4]
        mov edi, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x14]
        nop
        mov dword ptr [ebp + ebx], edi
        mov edi, dword ptr [g_roadPlacementLookup553784]
        mov ebp, dword ptr [esp + 0x10]
        mov dword ptr [edi + ebx + 8], eax
        mov dword ptr [edi + ebx + 4], ebp
        mov ebx, dword ptr [g_pTrackRoadSequence]
        mov dword ptr [ebx + edx], ecx
        mov ecx, dword ptr [g_pTrackRoadSequence]
        mov dword ptr [ecx + edx + 8], eax
        mov dword ptr [ecx + edx + 4], ebp
        add edx, 0x18
        mov ecx, dword ptr [g_pTrackRoadSequence]
        mov dword ptr [ecx + edx - 0xc], 0xfffffffe
        mov eax, dword ptr [g_pTrackRoadSequence]
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [eax + edx - 8], 0
        mov dword ptr [eax + edx - 4], 0xc0000000
        mov eax, dword ptr [esp + 0x18]
        mov ebx, dword ptr [g_pActivePLC]
        inc eax
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [ebx + esi + 8]
        cmp eax, 6
        je short loc_b1a
        mov eax, dword ptr [esp + 0x20]
        inc eax
        mov dword ptr [esp + 0x20], eax
        jmp loc_920
    loc_b1a:
        mov ecx, dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x2c]
        mov esi, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x38], eax
        mov dword ptr [esp + 0x18], edx
        mov dword ptr [esp + 0x24], esi
    loc_b36:
        xor esi, esi
        mov eax, dword ptr [g_pActivePLC]
        mov dword ptr [esp + 0x30], 0xfc000000
        mov dword ptr [esp + 0x34], 0x4197d783
        mov edx, dword ptr [eax]
        cmp edx, esi
        jle loc_bf7
        lea edi, [eax + 8]
    loc_b5a:
        cmp esi, ecx
        je loc_beb
        mov eax, dword ptr [edi]
        cmp eax, 5
        je short loc_b6e
        cmp eax, 6
        jne short loc_beb
    loc_b6e:
        mov al, byte ptr [esp + esi + ROAD_VISITED_HOME]
        test al, al
        jne short loc_beb
        lea eax, [ecx*4]
        mov ebx, dword ptr [g_pActivePLC]
        mov ebp, dword ptr [edi + 4]
        lea eax, [eax + eax*4]
        add eax, ebx
        mov ebx, dword ptr [eax + 0xc]
        sub ebx, ebp
        mov ebp, dword ptr [eax + 0x10]
        sub ebp, dword ptr [edi + 8]
        mov eax, dword ptr [eax + 0x14]
        add ebp, ebp
        sub eax, dword ptr [edi + 0xc]
        mov dword ptr [esp + 0x10], ebx
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], ebp
        fild dword ptr [esp + 0x10]
        fxch st(1)
        fmul st(0), st(0)
        fxch st(1)
        fmul st(0), st(0)
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fxch st(1)
        faddp st(2), st(0)
        fmul st(0), st(0)
        faddp st(1), st(0)
        fsqrt
        fcom qword ptr [esp + 0x30]
        fstp qword ptr [esp + 0x10]
        fnstsw ax
        test ah, 1
        je short loc_beb
        mov eax, dword ptr [esp + 0x14]
        mov ebx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x28], esi
        mov dword ptr [esp + 0x30], ebx
    loc_beb:
        add edi, 0x14
        inc esi
        cmp esi, edx
        jl loc_b5a
    loc_bf7:
        lea edi, [ecx*4]
        mov eax, dword ptr [g_pActivePLC]
        mov esi, dword ptr [g_pActivePLC]
        lea edi, [edi + edi*4]
        add edi, eax
        mov eax, dword ptr [esp + 0x28]
        shl eax, 2
        lea edx, [eax + eax*4]
        mov eax, dword ptr [edi + 0xc]
        add esi, edx
        mov ebp, dword ptr [esi + 0xc]
        mov ebx, dword ptr [esi + 0x14]
        sub eax, ebp
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [edi + 0x14]
        fild dword ptr [esp + 0x10]
        sub eax, ebx
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fpatan
        fchs
        fcom qword ptr [g_roadAngleZero]
        fstp qword ptr [esp + 0x10]
        fnstsw ax
        test ah, 1
        je short loc_c5d
        fld qword ptr [esp + 0x10]
        fadd qword ptr [g_roadAngleTurn]
        fstp qword ptr [esp + 0x10]
    loc_c5d:
        fld qword ptr [esp + 0x10]
        fcomp qword ptr [g_roadAngleTurn]
        fnstsw ax
        test ah, 1
        jne short loc_c7c
        fld qword ptr [esp + 0x10]
        fsub qword ptr [g_roadAngleTurn]
        fstp qword ptr [esp + 0x10]
    loc_c7c:
        lea eax, [ecx + ecx*2]
        mov esi, dword ptr [g_roadPlacementLookup553784]
        lea edi, [eax*4]
        mov eax, dword ptr [esp + 0x18]
        neg eax
        mov ebx, dword ptr [esp + 0x10]
        mov dword ptr [esi + edi], eax
        mov esi, dword ptr [g_roadPlacementLookup553784]
        mov eax, dword ptr [esp + 0x14]
        mov byte ptr [esp + ecx + ROAD_VISITED_HOME], 1
        mov dword ptr [esi + edi + 8], eax
        mov dword ptr [esi + edi + 4], ebx
        mov esi, dword ptr [esp + 0x24]
        mov ebp, dword ptr [g_pTrackRoadSequence]
        add esi, 0x18
        mov dword ptr [ebp + esi - 0xc], ecx
        mov ecx, dword ptr [g_pTrackRoadSequence]
        mov dword ptr [esp + 0x24], esi
        nop
        mov dword ptr [ecx + esi - 4], eax
        mov eax, dword ptr [esp + 0x18]
        inc eax
        mov dword ptr [ecx + esi - 8], ebx
        mov ecx, dword ptr [esp + 0x28]
        mov ebx, dword ptr [g_pActivePLC]
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [ebx + edx + 8]
        cmp eax, 6
        je short loc_cfe
        mov eax, dword ptr [esp + 0x20]
        inc eax
        mov dword ptr [esp + 0x20], eax
        jmp loc_b36
    loc_cfe:
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x18], eax
    loc_d06:
        lea edx, [ecx*4]
        mov eax, dword ptr [g_pActivePLC]
        lea edx, [edx + edx*4]
        add edx, eax
        mov ebx, dword ptr [edx + 8]
        cmp ebx, 7
        jne loc_eba
        xor esi, esi
        mov ebx, dword ptr [eax]
        mov dword ptr [esp + 0x38], ebx
        test ebx, ebx
        mov dword ptr [esp + 0x30], 0xfc000000
        mov dword ptr [esp + 0x34], 0x4197d783
        jle loc_dc4
        lea edi, [eax + 8]
    loc_d46:
        cmp esi, ecx
        je short loc_dba
        mov eax, dword ptr [edi]
        cmp eax, 7
        jne short loc_dba
        mov al, byte ptr [esp + esi + ROAD_VISITED_HOME]
        test al, al
        jne short loc_dba
        mov ebx, dword ptr [edx + 0xc]
        mov eax, dword ptr [edi + 4]
        sub ebx, eax
        mov ebp, dword ptr [edx + 0x10]
        mov eax, dword ptr [edi + 8]
        mov dword ptr [esp + 0x10], ebx
        fild dword ptr [esp + 0x10]
        sub ebp, eax
        mov eax, dword ptr [edx + 0x14]
        add ebp, ebp
        sub eax, dword ptr [edi + 0xc]
        fmul st(0), st(0)
        mov dword ptr [esp + 0x10], ebp
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fxch st(1)
        fmul st(0), st(0)
        faddp st(2), st(0)
        fmul st(0), st(0)
        faddp st(1), st(0)
        fsqrt
        fcom qword ptr [esp + 0x30]
        fstp qword ptr [esp + 0x10]
        fnstsw ax
        test ah, 1
        je short loc_dba
        mov eax, dword ptr [esp + 0x14]
        mov ebx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x28], esi
        mov dword ptr [esp + 0x30], ebx
    loc_dba:
        add edi, 0x14
        inc esi
        cmp esi, dword ptr [esp + 0x38]
        jl short loc_d46
    loc_dc4:
        mov esi, dword ptr [esp + 0x28]
        mov eax, dword ptr [g_pActivePLC]
        shl esi, 2
        lea esi, [esi + esi*4]
        add esi, eax
        mov eax, dword ptr [edx + 0xc]
        sub eax, dword ptr [esi + 0xc]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [edx + 0x14]
        fild dword ptr [esp + 0x10]
        sub eax, dword ptr [esi + 0x14]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fpatan
        fchs
        fcom qword ptr [g_roadAngleZero]
        fstp qword ptr [esp + 0x10]
        fnstsw ax
        test ah, 1
        je short loc_e14
        fld qword ptr [esp + 0x10]
        fadd qword ptr [g_roadAngleTurn]
        fstp qword ptr [esp + 0x10]
    loc_e14:
        fld qword ptr [esp + 0x10]
        fcomp qword ptr [g_roadAngleTurn]
        fnstsw ax
        test ah, 1
        jne short loc_e33
        fld qword ptr [esp + 0x10]
        fsub qword ptr [g_roadAngleTurn]
        fstp qword ptr [esp + 0x10]
    loc_e33:
        lea eax, [ecx + ecx*2]
        mov edx, dword ptr [g_roadPlacementLookup553784]
        mov byte ptr [esp + ecx + ROAD_VISITED_HOME], 1
        lea esi, [eax*4]
        mov edi, dword ptr [esp + 0x18]
        mov dword ptr [edx + esi], edi
        mov edx, dword ptr [g_roadPlacementLookup553784]
        mov eax, dword ptr [esp + 0x14]
        mov ebx, dword ptr [esp + 0x10]
        mov dword ptr [edx + esi + 8], eax
        lea eax, [edi + edi*2]
        mov dword ptr [edx + esi + 4], ebx
        mov ebx, dword ptr [g_pTrackRoadSequence]
        mov dword ptr [ebx + eax*8], ecx
        mov ecx, dword ptr [g_pTrackRoadSequence]
        mov ebx, dword ptr [esp + 0x10]
        lea edx, [eax*8]
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [ecx + edx + 8], eax
        inc edi
        mov dword ptr [ecx + edx + 4], ebx
        mov dword ptr [esp + 0x18], edi
        mov ecx, dword ptr [g_pTrackRoadSequence]
        mov dword ptr [ecx + edx + 0xc], 0xffffffff
        mov eax, dword ptr [g_pTrackRoadSequence]
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [eax + edx + 0x10], 0
        mov dword ptr [eax + edx + 0x14], 0xbff00000
    loc_eba:
        mov eax, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x44]
        inc eax
        mov dword ptr [esp + 0x20], eax
        cmp edx, eax
        jg loc_719
    loc_ecf:
        xor esi, esi
        mov eax, dword ptr [g_pActivePLC]
        mov edx, dword ptr [eax]
        cmp edx, esi
        jle short loc_ef3
        add eax, 8
    find_final_type_zero:
        mov ebx, dword ptr [eax]
        test ebx, ebx
        je short loc_eef
        add eax, 0x14
        inc esi
        cmp esi, edx
        jl short find_final_type_zero
        jmp short loc_ef3
    loc_eef:
        mov dword ptr [esp + 0x28], esi
    loc_ef3:
        lea eax, [ecx*4]
        mov edx, dword ptr [g_pActivePLC]
        mov esi, dword ptr [esp + 0x28]
        shl esi, 2
        lea eax, [eax + eax*4]
        add eax, edx
        lea esi, [esi + esi*4]
        add esi, edx
        mov edx, dword ptr [eax + 0xc]
        mov eax, dword ptr [eax + 0x14]
        nop
        mov ebp, dword ptr [esi + 0x14]
        mov ebx, dword ptr [esi + 0xc]
        sub edx, ebx
        sub eax, ebp
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fpatan
        fchs
        fcom qword ptr [g_roadAngleZero]
        fstp qword ptr [esp + 0x10]
        fnstsw ax
        test ah, 1
        je short loc_f55
        fld qword ptr [esp + 0x10]
        fadd qword ptr [g_roadAngleTurn]
        fstp qword ptr [esp + 0x10]
    loc_f55:
        fld qword ptr [esp + 0x10]
        fcomp qword ptr [g_roadAngleTurn]
        fnstsw ax
        test ah, 1
        jne short publish_final_sequence_entry
        fld qword ptr [esp + 0x10]
        fsub qword ptr [g_roadAngleTurn]
        fstp qword ptr [esp + 0x10]
    publish_final_sequence_entry:
        lea eax, [ecx + ecx*2]
        mov edx, dword ptr [g_roadPlacementLookup553784]
        mov byte ptr [esp + ecx + ROAD_VISITED_HOME], 1
        lea esi, [eax*4]
        mov edi, dword ptr [esp + 0x18]
        mov dword ptr [edx + esi], edi
        mov edx, dword ptr [g_roadPlacementLookup553784]
        mov eax, dword ptr [esp + 0x14]
        mov ebx, dword ptr [esp + 0x10]
        mov dword ptr [edx + esi + 8], eax
        lea eax, [edi + edi*2]
        mov dword ptr [edx + esi + 4], ebx
        mov ebx, dword ptr [g_pTrackRoadSequence]
        mov dword ptr [ebx + eax*8], ecx
        mov ecx, dword ptr [g_pTrackRoadSequence]
        mov ebx, dword ptr [esp + 0x10]
        lea edx, [eax*8]
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [ecx + edx + 8], eax
        mov dword ptr [ecx + edx + 4], ebx
        mov ecx, dword ptr [g_pTrackRoadSequence]
        mov dword ptr [ecx + edx + 0xc], 0xffffffff
        mov eax, dword ptr [g_pTrackRoadSequence]
        mov dword ptr [eax + edx + 0x10], 0
        mov dword ptr [eax + edx + 0x14], 0xbff00000
        mov edx, dword ptr [esp + 0x3c]
        lea eax, [edi + 1]
        pop ebp
        mov dword ptr [g_roadCandidateCount553074], edx
        pop edi
        mov dword ptr [g_TrackSplineCount], eax
        xor eax, eax
        pop esi
        pop ebx
        add esp, ROAD_FRAME_BYTES
        ret
    }
}
