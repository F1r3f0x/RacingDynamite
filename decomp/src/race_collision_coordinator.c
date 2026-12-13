/* Complete accumulator-driven contact/integration coordinator; original filename unknown. */
#include "race_collision_coordinator.h"
#include "race.h"
#include "race_physics_tick.h"
#include "race_vehicle_contacts.h"
#include "race_collision_math.h"
#include "race_vertical_body.h"
#include "race_dynamics_leaves.h"
#include "race_elimination.h"
#include "race_dynamics.h"
#include "race_collision_capture.h"
#include "race_road_reset.h"
#include "race_gear_selection.h"
#include "race_ai_control.h"
#include "race_vehicle_control_sink.h"
#include "math3d.h"
#include "crt_float_to_integer.h"
extern volatile int32_t g_ActiveVehicleIndex;
extern int32_t g_NumRacers;
extern volatile double g_RaceTimer;
extern volatile double g_RaceTimer_P2;
extern int32_t * volatile g_TrackSegmentTable;
extern volatile int32_t g_gameMode527F6C;
extern LisaCamera * volatile g_lisaCamera;
extern volatile int32_t g_lisaVisibilityRegion;
extern uint8_t * volatile g_pGamePlayers;
extern uint8_t * volatile g_pGameRacerStates;
extern void *g_pTrackRoadSequence;
extern uint8_t * volatile g_pVehicleCameraStates;
extern uint8_t * volatile g_pVehicleConfigs;
extern volatile int32_t g_raceNetworkState[3];
extern volatile uint32_t g_resetWord5531B8;
extern volatile uint32_t g_resetWord563D44;
extern volatile uint32_t g_resetWords54F948[2];
extern volatile int32_t g_variable5530B8;
const double g_coordinatorStep=0.5;
const double g_coordinatorSpeedScale=0.004545454545454545;
const double g_coordinatorScaleBase=1.0;
const double g_coordinatorContactVolumeScale=8192.0;
const double g_coordinatorContactVolumeBase=4096.0;
const double g_coordinatorLowGripThreshold=0.4;
const double g_coordinatorAirborneMargin=30.0;
const double g_coordinatorPairRange=200.0;
const double g_coordinatorPairHeight=70.0;
const double g_coordinatorTransformRange=25.0;
const double g_coordinatorImpactThreshold=15.0;
const double g_coordinatorPairVolumeScale=400.0;
const double g_coordinatorVisibilityTimerLimit=120.0;
const double g_coordinatorCameraHeight=500.0;
const double g_coordinatorClearanceCacheDistance=150.0;
const double g_coordinatorSceneryImpactThreshold=5.0;
const double g_coordinatorSceneryVolumeScale=2500.0;
const double g_coordinatorPositionScale=21.76;
const double g_coordinatorSpeedDisplayScale=3.6;
const double g_coordinatorAiTimerLimit=170.0;
const double g_coordinatorGhostTimerSentinel=-1.0;

/* @original sub_00422680 (IGN_WIN.EXE @ 0x00422680, original source unknown)
 * @fidelity EXACT
 * Original-evidence36-byte frame/access/private-x87 exception; see windows_race_collision_coordinator.md. */
