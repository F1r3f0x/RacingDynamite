/* Complete four-wheel contact and event consumer; original filename unknown. */
#include "race_vehicle_contacts.h"
#include "race_physics_tick.h"
#include "race_dynamics.h"
#include "race_road_reset.h"
#include "race_vehicle_object_update.h"
#include "race_vehicle_wreck.h"
#include "race_ghost_motion.h"
#include "menu_spatial_raycast.h"
#include "random.h"
#include "log.h"
#include "crt_float_to_integer.h"
extern int32_t g_CinematicCameraAngleState;
extern volatile int32_t g_IsSplitScreen;
extern volatile double g_RaceTimer;
extern int32_t g_TrackSplineCount;
extern volatile int32_t g_gameMode527F6C;
extern const volatile LisaObjectMesh * volatile g_ghostCarModels5DB000[11];
extern volatile LisaObjectMesh * volatile g_ghostWheelModels552E60[11][4];
extern volatile int32_t g_ghostWheelOffsetX5533B0[11][4];
extern volatile int32_t g_ghostWheelOffsetZ553300[11][4];
extern uint8_t * volatile g_pGamePlayers;
extern uint8_t * volatile g_pGameRacerStates;
extern volatile LisaObjectDescriptor * volatile g_pRaceCarDescriptors5DB02C;
extern volatile RaceWheelModelGeometry * volatile g_pRaceWheelModelGeometry563DA4;
extern uint8_t * volatile g_pVehicleCameraStates;
extern volatile int32_t g_physicsTransformSoundCooldown;
extern volatile uint8_t g_raceChangedCarMeshScratch[];
extern volatile SceneryParticle g_raceParticleScratch;
extern volatile double g_raceTime553090;
extern volatile int32_t g_raceTrackStyle563CE8;
extern volatile uint32_t g_resetShake527F40[2];
extern volatile uint32_t g_resetWord5285D0;
extern volatile int32_t g_variable553280;
extern int32_t g_leaderDebounceTimer4949A8;
extern double g_physicsModelGrip[12], g_physicsGroundGrip[30], g_physicsAiGrip[44];
extern int32_t g_raceAiModelRankIndex[11];
extern int32_t g_raceSmokeFrames[18][4];
const double g_contactsRayHeight=50.0;
const double g_contactsSupportMargin=20.0;
const double g_contactsQuarter=0.25;
const double g_contactsFixedScale=1024.0;
const double g_contactsParticleRange=4.0;
const double g_contactsParticleBias=2.0;
const double g_contactsThree=3.0;
const double g_contactsParticleSpinRange=100.0;
const double g_contactsMeshScaleX=1.2;
const double g_contactsMeshScaleY=0.2;
const double g_contactsMeshScaleZ=1.6;
const double g_contactsSmokePeriod=6.0;
const double g_contactsSmokePositionBias=25.0;
const double g_contactsSmokeHeight=10.0;
const double g_contactsHalf=0.5;
const double g_contactsOne=1.0;
const double g_contactsSmokeRotation=150.0;

/* @original sub_00426B40 (IGN_WIN.EXE @ 0x00426B40, original source unknown)
 * @fidelity EXACT
 * Original-evidence364-byte frame/access/private-x87 exception; see windows_race_vehicle_contacts.md. */