__declspec(naked)
void sub_00422680(double elapsed_units)
{
    RaceCollisionCoordinatorFrame frame;
    enum {
        CC_PLAYER_OFFSET = offsetof(RaceCollisionCoordinatorFrame,player_offset),
        CC_TEMPORARY = offsetof(RaceCollisionCoordinatorFrame,temporary),
        CC_NEXT_PAIR = offsetof(RaceCollisionCoordinatorFrame,next_pair),
        CC_VOLUME = offsetof(RaceCollisionCoordinatorFrame,volume),
        CC_FIRST_RACER = offsetof(RaceCollisionCoordinatorFrame,first_racer),
        CC_PLAYER_OR_RACER_CURSOR = offsetof(RaceCollisionCoordinatorFrame,player_or_racer_cursor),
        CC_SECOND_RACER = offsetof(RaceCollisionCoordinatorFrame,second_racer),
        CC_FIRST_CAMERA_OFFSET = offsetof(RaceCollisionCoordinatorFrame,first_camera_offset)
    };
    __asm {
        /* Accumulate before allocating the native frame; unordered and exact-half-step results return without a pass. */
        fld qword ptr [g_resetWords54F948]
        fadd qword ptr [esp + 4]
        sub esp, 0x24
        fcom qword ptr [g_coordinatorStep]
        push ebx
        push esi
        push edi
        push ebp
        fstp qword ptr [g_resetWords54F948]
        fnstsw ax
        test ah, 0x41
        jne coordinator_42360d
        /* First pass: live racer count, speed-dependent point scale, physical/remote contact routing and integration. */
    coordinator_4226a8:
        xor edi, edi
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edi
        jle coordinator_42298a
        xor esi, esi
        xor ebx, ebx
        mov dword ptr [esp + CC_PLAYER_OFFSET + 16], esi
    coordinator_4226bf:
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ebx
        fld qword ptr [eax + 0x118]
        fmul qword ptr [g_coordinatorSpeedScale]
        fadd qword ptr [g_coordinatorScaleBase]
        fstp qword ptr [eax + 0x5cc]
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, ebx
        mov ebp, dword ptr [ecx + 0x354]
        test ebp, ebp
        jne coordinator_422964
        mov eax, dword ptr [ecx + 0x358]
        test eax, eax
        jne coordinator_422964
        mov eax, dword ptr [ecx + 0x35c]
        test eax, eax
        jne coordinator_422964
        mov eax, dword ptr [ecx + 0x350]
        test eax, eax
        jne coordinator_422964
        mov eax, dword ptr [g_pGamePlayers]
        mov edx, dword ptr [esp + CC_PLAYER_OFFSET + 16]
        mov eax, dword ptr [eax + edx + 4]
        cmp eax, 2
        jne coordinator_422734
        test ebx, ebx
        jne coordinator_422743
    coordinator_422734:
        cmp eax, 1
        jne coordinator_422755
        mov eax, dword ptr [g_raceNetworkState]
        cmp eax, 4
        jne coordinator_422755
    coordinator_422743:
        mov eax, dword ptr [ecx + 0x4844]
        push eax
        push edi
        call sub_00426B40
        add esp, 8
        jmp coordinator_42275e
    coordinator_422755:
        push edi
        call sub_00424570
        add esp, 4
    coordinator_42275e:
        mov ebp, dword ptr [g_pGameRacerStates]
        add ebp, ebx
        mov eax, dword ptr [ebp + 0x278]
        test eax, eax
        jle coordinator_422815
        cmp eax, 1
        jne coordinator_4227eb
        /* Contact sound volume retains native extended FTOL and two outgoing float argument slots. */
        fld qword ptr [ebp + 0x20]
        fmul qword ptr [g_coordinatorContactVolumeScale]
        fabs
        fadd qword ptr [g_coordinatorContactVolumeBase]
        call _ftol
        mov dword ptr [esp + CC_VOLUME + 16], eax
        mov eax, 0x10000
        cmp dword ptr [esp + CC_VOLUME + 16], eax
        jle coordinator_4227a2
        mov dword ptr [esp + CC_VOLUME + 16], eax
    coordinator_4227a2:
        fld qword ptr [ebp + 0x10]
        call _ftol
        fld qword ptr [ebp]
        mov dword ptr [esp + CC_TEMPORARY + 16], eax
        sub esp, 4
        fild dword ptr [esp + CC_TEMPORARY + 20]
        fstp dword ptr [esp]
        call _ftol
        mov dword ptr [esp + CC_TEMPORARY + 20], eax
        sub esp, 4
        fild dword ptr [esp + CC_TEMPORARY + 24]
        mov eax, dword ptr [esp + CC_VOLUME + 24]
        push 0
        push 0x55f0
        push eax
        push 0
        push 9
        fstp dword ptr [esp + 0x14]
        push 2
        push 0
        call Race_PlaySpatialSound
        add esp, 0x24
    coordinator_4227eb:
        mov eax, dword ptr [g_pGameRacerStates]
        inc dword ptr [eax + ebx + 0x278]
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + ebx + 0x278]
        lea eax, [eax + ebx + 0x278]
        cmp edx, 4
        jle coordinator_422815
        mov dword ptr [eax], 0
        /* Publish pitch/roll camera fields and select original low-grip gravity factor. */
    coordinator_422815:
        mov ecx, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [g_pVehicleCameraStates]
        mov eax, dword ptr [ecx + ebx + 0x114]
        mov dword ptr [edx + esi + 0xb8], eax
        mov ecx, dword ptr [ecx + ebx + 0x110]
        mov dword ptr [edx + esi + 0xb4], ecx
        mov edx, dword ptr [g_pVehicleCameraStates]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [esp + CC_TEMPORARY + 16], 0
        mov ecx, dword ptr [eax + ebx + 0x10c]
        mov dword ptr [edx + esi + 0xc0], ecx
        mov eax, dword ptr [eax + ebx + 0x108]
        mov dword ptr [edx + esi + 0xbc], eax
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, ebx
        fld qword ptr [ecx + 0x148]
        fcomp qword ptr [g_coordinatorLowGripThreshold]
        fnstsw ax
        test ah, 0x41
        jne coordinator_422891
        mov dword ptr [esp + CC_TEMPORARY + 20], 0x3ff00000
        jmp coordinator_422899
    coordinator_422891:
        mov dword ptr [esp + CC_TEMPORARY + 20], 0x40100000
    coordinator_422899:
        mov eax, dword ptr [g_pGamePlayers]
        mov edx, dword ptr [esp + CC_PLAYER_OFFSET + 16]
        mov eax, dword ptr [eax + edx + 4]
        cmp eax, 2
        jne coordinator_4228af
        test ebx, ebx
        jne coordinator_4228be
    coordinator_4228af:
        cmp eax, 1
        jne coordinator_4228d9
        mov eax, dword ptr [g_raceNetworkState]
        cmp eax, 4
        jne coordinator_4228d9
    coordinator_4228be:
        mov eax, dword ptr [ecx + 0x528]
        test eax, eax
        jne coordinator_422917
        push edi
        call sub_00423F00
        add esp, 4
        push edi
        call sub_00423EA0
        jmp coordinator_422914
    coordinator_4228d9:
        mov eax, dword ptr [esp + CC_TEMPORARY + 20]
        mov edx, dword ptr [esp + CC_TEMPORARY + 16]
        push eax
        mov ecx, dword ptr [ecx + 0x270]
        push edx
        mov eax, dword ptr [g_pVehicleCameraStates]
        push ecx
        add eax, esi
        push eax
        call sub_0040E6B0
        add esp, 0x10
        push edi
        call sub_00423AA0
        add esp, 4
        mov ecx, dword ptr [g_raceNetworkState]
        cmp ecx, 2
        je coordinator_422917
        push edi
        call sub_00423F70
    coordinator_422914:
        add esp, 4
    coordinator_422917:
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, ebx
        fld qword ptr [ecx + 0x120]
        fadd qword ptr [g_coordinatorAirborneMargin]
        fcomp qword ptr [ecx + 8]
        fnstsw ax
        test ah, 1
        je coordinator_42293f
        mov dword ptr [ecx + 0x270], 1
    coordinator_42293f:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + ebx + 0x5d0]
        mov edx, dword ptr [eax + ebx + 0x5cc]
        push ecx
        mov eax, dword ptr [g_pVehicleCameraStates]
        push edx
        add eax, esi
        push eax
        call sub_0040FEE0
        add esp, 0xc
    coordinator_422964:
        add esi, 0x1d0
        mov eax, dword ptr [esp + CC_PLAYER_OFFSET + 16]
        add eax, 0x4c
        add ebx, 0x484c
        inc edi
        mov ecx, dword ptr [g_NumRacers]
        mov dword ptr [esp + CC_PLAYER_OFFSET + 16], eax
        cmp ecx, edi
        jg coordinator_4226bf
        /* Recalculate standings, optional elimination, then reset original final per-racer collision words. */
    coordinator_42298a:
        call Race_RecalculateStandings
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 3
        jne coordinator_42299e
        call sub_00423620
    coordinator_42299e:
        xor eax, eax
        mov ecx, dword ptr [g_NumRacers]
        cmp ecx, eax
        jle coordinator_4229c7
        xor ecx, ecx
        xor edx, edx
    coordinator_4229ae:
        mov esi, dword ptr [g_pGameRacerStates]
        add ecx, 0x484c
        inc eax
        mov dword ptr [esi + ecx - 4], edx
        cmp dword ptr [g_NumRacers], eax
        jg coordinator_4229ae
        /* Second pass: each unordered racer pair uses the original eligibility gates and narrow transformation test. */
    coordinator_4229c7:
        mov dword ptr [esp + CC_FIRST_RACER + 16], 0
        mov eax, dword ptr [g_NumRacers]
        dec eax
        test eax, eax
        jle coordinator_422d4e
        mov dword ptr [esp + CC_FIRST_CAMERA_OFFSET + 16], 0
        mov dword ptr [esp + CC_PLAYER_OR_RACER_CURSOR + 16], 0
        xor esi, esi
    coordinator_4229ef:
        mov eax, dword ptr [esp + CC_FIRST_RACER + 16]
        mov ecx, dword ptr [g_NumRacers]
        inc eax
        mov dword ptr [esp + CC_NEXT_PAIR + 16], eax
        mov dword ptr [esp + CC_SECOND_RACER + 16], eax
        cmp ecx, eax
        jle coordinator_422d16
        lea edi, [eax*8]
        mov ecx, dword ptr [esp + CC_NEXT_PAIR + 16]
        sub edi, eax
        lea edi, [eax + edi*4]
        lea eax, [eax + eax*8]
        shl edi, 4
        lea eax, [ecx + eax*2]
        shl eax, 2
        mov dword ptr [esp + CC_PLAYER_OFFSET + 16], eax
        mov eax, ecx
        shl eax, 8
        add eax, ecx
        lea edx, [eax + eax*8]
        lea eax, [ecx + edx*2]
        lea ebx, [eax*4]
    coordinator_422a3e:
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + esi]
        fsub qword ptr [eax + ebx]
        fabs
        fcomp qword ptr [g_coordinatorPairRange]
        fnstsw ax
        test ah, 1
        je coordinator_422ce8
        mov edx, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_pGameRacerStates]
        add edx, esi
        add ecx, ebx
        fld qword ptr [edx + 0x10]
        fsub qword ptr [ecx + 0x10]
        fabs
        fcom qword ptr [g_coordinatorPairRange]
        fstp qword ptr [esp + CC_TEMPORARY + 16]
        fnstsw ax
        test ah, 1
        je coordinator_422ce8
        mov eax, dword ptr [edx + 0x354]
        test eax, eax
        jne coordinator_422ce8
        mov eax, dword ptr [edx + 0x358]
        test eax, eax
        jne coordinator_422ce8
        mov eax, dword ptr [edx + 0x35c]
        test eax, eax
        jne coordinator_422ce8
        mov eax, dword ptr [ecx + 0x354]
        test eax, eax
        jne coordinator_422ce8
        mov eax, dword ptr [ecx + 0x358]
        test eax, eax
        jne coordinator_422ce8
        mov eax, dword ptr [ecx + 0x35c]
        test eax, eax
        jne coordinator_422ce8
        mov eax, dword ptr [edx + 0x350]
        test eax, eax
        jne coordinator_422ce8
        mov eax, dword ptr [ecx + 0x350]
        test eax, eax
        jne coordinator_422ce8
        mov eax, dword ptr [edx + 0x558]
        test eax, eax
        jne coordinator_422ce8
        mov eax, dword ptr [ecx + 0x558]
        lea ebp, [ecx + 0x558]
        test eax, eax
        jne coordinator_422ce8
        fld qword ptr [edx + 8]
        fsub qword ptr [ecx + 8]
        fabs
        fcomp qword ptr [g_coordinatorPairHeight]
        fnstsw ax
        test ah, 1
        je coordinator_422ce8
        fld qword ptr [edx]
        fsub qword ptr [ecx]
        fabs
        fcomp qword ptr [g_coordinatorTransformRange]
        fnstsw ax
        test ah, 1
        je coordinator_422bff
        fld qword ptr [esp + CC_TEMPORARY + 16]
        fcomp qword ptr [g_coordinatorTransformRange]
        fnstsw ax
        test ah, 1
        je coordinator_422bff
        /* Lower longitudinal speed selects the transformed racer; retain live player/base reads and owner gating. */
        fld qword ptr [edx + 0x20]
        fcomp qword ptr [ecx + 0x20]
        fnstsw ax
        test ah, 1
        je coordinator_422bb4
        mov dword ptr [edx + 0x558], 1
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [esp + CC_PLAYER_OR_RACER_CURSOR + 16]
        mov dword ptr [eax + esi + 0x55c], 1
        mov ecx, dword ptr [g_pGamePlayers]
        mov eax, dword ptr [ecx + edx + 4]
        cmp eax, 2
        jne coordinator_422b9e
        test esi, esi
        jne coordinator_422bae
    coordinator_422b9e:
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + esi + 0x560], 1
    coordinator_422bae:
        mov eax, dword ptr [esp + CC_FIRST_RACER + 16]
        jmp coordinator_422bf6
    coordinator_422bb4:
        mov edx, dword ptr [esp + CC_PLAYER_OFFSET + 16]
        mov dword ptr [ebp], 1
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x55c], 1
        mov ecx, dword ptr [g_pGamePlayers]
        mov eax, dword ptr [ecx + edx + 4]
        cmp eax, 2
        jne coordinator_422be2
        test ebx, ebx
        jne coordinator_422bf2
    coordinator_422be2:
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x560], 1
    coordinator_422bf2:
        mov eax, dword ptr [esp + CC_SECOND_RACER + 16]
    coordinator_422bf6:
        push eax
        call sub_004269A0
        add esp, 4
        /* Actual camera-pair response feeds impact particles and uncancelled original spatial sound. */
    coordinator_422bff:
        mov eax, dword ptr [g_pVehicleCameraStates]
        mov ecx, dword ptr [esp + CC_FIRST_CAMERA_OFFSET + 16]
        add eax, edi
        push eax
        mov eax, dword ptr [g_pVehicleCameraStates]
        add eax, ecx
        push eax
        call sub_0040F050
        add esp, 8
        cmp eax, 1
        jne coordinator_422ce8
        mov eax, dword ptr [g_pVehicleCameraStates]
        mov ecx, dword ptr [esp + CC_FIRST_CAMERA_OFFSET + 16]
        fld qword ptr [eax + ecx + 0x1b8]
        fadd qword ptr [eax + edi + 0x1b8]
        fmul qword ptr [g_coordinatorStep]
        fcomp qword ptr [g_coordinatorImpactThreshold]
        fnstsw ax
        test ah, 0x41
        jne coordinator_422c60
        mov eax, dword ptr [esp + CC_SECOND_RACER + 16]
        mov ecx, dword ptr [esp + CC_FIRST_RACER + 16]
        push eax
        push ecx
        call sub_004242B0
        add esp, 8
    coordinator_422c60:
        mov eax, dword ptr [g_pVehicleCameraStates]
        mov ecx, dword ptr [esp + CC_FIRST_CAMERA_OFFSET + 16]
        fld qword ptr [eax + ecx + 0x1b8]
        fadd qword ptr [eax + edi + 0x1b8]
        fmul qword ptr [g_coordinatorPairVolumeScale]
        fabs
        call _ftol
        mov dword ptr [esp + CC_VOLUME + 16], eax
        mov eax, 0x10000
        cmp dword ptr [esp + CC_VOLUME + 16], eax
        jle coordinator_422c97
        mov dword ptr [esp + CC_VOLUME + 16], eax
    coordinator_422c97:
        mov ebp, dword ptr [g_pGameRacerStates]
        add ebp, esi
        fld qword ptr [ebp + 0x10]
        call _ftol
        fld qword ptr [ebp]
        mov dword ptr [esp + CC_TEMPORARY + 16], eax
        sub esp, 4
        fild dword ptr [esp + CC_TEMPORARY + 20]
        fstp dword ptr [esp]
        call _ftol
        mov ecx, dword ptr [esp + CC_VOLUME + 20]
        mov dword ptr [esp + CC_TEMPORARY + 20], eax
        fild dword ptr [esp + CC_TEMPORARY + 20]
        sub esp, 4
        push 0
        push 0x55f0
        push ecx
        push 0
        fstp dword ptr [esp + 0x10]
        push 3
        push 2
        push 0
        call Race_PlaySpatialSound
        add esp, 0x24
    coordinator_422ce8:
        add edi, 0x1d0
        mov eax, dword ptr [esp + CC_PLAYER_OFFSET + 16]
        add eax, 0x4c
        add ebx, 0x484c
        mov ecx, dword ptr [esp + CC_SECOND_RACER + 16]
        mov edx, dword ptr [g_NumRacers]
        inc ecx
        mov dword ptr [esp + CC_PLAYER_OFFSET + 16], eax
        mov dword ptr [esp + CC_SECOND_RACER + 16], ecx
        cmp edx, ecx
        jg coordinator_422a3e
    coordinator_422d16:
        mov eax, dword ptr [esp + CC_FIRST_CAMERA_OFFSET + 16]
        mov ecx, dword ptr [esp + CC_PLAYER_OR_RACER_CURSOR + 16]
        add eax, 0x1d0
        add ecx, 0x4c
        add esi, 0x484c
        mov dword ptr [esp + CC_FIRST_CAMERA_OFFSET + 16], eax
        mov eax, dword ptr [esp + CC_NEXT_PAIR + 16]
        mov edx, dword ptr [esp + CC_NEXT_PAIR + 16]
        mov dword ptr [esp + CC_PLAYER_OR_RACER_CURSOR + 16], ecx
        mov dword ptr [esp + CC_FIRST_RACER + 16], eax
        mov eax, dword ptr [g_NumRacers]
        dec eax
        cmp eax, edx
        jg coordinator_4229ef
        /* Third pass: flagged scenery contact, signed road lookup, visibility region and exact camera/config publications. */
    coordinator_422d4e:
        mov dword ptr [esp + CC_PLAYER_OR_RACER_CURSOR + 16], 0
        mov eax, dword ptr [g_NumRacers]
        test eax, eax
        jle coordinator_4230df
        xor ebx, ebx
        xor edi, edi
        xor esi, esi
        mov dword ptr [esp + CC_FIRST_RACER + 16], ebx
        mov dword ptr [esp + CC_PLAYER_OFFSET + 16], ebx
    coordinator_422d71:
        mov edx, dword ptr [g_pGameRacerStates]
        add edx, edi
        mov ecx, dword ptr [edx + 0x57c]
        cmp ecx, 1
        jne coordinator_4230a4
        mov eax, dword ptr [edx + 0x354]
        test eax, eax
        jne coordinator_422fc6
        mov eax, dword ptr [edx + 0x358]
        test eax, eax
        jne coordinator_422fc6
        mov eax, dword ptr [edx + 0x35c]
        test eax, eax
        jne coordinator_422fc6
        mov eax, dword ptr [edx + 0x350]
        test eax, eax
        jne coordinator_422fc6
        mov ecx, dword ptr [g_pGamePlayers]
        mov eax, dword ptr [esp + CC_PLAYER_OFFSET + 16]
        mov eax, dword ptr [ecx + eax + 4]
        cmp eax, 2
        jne coordinator_422ddb
        test edi, edi
        jne coordinator_422fc6
    coordinator_422ddb:
        cmp eax, 1
        jne coordinator_422dee
        mov eax, dword ptr [g_raceNetworkState]
        cmp eax, 4
        je coordinator_422fc6
    coordinator_422dee:
        mov eax, dword ptr [edx + 0x364]
        test eax, eax
        jl coordinator_422e06
        lea eax, [eax + eax*2]
        mov ecx, dword ptr [g_pTrackRoadSequence]
        mov ecx, dword ptr [ecx + eax*8]
        jmp coordinator_422e18
    coordinator_422e06:
        cdq
        xor eax, edx
        mov ecx, dword ptr [g_pTrackRoadSequence]
        sub eax, edx
        lea eax, [eax + eax*2]
        mov ecx, dword ptr [ecx + eax*8 + 0xc]
    coordinator_422e18:
        fld qword ptr [g_RaceTimer]
        fcomp qword ptr [g_coordinatorVisibilityTimerLimit]
        fnstsw ax
        test ah, 1
        je coordinator_422e3e
        lea ecx, [ecx + ecx*2]
        mov eax, dword ptr [g_TrackSegmentTable]
        mov edx, dword ptr [eax + ecx*4]
        mov dword ptr [g_lisaVisibilityRegion], edx
        jmp coordinator_422e44
    coordinator_422e3e:
        mov dword ptr [g_lisaVisibilityRegion], esi
    coordinator_422e44:
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x38], esi
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [g_lisaCamera]
        mov ecx, dword ptr [eax + edi + 4]
        mov dword ptr [edx + 4], ecx
        mov eax, dword ptr [eax + edi]
        mov dword ptr [edx], eax
        mov edx, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_lisaCamera]
        fld qword ptr [edx + edi + 8]
        fadd qword ptr [g_coordinatorCameraHeight]
        fstp qword ptr [ecx + 8]
        mov ecx, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [g_lisaCamera]
        mov eax, dword ptr [ecx + edi + 0x14]
        mov dword ptr [edx + 0x14], eax
        mov ecx, dword ptr [ecx + edi + 0x10]
        mov dword ptr [edx + 0x10], ecx
        mov ecx, dword ptr [esp + CC_FIRST_RACER + 16]
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x18], esi
        mov dword ptr [eax + 0x1c], 0x408a9000
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x20], esi
        mov dword ptr [eax + 0x24], esi
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x28], esi
        mov dword ptr [eax + 0x2c], esi
        mov eax, dword ptr [g_lisaCamera]
        mov dword ptr [eax + 0x7c], esi
        mov eax, dword ptr [g_lisaCamera]
        mov edx, dword ptr [g_pVehicleConfigs]
        mov ebp, dword ptr [edx + ecx + 0x58]
        mov dword ptr [eax + 0x80], ebp
        mov edx, dword ptr [g_pVehicleConfigs]
        mov eax, dword ptr [edx + ecx + 0x5c]
        mov edx, dword ptr [g_lisaCamera]
        mov dword ptr [edx + 0x84], eax
        mov ebp, dword ptr [g_pVehicleConfigs]
        fld qword ptr [ebp + ecx + 0x60]
        call _ftol
        mov ecx, dword ptr [g_lisaCamera]
        mov dword ptr [ecx + 0x88], eax
        /* Actual orthographic visibility producer runs before the original cached-clearance movement test. */
        call sub_00448C30
        mov ebp, dword ptr [g_pGameRacerStates]
        add ebp, edi
        fld qword ptr [ebp]
        fsub qword ptr [ebp + 0x4834]
        fabs
        fcomp qword ptr [g_coordinatorClearanceCacheDistance]
        fnstsw ax
        test ah, 0x41
        je coordinator_422f4a
        fld qword ptr [ebp + 0x10]
        fsub qword ptr [ebp + 0x483c]
        fabs
        fcomp qword ptr [g_coordinatorClearanceCacheDistance]
        fnstsw ax
        test ah, 0x41
        jne coordinator_422fb8
    coordinator_422f4a:
        fld qword ptr [ebp + 0x10]
        mov eax, dword ptr [ebp + 0x274]
        push eax
        call _ftol
        fld qword ptr [ebp + 8]
        push eax
        call _ftol
        fld qword ptr [ebp]
        push eax
        call _ftol
        push eax
        lea eax, [ebp + 0x9b0]
        push eax
        call sub_00428B90
        add esp, 0x14
        mov dword ptr [ebp + 0x4830], eax
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, edi
        mov edx, dword ptr [ecx + 4]
        mov dword ptr [ecx + 0x4838], edx
        mov eax, dword ptr [ecx]
        mov dword ptr [ecx + 0x4834], eax
        mov ebp, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ebp + edi + 0x14]
        lea ecx, [ebp + edi]
        mov dword ptr [ebp + edi + 0x4840], eax
        mov edx, dword ptr [ecx + 0x10]
        mov dword ptr [ecx + 0x483c], edx
    coordinator_422fb8:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + edi + 0x4830]
        jmp coordinator_422fc8
    coordinator_422fc6:
        xor ecx, ecx
        /* Scenery response retains signed segment counts and the original disabled-third-flag gate. */
    coordinator_422fc8:
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, edi
        mov edx, dword ptr [eax + 0x35c]
        test edx, edx
        jne coordinator_422ff0
        push ecx
        add eax, 0x9b0
        push eax
        mov eax, dword ptr [g_pVehicleCameraStates]
        add eax, ebx
        push eax
        call sub_0040F960
        add esp, 0xc
    coordinator_422ff0:
        mov eax, dword ptr [g_pVehicleCameraStates]
        fld qword ptr [eax + ebx + 0x1b8]
        fcomp qword ptr [g_coordinatorSceneryImpactThreshold]
        lea ecx, [eax + ebx + 0x1b8]
        fnstsw ax
        test ah, 0x41
        jne coordinator_423084
        fld qword ptr [ecx]
        fsub qword ptr [g_coordinatorSceneryImpactThreshold]
        fmul qword ptr [g_coordinatorSceneryVolumeScale]
        call _ftol
        mov dword ptr [esp + CC_VOLUME + 16], eax
        mov eax, 0x10000
        cmp dword ptr [esp + CC_VOLUME + 16], eax
        jle coordinator_423036
        mov dword ptr [esp + CC_VOLUME + 16], eax
    coordinator_423036:
        mov ebp, dword ptr [g_pGameRacerStates]
        add ebp, edi
        fld qword ptr [ebp + 0x10]
        call _ftol
        fld qword ptr [ebp]
        mov dword ptr [esp + CC_TEMPORARY + 16], eax
        sub esp, 4
        fild dword ptr [esp + CC_TEMPORARY + 20]
        fstp dword ptr [esp]
        call _ftol
        mov ecx, dword ptr [esp + CC_VOLUME + 20]
        mov dword ptr [esp + CC_TEMPORARY + 20], eax
        fild dword ptr [esp + CC_TEMPORARY + 20]
        sub esp, 4
        push esi
        push 0x55f0
        push ecx
        push esi
        fstp dword ptr [esp + 0x10]
        push 3
        push 2
        push esi
        call Race_PlaySpatialSound
        add esp, 0x24
    coordinator_423084:
        mov eax, dword ptr [g_pVehicleCameraStates]
        mov dword ptr [eax + ebx + 0x1b8], esi
        mov dword ptr [eax + ebx + 0x1bc], esi
        mov ecx, dword ptr [g_pGameRacerStates]
        mov dword ptr [ecx + edi + 0x57c], esi
    coordinator_4230a4:
        add ebx, 0x1d0
        mov eax, dword ptr [esp + CC_FIRST_RACER + 16]
        add eax, 0xc8
        mov ecx, dword ptr [esp + CC_PLAYER_OFFSET + 16]
        add ecx, 0x4c
        add edi, 0x484c
        mov edx, dword ptr [esp + CC_PLAYER_OR_RACER_CURSOR + 16]
        mov ebp, dword ptr [g_NumRacers]
        inc edx
        mov dword ptr [esp + CC_FIRST_RACER + 16], eax
        mov dword ptr [esp + CC_PLAYER_OFFSET + 16], ecx
        mov dword ptr [esp + CC_PLAYER_OR_RACER_CURSOR + 16], edx
        cmp ebp, edx
        jg coordinator_422d71
        /* Fourth pass: normalization, camera-to-world publication and native extended front/rear point deltas. */
    coordinator_4230df:
        xor edi, edi
        mov eax, dword ptr [g_NumRacers]
        cmp eax, edi
        jle coordinator_42358a
        xor ebx, ebx
        xor esi, esi
        mov dword ptr [esp + CC_PLAYER_OFFSET + 16], edi
    coordinator_4230f6:
        mov ebp, dword ptr [g_pGameRacerStates]
        add ebp, esi
        mov ecx, dword ptr [ebp + 0x354]
        test ecx, ecx
        jne coordinator_423564
        mov eax, dword ptr [ebp + 0x358]
        test eax, eax
        jne coordinator_423564
        mov eax, dword ptr [ebp + 0x35c]
        test eax, eax
        jne coordinator_423564
        mov eax, dword ptr [ebp + 0x350]
        test eax, eax
        jne coordinator_423564
        mov eax, dword ptr [g_pVehicleCameraStates]
        mov ecx, dword ptr [eax + ebx + 0x2c]
        mov edx, dword ptr [eax + ebx + 0x28]
        push ecx
        push edx
        call Math_NormalizeAngleRadians
        fstp qword ptr [ebp + 0xf8]
        add esp, 8
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, esi
        mov eax, dword ptr [ecx + 0x1c]
        mov dword ptr [ecx + 0x34], eax
        mov edx, dword ptr [ecx + 0x18]
        mov dword ptr [ecx + 0x30], edx
        mov ebp, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ebp + esi + 0x2c]
        lea ecx, [ebp + esi]
        mov dword ptr [ebp + esi + 0x44], eax
        mov edx, dword ptr [ecx + 0x28]
        mov dword ptr [ecx + 0x40], edx
        mov ecx, dword ptr [g_pVehicleCameraStates]
        mov ebp, dword ptr [g_pGameRacerStates]
        fld qword ptr [ecx + ebx + 0x68]
        fmul qword ptr [g_coordinatorPositionScale]
        lea eax, [ebp + esi]
        fsub qword ptr [eax]
        fstp qword ptr [eax + 0x18]
        mov ebp, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_pVehicleCameraStates]
        fld qword ptr [ecx + ebx + 0x70]
        fmul qword ptr [g_coordinatorPositionScale]
        lea eax, [ebp + esi]
        fsub qword ptr [eax + 0x10]
        fstp qword ptr [eax + 0x28]
        mov ecx, dword ptr [g_pVehicleCameraStates]
        mov ebp, dword ptr [g_pGameRacerStates]
        fld qword ptr [ecx + ebx + 0x68]
        fmul qword ptr [g_coordinatorPositionScale]
        fstp qword ptr [ebp + esi]
        mov ecx, dword ptr [g_pVehicleCameraStates]
        mov ebp, dword ptr [g_pGameRacerStates]
        fld qword ptr [ecx + ebx + 0x70]
        fmul qword ptr [g_coordinatorPositionScale]
        fstp qword ptr [ebp + esi + 0x10]
        mov ebp, dword ptr [g_pGameRacerStates]
        fild dword ptr [ebp + esi + 0x5b0]
        fild dword ptr [ebp + esi + 0x5ac]
        fld qword ptr [ebp + esi + 0xf8]
        fcos
        lea ecx, [ebp + esi]
        fxch st(1)
        fstp qword ptr [esp + CC_TEMPORARY + 16]
        fld st(0)
        fmul st(0), st(2)
        fld qword ptr [ecx + 0xf8]
        fxch st(2)
        fmul qword ptr [esp + CC_TEMPORARY + 16]
        fxch st(1)
        fsubr qword ptr [ecx]
        fxch st(2)
        fsin
        fxch st(1)
        fadd qword ptr [ecx]
        fld st(1)
        fmul st(0), st(4)
        fxch st(2)
        fmul qword ptr [esp + CC_TEMPORARY + 16]
        fxch st(2)
        fsubr qword ptr [ecx + 0x10]
        fxch st(2)
        fadd qword ptr [ecx + 0x10]
        fld qword ptr [ecx + 0x48]
        fsubr st(0), st(4)
        fstp qword ptr [ecx + 0x58]
        mov ebp, dword ptr [g_pGameRacerStates]
        lea eax, [ebp + esi]
        fld qword ptr [eax + 0x50]
        fsubr st(0), st(3)
        fstp qword ptr [eax + 0x60]
        mov ebp, dword ptr [g_pGameRacerStates]
        lea eax, [ebp + esi]
        fld qword ptr [eax + 0x68]
        fsubr st(0), st(2)
        fstp qword ptr [eax + 0x78]
        mov ebp, dword ptr [g_pGameRacerStates]
        lea eax, [ebp + esi]
        fld qword ptr [eax + 0x70]
        fsubr st(0), st(1)
        fstp qword ptr [eax + 0x80]
        mov ebp, dword ptr [g_pGameRacerStates]
        fxch st(3)
        fstp qword ptr [ebp + esi + 0x48]
        mov ebp, dword ptr [g_pGameRacerStates]
        fxch st(1)
        fstp qword ptr [ebp + esi + 0x50]
        mov ebp, dword ptr [g_pGameRacerStates]
        fstp qword ptr [ebp + esi + 0x68]
        fxch st(1)
        fstp st(0)
        mov ebp, dword ptr [g_pGameRacerStates]
        fstp qword ptr [ebp + esi + 0x70]
        mov ebp, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ebp + esi + 0x2f8]
        lea ecx, [ebp + esi + 0x2f8]
        test eax, eax
        jle coordinator_4232d5
        dec eax
        mov dword ptr [ecx], eax
        /* Signed-zero word tests precede FPATAN; no scalar comparison replaces their original bit semantics. */
    coordinator_4232d5:
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, esi
        mov eax, dword ptr [ecx + 0x2c]
        mov ebp, dword ptr [ecx + 0x28]
        lea edx, [ecx + 0x28]
        and eax, 0x7fffffff
        or eax, ebp
        jne coordinator_423314
        mov eax, dword ptr [ecx + 0x1c]
        mov ebp, dword ptr [ecx + 0x18]
        and eax, 0x7fffffff
        or eax, ebp
        jne coordinator_423314
        mov dword ptr [ecx + 0x100], 0
        mov dword ptr [ecx + 0x104], 0
        jmp coordinator_423321
    coordinator_423314:
        fld qword ptr [edx]
        fld qword ptr [ecx + 0x18]
        fpatan
        fstp qword ptr [ecx + 0x100]
        /* Publish absolute camera speed and front/rear motion angles in the original live-read order. */
    coordinator_423321:
        mov eax, dword ptr [g_pVehicleCameraStates]
        mov ecx, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx + 0x98]
        fmul qword ptr [g_coordinatorSpeedDisplayScale]
        fabs
        fstp qword ptr [ecx + esi + 0x118]
        mov edx, dword ptr [g_pGameRacerStates]
        add edx, esi
        mov eax, dword ptr [edx + 0x64]
        mov ebp, dword ptr [edx + 0x60]
        lea ecx, [edx + 0x60]
        and eax, 0x7fffffff
        or eax, ebp
        jne coordinator_423381
        mov eax, dword ptr [edx + 0x5c]
        mov ebp, dword ptr [edx + 0x58]
        and eax, 0x7fffffff
        or eax, ebp
        jne coordinator_423381
        mov dword ptr [edx + 0x88], 0
        mov dword ptr [edx + 0x8c], 0
        jmp coordinator_42338e
    coordinator_423381:
        fld qword ptr [ecx]
        fld qword ptr [edx + 0x58]
        fpatan
        fstp qword ptr [edx + 0x88]
        /* Network/local ownership gates wrap front/rear angles with the exact immediate binary64 turn argument. */
    coordinator_42338e:
        mov eax, dword ptr [g_raceNetworkState]
        cmp eax, 2
        je coordinator_4233b3
        cmp eax, 3
        jne coordinator_4233af
        mov eax, dword ptr [g_pGamePlayers]
        mov ecx, dword ptr [esp + CC_PLAYER_OFFSET + 16]
        mov edx, dword ptr [eax + ecx + 4]
        cmp edx, 1
        je coordinator_4233b3
    coordinator_4233af:
        test esi, esi
        jne coordinator_4233e5
    coordinator_4233b3:
        mov ebp, dword ptr [g_pGameRacerStates]
        push 0x401921fb
        add ebp, esi
        push 0x54442d28
        sub esp, 8
        fld qword ptr [ebp + 0x88]
        fsub qword ptr [ebp + 0xf8]
        fstp qword ptr [esp]
        call Math_WrapRange
        fstp qword ptr [ebp + 0x90]
        add esp, 0x10
    coordinator_4233e5:
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, esi
        mov eax, dword ptr [ecx + 0x84]
        mov ebp, dword ptr [ecx + 0x80]
        lea edx, [ecx + 0x80]
        and eax, 0x7fffffff
        or eax, ebp
        jne coordinator_42342d
        mov eax, dword ptr [ecx + 0x7c]
        mov ebp, dword ptr [ecx + 0x78]
        and eax, 0x7fffffff
        or eax, ebp
        jne coordinator_42342d
        mov dword ptr [ecx + 0x98], 0
        mov dword ptr [ecx + 0x9c], 0
        jmp coordinator_42343a
    coordinator_42342d:
        fld qword ptr [edx]
        fld qword ptr [ecx + 0x78]
        fpatan
        fstp qword ptr [ecx + 0x98]
    coordinator_42343a:
        mov eax, dword ptr [g_raceNetworkState]
        cmp eax, 2
        je coordinator_42345f
        cmp eax, 3
        jne coordinator_42345b
        mov eax, dword ptr [g_pGamePlayers]
        mov ecx, dword ptr [esp + CC_PLAYER_OFFSET + 16]
        mov edx, dword ptr [eax + ecx + 4]
        cmp edx, 1
        je coordinator_42345f
    coordinator_42345b:
        test esi, esi
        jne coordinator_42349e
    coordinator_42345f:
        mov ebp, dword ptr [g_pGameRacerStates]
        push 0x401921fb
        add ebp, esi
        push 0x54442d28
        mov ecx, dword ptr [g_pVehicleCameraStates]
        sub esp, 8
        fld qword ptr [ecx + ebx + 0xac]
        fadd qword ptr [ebp + 0xf8]
        fsubr qword ptr [ebp + 0x98]
        fstp qword ptr [esp]
        call Math_WrapRange
        fstp qword ptr [ebp + 0xa0]
        add esp, 0x10
        /* Alternating AI/control updates retain active-index, gear, selected-racer and timer gates. */
    coordinator_42349e:
        mov eax, dword ptr [g_resetWord5531B8]
        cmp eax, 1
        jne coordinator_423564
        mov eax, dword ptr [g_pGamePlayers]
        add eax, dword ptr [esp + CC_PLAYER_OFFSET + 16]
        mov edx, dword ptr [eax + 4]
        cmp edx, 1
        je coordinator_4234d3
        mov ecx, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [ecx + esi + 0x604]
        cmp edx, 1
        jne coordinator_423564
    coordinator_4234d3:
        mov ecx, dword ptr [g_raceNetworkState]
        mov dword ptr [g_ActiveVehicleIndex], edi
        cmp ecx, 2
        je coordinator_4234e9
        cmp ecx, 3
        jne coordinator_423564
    coordinator_4234e9:
        mov ecx, dword ptr [eax + 0xc]
        cmp ecx, 1
        jne coordinator_423501
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + esi + 0x27c]
        test ecx, ecx
        jne coordinator_423512
    coordinator_423501:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + esi + 0x604]
        cmp ecx, 1
        jne coordinator_42351b
    coordinator_423512:
        push edi
        call sub_00444E20
        add esp, 4
    coordinator_42351b:
        mov eax, dword ptr [g_resetWord563D44]
        cmp eax, edi
        jne coordinator_423551
        fldz
        fcomp qword ptr [g_RaceTimer_P2]
        fnstsw ax
        test ah, 0x41
        je coordinator_423546
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_coordinatorAiTimerLimit]
        fnstsw ax
        test ah, 0x41
        jne coordinator_423551
    coordinator_423546:
        push edi
        call sub_004134E0
        add esp, 4
        jmp coordinator_423564
    coordinator_423551:
        push 0
        push 0
        push 0
        push 0x1f02
        call sub_00442030
        add esp, 0x10
    coordinator_423564:
        mov eax, dword ptr [esp + CC_PLAYER_OFFSET + 16]
        add ebx, 0x1d0
        add eax, 0x4c
        add esi, 0x484c
        inc edi
        mov ecx, dword ptr [g_NumRacers]
        mov dword ptr [esp + CC_PLAYER_OFFSET + 16], eax
        cmp ecx, edi
        jg coordinator_4230f6
        /* Advance selected racer only on the original zero parity value; ghost capture precedes accumulator subtraction. */
    coordinator_42358a:
        mov eax, dword ptr [g_resetWord5531B8]
        test eax, eax
        jne coordinator_4235b2
        mov eax, dword ptr [g_resetWord563D44]
        mov ecx, dword ptr [g_NumRacers]
        inc eax
        mov dword ptr [g_resetWord563D44], eax
        cmp ecx, eax
        jg coordinator_4235b2
        mov dword ptr [g_resetWord563D44], 0
    coordinator_4235b2:
        mov eax, dword ptr [g_gameMode527F6C]
        cmp eax, 2
        jne coordinator_4235dd
        fld qword ptr [g_RaceTimer_P2]
        fcomp qword ptr [g_coordinatorGhostTimerSentinel]
        fnstsw ax
        test ah, 0x40
        je coordinator_4235dd
        mov eax, dword ptr [g_variable5530B8]
        test eax, eax
        jne coordinator_4235dd
        call sub_00445C10
        /* Toggle the complete parity word and subtract exactly0.5; continue only while strictly above0.5. */
    coordinator_4235dd:
        fld qword ptr [g_resetWords54F948]
        fsub qword ptr [g_coordinatorStep]
        mov eax, dword ptr [g_resetWord5531B8]
        xor eax, 1
        fcom qword ptr [g_coordinatorStep]
        mov dword ptr [g_resetWord5531B8], eax
        fstp qword ptr [g_resetWords54F948]
        fnstsw ax
        test ah, 0x41
        je coordinator_4226a8
        /* Restore the borrowed frame/registers; no remaining accumulator step is forced. */
    coordinator_42360d:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x24
        ret
    }
}