__declspec(naked)
void sub_00426B40(int32_t racer_index,int32_t contact_event)
{
    RaceVehicleContactsFrame frame;
    enum {
        VC_RACER_OFFSET = offsetof(RaceVehicleContactsFrame,racer_offset),
        VC_TEMPORARY = offsetof(RaceVehicleContactsFrame,temporary),
        VC_RACER_WORD_CURSOR = offsetof(RaceVehicleContactsFrame,racer_word_cursor),
        VC_PACKET_CURSOR = offsetof(RaceVehicleContactsFrame,packet_cursor),
        VC_UNTOUCHED_WORD = offsetof(RaceVehicleContactsFrame,untouched_word),
        VC_WHEEL_RACER_OFFSET = offsetof(RaceVehicleContactsFrame,wheel_racer_offset),
        VC_NEGATIVE_HEIGHT_SUM = offsetof(RaceVehicleContactsFrame,negative_height_sum),
        VC_SIDE_A = offsetof(RaceVehicleContactsFrame,side_a),
        VC_SIDE_B = offsetof(RaceVehicleContactsFrame,side_b),
        VC_DIAGONAL_A = offsetof(RaceVehicleContactsFrame,diagonal_a),
        VC_DIAGONAL_B = offsetof(RaceVehicleContactsFrame,diagonal_b),
        VC_WHEEL_X = offsetof(RaceVehicleContactsFrame,wheel_x),
        VC_WHEEL_HEIGHTS = offsetof(RaceVehicleContactsFrame,wheel_heights),
        VC_PACKETS = offsetof(RaceVehicleContactsFrame,packets)
    };
    __asm {
        /* Allocate the complete364-byte native frame; initialize only the original accumulator words. */
        sub esp, 0x16c
        mov dword ptr [esp + VC_NEGATIVE_HEIGHT_SUM + 0], 0
        mov dword ptr [esp + VC_NEGATIVE_HEIGHT_SUM + 4], 0
        mov dword ptr [esp + VC_DIAGONAL_A + 0], 0
        mov dword ptr [esp + VC_DIAGONAL_A + 4], 0
        mov dword ptr [esp + VC_DIAGONAL_B + 0], 0
        mov dword ptr [esp + VC_SIDE_B + 0], 0
        push ebx
        push esi
        push edi
        push ebp
        mov eax, dword ptr [esp + 384]
        mov ecx, dword ptr [esp + 384]
        mov dword ptr [esp + VC_DIAGONAL_B + 20], 0
        mov dword ptr [esp + VC_SIDE_A + 16], 0
        shl eax, 8
        add eax, ecx
        mov dword ptr [esp + VC_SIDE_A + 20], 0
        lea edx, [eax + eax*8]
        mov dword ptr [esp + VC_SIDE_B + 20], 0
        lea eax, [ecx + edx*2]
        shl eax, 2
        mov dword ptr [esp + VC_RACER_OFFSET + 16], eax
        /* Publish previous wheel tags, reset four live material words, then visit all four rotated contacts. */
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov edx, dword ptr [eax + 0x150]
        mov dword ptr [eax + 0x160], edx
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov edx, dword ptr [eax + 0x154]
        mov dword ptr [eax + 0x164], edx
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov edx, dword ptr [eax + 0x158]
        mov dword ptr [eax + 0x168], edx
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov edx, dword ptr [eax + 0x15c]
        mov dword ptr [eax + 0x16c], edx
        mov edx, 0xffffffff
        mov ebx, dword ptr [g_pGameRacerStates]
        mov dword ptr [ebx + ecx + 0x150], edx
        mov ebx, dword ptr [g_pGameRacerStates]
        lea eax, [esp + VC_PACKETS + 16]
        mov dword ptr [esp + VC_RACER_WORD_CURSOR + 16], ecx
        mov dword ptr [ebx + ecx + 0x154], edx
        mov dword ptr [esp + VC_PACKET_CURSOR + 16], eax
        mov ebx, dword ptr [g_pGameRacerStates]
        mov dword ptr [esp + VC_WHEEL_RACER_OFFSET + 16], ecx
        mov dword ptr [ebx + ecx + 0x158], edx
        mov ebx, dword ptr [g_pGameRacerStates]
        mov dword ptr [ebx + ecx + 0x15c], edx
        lea ebx, [esp + VC_WHEEL_HEIGHTS + 16]
        /* Retain extended FCOS/FSIN intermediates, live wheel offsets and exact three-FTOL call order. */
    contacts_426c5f:
        mov edx, dword ptr [g_pGameRacerStates]
        mov ebp, dword ptr [g_pGameRacerStates]
        add edx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov eax, dword ptr [esp + VC_WHEEL_RACER_OFFSET + 16]
        add eax, ebp
        fld qword ptr [edx + 0xf8]
        fcos
        fld qword ptr [edx + 0xf8]
        fsin
        fld qword ptr [eax + 0x2fc]
        fmul st(0), st(2)
        fld qword ptr [eax + 0x31c]
        fmul st(0), st(2)
        fxch st(3)
        fmul qword ptr [eax + 0x31c]
        fxch st(3)
        fsubp st(1), st(0)
        fld qword ptr [edx + 8]
        fxch st(1)
        fmul qword ptr [edx + 0x5cc]
        fld qword ptr [eax + 0x2fc]
        fmulp st(3), st(0)
        fadd qword ptr [edx]
        fxch st(3)
        faddp st(2), st(0)
        fxch st(1)
        fmul qword ptr [edx + 0x5cc]
        fxch st(2)
        fstp qword ptr [esp + VC_WHEEL_X + 16]
        fxch st(1)
        fadd qword ptr [edx + 0x10]
        fst qword ptr [esp + VC_TEMPORARY + 16]
        call _ftol
        fadd qword ptr [g_contactsRayHeight]
        push eax
        call _ftol
        fld qword ptr [esp + VC_WHEEL_X + 20]
        push eax
        call _ftol
        push eax
        call Menu_RaycastSpatialGrid
        lea ecx, [esp + VC_WHEEL_HEIGHTS + 28]
        add esp, 0xc
        mov ebp, eax
        cmp ebx, ecx
        jne contacts_426d4e
        /* First-wheel special query may replace the physical second argument with event1. */
        mov eax, dword ptr [g_resetWord5285D0]
        cmp eax, 1
        jne contacts_426d4e
        mov esi, dword ptr [g_pGameRacerStates]
        push 0x32
        add esi, dword ptr [esp + VC_RACER_OFFSET + 20]
        push -1
        fld qword ptr [esi + 0x10]
        call _ftol
        fld qword ptr [esi + 8]
        push eax
        call _ftol
        fld qword ptr [esi]
        push eax
        call _ftol
        push eax
        call sub_00427DC0
        add esp, 0x14
        mov ecx, dword ptr [eax]
        cmp ecx, 0x12d
        jne contacts_426d4e
        mov dword ptr [esp + 388], 1
        /* Lap/checkpoint crossing and finish bookkeeping retain signed wrapping and repeated live reads. */
    contacts_426d4e:
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        add ecx, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [ecx + 0x378]
        cmp edx, 3
        jne contacts_426ee2
        mov eax, dword ptr [ebp + 0x38]
        test eax, eax
        jne contacts_426ee2
        mov eax, dword ptr [ecx + 0x370]
        cdq
        xor eax, edx
        sub eax, edx
        mov edx, dword ptr [g_TrackSplineCount]
        sub eax, edx
        cmp eax, -1
        jne contacts_426ee2
        mov eax, dword ptr [ecx + 0x604]
        test eax, eax
        jne contacts_426ee2
        inc dword ptr [ecx + 0x374]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov edx, dword ptr [g_pGameRacerStates]
        mov dword ptr [edx + ecx + 0x378], 0
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ecx
        mov esi, dword ptr [eax + 0x374]
        cmp esi, 3
        jl contacts_426e5c
        mov ecx, dword ptr [g_gameMode527F6C]
        cmp ecx, 3
        je contacts_426e5c
        mov dword ptr [eax + 0x528], 1
        mov eax, dword ptr [g_pGameRacerStates]
        mov edi, dword ptr [esp + 384]
        add eax, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov edx, dword ptr [eax + 0x39c]
        mov dword ptr [eax + 0x3a0], edx
        mov esi, dword ptr [g_variable553280]
        inc esi
        test edi, edi
        mov dword ptr [g_variable553280], esi
        je contacts_426e22
        cmp edi, 1
        jne contacts_426e5c
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne contacts_426e5c
    contacts_426e22:
        mov dword ptr [g_RaceTimer], 0
        mov dword ptr [g_RaceTimer + 4], 0
        mov dword ptr [g_CinematicCameraAngleState], 3
        mov ecx, dword ptr [esp + 384]
        mov dword ptr [g_leaderDebounceTimer4949A8], 0x64
        mov dword ptr [g_resetShake527F40 + ecx*4], 0
    contacts_426e5c:
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        add ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ecx + 0x3b0]
        mov dword ptr [ecx + 0x3b8], eax
        mov edx, dword ptr [ecx + 0x3ac]
        mov dword ptr [ecx + 0x3b4], edx
        mov edx, dword ptr [g_pGameRacerStates]
        add edx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov eax, dword ptr [edx + 0x374]
        cmp eax, 4
        jge contacts_426ebf
        lea esi, [eax*8]
        mov edi, dword ptr [edx + 0x3b0]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        add esi, eax
        mov dword ptr [esi + ecx + 0x3b8], edi
        mov eax, dword ptr [edx + 0x3ac]
        mov dword ptr [esi + ecx + 0x3b4], eax
    contacts_426ebf:
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov edx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [g_raceTime553090 + 4]
        mov dword ptr [edx + ecx + 0x3d8], eax
        mov esi, dword ptr [g_raceTime553090]
        mov dword ptr [edx + ecx + 0x3d4], esi
    contacts_426ee2:
        mov eax, dword ptr [ebp + 0x38]
        cmp eax, 0x2710
        je contacts_426efd
        mov edx, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov dword ptr [edx + ecx + 0x370], eax
        /* Solve the contacted triangle plane with the original x87 operand schedule and integer differences. */
    contacts_426efd:
        fild dword ptr [ebp + 8]
        fild dword ptr [ebp + 0x18]
        fild dword ptr [ebp + 0xc]
        fild dword ptr [ebp + 0x10]
        fxch st(2)
        fsubr qword ptr [esp + VC_TEMPORARY + 16]
        fxch st(2)
        fsubr qword ptr [esp + VC_WHEEL_X + 16]
        mov eax, dword ptr [ebp + 0x24]
        lea ecx, [esp + VC_WHEEL_HEIGHTS + 24]
        sub eax, dword ptr [ebp + 0x18]
        mov dword ptr [esp + VC_TEMPORARY + 16], eax
        mov eax, dword ptr [ebp + 0x1c]
        sub eax, dword ptr [ebp + 0x10]
        fild dword ptr [esp + VC_TEMPORARY + 16]
        mov dword ptr [esp + VC_TEMPORARY + 16], eax
        mov eax, dword ptr [ebp + 0x20]
        sub eax, dword ptr [ebp + 0x14]
        cmp ebx, ecx
        fsubrp st(3), st(0)
        fild dword ptr [esp + VC_TEMPORARY + 16]
        fxch st(2)
        fmulp st(3), st(0)
        fsubp st(1), st(0)
        fild dword ptr [ebp + 4]
        mov dword ptr [esp + VC_TEMPORARY + 16], eax
        fmulp st(1), st(0)
        fild dword ptr [esp + VC_TEMPORARY + 16]
        fxch st(1)
        faddp st(2), st(0)
        fmul st(0), st(2)
        fild dword ptr [ebp + 0x14]
        fxch st(1)
        faddp st(2), st(0)
        fxch st(1)
        fdivrp st(2), st(0)
        faddp st(1), st(0)
        fstp qword ptr [ebx]
        fld qword ptr [ebx]
        jbe contacts_426f75
        fadd qword ptr [esp + VC_SIDE_A + 16]
        fstp qword ptr [esp + VC_SIDE_A + 16]
        jmp contacts_426f7d
    contacts_426f75:
        fadd qword ptr [esp + VC_SIDE_B + 16]
        fstp qword ptr [esp + VC_SIDE_B + 16]
    contacts_426f7d:
        lea eax, [esp + VC_WHEEL_HEIGHTS + 16]
        cmp ebx, eax
        je contacts_426f99
        lea eax, [esp + VC_WHEEL_HEIGHTS + 40]
        cmp ebx, eax
        je contacts_426f99
        fld qword ptr [ebx]
        fadd qword ptr [esp + VC_DIAGONAL_A + 16]
        fstp qword ptr [esp + VC_DIAGONAL_A + 16]
        jmp contacts_426fa3
    contacts_426f99:
        fld qword ptr [ebx]
        fadd qword ptr [esp + VC_DIAGONAL_B + 16]
        fstp qword ptr [esp + VC_DIAGONAL_B + 16]
        /* Copy the complete64-byte ray packet forward with the incoming direction flag unchanged. */
    contacts_426fa3:
        mov edi, dword ptr [esp + VC_PACKET_CURSOR + 16]
        mov esi, ebp
        mov ecx, 0x10
        add ebx, 8
        rep movsd
        fld qword ptr [g_contactsSupportMargin]
        fsub qword ptr [ebx - 8]
        mov eax, dword ptr [esp + VC_PACKET_CURSOR + 16]
        mov esi, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + VC_RACER_WORD_CURSOR + 16]
        mov edi, dword ptr [esp + VC_WHEEL_RACER_OFFSET + 16]
        mov edx, dword ptr [eax]
        add ecx, 4
        mov eax, dword ptr [esp + VC_RACER_OFFSET + 16]
        add edi, 8
        mov dword ptr [esi + ecx + 0x14c], edx
        mov dword ptr [esp + VC_RACER_WORD_CURSOR + 16], ecx
        mov esi, dword ptr [g_pGameRacerStates]
        mov dword ptr [esp + VC_WHEEL_RACER_OFFSET + 16], edi
        fcomp qword ptr [esi + eax + 8]
        mov dword ptr [esi + ecx + 0x5d4], edx
        mov esi, dword ptr [esp + VC_PACKET_CURSOR + 16]
        add esi, 0x40
        mov dword ptr [esp + VC_PACKET_CURSOR + 16], esi
        fnstsw ax
        fld qword ptr [esp + VC_NEGATIVE_HEIGHT_SUM + 16]
        fsub qword ptr [ebx - 8]
        sahf
        lea eax, [esp + VC_PACKETS + 16]
        fstp qword ptr [esp + VC_NEGATIVE_HEIGHT_SUM + 16]
        cmp ebx, eax
        jb contacts_426c5f
        /* Choose new/previous tracking words, publish progress and advance the original quarter-track state machine. */
        xor esi, esi
        mov eax, dword ptr [esp + VC_PACKETS + 136]
        cmp dword ptr [esp + VC_PACKETS + 72], eax
        jne contacts_427036
        mov esi, 1
    contacts_427036:
        xor edx, edx
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        add ecx, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [ecx + 0x270]
        cmp ebx, 1
        je contacts_427077
        mov eax, dword ptr [ecx + 0x278]
        cmp eax, edx
        jne contacts_427077
        mov eax, dword ptr [ebp]
        cmp eax, -1
        je contacts_427077
        test esi, esi
        je contacts_427077
        mov eax, dword ptr [esp + VC_PACKETS + 16]
        cmp eax, 0x64
        jge contacts_427077
        mov eax, dword ptr [ecx + 0x350]
        cmp eax, 1
        jne contacts_427091
    contacts_427077:
        mov eax, dword ptr [ecx + 0x364]
        mov ebx, dword ptr [ecx + 0x36c]
        mov dword ptr [esp + VC_PACKETS + 72], eax
        mov dword ptr [esp + VC_PACKETS + 76], ebx
    contacts_427091:
        mov eax, dword ptr [esp + VC_PACKETS + 72]
        cmp eax, 0x2710
        je contacts_4270e7
        mov eax, dword ptr [ecx + 0x364]
        mov ebx, dword ptr [esp + VC_PACKETS + 72]
        cmp ebx, eax
        je contacts_4270bb
        mov edx, 1
        mov dword ptr [ecx + 0x368], eax
    contacts_4270bb:
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov eax, dword ptr [esp + VC_PACKETS + 72]
        mov esi, dword ptr [g_pGameRacerStates]
        mov dword ptr [esi + ecx + 0x364], eax
        mov eax, dword ptr [esp + VC_PACKETS + 76]
        mov esi, dword ptr [g_pGameRacerStates]
        mov dword ptr [esi + ecx + 0x36c], eax
    contacts_4270e7:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        cmp edx, 1
        jne contacts_427102
        mov dword ptr [eax + ecx + 0x608], 0
        jmp contacts_427113
    contacts_427102:
        lea eax, [eax + ecx + 0x608]
        mov ecx, dword ptr [eax]
        cmp ecx, 0x1d
        jge contacts_427113
        inc ecx
        mov dword ptr [eax], ecx
    contacts_427113:
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov edx, dword ptr [eax + 0x378]
        lea ecx, [eax + 0x378]
        test edx, edx
        jne contacts_427159
        mov eax, dword ptr [eax + 0x364]
        cdq
        xor eax, edx
        sub eax, edx
        mov esi, eax
        mov eax, dword ptr [g_TrackSplineCount]
        cdq
        and edx, 3
        add eax, edx
        sar eax, 2
        cmp esi, eax
        jl contacts_4271c7
        add eax, eax
        cmp eax, esi
        jle contacts_4271c7
        mov dword ptr [ecx], 1
        jmp contacts_4271c7
    contacts_427159:
        cmp edx, 1
        jne contacts_427193
        mov eax, dword ptr [eax + 0x364]
        cdq
        xor eax, edx
        sub eax, edx
        mov esi, eax
        mov eax, dword ptr [g_TrackSplineCount]
        cdq
        and edx, 3
        add eax, edx
        sar eax, 2
        lea edx, [eax*2]
        cmp edx, esi
        jg contacts_4271c7
        lea eax, [eax + eax*2]
        cmp eax, esi
        jle contacts_4271c7
        mov dword ptr [ecx], 2
        jmp contacts_4271c7
    contacts_427193:
        cmp edx, 2
        jne contacts_4271c7
        mov eax, dword ptr [eax + 0x364]
        cdq
        xor eax, edx
        sub eax, edx
        mov esi, eax
        mov eax, dword ptr [g_TrackSplineCount]
        cdq
        and edx, 3
        add eax, edx
        sar eax, 2
        lea edx, [eax + eax*2]
        cmp edx, esi
        jg contacts_4271c7
        shl eax, 2
        cmp eax, esi
        jle contacts_4271c7
        mov dword ptr [ecx], 3
        /* Average four valid material grip values; human style3 shares the physical score span. */
    contacts_4271c7:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov dword ptr [eax + ecx + 0x5fc], 0
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, ecx
        mov ecx, dword ptr [esi + 0x150]
        test ecx, ecx
        jl contacts_427381
        cmp ecx, 0x1e
        jge contacts_427381
        mov edi, dword ptr [esi + 0x154]
        test edi, edi
        jl contacts_427381
        cmp edi, 0x1e
        jge contacts_427381
        mov edx, dword ptr [esi + 0x158]
        test edx, edx
        jl contacts_427381
        cmp edx, 0x1e
        jge contacts_427381
        mov eax, dword ptr [esi + 0x15c]
        test eax, eax
        jl contacts_427381
        cmp eax, 0x1e
        jge contacts_427381
        fld qword ptr [g_physicsGroundGrip + edx*8]
        fadd qword ptr [g_physicsGroundGrip + eax*8]
        fadd qword ptr [g_physicsGroundGrip + edi*8]
        fadd qword ptr [g_physicsGroundGrip + ecx*8]
        mov ecx, dword ptr [esp + 384]
        fmul qword ptr [g_contactsQuarter]
        lea eax, [ecx + ecx*8]
        lea edx, [ecx + eax*2]
        fstp qword ptr [esi + 0x148]
        lea esi, [edx*4]
        mov edi, dword ptr [g_pGamePlayers]
        add edi, esi
        mov ebx, dword ptr [edi + 4]
        cmp ebx, 1
        je contacts_4272fd
        lea edx, [ecx*8]
        mov eax, dword ptr [g_pGameRacerStates]
        sub edx, ecx
        mov ebx, dword ptr [edi]
        lea edx, [ecx + edx*4]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        shl edx, 4
        fld qword ptr [eax + ecx + 0x148]
        fmul qword ptr [g_physicsModelGrip + ebx*8]
        mov eax, dword ptr [g_pVehicleCameraStates]
        fstp qword ptr [eax + edx + 0xc4]
        mov ecx, dword ptr [g_pGamePlayers]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ebx, dword ptr [ecx + esi]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        fld qword ptr [g_physicsModelGrip + ebx*8]
        fmul qword ptr [eax + ecx + 0x148]
        mov ebx, dword ptr [g_raceTrackStyle563CE8]
        mov eax, dword ptr [g_pVehicleCameraStates]
        fmul qword ptr [g_raceGhostStyleScores + ebx*8]
        fstp qword ptr [eax + edx + 0xcc]
        jmp contacts_427381
    contacts_4272fd:
        mov edx, dword ptr [esp + 384]
        mov eax, dword ptr [esp + 384]
        shl edx, 3
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        sub edx, eax
        mov ebx, dword ptr [g_pVehicleCameraStates]
        lea edx, [eax + edx*4]
        mov eax, dword ptr [g_pGameRacerStates]
        shl edx, 4
        fld qword ptr [eax + ecx + 0x148]
        fmul qword ptr [g_physicsModelGrip + 88]
        fstp qword ptr [ebx + edx + 0xc4]
        mov eax, dword ptr [g_pGamePlayers]
        mov ebp, dword ptr [eax + esi]
        mov esi, dword ptr [g_raceTrackStyle563CE8]
        lea ebx, [esi + esi*4]
        mov ecx, dword ptr [g_raceAiModelRankIndex + ebp*4]
        mov eax, dword ptr [g_pGameRacerStates]
        nop
        lea esi, [esi + ebx*2]
        mov ebx, dword ptr [esp + VC_RACER_OFFSET + 16]
        add ecx, esi
        fld qword ptr [g_physicsAiGrip + ecx*8]
        fmul qword ptr [eax + ebx + 0x148]
        mov ecx, dword ptr [g_pVehicleCameraStates]
        fmul qword ptr [g_physicsModelGrip + 88]
        fstp qword ptr [ecx + edx + 0xcc]
        /* Publish all four64-byte packets, preserving the native repeated base reads and countdown loops. */
    contacts_427381:
        mov eax, dword ptr [esp + VC_RACER_OFFSET + 16]
        lea edx, [esp + VC_PACKETS + 16]
        mov ecx, 4
    contacts_42738e:
        mov esi, 0x10
    contacts_427393:
        mov edi, dword ptr [edx]
        mov ebx, dword ptr [g_pGameRacerStates]
        add edx, 4
        add eax, 4
        dec esi
        nop
        mov dword ptr [ebx + eax + 0x16c], edi
        jne contacts_427393
        dec ecx
        jne contacts_42738e
        /* Average wheel heights and retain all event-specific particle/live-state writes. */
        fld qword ptr [esp + VC_NEGATIVE_HEIGHT_SUM + 16]
        fmul qword ptr [g_contactsQuarter]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        add ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ecx + 0x124]
        mov ebp, dword ptr [esp + 388]
        mov dword ptr [ecx + 0x12c], eax
        cmp ebp, -1
        mov edx, dword ptr [ecx + 0x120]
        mov dword ptr [ecx + 0x128], edx
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov ebx, dword ptr [g_pGameRacerStates]
        jne contacts_427484
        fstp qword ptr [ebx + ecx + 0x120]
        mov eax, dword ptr [g_pGameRacerStates]
        mov esi, 1
        mov dword ptr [eax + ecx + 0x354], esi
        mov dword ptr [g_raceParticleScratch], 3
        mov edi, dword ptr [g_pGameRacerStates]
        add edi, ecx
        fld qword ptr [edi + 0x48]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 4], eax
        fld qword ptr [edi + 8]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        fld qword ptr [edi + 0x50]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov ecx, dword ptr [esp + 384]
        mov dword ptr [g_raceParticleScratch + 12], eax
        mov dword ptr [g_raceParticleScratch + 16], ecx
        mov dword ptr [g_raceParticleScratch + 28], esi
        mov dword ptr [g_raceParticleScratch + 20], 0
        mov dword ptr [g_raceParticleScratch + 24], 0x50
        jmp contacts_427547
    contacts_427484:
        fstp qword ptr [ebx + ecx + 0x120]
        mov eax, dword ptr [esp + 388]
        cmp eax, -2
        jne contacts_4274b7
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov dword ptr [eax + ecx + 0x358], 1
        mov dword ptr [g_raceParticleScratch], 7
        jmp contacts_4274e5
    contacts_4274b7:
        mov eax, dword ptr [esp + 388]
        cmp eax, -3
        jne contacts_427554
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov dword ptr [eax + ecx + 0x35c], 1
        mov dword ptr [g_raceParticleScratch], 0xa
    contacts_4274e5:
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, ecx
        fld qword ptr [esi + 0x48]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 4], eax
        fld qword ptr [esi + 8]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        fld qword ptr [esi + 0x50]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov ecx, dword ptr [esp + 384]
        mov dword ptr [g_raceParticleScratch + 12], eax
        mov dword ptr [g_raceParticleScratch + 20], 0
        mov dword ptr [g_raceParticleScratch + 24], 0x50
        mov dword ptr [g_raceParticleScratch + 16], ecx
    contacts_427547:
        push OFFSET g_raceParticleScratch
        call sub_00434380
        add esp, 4
        /* Event1 emits one random particle unless flight or the existing event latch suppresses it. */
    contacts_427554:
        mov eax, dword ptr [esp + 388]
        cmp eax, 1
        jne contacts_42770e
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov edx, dword ptr [eax + 0x270]
        test edx, edx
        jne contacts_42770e
        mov ecx, dword ptr [eax + 0x554]
        test ecx, ecx
        jne contacts_42770e
        mov ebx, 1
        xor esi, esi
        mov dword ptr [eax + 0x554], 1
        mov edi, 5
    contacts_42759f:
        mov ebp, dword ptr [g_pGameRacerStates]
        mov dword ptr [g_raceParticleScratch], edi
        add ebp, dword ptr [esp + VC_RACER_OFFSET + 16]
        fld qword ptr [ebp]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 4], eax
        fld qword ptr [ebp + 8]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        fld qword ptr [ebp + 0x10]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 12], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_contactsParticleRange]
        fsub qword ptr [g_contactsParticleBias]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 16], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_contactsThree]
        fadd qword ptr [g_contactsThree]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 20], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_contactsParticleRange]
        fsub qword ptr [g_contactsParticleBias]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 24], eax
        mov dword ptr [g_raceParticleScratch + 36], esi
        mov dword ptr [g_raceParticleScratch + 40], esi
        mov dword ptr [g_raceParticleScratch + 44], esi
        mov dword ptr [g_raceParticleScratch + 28], 0x400
        mov dword ptr [g_raceParticleScratch + 32], 0xfffffe34
        call Random_GetUnitFloat
        fmul qword ptr [g_contactsParticleSpinRange]
        fsub qword ptr [g_contactsRayHeight]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 48], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_contactsParticleSpinRange]
        fsub qword ptr [g_contactsRayHeight]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 52], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_contactsParticleSpinRange]
        fsub qword ptr [g_contactsRayHeight]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 56], eax
        mov dword ptr [g_raceParticleScratch + 60], esi
        mov dword ptr [g_raceParticleScratch + 68], esi
        mov dword ptr [g_raceParticleScratch + 72], esi
        mov dword ptr [g_raceParticleScratch + 64], 1
        mov dword ptr [g_raceParticleScratch + 76], 0x1e
        push OFFSET g_raceParticleScratch
        call sub_00434380
        add esp, 4
        dec ebx
        jne contacts_42759f
        /* Event2 uses the shared transformation-sound cooldown and native outgoing float stack slots. */
    contacts_42770e:
        mov eax, dword ptr [esp + 388]
        cmp eax, 2
        jne contacts_4277ac
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov edx, dword ptr [esi + 0x270]
        test edx, edx
        jne contacts_4277ac
        fld qword ptr [esi + 8]
        fsub qword ptr [esi + 0x120]
        fcomp qword ptr [g_contactsRayHeight]
        fnstsw ax
        test ah, 1
        je contacts_4277ac
        mov eax, dword ptr [g_physicsTransformSoundCooldown]
        test eax, eax
        jne contacts_4277b3
        fld qword ptr [esi + 0x10]
        call _ftol
        fld qword ptr [esi]
        mov dword ptr [esp + VC_PACKETS + 16], eax
        sub esp, 4
        fild dword ptr [esp + VC_PACKETS + 20]
        fstp dword ptr [esp]
        call _ftol
        mov dword ptr [esp + VC_PACKETS + 20], eax
        sub esp, 4
        fild dword ptr [esp + VC_PACKETS + 24]
        push 0
        push 0x55f0
        push 0x10000
        push 0
        push 8
        push 0
        fstp dword ptr [esp + 0x18]
        push 1
        call Race_PlaySpatialSound
        mov dword ptr [g_physicsTransformSoundCooldown], 0xf
        add esp, 0x24
    contacts_4277ac:
        mov eax, dword ptr [g_physicsTransformSoundCooldown]
        test eax, eax
    contacts_4277b3:
        jle contacts_4277bb
        dec eax
        mov dword ptr [g_physicsTransformSoundCooldown], eax
        /* Event3 or delayed reactivation replaces the car mesh with a scaled numeric scratch copy. */
    contacts_4277bb:
        mov eax, dword ptr [esp + 388]
        cmp eax, 3
        jne contacts_4277db
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov edx, dword ptr [eax + ecx + 0x558]
        test edx, edx
        je contacts_427801
    contacts_4277db:
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov edx, dword ptr [eax + 0x55c]
        test edx, edx
        jne contacts_4279e8
        mov ecx, dword ptr [eax + 0x560]
        cmp ecx, 1
        jne contacts_4279e8
    contacts_427801:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov edx, dword ptr [esp + 384]
        mov dword ptr [eax + ecx + 0x55c], 1
        lea eax, [edx + edx*8]
        lea ecx, [edx + eax*2]
        mov eax, dword ptr [g_pGamePlayers]
        mov eax, dword ptr [eax + ecx*4 + 4]
        lea edx, [ecx*4]
        cmp eax, 2
        jne contacts_427842
        mov eax, dword ptr [esp + 384]
        test eax, eax
        jne contacts_427856
    contacts_427842:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov dword ptr [eax + ecx + 0x560], 1
    contacts_427856:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov dword ptr [eax + ecx + 0x558], 1
        mov ebx, dword ptr [g_pGamePlayers]
        mov eax, dword ptr [ebx + edx]
        xor edx, edx
        mov esi, dword ptr [g_ghostCarModels5DB000 + eax*4]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esi + 4]
        lea eax, [eax + eax*2]
        lea ebx, [ecx + ecx*4]
        lea ecx, [ecx + ebx*2]
        add eax, ecx
        add eax, 2
        test eax, eax
        jle contacts_4278d3
        mov edi, esi
        mov ecx, dword ptr [esp + 384]
        lea eax, [ecx + ecx*4]
        lea ebx, [eax + eax*4]
        lea eax, [ebx + ebx*4]
        shl eax, 6
        lea ebx, [g_raceChangedCarMeshScratch + eax]
        /* Original mesh counts are repeatedly reloaded; no inferred capacity or range guard is added. */
    contacts_4278ae:
        mov eax, dword ptr [edi]
        add edi, 4
        mov dword ptr [ebx], eax
        add ebx, 4
        inc edx
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esi + 4]
        mov ebp, ecx
        lea eax, [eax + eax*2]
        lea ecx, [ecx + ecx*4]
        lea ebp, [ebp + ecx*2]
        add eax, ebp
        add eax, 2
        cmp eax, edx
        jg contacts_4278ae
    contacts_4278d3:
        xor edi, edi
        mov eax, dword ptr [esi]
        cmp eax, edi
        jle contacts_427934
        lea ebx, [esi + 8]
        mov ecx, dword ptr [esp + 384]
        lea eax, [ecx + ecx*4]
        lea edx, [eax + eax*4]
        lea eax, [edx + edx*4]
        shl eax, 6
        lea ebp, [g_raceChangedCarMeshScratch + eax + 8]
    contacts_4278f7:
        fild dword ptr [ebx]
        add ebx, 0xc
        add ebp, 0xc
        inc edi
        fmul qword ptr [g_contactsMeshScaleX]
        call _ftol
        mov dword ptr [ebp - 0xc], eax
        fild dword ptr [ebx - 8]
        fmul qword ptr [g_contactsMeshScaleY]
        call _ftol
        mov dword ptr [ebp - 8], eax
        fild dword ptr [ebx - 4]
        fmul qword ptr [g_contactsMeshScaleZ]
        call _ftol
        mov dword ptr [ebp - 4], eax
        cmp dword ptr [esi], edi
        jg contacts_4278f7
    contacts_427934:
        mov eax, dword ptr [esp + 384]
        push 0
        add ax, 0x64
        push -1
        mov ecx, dword ptr [esp + 392]
        push 0
        lea edx, [ecx + ecx*4]
        push eax
        push 1
        lea eax, [edx + edx*4]
        mov ebx, dword ptr [g_pRaceCarDescriptors5DB02C]
        lea eax, [eax + eax*4]
        shl eax, 6
        add eax, OFFSET g_raceChangedCarMeshScratch
        push eax
        mov eax, dword ptr [esp + 408]
        shl eax, 5
        add eax, ebx
        push eax
        call Lisa_SetDynamicObjectMesh
        add esp, 0x1c
        test eax, eax
        je contacts_42798d
        push OFFSET g_raceRoadResetMeshError
        call Log_Printf
        add esp, 4
    contacts_42798d:
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, dword ptr [esp + VC_RACER_OFFSET + 16]
        fld qword ptr [esi + 0x10]
        call _ftol
        fld qword ptr [esi]
        mov dword ptr [esp + VC_PACKETS + 16], eax
        sub esp, 4
        fild dword ptr [esp + VC_PACKETS + 20]
        fstp dword ptr [esp]
        call _ftol
        mov dword ptr [esp + VC_PACKETS + 20], eax
        sub esp, 4
        fild dword ptr [esp + VC_PACKETS + 24]
        push 0
        push 0x55f0
        push 0x9000
        push 0
        push 6
        push 2
        fstp dword ptr [esp + 0x18]
        push 0
        call Race_PlaySpatialSound
        add esp, 0x24
    contacts_4279e8:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        lea ecx, [eax + ecx + 0x558]
        mov eax, dword ptr [ecx]
        test eax, eax
        jle contacts_427d5a
        inc eax
        mov dword ptr [ecx], eax
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov edx, dword ptr [eax + 0x558]
        cmp edx, 0xc8
        jge contacts_427a39
        mov ecx, dword ptr [eax + 0x55c]
        cmp ecx, 1
        jne contacts_427bb6
        mov ecx, dword ptr [eax + 0x560]
        test ecx, ecx
        jne contacts_427bb6
        /* Expiry or control ownership restores the original model and all four offset wheel meshes. */
    contacts_427a39:
        mov ecx, dword ptr [esp + 384]
        push 0
        lea eax, [ecx + ecx*8]
        push -1
        push 0
        lea edx, [ecx + eax*2]
        mov eax, dword ptr [esp + 396]
        add ax, 0x64
        mov ecx, dword ptr [g_pGamePlayers]
        lea esi, [edx*4]
        push eax
        mov edx, dword ptr [ecx + esi]
        push 1
        mov ebx, dword ptr [g_pRaceCarDescriptors5DB02C]
        mov eax, dword ptr [g_ghostCarModels5DB000 + edx*4]
        push eax
        mov eax, dword ptr [esp + 408]
        shl eax, 5
        add eax, ebx
        push eax
        call Lisa_SetDynamicObjectMesh
        add esp, 0x1c
        test eax, eax
        je contacts_427a9e
        push OFFSET g_raceRoadResetMeshError
        call Log_Printf
        add esp, 4
    contacts_427a9e:
        xor ecx, ecx
        mov eax, dword ptr [esp + 384]
        shl eax, 6
        mov edx, dword ptr [esp + 384]
        add eax, edx
        add esi, dword ptr [g_pGamePlayers]
        shl eax, 7
        add eax, OFFSET g_raceWheelGeometryScratch + 8
        mov dword ptr [esp + VC_PACKETS + 16], eax
    contacts_427ac5:
        mov eax, dword ptr [esi]
        xor edx, edx
        mov ebx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        lea eax, [ecx + eax*4]
        mov edi, dword ptr [g_ghostWheelModels552E60 + eax*4]
        lea eax, [eax + eax*2]
        cmp dword ptr [ebx + eax*4], edx
        jle contacts_427b32
        add edi, 8
        mov ebx, dword ptr [esp + VC_PACKETS + 16]
    contacts_427ae8:
        mov eax, dword ptr [esi]
        add edi, 0xc
        lea ebp, [ecx + eax*4]
        add ebx, 0xc
        inc edx
        mov eax, dword ptr [g_ghostWheelOffsetX5533B0 + ebp*4]
        mov ebp, dword ptr [edi - 0xc]
        add eax, ebp
        mov dword ptr [ebx - 0xc], eax
        mov eax, dword ptr [edi - 8]
        mov dword ptr [ebx - 8], eax
        mov ebp, dword ptr [esi]
        lea eax, [ecx + ebp*4]
        mov ebp, dword ptr [edi - 4]
        mov eax, dword ptr [g_ghostWheelOffsetZ553300 + eax*4]
        add eax, ebp
        mov dword ptr [ebx - 4], eax
        mov eax, dword ptr [esi]
        lea ebp, [ecx + eax*4]
        lea eax, [ebp + ebp*2]
        mov ebp, dword ptr [g_pRaceWheelModelGeometry563DA4]
        cmp dword ptr [ebp + eax*4], edx
        jg contacts_427ae8
    contacts_427b32:
        mov eax, dword ptr [esp + VC_PACKETS + 16]
        inc ecx
        add eax, 0x820
        cmp ecx, 4
        mov dword ptr [esp + VC_PACKETS + 16], eax
        jl contacts_427ac5
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        mov dword ptr [eax + ecx + 0x558], 0
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, ecx
        fld qword ptr [esi + 0x10]
        call _ftol
        fld qword ptr [esi]
        mov dword ptr [esp + VC_PACKETS + 16], eax
        sub esp, 4
        fild dword ptr [esp + VC_PACKETS + 20]
        fstp dword ptr [esp]
        call _ftol
        mov dword ptr [esp + VC_PACKETS + 20], eax
        sub esp, 4
        fild dword ptr [esp + VC_PACKETS + 24]
        push 0
        push 0x55f0
        push 0x9000
        push 0
        push 7
        push 2
        fstp dword ptr [esp + 0x18]
        push 0
        call Race_PlaySpatialSound
        add esp, 0x24
        /* Native random smoke gate and scratch publication preserve stale fields and original order. */
    contacts_427bb6:
        call Random_GetUnitFloat
        fmul qword ptr [g_contactsSmokePeriod]
        call _ftol
        test eax, eax
        jne contacts_427d5a
        mov dword ptr [g_raceParticleScratch], 1
        call Random_GetUnitFloat
        fmul qword ptr [g_contactsRayHeight]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + VC_RACER_OFFSET + 16]
        fadd qword ptr [eax + ecx]
        fsub qword ptr [g_contactsSmokePositionBias]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov esi, dword ptr [g_pGameRacerStates]
        mov dword ptr [g_raceParticleScratch + 4], eax
        add esi, dword ptr [esp + VC_RACER_OFFSET + 16]
        fld qword ptr [esi + 8]
        fadd qword ptr [g_contactsSmokeHeight]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_contactsRayHeight]
        fadd qword ptr [esi + 0x10]
        fsub qword ptr [g_contactsSmokePositionBias]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 12], eax
        call Random_GetUnitFloat
        fsub qword ptr [g_contactsHalf]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 16], eax
        call Random_GetUnitFloat
        fadd qword ptr [g_contactsOne]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 20], eax
        call Random_GetUnitFloat
        fsub qword ptr [g_contactsHalf]
        xor esi, esi
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 24], eax
        mov dword ptr [g_raceParticleScratch + 32], esi
        mov dword ptr [g_raceParticleScratch + 28], 0x400
        mov dword ptr [g_raceParticleScratch + 36], 5
        mov dword ptr [g_raceParticleScratch + 40], 0xc00
        mov dword ptr [g_raceParticleScratch + 44], 0x66
        call Random_GetUnitFloat
        fmul qword ptr [g_contactsSmokeRotation]
        fadd qword ptr [g_contactsSmokeRotation]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 48], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_contactsThree]
        fadd qword ptr [g_contactsThree]
        fmul qword ptr [g_contactsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 52], eax
        mov dword ptr [g_raceParticleScratch + 60], esi
        mov dword ptr [g_raceParticleScratch + 56], OFFSET g_raceSmokeFrames
        mov dword ptr [g_raceParticleScratch + 64], esi
        mov dword ptr [g_raceParticleScratch + 68], esi
        mov dword ptr [g_raceParticleScratch + 72], esi
        mov dword ptr [g_raceParticleScratch + 76], esi
        push OFFSET g_raceParticleScratch
        mov dword ptr [g_raceParticleScratch + 80], esi
        mov dword ptr [g_raceParticleScratch + 88], 0x32
        mov dword ptr [g_raceParticleScratch + 84], esi
        call sub_00434380
        add esp, 4
        /* Restore the complete borrowed frame and return with original private register/flag/x87 state. */
    contacts_427d5a:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x16c
        ret
    }
}
