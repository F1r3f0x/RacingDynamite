/* Complete native per-racer physics tick; original filename unknown. */
#include "race_physics_tick.h"
#include "race_state_reset.h"
#include "race_ai_setup.h"
#include "race_vehicle_wreck.h"
#include "race_ghost_motion.h"
#include "menu_spatial_raycast.h"
#include "platform.h"
#include "random.h"
#include "log.h"
#include "crt_exit.h"
#include "crt_float_to_integer.h"
#include "crt_inverse_trig_entry.h"
#include "crt_fmod.h"
#include <stdio.h>
typedef struct RaceSceneryParticleSource RaceSceneryParticleSource;
extern int32_t g_raceSmokeFrames[18][4];
extern int32_t g_CinematicCameraAngleState;
extern int32_t g_CurrentTrackIndex;
extern volatile int32_t g_IsSplitScreen;
extern int32_t g_NumRacers;
extern volatile double g_RaceTimer;
extern int32_t g_TrackSplineCount;
extern volatile int32_t g_gameMode527F6C;
extern const volatile LisaObjectMesh * volatile g_ghostCarModels5DB000[11];
extern volatile LisaObjectMesh * volatile g_ghostWheelModels552E60[11][4];
extern volatile int32_t g_ghostWheelOffsetX5533B0[11][4];
extern volatile int32_t g_ghostWheelOffsetZ553300[11][4];
extern uint32_t * volatile g_pActivePLC;
extern uint8_t * volatile g_pGamePlayers;
extern uint8_t * volatile g_pGameRacerStates;
extern volatile LisaObjectDescriptor * volatile g_pRaceCarDescriptors5DB02C;
extern volatile RaceWheelModelGeometry * volatile g_pRaceWheelModelGeometry563DA4;
extern uint8_t * volatile g_pVehicleCameraStates;
extern LisaObjectDescriptor * volatile g_posAnimatedDescriptors;
extern volatile int32_t g_raceNetworkState[3];
extern volatile SceneryParticle g_raceParticleScratch;
extern volatile RaceSceneryParticleSource * volatile g_raceSceneryParticleSources;
extern volatile double g_raceTime553090;
extern volatile int32_t g_raceTrackStyle563CE8;
extern volatile int32_t g_raceWeatherParticleCount552F78;
extern volatile uint32_t g_resetShake527F40[2];
extern volatile uint32_t g_resetWord5285D0;
extern volatile int32_t g_variable553280;
extern volatile uint32_t g_raceTrackBestTimeWords[2];
extern int32_t g_leaderDebounceTimer4949A8;
const double g_physicsRayHeight=50.0;
const double g_physicsSourceRange=200.0;
const double g_physicsContactRange=30.0;
const double g_physicsImpactRange=80.0;
const double g_physicsTrackHeightTolerance=5.0;
const double g_physicsSupportMargin=20.0;
const double g_physicsHalf=0.5;
const double g_physicsSuspensionBias=100.0;
const double g_physicsQuarter=0.25;
const double g_physicsMaximumGround=1800.0;
const double g_physicsMinimumGround=-1800.0;
const double g_physicsAsinMaximum=0.95;
const double g_physicsAsinMinimum=-0.95;
const double g_physicsAngleStep=0.1;
const double g_physicsNegativeAngleStep=-0.1;
const double g_physicsAirTurnScale=-0.6;
const double g_physicsSpinStep=0.078;
const double g_physicsTurn=6.2831853071796;
const double g_physicsDegrees=57.295779513082195;
const double g_physicsDegreesTenths=10.0;
const double g_physicsRollLimit=0.78539816339745;
const double g_physicsFixedScale=1024.0;
const double g_physicsCrashLoss=8.0;
const double g_physicsMinimumSpeed=-10.0;
const double g_physicsImpactRangeFour=4.0;
const double g_physicsTwo=2.0;
const double g_physicsThree=3.0;
const double g_physicsNegativeThree=-3.0;
const double g_physicsParticleBias=4.5;
const double g_physicsParticleReverse=-1.5;
const double g_physicsParticleSecondBias=2.5;
const double g_physicsLandingLoss=6.0;
const double g_physicsWheelScale=25.0;
const double g_physicsOne=1.0;
const double g_physicsParticleVerticalScale=150.0;
double g_physicsModelGrip[12]={1.3,1.0,1.3,1.1,1.1,1.2,1.01,1.2,1.5,1.0,1.45,1.3};
#pragma data_seg(".RTEXT$U4")
double g_physicsGroundGrip[30]={4.5,4.0,4.5,4.5,3.5,3.5,3.5,4.5,4.5,0.01,4.5,4.0,4.5,4.5,3.5,3.5,3.5,4.5,4.5,0.01,4.5,4.0,4.5,4.5,3.5,3.5,3.5,4.5,4.5,0.01};
#pragma data_seg()
double g_physicsAiGrip[44]={1.4,1.37,1.4,1.4,1.33,1.37,1.33,1.29,1.29,1.24,1.24,1.55,1.5,1.55,1.55,1.45,1.5,1.45,1.4,1.4,1.3,1.3,1.7,1.65,1.7,1.7,1.6,1.65,1.6,1.55,1.55,1.45,1.45,1.7,1.65,1.7,1.7,1.6,1.65,1.6,1.55,1.55,1.45,1.45};
RacePhysicsRecordMessages g_physicsRecordMessages={
    "RECORD DU CIRCUIT",
    "BAN REKORD",
    "RECORD DE PISTA",
    "RECORD DELLA PISTA",
    "STRECHENREKORD",
    "TRACK RECORD",
    "RECORD DU TOUR",
    "VARV REKORD",
    "RECORD DE VUELTA",
    "RECORD SUL GIRO",
    "RUNDENREKORD",
    "LAP RECORD",
};

/* @original sub_00424570 (IGN_WIN.EXE @ 0x00424570, original source unknown)
 * Whole native536-byte frame/access/private-x87 exception; see windows_race_physics_tick.md. */
__declspec(naked)
void sub_00424570(int32_t racer_index)
{
    RacePhysicsTickFrame frame;
    enum {
        PT_TEMPORARY = offsetof(RacePhysicsTickFrame,temporary),
        PT_RAY_RESULT = offsetof(RacePhysicsTickFrame,ray_result),
        PT_IMPACT = offsetof(RacePhysicsTickFrame,impact),
        PT_GROUND = offsetof(RacePhysicsTickFrame,ground),
        PT_TERRAIN_EVENT = offsetof(RacePhysicsTickFrame,terrain_event),
        PT_SUPPORTED_WHEELS = offsetof(RacePhysicsTickFrame,supported_wheels),
        PT_SOURCE_OR_CURSOR = offsetof(RacePhysicsTickFrame,source_or_cursor),
        PT_TEMPORARY_WORD = offsetof(RacePhysicsTickFrame,temporary_word),
        PT_DIAGONAL_A = offsetof(RacePhysicsTickFrame,diagonal_a),
        PT_DIAGONAL_B = offsetof(RacePhysicsTickFrame,diagonal_b),
        PT_TILT_WORK = offsetof(RacePhysicsTickFrame,tilt_work),
        PT_FALLBACK_HEIGHTS = offsetof(RacePhysicsTickFrame,fallback_heights),
        PT_WHEEL_OFFSET = offsetof(RacePhysicsTickFrame,wheel_offset),
        PT_WHEEL_HEIGHTS = offsetof(RacePhysicsTickFrame,wheel_heights),
        PT_SIDE_A = offsetof(RacePhysicsTickFrame,side_a),
        PT_SIDE_B = offsetof(RacePhysicsTickFrame,side_b),
        PT_WHEEL_Z = offsetof(RacePhysicsTickFrame,wheel_z),
        PT_TEMPORARY_OFFSET = offsetof(RacePhysicsTickFrame,temporary_offset),
        PT_CURRENT_PACKET = offsetof(RacePhysicsTickFrame,current_packet),
        PT_RACER_WORD_OFFSET = offsetof(RacePhysicsTickFrame,racer_word_offset),
        PT_PACKET_CURSOR = offsetof(RacePhysicsTickFrame,packet_cursor),
        PT_RACER_OFFSET = offsetof(RacePhysicsTickFrame,racer_offset),
        PT_WHEEL_RACER_OFFSET = offsetof(RacePhysicsTickFrame,wheel_racer_offset),
        PT_WHEEL_X = offsetof(RacePhysicsTickFrame,wheel_x),
        PT_PACKETS = offsetof(RacePhysicsTickFrame,packets),
        PT_RECORD_MESSAGE = offsetof(RacePhysicsTickFrame,record_message)
    };
    __asm {
        /* Native536-byte frame. Initialize exactly the observed work flags; preserve all other local bytes. */
        sub esp, 0x218
        mov dword ptr [esp + PT_SUPPORTED_WHEELS + 0], 0
        mov dword ptr [esp + PT_IMPACT + 0], 0
        mov dword ptr [esp + PT_TERRAIN_EVENT + 0], 0
        mov dword ptr [esp + PT_GROUND + 0], 0
        mov dword ptr [esp + PT_GROUND + 4], 0
        mov dword ptr [esp + PT_DIAGONAL_B + 0], 0
        push ebx
        push esi
        push edi
        push ebp
        mov dword ptr [esp + PT_DIAGONAL_B + 20], 0
        mov dword ptr [esp + PT_DIAGONAL_A + 16], 0
        mov dword ptr [esp + PT_DIAGONAL_A + 20], 0
        mov eax, dword ptr [esp + 556]
        mov ecx, dword ptr [esp + 556]
        mov dword ptr [esp + PT_SIDE_A + 16], 0
        mov dword ptr [esp + PT_SIDE_B + 16], 0
        shl eax, 8
        add eax, ecx
        mov dword ptr [esp + PT_SIDE_B + 20], 0
        lea ebx, [eax + eax*8]
        mov dword ptr [esp + PT_SIDE_A + 20], 0
        lea eax, [ecx + ebx*2]
        lea ebx, [eax*4]
        /* Publish previous four wheel materials, then reset only their live tags to -1. */
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ebx
        mov ecx, dword ptr [eax + 0x150]
        mov dword ptr [eax + 0x160], ecx
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ebx
        mov ecx, dword ptr [eax + 0x154]
        mov dword ptr [eax + 0x164], ecx
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ebx
        mov ecx, dword ptr [eax + 0x158]
        mov dword ptr [eax + 0x168], ecx
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ebx
        mov ecx, dword ptr [eax + 0x15c]
        mov dword ptr [eax + 0x16c], ecx
        mov ecx, 0xffffffff
        mov edx, dword ptr [g_pGameRacerStates]
        mov dword ptr [edx + ebx + 0x150], ecx
        mov edx, dword ptr [g_pGameRacerStates]
        lea eax, [esp + PT_PACKETS + 16]
        mov dword ptr [esp + PT_RACER_WORD_OFFSET + 16], ebx
        lea ebp, [esp + PT_WHEEL_HEIGHTS + 16]
        mov dword ptr [edx + ebx + 0x154], ecx
        mov edx, dword ptr [g_pGameRacerStates]
        mov dword ptr [esp + PT_PACKET_CURSOR + 16], eax
        mov dword ptr [edx + ebx + 0x158], ecx
        mov edx, dword ptr [g_pGameRacerStates]
        mov dword ptr [esp + PT_WHEEL_RACER_OFFSET + 16], ebx
        mov dword ptr [esp + PT_RACER_OFFSET + 16], ebx
        mov dword ptr [edx + ebx + 0x15c], ecx
        /* Four original wheel rays retain extended FCOS/FSIN intermediates and exact FTOL ordering. */
    physics_4246ba:
        mov edx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [esp + PT_WHEEL_RACER_OFFSET + 16]
        add edx, ebx
        add eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [edx + 0xf8]
        fcos
        fld qword ptr [edx + 0xf8]
        fsin
        fld qword ptr [eax + 0x2fc]
        fmul st(0), st(2)
        fld qword ptr [eax + 0x31c]
        fmul st(0), st(2)
        fxch st(2)
        fmul qword ptr [eax + 0x2fc]
        fxch st(2)
        fsubp st(1), st(0)
        fld qword ptr [edx + 8]
        fxch st(1)
        fmul qword ptr [edx + 0x5cc]
        fld qword ptr [eax + 0x31c]
        fmul st(0), st(4)
        fxch st(1)
        fadd qword ptr [edx]
        fstp qword ptr [esp + PT_WHEEL_X + 16]
        faddp st(2), st(0)
        fxch st(1)
        fmul qword ptr [edx + 0x5cc]
        fadd qword ptr [edx + 0x10]
        fst qword ptr [esp + PT_WHEEL_Z + 16]
        call _ftol
        fadd qword ptr [g_physicsRayHeight]
        push eax
        call _ftol
        fld qword ptr [esp + PT_WHEEL_X + 20]
        push eax
        call _ftol
        fstp st(0)
        push eax
        call Menu_RaycastSpatialGrid
        lea ecx, [esp + PT_WHEEL_HEIGHTS + 28]
        mov dword ptr [esp + PT_RAY_RESULT + 28], eax
        add esp, 0xc
        cmp ebp, ecx
        jne physics_424901
        /* First-wheel special/vehicle-contact queries retain the original sticky local flags. */
        mov dword ptr [esp + PT_WHEEL_OFFSET + 16], 0
        mov eax, dword ptr [g_resetWord5285D0]
        cmp eax, 1
        jne physics_4247bd
        mov esi, dword ptr [g_pGameRacerStates]
        push 0x32
        add esi, ebx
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
        mov dword ptr [esp + PT_CURRENT_PACKET + 36], eax
        add esp, 0x14
        cmp dword ptr [eax], 0x12d
        jne physics_4247bd
        mov dword ptr [esp + PT_TERRAIN_EVENT + 16], 1
    physics_4247bd:
        mov dword ptr [esp + PT_SOURCE_OR_CURSOR + 16], 0
        mov eax, dword ptr [g_raceWeatherParticleCount552F78]
        test eax, eax
        jle physics_424901
        mov ecx, dword ptr [g_raceSceneryParticleSources]
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, ebx
    physics_4247e0:
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [g_posAnimatedDescriptors]
        shl edx, 5
        add edx, eax
        mov edi, dword ptr [edx + 4]
        mov dword ptr [esp + PT_TILT_WORK + 16], edi
        fild dword ptr [esp + PT_TILT_WORK + 16]
        fsubr qword ptr [esi]
        fcom qword ptr [g_physicsSourceRange]
        fstp qword ptr [esp + PT_TILT_WORK + 16]
        fnstsw ax
        test ah, 1
        je physics_424897
        fild dword ptr [edx + 0xc]
        fsubr qword ptr [esi + 0x10]
        fcom qword ptr [g_physicsSourceRange]
        fstp qword ptr [esp + PT_TEMPORARY + 16]
        fnstsw ax
        test ah, 1
        je physics_424897
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 5
        jne physics_4248b9
        mov edi, dword ptr [ecx]
        mov eax, dword ptr [g_pActivePLC]
        shl edi, 2
        lea edi, [edi + edi*4]
        mov ebx, dword ptr [edi + eax + 8]
        cmp ebx, 0x12c
        jne physics_4248b9
        fld qword ptr [esp + PT_TILT_WORK + 16]
        fabs
        fcomp qword ptr [g_physicsContactRange]
        fnstsw ax
        test ah, 1
        je physics_424897
        mov eax, dword ptr [edx + 8]
        mov dword ptr [esp + PT_TILT_WORK + 16], eax
        fild dword ptr [esp + PT_TILT_WORK + 16]
        fsubr qword ptr [esi + 8]
        fabs
        fcomp qword ptr [g_physicsContactRange]
        fnstsw ax
        test ah, 1
        je physics_424897
        fld qword ptr [esp + PT_TEMPORARY + 16]
        fabs
        fcomp qword ptr [g_physicsContactRange]
        fnstsw ax
        test ah, 1
        je physics_424897
        mov dword ptr [esp + PT_IMPACT + 16], 1
    physics_424897:
        add ecx, 0x10
        mov ebx, dword ptr [esp + PT_SOURCE_OR_CURSOR + 16]
        inc ebx
        mov eax, dword ptr [g_raceWeatherParticleCount552F78]
        mov dword ptr [esp + PT_SOURCE_OR_CURSOR + 16], ebx
        cmp ebx, eax
        jl physics_4247e0
        mov ebx, dword ptr [esp + PT_RACER_OFFSET + 16]
        jmp physics_424901
    physics_4248b9:
        fld qword ptr [esi + 0x10]
        mov ebx, dword ptr [esp + PT_RACER_OFFSET + 16]
        mov edx, dword ptr [esp + 556]
        push edx
        call _ftol
        fld qword ptr [esi + 8]
        push eax
        call _ftol
        fld qword ptr [esi]
        push eax
        call _ftol
        push eax
        call sub_00428730
        mov dword ptr [esp + PT_CURRENT_PACKET + 32], eax
        add esp, 0x10
        cmp dword ptr [eax], 0x12c
        jl physics_424901
        mov dword ptr [esp + PT_WHEEL_OFFSET + 16], 1
    physics_424901:
        mov eax, dword ptr [esp + PT_WHEEL_OFFSET + 16]
        cmp eax, 1
        jne physics_4249f5
        mov eax, dword ptr [esp + PT_CURRENT_PACKET + 16]
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + PT_TEMPORARY + 16], ecx
        cmp ecx, 0x12c
        jne physics_42492b
        mov dword ptr [esp + PT_IMPACT + 16], 1
    physics_42492b:
        mov eax, dword ptr [esp + PT_TEMPORARY + 16]
        cmp eax, 0x12d
        jne physics_42493e
        mov dword ptr [esp + PT_TERRAIN_EVENT + 16], 1
    physics_42493e:
        mov eax, dword ptr [esp + PT_TEMPORARY + 16]
        cmp eax, 0x131
        jne physics_4249bc
        mov eax, dword ptr [g_raceWeatherParticleCount552F78]
        test eax, eax
        jle physics_4249bc
        mov edx, dword ptr [g_raceSceneryParticleSources]
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, ebx
        mov ecx, eax
    physics_424962:
        mov edi, dword ptr [edx]
        mov eax, dword ptr [g_posAnimatedDescriptors]
        shl edi, 5
        add edi, eax
        mov eax, dword ptr [edi + 4]
        mov dword ptr [esp + PT_TILT_WORK + 16], eax
        fild dword ptr [esp + PT_TILT_WORK + 16]
        fsub qword ptr [esi]
        fabs
        fcomp qword ptr [g_physicsImpactRange]
        fnstsw ax
        test ah, 1
        je physics_4249b6
        mov eax, dword ptr [edi + 0xc]
        mov dword ptr [esp + PT_TILT_WORK + 16], eax
        fild dword ptr [esp + PT_TILT_WORK + 16]
        fsub qword ptr [esi + 0x10]
        fabs
        fcomp qword ptr [g_physicsImpactRange]
        fnstsw ax
        test ah, 1
        je physics_4249b6
        mov eax, dword ptr [edx + 0xc]
        test eax, eax
        jle physics_4249b6
        mov dword ptr [esp + PT_TERRAIN_EVENT + 16], 1
    physics_4249b6:
        add edx, 0x10
        dec ecx
        jne physics_424962
    physics_4249bc:
        mov eax, dword ptr [esp + PT_TEMPORARY + 16]
        cmp eax, 0x12e
        jne physics_4249cf
        mov dword ptr [esp + PT_TERRAIN_EVENT + 16], 2
    physics_4249cf:
        mov eax, dword ptr [esp + PT_TEMPORARY + 16]
        cmp eax, 0x12f
        jne physics_4249e2
        mov dword ptr [esp + PT_TERRAIN_EVENT + 16], 3
    physics_4249e2:
        mov eax, dword ptr [esp + PT_TEMPORARY + 16]
        cmp eax, 0x130
        jne physics_4249f5
        mov dword ptr [esp + PT_IMPACT + 16], 3
    physics_4249f5:
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, ebx
        mov edx, dword ptr [ecx + 0x378]
        cmp edx, 3
        jne physics_424d93
        mov eax, dword ptr [esp + PT_RAY_RESULT + 16]
        mov edx, dword ptr [eax + 0x38]
        test edx, edx
        jne physics_424d93
        mov eax, dword ptr [ecx + 0x370]
        cdq
        xor eax, edx
        sub eax, edx
        mov edx, dword ptr [g_TrackSplineCount]
        sub eax, edx
        cmp eax, -1
        jne physics_424d93
        mov eax, dword ptr [ecx + 0x604]
        test eax, eax
        jne physics_424d93
        inc dword ptr [ecx + 0x374]
        mov ecx, dword ptr [g_pGameRacerStates]
        mov dword ptr [ecx + ebx + 0x378], 0
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ebx
        mov edx, dword ptr [eax + 0x374]
        cmp edx, 3
        jl physics_424afb
        mov ecx, dword ptr [g_gameMode527F6C]
        cmp ecx, 3
        je physics_424afb
        mov dword ptr [eax + 0x528], 1
        mov eax, dword ptr [g_pGameRacerStates]
        mov esi, dword ptr [esp + 556]
        add eax, ebx
        mov ecx, dword ptr [eax + 0x39c]
        mov dword ptr [eax + 0x3a0], ecx
        mov edx, dword ptr [g_variable553280]
        inc edx
        test esi, esi
        mov dword ptr [g_variable553280], edx
        je physics_424ac1
        cmp esi, 1
        jne physics_424afb
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne physics_424afb
    physics_424ac1:
        mov dword ptr [g_RaceTimer], 0
        mov dword ptr [g_RaceTimer + 4], 0
        mov dword ptr [g_CinematicCameraAngleState], 3
        mov edx, dword ptr [esp + 556]
        mov dword ptr [g_leaderDebounceTimer4949A8], 0x64
        mov dword ptr [g_resetShake527F40 + edx*4], 0
    physics_424afb:
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, ebx
        mov edx, dword ptr [ecx + 0x3b0]
        mov dword ptr [ecx + 0x3b8], edx
        mov eax, dword ptr [ecx + 0x3ac]
        mov dword ptr [ecx + 0x3b4], eax
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, ebx
        mov eax, dword ptr [ecx + 0x374]
        cmp eax, 4
        jge physics_424b55
        lea edx, [eax*8]
        mov esi, dword ptr [ecx + 0x3b0]
        add edx, dword ptr [g_pGameRacerStates]
        mov dword ptr [edx + ebx + 0x3b8], esi
        mov ecx, dword ptr [ecx + 0x3ac]
        mov dword ptr [edx + ebx + 0x3b4], ecx
    physics_424b55:
        mov ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [g_raceTime553090 + 4]
        mov dword ptr [ecx + ebx + 0x3d8], eax
        mov edx, dword ptr [g_raceTime553090]
        mov dword ptr [ecx + ebx + 0x3d4], edx
        mov esi, dword ptr [g_pGameRacerStates]
        fld qword ptr [esi + ebx + 0x3b4]
        fcomp qword ptr [g_raceTrackBestTimeWords]
        lea ecx, [esi + ebx + 0x3b4]
        fnstsw ax
        test ah, 1
        je physics_424c7a
        mov eax, dword ptr [ecx + 4]
        /* Localized lap record text uses the native packed game-settings language cell. */
        mov edx, dword ptr [g_gameSavedSettings + 1427]
        mov dword ptr [g_raceTrackBestTimeWords + 4], eax
        test edx, edx
        mov ecx, dword ptr [ecx]
        mov dword ptr [g_raceTrackBestTimeWords], ecx
        jne physics_424bba
        push OFFSET g_physicsRecordMessages + 180
        jmp physics_424c0d
    physics_424bba:
        mov eax, dword ptr [g_gameSavedSettings + 1427]
        cmp eax, 1
        jne physics_424bcb
        push OFFSET g_physicsRecordMessages + 164
        jmp physics_424c0d
    physics_424bcb:
        mov eax, dword ptr [g_gameSavedSettings + 1427]
        cmp eax, 2
        jne physics_424bdc
        push OFFSET g_physicsRecordMessages + 148
        jmp physics_424c0d
    physics_424bdc:
        mov eax, dword ptr [g_gameSavedSettings + 1427]
        cmp eax, 3
        jne physics_424bed
        push OFFSET g_physicsRecordMessages + 128
        jmp physics_424c0d
    physics_424bed:
        mov eax, dword ptr [g_gameSavedSettings + 1427]
        cmp eax, 4
        jne physics_424bfe
        push OFFSET g_physicsRecordMessages + 116
        jmp physics_424c0d
    physics_424bfe:
        mov eax, dword ptr [g_gameSavedSettings + 1427]
        cmp eax, 5
        jne physics_424c1d
        push OFFSET g_physicsRecordMessages + 100
    physics_424c0d:
        lea eax, [esp + PT_RECORD_MESSAGE + 20]
        push eax
        call sprintf
        add esp, 8
    physics_424c1d:
        mov eax, dword ptr [esp + 556]
        test eax, eax
        jne physics_424c4e
        mov eax, dword ptr [g_IsSplitScreen]
        test eax, eax
        jne physics_424c35
        push -1
        jmp physics_424c66
    physics_424c35:
        mov eax, dword ptr [esp + 556]
        test eax, eax
        jne physics_424c4e
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne physics_424c4e
        push 0
        jmp physics_424c66
    physics_424c4e:
        mov eax, dword ptr [esp + 556]
        cmp eax, 1
        jne physics_424c7a
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne physics_424c7a
        push 1
    physics_424c66:
        lea eax, [esp + PT_RECORD_MESSAGE + 20]
        push 8
        push 0x50
        push eax
        call Race_AddNotification
        add esp, 0x10
        /* Track-record threshold uses the original unaligned120-byte saved-settings records. */
    physics_424c7a:
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ebx
        mov ecx, dword ptr [eax + 0x374]
        cmp ecx, 3
        jne physics_424d93
        mov ecx, dword ptr [g_gameMode527F6C]
        cmp ecx, 3
        je physics_424d93
        mov ecx, dword ptr [g_CurrentTrackIndex]
        shl ecx, 3
        lea edx, [ecx + ecx*2]
        fld qword ptr [g_gameSavedSettings + edx + edx*4 + 467]
        fcomp qword ptr [eax + 0x3a4]
        fnstsw ax
        test ah, 0x41
        jne physics_424d93
        mov eax, dword ptr [g_gameSavedSettings + 1427]
        test eax, eax
        jne physics_424cd3
        push OFFSET g_physicsRecordMessages + 84
        jmp physics_424d26
    physics_424cd3:
        mov eax, dword ptr [g_gameSavedSettings + 1427]
        cmp eax, 1
        jne physics_424ce4
        push OFFSET g_physicsRecordMessages + 68
        jmp physics_424d26
    physics_424ce4:
        mov eax, dword ptr [g_gameSavedSettings + 1427]
        cmp eax, 2
        jne physics_424cf5
        push OFFSET g_physicsRecordMessages + 48
        jmp physics_424d26
    physics_424cf5:
        mov eax, dword ptr [g_gameSavedSettings + 1427]
        cmp eax, 3
        jne physics_424d06
        push OFFSET g_physicsRecordMessages + 32
        jmp physics_424d26
    physics_424d06:
        mov eax, dword ptr [g_gameSavedSettings + 1427]
        cmp eax, 4
        jne physics_424d17
        push OFFSET g_physicsRecordMessages + 20
        jmp physics_424d26
    physics_424d17:
        mov eax, dword ptr [g_gameSavedSettings + 1427]
        cmp eax, 5
        jne physics_424d36
        push OFFSET g_physicsRecordMessages
    physics_424d26:
        lea eax, [esp + PT_RECORD_MESSAGE + 20]
        push eax
        call sprintf
        add esp, 8
    physics_424d36:
        mov eax, dword ptr [esp + 556]
        test eax, eax
        jne physics_424d67
        mov eax, dword ptr [g_IsSplitScreen]
        test eax, eax
        jne physics_424d4e
        push -1
        jmp physics_424d7f
    physics_424d4e:
        mov eax, dword ptr [esp + 556]
        test eax, eax
        jne physics_424d67
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne physics_424d67
        push 0
        jmp physics_424d7f
    physics_424d67:
        mov eax, dword ptr [esp + 556]
        cmp eax, 1
        jne physics_424d93
        mov eax, dword ptr [g_IsSplitScreen]
        cmp eax, 1
        jne physics_424d93
        push 1
    physics_424d7f:
        lea eax, [esp + PT_RECORD_MESSAGE + 20]
        push 8
        push 0x50
        push eax
        call Race_AddNotification
        add esp, 0x10
        /* Suspension height/plane calculations and complete64-byte per-wheel packet copies. */
    physics_424d93:
        mov eax, dword ptr [esp + PT_RAY_RESULT + 16]
        mov eax, dword ptr [eax + 0x38]
        cmp eax, 0x2710
        je physics_424dae
        mov ecx, dword ptr [g_pGameRacerStates]
        mov dword ptr [ecx + ebx + 0x370], eax
    physics_424dae:
        mov eax, dword ptr [esp + PT_RAY_RESULT + 16]
        mov edi, dword ptr [eax + 0x18]
        mov esi, dword ptr [eax + 0x10]
        mov ecx, dword ptr [eax + 0x14]
        mov edx, dword ptr [eax + 8]
        mov dword ptr [esp + PT_TILT_WORK + 16], edx
        mov dword ptr [esp + PT_TEMPORARY + 16], edi
        fild dword ptr [esp + PT_TILT_WORK + 16]
        fild dword ptr [esp + PT_TEMPORARY + 16]
        fsubr qword ptr [esp + PT_WHEEL_Z + 16]
        fxch st(1)
        fstp qword ptr [esp + PT_TILT_WORK + 16]
        mov eax, dword ptr [eax + 0x24]
        sub eax, edi
        mov edi, dword ptr [esp + PT_RAY_RESULT + 16]
        mov dword ptr [esp + PT_TEMPORARY + 16], eax
        fild dword ptr [esp + PT_TEMPORARY + 16]
        fild dword ptr [edi + 0xc]
        fxch st(1)
        fsubrp st(2), st(0)
        mov eax, dword ptr [edi + 0x1c]
        mov dword ptr [esp + PT_TEMPORARY + 16], esi
        fild dword ptr [esp + PT_TEMPORARY + 16]
        fild dword ptr [edi + 4]
        fxch st(1)
        fsubr qword ptr [esp + PT_WHEEL_X + 16]
        fxch st(2)
        fmulp st(3), st(0)
        sub eax, esi
        mov dword ptr [esp + PT_TEMPORARY + 16], eax
        mov eax, dword ptr [edi + 0x20]
        fild dword ptr [esp + PT_TEMPORARY + 16]
        sub eax, ecx
        mov dword ptr [esp + PT_TEMPORARY + 16], eax
        fsubrp st(2), st(0)
        fild dword ptr [esp + PT_TEMPORARY + 16]
        fxch st(1)
        fmulp st(2), st(0)
        test edx, edx
        fmul qword ptr [esp + PT_TILT_WORK + 16]
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        je physics_424e41
        fst qword ptr [esp + PT_TEMPORARY + 16]
        fdiv qword ptr [esp + PT_TILT_WORK + 16]
    physics_424e41:
        fstp qword ptr [esp + PT_TEMPORARY + 16]
        mov dword ptr [esp + PT_TILT_WORK + 16], ecx
        mov ecx, dword ptr [g_pGameRacerStates]
        fild dword ptr [esp + PT_TILT_WORK + 16]
        add ecx, ebx
        fadd qword ptr [esp + PT_TEMPORARY + 16]
        fst qword ptr [ebp]
        fadd qword ptr [ecx + 0x120]
        fabs
        fcomp qword ptr [g_physicsTrackHeightTolerance]
        fnstsw ax
        test ah, 0x41
        jne physics_424e9a
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 6
        jne physics_424e9a
        mov eax, dword ptr [ecx + 0x364]
        cmp eax, 0xc1
        jle physics_424e9a
        cmp eax, 0xc9
        jge physics_424e9a
        fld qword ptr [ecx + 0x120]
        fchs
        fstp qword ptr [ebp]
    physics_424e9a:
        fld qword ptr [ebp]
        lea eax, [esp + PT_WHEEL_HEIGHTS + 24]
        cmp ebp, eax
        jbe physics_424eb5
        fadd qword ptr [esp + PT_SIDE_B + 16]
        fstp qword ptr [esp + PT_SIDE_B + 16]
        jmp physics_424ec3
    physics_424eb5:
        fadd qword ptr [esp + PT_SIDE_A + 16]
        fstp qword ptr [esp + PT_SIDE_A + 16]
    physics_424ec3:
        lea eax, [esp + PT_WHEEL_HEIGHTS + 16]
        cmp ebp, eax
        je physics_424ee3
        lea eax, [esp + PT_WHEEL_HEIGHTS + 40]
        cmp ebp, eax
        je physics_424ee3
        fld qword ptr [ebp]
        fadd qword ptr [esp + PT_DIAGONAL_B + 16]
        fstp qword ptr [esp + PT_DIAGONAL_B + 16]
        jmp physics_424eee
    physics_424ee3:
        fld qword ptr [ebp]
        fadd qword ptr [esp + PT_DIAGONAL_A + 16]
        fstp qword ptr [esp + PT_DIAGONAL_A + 16]
    physics_424eee:
        mov edi, dword ptr [esp + PT_PACKET_CURSOR + 16]
        mov esi, dword ptr [esp + PT_RAY_RESULT + 16]
        mov ecx, 0x10
        rep movsd
        fld qword ptr [g_physicsSupportMargin]
        fsub qword ptr [ebp]
        mov eax, dword ptr [esp + PT_PACKET_CURSOR + 16]
        mov esi, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [esp + PT_RACER_WORD_OFFSET + 16]
        mov dword ptr [esp + PT_TEMPORARY_WORD + 16], 0
        mov ecx, dword ptr [eax]
        mov dword ptr [esi + edx + 0x150], ecx
        mov esi, dword ptr [g_pGameRacerStates]
        fcomp qword ptr [esi + ebx + 8]
        fnstsw ax
        test ah, 0x41
        je physics_424f47
        mov dword ptr [esp + PT_TEMPORARY_WORD + 16], 1
    physics_424f47:
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [esp + PT_RACER_WORD_OFFSET + 16]
        cmp ecx, 0x50
        nop
        mov dword ptr [eax + edx + 0x5d8], ecx
        jl physics_425094
        je physics_425073
        cmp ecx, 0x51
        jne physics_424f7b
        mov eax, dword ptr [esp + PT_TEMPORARY_WORD + 16]
        test eax, eax
        je physics_425073
    physics_424f7b:
        cmp ecx, 0x5a
        je physics_425073
        cmp ecx, 0x5b
        je physics_425073
        cmp ecx, 0x5c
        jne physics_424f9e
        mov eax, dword ptr [esp + PT_TEMPORARY_WORD + 16]
        test eax, eax
        je physics_425073
    physics_424f9e:
        cmp ecx, 0x5d
        jne physics_424faf
        mov eax, dword ptr [esp + PT_TEMPORARY_WORD + 16]
        test eax, eax
        je physics_425073
    physics_424faf:
        cmp ecx, 0x6e
        jne physics_424fc8
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + ebx + 0x274]
        test edx, edx
        je physics_425073
    physics_424fc8:
        cmp ecx, 0x6f
        jne physics_424fe9
        mov eax, dword ptr [esp + PT_TEMPORARY_WORD + 16]
        test eax, eax
        jne physics_424fe9
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + ebx + 0x274]
        test edx, edx
        je physics_425073
    physics_424fe9:
        cmp ecx, 0x78
        jne physics_424ffe
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + ebx + 0x274]
        test edx, edx
        je physics_425073
    physics_424ffe:
        cmp ecx, 0x79
        jne physics_425013
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + ebx + 0x274]
        test edx, edx
        je physics_425073
    physics_425013:
        cmp ecx, 0x82
        jne physics_42502b
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + ebx + 0x274]
        test edx, edx
        je physics_425073
    physics_42502b:
        cmp ecx, 0x83
        jne physics_425043
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + ebx + 0x274]
        test edx, edx
        je physics_425073
    physics_425043:
        cmp ecx, 0x8c
        jne physics_42505b
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + ebx + 0x274]
        test edx, edx
        je physics_425073
    physics_42505b:
        cmp ecx, 0x8d
        jne physics_4250d1
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + ebx + 0x274]
        test edx, edx
        jne physics_4250d1
    physics_425073:
        mov eax, dword ptr [g_pGameRacerStates]
        cmp ecx, 0x51
        mov dword ptr [eax + ebx + 0x57c], 1
        je physics_4250e0
        cmp ecx, 0x5c
        je physics_4250e0
        cmp ecx, 0x6f
        je physics_4250e0
        jmp physics_4250d1
    physics_425094:
        cmp ecx, 0xa
        jl physics_4250b0
        cmp ecx, 0x14
        jge physics_4250b0
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x274], 1
        jmp physics_4250d1
    physics_4250b0:
        test ecx, ecx
        jl physics_4250d1
        cmp ecx, 0xa
        jge physics_4250d1
        mov eax, dword ptr [esp + PT_TEMPORARY_WORD + 16]
        test eax, eax
        jne physics_4250d1
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x274], 0
    physics_4250d1:
        fld qword ptr [esp + PT_GROUND + 16]
        fsub qword ptr [ebp]
        inc dword ptr [esp + PT_SUPPORTED_WHEELS + 16]
        fstp qword ptr [esp + PT_GROUND + 16]
    physics_4250e0:
        mov eax, dword ptr [esp + PT_RACER_WORD_OFFSET + 16]
        mov ecx, dword ptr [esp + PT_PACKET_CURSOR + 16]
        add eax, 4
        add ecx, 0x40
        add ebp, 8
        mov edx, dword ptr [esp + PT_WHEEL_RACER_OFFSET + 16]
        add edx, 8
        mov dword ptr [esp + PT_RACER_WORD_OFFSET + 16], eax
        lea eax, [esp + PT_SIDE_A + 16]
        mov dword ptr [esp + PT_PACKET_CURSOR + 16], ecx
        mov dword ptr [esp + PT_WHEEL_RACER_OFFSET + 16], edx
        cmp ebp, eax
        jb physics_4246ba
        xor esi, esi
        mov eax, dword ptr [esp + PT_PACKETS + 136]
        cmp dword ptr [esp + PT_PACKETS + 72], eax
        jne physics_42513c
        mov esi, 1
    physics_42513c:
        xor ecx, ecx
        mov edx, dword ptr [g_pGameRacerStates]
        add edx, ebx
        mov ebp, dword ptr [edx + 0x270]
        cmp ebp, 1
        je physics_42517f
        mov eax, dword ptr [edx + 0x278]
        cmp eax, ecx
        jne physics_42517f
        mov eax, dword ptr [esp + PT_RAY_RESULT + 16]
        cmp dword ptr [eax], -1
        je physics_42517f
        test esi, esi
        je physics_42517f
        mov eax, dword ptr [esp + PT_PACKETS + 16]
        cmp eax, 0x64
        jge physics_42517f
        mov eax, dword ptr [edx + 0x350]
        cmp eax, 1
        jne physics_425199
    physics_42517f:
        mov eax, dword ptr [edx + 0x364]
        mov dword ptr [esp + PT_PACKETS + 72], eax
        mov ebp, dword ptr [edx + 0x36c]
        mov dword ptr [esp + PT_PACKETS + 76], ebp
    physics_425199:
        mov eax, dword ptr [esp + PT_PACKETS + 72]
        cmp eax, 0x2710
        je physics_4251eb
        mov eax, dword ptr [edx + 0x364]
        mov ebp, dword ptr [esp + PT_PACKETS + 72]
        cmp eax, ebp
        je physics_4251c3
        mov ecx, 1
        mov dword ptr [edx + 0x368], eax
    physics_4251c3:
        mov eax, dword ptr [esp + PT_PACKETS + 72]
        mov edx, dword ptr [g_pGameRacerStates]
        mov dword ptr [edx + ebx + 0x364], eax
        mov edx, dword ptr [g_pGameRacerStates]
        mov ebp, dword ptr [esp + PT_PACKETS + 76]
        mov dword ptr [edx + ebx + 0x36c], ebp
    physics_4251eb:
        mov eax, dword ptr [g_pGameRacerStates]
        cmp ecx, 1
        jne physics_425202
        mov dword ptr [eax + ebx + 0x608], 0
        jmp physics_425218
    physics_425202:
        mov ecx, dword ptr [eax + ebx + 0x608]
        lea eax, [eax + ebx + 0x608]
        cmp ecx, 0x1d
        jge physics_425218
        inc ecx
        mov dword ptr [eax], ecx
    physics_425218:
        mov edx, dword ptr [g_pGameRacerStates]
        add edx, ebx
        mov eax, dword ptr [edx + 0x378]
        lea ecx, [edx + 0x378]
        test eax, eax
        jne physics_42525d
        mov eax, dword ptr [edx + 0x364]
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
        jl physics_4252cb
        add eax, eax
        cmp eax, esi
        jle physics_4252cb
        mov dword ptr [ecx], 1
        jmp physics_4252cb
    physics_42525d:
        cmp eax, 1
        jne physics_425297
        mov eax, dword ptr [edx + 0x364]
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
        jg physics_4252cb
        lea eax, [eax + eax*2]
        cmp eax, esi
        jle physics_4252cb
        mov dword ptr [ecx], 2
        jmp physics_4252cb
    physics_425297:
        cmp eax, 2
        jne physics_4252cb
        mov eax, dword ptr [edx + 0x364]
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
        jg physics_4252cb
        shl eax, 2
        cmp eax, esi
        jle physics_4252cb
        mov dword ptr [ecx], 3
    physics_4252cb:
        mov eax, dword ptr [esp + PT_PACKETS + 16]
        test eax, eax
        jge physics_4252ff
        mov eax, dword ptr [esp + PT_PACKETS + 80]
        test eax, eax
        jge physics_4252ff
        mov eax, dword ptr [esp + PT_PACKETS + 144]
        test eax, eax
        jge physics_4252ff
        mov eax, dword ptr [esp + PT_PACKETS + 208]
        test eax, eax
        jge physics_4252ff
        mov dword ptr [esp + PT_IMPACT + 16], 1
    physics_4252ff:
        mov eax, dword ptr [esp + PT_PACKETS + 16]
        cmp eax, 0x28
        jle physics_425361
        mov eax, dword ptr [esp + PT_PACKETS + 80]
        cmp eax, 0x28
        jle physics_425361
        mov eax, dword ptr [esp + PT_PACKETS + 144]
        cmp eax, 0x28
        jle physics_425361
        mov eax, dword ptr [esp + PT_PACKETS + 208]
        cmp eax, 0x28
        jle physics_425361
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ebx
        mov ecx, dword ptr [eax + 0x270]
        test ecx, ecx
        jne physics_425361
        inc dword ptr [eax + 0x5c8]
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + ebx + 0x5c8]
        cmp edx, 5
        jle physics_425371
        mov dword ptr [esp + PT_IMPACT + 16], 1
        jmp physics_425371
    physics_425361:
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x5c8], 0
    physics_425371:
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x5fc], 0
        mov ecx, dword ptr [esp + PT_PACKETS + 16]
        cmp ecx, 0x13
        jg physics_4253b5
        mov eax, dword ptr [esp + PT_PACKETS + 80]
        cmp eax, 0x13
        jg physics_4253b5
        mov eax, dword ptr [esp + PT_PACKETS + 144]
        cmp eax, 0x13
        jg physics_4253b5
        mov eax, dword ptr [esp + PT_PACKETS + 208]
        cmp eax, 0x13
        jle physics_4256cc
    physics_4253b5:
        mov dword ptr [esp + PT_GROUND + 16], 0
        mov dword ptr [esp + PT_GROUND + 20], 0
        mov dword ptr [esp + PT_SIDE_A + 16], 0
        mov dword ptr [esp + PT_SIDE_A + 20], 0
        mov dword ptr [esp + PT_SIDE_B + 16], 0
        mov dword ptr [esp + PT_SIDE_B + 20], 0
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [esp + PT_TEMPORARY_OFFSET + 16], ebx
        mov dword ptr [esp + PT_DIAGONAL_A + 16], 0
        mov dword ptr [eax + ebx + 0x5fc], 1
        lea eax, [esp + PT_PACKETS + 16]
        lea ebp, [esp + PT_WHEEL_HEIGHTS + 16]
        mov dword ptr [esp + PT_SOURCE_OR_CURSOR + 16], eax
        mov dword ptr [esp + PT_WHEEL_OFFSET + 16], ebx
        mov dword ptr [esp + PT_DIAGONAL_A + 20], 0
        mov dword ptr [esp + PT_DIAGONAL_B + 16], 0
        mov dword ptr [esp + PT_DIAGONAL_B + 20], 0
        mov dword ptr [esp + PT_SUPPORTED_WHEELS + 16], 4
    physics_425443:
        mov edx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [esp + PT_WHEEL_OFFSET + 16]
        add edx, ebx
        add eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [edx + 0xf8]
        fcos
        fld qword ptr [edx + 0xf8]
        fsin
        fld qword ptr [eax + 0x2fc]
        fmul st(0), st(2)
        fld qword ptr [eax + 0x31c]
        fmul st(0), st(2)
        fxch st(2)
        fmul qword ptr [eax + 0x2fc]
        fxch st(2)
        fsubp st(1), st(0)
        fld qword ptr [edx + 8]
        fxch st(1)
        fmul qword ptr [edx + 0x5cc]
        fld qword ptr [eax + 0x31c]
        fmul st(0), st(4)
        fxch st(1)
        fmul qword ptr [g_physicsHalf]
        fadd qword ptr [edx]
        fstp qword ptr [esp + PT_WHEEL_X + 16]
        faddp st(2), st(0)
        fxch st(1)
        fmul qword ptr [edx + 0x5cc]
        fmul qword ptr [g_physicsHalf]
        fadd qword ptr [edx + 0x10]
        fst qword ptr [esp + PT_WHEEL_Z + 16]
        call _ftol
        fadd qword ptr [g_physicsRayHeight]
        push eax
        call _ftol
        fld qword ptr [esp + PT_WHEEL_X + 20]
        push eax
        call _ftol
        fstp st(0)
        push eax
        call Menu_RaycastSpatialGrid
        mov edx, dword ptr [eax + 0x10]
        mov ecx, dword ptr [eax + 0x14]
        mov edi, dword ptr [eax + 8]
        add esp, 0xc
        mov esi, eax
        mov eax, dword ptr [eax + 0x18]
        mov dword ptr [esp + PT_TILT_WORK + 16], edi
        mov dword ptr [esp + PT_TEMPORARY + 16], eax
        fild dword ptr [esp + PT_TILT_WORK + 16]
        fild dword ptr [esp + PT_TEMPORARY + 16]
        fsubr qword ptr [esp + PT_WHEEL_Z + 16]
        fxch st(1)
        fstp qword ptr [esp + PT_TILT_WORK + 16]
        mov edi, dword ptr [esi + 0x24]
        sub edi, eax
        mov eax, dword ptr [esi + 0x1c]
        sub eax, edx
        mov dword ptr [esp + PT_TEMPORARY + 16], edi
        fild dword ptr [esp + PT_TEMPORARY + 16]
        mov dword ptr [esp + PT_TEMPORARY + 16], edx
        fsubrp st(1), st(0)
        fild dword ptr [esi + 0xc]
        fild dword ptr [esp + PT_TEMPORARY + 16]
        fxch st(1)
        fmulp st(2), st(0)
        fsubr qword ptr [esp + PT_WHEEL_X + 16]
        mov dword ptr [esp + PT_TEMPORARY + 16], eax
        mov eax, dword ptr [esi + 0x20]
        sub eax, ecx
        fild dword ptr [esp + PT_TEMPORARY + 16]
        mov dword ptr [esp + PT_TEMPORARY + 16], eax
        fsubrp st(1), st(0)
        fild dword ptr [esi + 4]
        fild dword ptr [esp + PT_TEMPORARY + 16]
        fxch st(1)
        fmulp st(2), st(0)
        fmul qword ptr [esp + PT_TILT_WORK + 16]
        fxch st(1)
        faddp st(2), st(0)
        faddp st(1), st(0)
        fstp qword ptr [esp + PT_TEMPORARY + 16]
        mov edx, dword ptr [esi + 8]
        test edx, edx
        je physics_42557c
        fld qword ptr [esp + PT_TEMPORARY + 16]
        fdiv qword ptr [esp + PT_TILT_WORK + 16]
        fstp qword ptr [esp + PT_TEMPORARY + 16]
    physics_42557c:
        mov dword ptr [esp + PT_TILT_WORK + 16], ecx
        mov ecx, dword ptr [g_pGameRacerStates]
        fild dword ptr [esp + PT_TILT_WORK + 16]
        add ecx, ebx
        fadd qword ptr [esp + PT_TEMPORARY + 16]
        fst qword ptr [ebp]
        fadd qword ptr [ecx + 0x120]
        fabs
        fcomp qword ptr [g_physicsTrackHeightTolerance]
        fnstsw ax
        test ah, 0x41
        jne physics_4255d1
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 6
        jne physics_4255d1
        mov eax, dword ptr [ecx + 0x364]
        cmp eax, 0xc1
        jle physics_4255d1
        cmp eax, 0xc9
        jge physics_4255d1
        fld qword ptr [ecx + 0x120]
        fchs
        fstp qword ptr [ebp]
    physics_4255d1:
        fld qword ptr [ebp]
        lea eax, [esp + PT_WHEEL_HEIGHTS + 24]
        cmp ebp, eax
        jbe physics_4255ec
        fadd qword ptr [esp + PT_SIDE_B + 16]
        fstp qword ptr [esp + PT_SIDE_B + 16]
        jmp physics_4255fa
    physics_4255ec:
        fadd qword ptr [esp + PT_SIDE_A + 16]
        fstp qword ptr [esp + PT_SIDE_A + 16]
    physics_4255fa:
        lea eax, [esp + PT_WHEEL_HEIGHTS + 16]
        cmp ebp, eax
        je physics_42561a
        lea eax, [esp + PT_WHEEL_HEIGHTS + 40]
        cmp ebp, eax
        je physics_42561a
        fld qword ptr [ebp]
        fadd qword ptr [esp + PT_DIAGONAL_B + 16]
        fstp qword ptr [esp + PT_DIAGONAL_B + 16]
        jmp physics_425625
    physics_42561a:
        fld qword ptr [ebp]
        fadd qword ptr [esp + PT_DIAGONAL_A + 16]
        fstp qword ptr [esp + PT_DIAGONAL_A + 16]
    physics_425625:
        mov edi, dword ptr [esp + PT_SOURCE_OR_CURSOR + 16]
        mov ecx, 0x10
        rep movsd
        mov eax, dword ptr [esp + PT_SOURCE_OR_CURSOR + 16]
        mov edx, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax]
        mov eax, dword ptr [esp + PT_TEMPORARY_OFFSET + 16]
        cmp ecx, 0xa
        nop
        mov dword ptr [edx + eax + 0x150], ecx
        jl physics_425667
        cmp ecx, 0x14
        jge physics_425667
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x274], 1
        jmp physics_425688
    physics_425667:
        test ecx, ecx
        jl physics_425688
        cmp ecx, 0xa
        jge physics_425688
        mov eax, dword ptr [esp + PT_TEMPORARY_WORD + 16]
        test eax, eax
        jne physics_425688
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x274], 0
    physics_425688:
        fld qword ptr [esp + PT_GROUND + 16]
        fsub qword ptr [ebp]
        mov eax, dword ptr [esp + PT_TEMPORARY_OFFSET + 16]
        mov ecx, dword ptr [esp + PT_SOURCE_OR_CURSOR + 16]
        add eax, 4
        add ecx, 0x40
        add ebp, 8
        mov edx, dword ptr [esp + PT_WHEEL_OFFSET + 16]
        fstp qword ptr [esp + PT_GROUND + 16]
        add edx, 8
        mov dword ptr [esp + PT_TEMPORARY_OFFSET + 16], eax
        lea eax, [esp + PT_SIDE_A + 16]
        mov dword ptr [esp + PT_SOURCE_OR_CURSOR + 16], ecx
        mov dword ptr [esp + PT_WHEEL_OFFSET + 16], edx
        cmp ebp, eax
        jb physics_425443
    physics_4256cc:
        mov eax, dword ptr [esp + PT_PACKETS + 16]
        test eax, eax
        jge physics_425700
        mov eax, dword ptr [esp + PT_PACKETS + 80]
        test eax, eax
        jge physics_425700
        mov eax, dword ptr [esp + PT_PACKETS + 144]
        test eax, eax
        jge physics_425700
        mov eax, dword ptr [esp + PT_PACKETS + 208]
        test eax, eax
        jge physics_425700
        mov dword ptr [esp + PT_IMPACT + 16], 1
    physics_425700:
        mov eax, dword ptr [g_pGameRacerStates]
        lea ebp, [esp + PT_PACKETS + 16]
        lea edx, [eax + ebx + 0x170]
    physics_425713:
        mov eax, dword ptr [ebp]
        test eax, eax
        jge physics_425725
        mov edi, ebp
        mov esi, edx
        mov ecx, 0x10
        rep movsd
    physics_425725:
        add edx, 0x40
        add ebp, 0x40
        lea eax, [esp + PT_RECORD_MESSAGE + 16]
        cmp ebp, eax
        jb physics_425713
        xor esi, esi
        mov eax, dword ptr [esp + PT_WHEEL_HEIGHTS + 20]
        mov ecx, dword ptr [esp + PT_WHEEL_HEIGHTS + 16]
        mov edx, dword ptr [esp + PT_WHEEL_HEIGHTS + 28]
        mov dword ptr [esp + PT_TILT_WORK + 20], eax
        mov eax, dword ptr [esp + PT_WHEEL_HEIGHTS + 24]
        mov dword ptr [esp + PT_TILT_WORK + 16], ecx
        mov ecx, dword ptr [esp + PT_WHEEL_HEIGHTS + 36]
        mov dword ptr [esp + PT_FALLBACK_HEIGHTS + 20], edx
        mov edx, dword ptr [esp + PT_WHEEL_HEIGHTS + 32]
        mov dword ptr [esp + PT_FALLBACK_HEIGHTS + 16], eax
        mov eax, dword ptr [esp + PT_WHEEL_HEIGHTS + 44]
        mov dword ptr [esp + PT_FALLBACK_HEIGHTS + 28], ecx
        mov edi, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [esp + PT_WHEEL_HEIGHTS + 40]
        add edi, ebx
        mov dword ptr [esp + PT_FALLBACK_HEIGHTS + 24], edx
        mov dword ptr [esp + PT_FALLBACK_HEIGHTS + 36], eax
        mov dword ptr [esp + PT_FALLBACK_HEIGHTS + 32], ecx
        fld qword ptr [edi + 0x118]
        fmul qword ptr [g_physicsHalf]
        fld qword ptr [edi + 0x120]
        fadd qword ptr [esp + PT_WHEEL_HEIGHTS + 16]
        fxch st(1)
        fadd qword ptr [g_physicsSuspensionBias]
        fxch st(1)
        fchs
        fxch st(1)
        fstp qword ptr [esp + PT_TEMPORARY + 16]
        call _ftol
        cdq
        xor eax, edx
        sub eax, edx
        mov dword ptr [esp + PT_WHEEL_Z + 16], eax
        fild dword ptr [esp + PT_WHEEL_Z + 16]
        fcomp qword ptr [esp + PT_TEMPORARY + 16]
        fnstsw ax
        /* Missing contacts reuse previous racer packets in original forward-copy order. */
        test ah, 0x41
        je physics_4257e0
        mov eax, dword ptr [esp + PT_PACKETS + 16]
        cmp eax, 0x50
        jl physics_4257f2
    physics_4257e0:
        fld qword ptr [edi + 0x20]
        fsub qword ptr [edi + 0x120]
        mov esi, 1
        fstp qword ptr [esp + PT_TILT_WORK + 16]
    physics_4257f2:
        fld qword ptr [edi + 0x120]
        fadd qword ptr [esp + PT_WHEEL_HEIGHTS + 24]
        fchs
        call _ftol
        cdq
        xor eax, edx
        sub eax, edx
        mov dword ptr [esp + PT_WHEEL_Z + 16], eax
        fild dword ptr [esp + PT_WHEEL_Z + 16]
        fcomp qword ptr [esp + PT_TEMPORARY + 16]
        fnstsw ax
        test ah, 0x41
        je physics_42582d
        mov eax, dword ptr [esp + PT_PACKETS + 80]
        cmp eax, 0x50
        jl physics_42583b
    physics_42582d:
        fld qword ptr [edi + 0x20]
        fsub qword ptr [edi + 0x120]
        inc esi
        fstp qword ptr [esp + PT_FALLBACK_HEIGHTS + 16]
    physics_42583b:
        fld qword ptr [edi + 0x120]
        fadd qword ptr [esp + PT_WHEEL_HEIGHTS + 32]
        fchs
        call _ftol
        cdq
        xor eax, edx
        sub eax, edx
        mov dword ptr [esp + PT_WHEEL_Z + 16], eax
        fild dword ptr [esp + PT_WHEEL_Z + 16]
        fcomp qword ptr [esp + PT_TEMPORARY + 16]
        fnstsw ax
        test ah, 0x41
        je physics_425876
        mov eax, dword ptr [esp + PT_PACKETS + 144]
        cmp eax, 0x50
        jl physics_425884
    physics_425876:
        fld qword ptr [edi + 0x20]
        fsub qword ptr [edi + 0x120]
        inc esi
        fstp qword ptr [esp + PT_FALLBACK_HEIGHTS + 24]
    physics_425884:
        fld qword ptr [edi + 0x120]
        fadd qword ptr [esp + PT_WHEEL_HEIGHTS + 40]
        fchs
        call _ftol
        cdq
        xor eax, edx
        sub eax, edx
        mov dword ptr [esp + PT_WHEEL_Z + 16], eax
        fild dword ptr [esp + PT_WHEEL_Z + 16]
        fcomp qword ptr [esp + PT_TEMPORARY + 16]
        fnstsw ax
        test ah, 0x41
        je physics_4258c2
        mov eax, dword ptr [esp + PT_PACKETS + 208]
        cmp eax, 0x50
        jl physics_4258d0
    physics_4258c2:
        fld qword ptr [edi + 0x20]
        fsub qword ptr [edi + 0x120]
        inc esi
        fstp qword ptr [esp + PT_FALLBACK_HEIGHTS + 32]
    physics_4258d0:
        xor ecx, ecx
        test esi, esi
        jle physics_4259d5
        cmp esi, 4
        jge physics_4259d5
        mov eax, dword ptr [esp + PT_TILT_WORK + 20]
        mov edx, dword ptr [esp + PT_TILT_WORK + 16]
        mov ebp, dword ptr [esp + PT_FALLBACK_HEIGHTS + 20]
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 20], eax
        mov eax, dword ptr [esp + PT_FALLBACK_HEIGHTS + 16]
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 16], edx
        mov edx, dword ptr [esp + PT_FALLBACK_HEIGHTS + 28]
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 28], ebp
        mov ebp, dword ptr [esp + PT_FALLBACK_HEIGHTS + 24]
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 24], eax
        mov eax, dword ptr [esp + PT_FALLBACK_HEIGHTS + 36]
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 36], edx
        mov edx, dword ptr [esp + PT_FALLBACK_HEIGHTS + 32]
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 32], ebp
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 44], eax
        mov dword ptr [esp + PT_GROUND + 16], ecx
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 40], edx
        mov dword ptr [esp + PT_GROUND + 20], ecx
        mov dword ptr [esp + PT_SIDE_B + 16], ecx
        mov dword ptr [esp + PT_SIDE_A + 16], ecx
        mov dword ptr [esp + PT_SIDE_B + 20], ecx
        mov dword ptr [esp + PT_SIDE_A + 20], ecx
        mov dword ptr [esp + PT_DIAGONAL_A + 16], ecx
        mov dword ptr [esp + PT_DIAGONAL_B + 16], ecx
        mov dword ptr [esp + PT_DIAGONAL_A + 20], ecx
        mov dword ptr [esp + PT_DIAGONAL_B + 20], ecx
        fld qword ptr [esp + PT_DIAGONAL_B + 16]
        fld qword ptr [esp + PT_GROUND + 16]
        fld qword ptr [esp + PT_SIDE_A + 16]
        fld qword ptr [esp + PT_SIDE_B + 16]
        lea ecx, [esp + PT_WHEEL_HEIGHTS + 16]
        fld qword ptr [esp + PT_DIAGONAL_A + 16]
    physics_42597e:
        fld qword ptr [ecx]
        fsubp st(4), st(0)
        fld qword ptr [ecx]
        lea eax, [esp + PT_WHEEL_HEIGHTS + 24]
        cmp ecx, eax
        jbe physics_425990
        faddp st(2), st(0)
        jmp physics_425992
    physics_425990:
        faddp st(3), st(0)
    physics_425992:
        lea eax, [esp + PT_WHEEL_HEIGHTS + 16]
        cmp ecx, eax
        je physics_4259ab
        lea eax, [esp + PT_WHEEL_HEIGHTS + 40]
        cmp ecx, eax
        je physics_4259ab
        fld qword ptr [ecx]
        faddp st(5), st(0)
        jmp physics_4259ad
    physics_4259ab:
        fadd qword ptr [ecx]
    physics_4259ad:
        add ecx, 8
        lea eax, [esp + PT_SIDE_A + 16]
        cmp ecx, eax
        jb physics_42597e
        fstp qword ptr [esp + PT_DIAGONAL_A + 16]
        fstp qword ptr [esp + PT_SIDE_B + 16]
        fstp qword ptr [esp + PT_SIDE_A + 16]
        fstp qword ptr [esp + PT_GROUND + 16]
        fstp qword ptr [esp + PT_DIAGONAL_B + 16]
    physics_4259d5:
        fld qword ptr [esp + PT_GROUND + 16]
        fmul qword ptr [g_physicsQuarter]
        fcom qword ptr [g_physicsMaximumGround]
        fstp qword ptr [esp + PT_TILT_WORK + 16]
        fnstsw ax
        test ah, 0x41
        je physics_425a01
        fld qword ptr [esp + PT_TILT_WORK + 16]
        fcomp qword ptr [g_physicsMinimumGround]
        fnstsw ax
        test ah, 1
        je physics_425a0b
    physics_425a01:
        mov dword ptr [g_CameraShakeActive], 0
    physics_425a0b:
        mov eax, dword ptr [edi + 0x150]
        test eax, eax
        jl physics_425b99
        cmp eax, 0x1e
        jge physics_425b99
        mov ecx, dword ptr [edi + 0x154]
        test ecx, ecx
        jl physics_425b99
        cmp ecx, 0x1e
        jge physics_425b99
        mov edx, dword ptr [edi + 0x158]
        test edx, edx
        jl physics_425b99
        cmp edx, 0x1e
        jge physics_425b99
        mov esi, dword ptr [edi + 0x15c]
        test esi, esi
        jl physics_425b99
        cmp esi, 0x1e
        jge physics_425b99
        /* Four material grip values use the native addition order; human style3 overlaps the ghost-score high word. */
        fld qword ptr [g_physicsGroundGrip + esi*8]
        fadd qword ptr [g_physicsGroundGrip + edx*8]
        mov edx, dword ptr [esp + 556]
        fadd qword ptr [g_physicsGroundGrip + eax*8]
        lea eax, [edx + edx*8]
        fadd qword ptr [g_physicsGroundGrip + ecx*8]
        lea ecx, [edx + eax*2]
        fmul qword ptr [g_physicsQuarter]
        lea esi, [ecx*4]
        fstp qword ptr [edi + 0x148]
        mov edi, dword ptr [g_pGamePlayers]
        add edi, esi
        mov ebp, dword ptr [edi + 4]
        cmp ebp, 1
        je physics_425b1b
        lea ecx, [edx*8]
        mov eax, dword ptr [g_pGameRacerStates]
        sub ecx, edx
        mov ebp, dword ptr [g_pVehicleCameraStates]
        fld qword ptr [eax + ebx + 0x148]
        lea ecx, [edx + ecx*4]
        mov edx, dword ptr [edi]
        shl ecx, 4
        fmul qword ptr [g_physicsModelGrip + edx*8]
        fstp qword ptr [ebp + ecx + 0xc4]
        mov eax, dword ptr [g_pGamePlayers]
        mov ebp, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [eax + esi]
        mov eax, dword ptr [g_raceTrackStyle563CE8]
        fld qword ptr [g_physicsModelGrip + edx*8]
        fmul qword ptr [ebp + ebx + 0x148]
        mov edx, dword ptr [g_pVehicleCameraStates]
        fmul qword ptr [g_raceGhostStyleScores + eax*8]
        fstp qword ptr [edx + ecx + 0xcc]
        jmp physics_425b99
    physics_425b1b:
        mov ecx, dword ptr [esp + 556]
        mov eax, dword ptr [esp + 556]
        shl ecx, 3
        mov edx, dword ptr [g_pVehicleCameraStates]
        sub ecx, eax
        lea ecx, [eax + ecx*4]
        mov eax, dword ptr [g_pGameRacerStates]
        shl ecx, 4
        fld qword ptr [eax + ebx + 0x148]
        fmul qword ptr [g_physicsModelGrip + 88]
        fstp qword ptr [edx + ecx + 0xc4]
        mov ebp, dword ptr [g_pGamePlayers]
        mov eax, dword ptr [ebp + esi]
        mov esi, dword ptr [g_raceTrackStyle563CE8]
        mov edx, dword ptr [g_raceAiModelRankIndex + eax*4]
        lea ebp, [esi + esi*4]
        mov eax, dword ptr [g_pGameRacerStates]
        nop
        lea esi, [esi + ebp*2]
        mov ebp, dword ptr [g_pVehicleCameraStates]
        add edx, esi
        fld qword ptr [g_physicsAiGrip + edx*8]
        fmul qword ptr [eax + ebx + 0x148]
        fmul qword ptr [g_physicsModelGrip + 88]
        fstp qword ptr [ebp + ecx + 0xcc]
        /* Publish all four64-byte packets before solving pitch/roll and height transitions. */
    physics_425b99:
        mov eax, ebx
        lea esi, [esp + PT_PACKETS + 16]
        mov edx, 4
    physics_425ba7:
        mov ecx, 0x10
    physics_425bac:
        mov edi, dword ptr [esi]
        mov ebp, dword ptr [g_pGameRacerStates]
        add esi, 4
        add eax, 4
        dec ecx
        nop
        mov dword ptr [ebp + eax + 0x16c], edi
        jne physics_425bac
        dec edx
        jne physics_425ba7
        mov eax, dword ptr [esp + PT_SUPPORTED_WHEELS + 16]
        test eax, eax
        jle physics_425bda
        fild dword ptr [esp + PT_SUPPORTED_WHEELS + 16]
        fdivr qword ptr [esp + PT_GROUND + 16]
        jmp physics_425bef
    physics_425bda:
        mov eax, dword ptr [esp + PT_PACKETS + 36]
        mov dword ptr [esp + PT_PACKETS + 16], eax
        fild dword ptr [esp + PT_PACKETS + 16]
    physics_425bef:
        fstp qword ptr [esp + PT_GROUND + 16]
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, ebx
        mov ecx, dword ptr [esi + 0x270]
        test ecx, ecx
        jne physics_425de3
        fld qword ptr [esp + PT_SIDE_A + 16]
        fmul qword ptr [g_physicsHalf]
        fld qword ptr [esp + PT_SIDE_B + 16]
        fmul qword ptr [g_physicsHalf]
        fld qword ptr [esp + PT_DIAGONAL_B + 16]
        fmul qword ptr [g_physicsHalf]
        fld qword ptr [esp + PT_DIAGONAL_A + 16]
        fmul qword ptr [g_physicsHalf]
        fxch st(1)
        fstp qword ptr [esp + PT_DIAGONAL_B + 16]
        fstp qword ptr [esp + PT_DIAGONAL_A + 16]
        mov eax, dword ptr [esi + 0x5fc]
        inc eax
        mov dword ptr [esp + PT_PACKETS + 16], eax
        fild dword ptr [esp + PT_PACKETS + 16]
        fstp qword ptr [esp + PT_PACKETS + 16]
        fsubrp st(1), st(0)
        fld qword ptr [esi + 0x2fc]
        fsub qword ptr [esi + 0x314]
        fmul qword ptr [esi + 0x5cc]
        fabs
        fdiv qword ptr [esp + PT_PACKETS + 16]
        fdivp st(1), st(0)
        fcom qword ptr [g_physicsAsinMaximum]
        fstp qword ptr [esp + PT_WHEEL_HEIGHTS + 16]
        fnstsw ax
        test ah, 0x41
        jne physics_425c9d
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 16], 0x66666666
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 20], 0x3fee6666
    physics_425c9d:
        fld qword ptr [esp + PT_WHEEL_HEIGHTS + 16]
        fcomp qword ptr [g_physicsAsinMinimum]
        fnstsw ax
        test ah, 1
        je physics_425cbe
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 16], 0x66666666
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 20], 0xbfee6666
        /* Compiler-private ASIN input remains extended ST(0); post-call spill/step comparisons retain native flags. */
    physics_425cbe:
        fld qword ptr [esp + PT_WHEEL_HEIGHTS + 16]
        call _CIasin
        fst qword ptr [esp + PT_TILT_WORK + 16]
        fsub qword ptr [esi + 0x110]
        fcomp qword ptr [g_physicsAngleStep]
        fnstsw ax
        test ah, 0x41
        jne physics_425cee
        fld qword ptr [esi + 0x110]
        fadd qword ptr [g_physicsAngleStep]
        fstp qword ptr [esp + PT_TILT_WORK + 16]
    physics_425cee:
        fld qword ptr [esp + PT_TILT_WORK + 16]
        fsub qword ptr [esi + 0x110]
        fcomp qword ptr [g_physicsNegativeAngleStep]
        fnstsw ax
        test ah, 1
        je physics_425d15
        fld qword ptr [esi + 0x110]
        fsub qword ptr [g_physicsAngleStep]
        fstp qword ptr [esp + PT_TILT_WORK + 16]
    physics_425d15:
        fld qword ptr [esi + 0x31c]
        fsub qword ptr [esi + 0x324]
        fld qword ptr [esp + PT_DIAGONAL_A + 16]
        fsub qword ptr [esp + PT_DIAGONAL_B + 16]
        fxch st(1)
        fabs
        fdiv qword ptr [esp + PT_PACKETS + 16]
        fdivp st(1), st(0)
        fcom qword ptr [g_physicsAsinMaximum]
        fstp qword ptr [esp + PT_WHEEL_HEIGHTS + 16]
        fnstsw ax
        test ah, 0x41
        jne physics_425d57
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 16], 0x66666666
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 20], 0x3fee6666
    physics_425d57:
        fld qword ptr [esp + PT_WHEEL_HEIGHTS + 16]
        fcomp qword ptr [g_physicsAsinMinimum]
        fnstsw ax
        test ah, 1
        je physics_425d78
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 16], 0x66666666
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 20], 0xbfee6666
    physics_425d78:
        fld qword ptr [esp + PT_WHEEL_HEIGHTS + 16]
        fmul qword ptr [g_physicsAirTurnScale]
        call _CIasin
        fst qword ptr [esp + PT_PACKETS + 16]
        fsub qword ptr [esi + 0x108]
        fcomp qword ptr [g_physicsAngleStep]
        fnstsw ax
        test ah, 0x41
        jne physics_425db4
        fld qword ptr [esi + 0x108]
        fadd qword ptr [g_physicsAngleStep]
        fstp qword ptr [esp + PT_PACKETS + 16]
    physics_425db4:
        fld qword ptr [esp + PT_PACKETS + 16]
        fsub qword ptr [esi + 0x108]
        fcomp qword ptr [g_physicsNegativeAngleStep]
        fnstsw ax
        test ah, 1
        je physics_425e11
        fld qword ptr [esi + 0x108]
        fsub qword ptr [g_physicsAngleStep]
        fstp qword ptr [esp + PT_PACKETS + 16]
        jmp physics_425e11
    physics_425de3:
        mov eax, dword ptr [esi + 0x10c]
        mov dword ptr [esp + PT_PACKETS + 20], eax
        mov ecx, dword ptr [esi + 0x108]
        mov dword ptr [esp + PT_PACKETS + 16], ecx
        mov edx, dword ptr [esi + 0x114]
        mov dword ptr [esp + PT_TILT_WORK + 20], edx
        mov eax, dword ptr [esi + 0x110]
        mov dword ptr [esp + PT_TILT_WORK + 16], eax
    physics_425e11:
        mov eax, dword ptr [esi + 0x124]
        mov edx, dword ptr [esp + PT_GROUND + 16]
        mov dword ptr [esi + 0x12c], eax
        mov eax, dword ptr [esp + PT_GROUND + 20]
        mov ecx, dword ptr [esi + 0x120]
        mov dword ptr [esi + 0x128], ecx
        mov ecx, dword ptr [g_pGameRacerStates]
        mov dword ptr [ecx + ebx + 0x124], eax
        mov dword ptr [ecx + ebx + 0x120], edx
        mov ebp, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [ebp + ebx + 0x5fc]
        lea ecx, [ebp + ebx]
        cmp eax, 1
        jne physics_425e65
        mov edx, dword ptr [ecx + 0x600]
        test edx, edx
        je physics_425e74
    physics_425e65:
        test eax, eax
        jne physics_425e88
        mov eax, dword ptr [ecx + 0x600]
        cmp eax, 1
        jne physics_425e88
    physics_425e74:
        mov eax, dword ptr [esp + PT_GROUND + 20]
        mov edx, dword ptr [esp + PT_GROUND + 16]
        mov dword ptr [ecx + 0x12c], eax
        mov dword ptr [ecx + 0x128], edx
    physics_425e88:
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ebx
        mov ecx, dword ptr [eax + 0x5fc]
        mov dword ptr [eax + 0x600], ecx
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, ebx
        mov ebp, dword ptr [ecx + 0x270]
        test ebp, ebp
        jne physics_425ef2
        mov eax, dword ptr [ecx + 0x554]
        test eax, eax
        jne physics_425ef2
        mov eax, dword ptr [esp + PT_PACKETS + 20]
        mov dword ptr [ecx + 0x10c], eax
        mov edx, dword ptr [esp + PT_PACKETS + 16]
        mov dword ptr [ecx + 0x108], edx
        mov ecx, dword ptr [g_pGameRacerStates]
        mov eax, dword ptr [esp + PT_TILT_WORK + 20]
        mov dword ptr [ecx + ebx + 0x114], eax
        mov edx, dword ptr [esp + PT_TILT_WORK + 16]
        mov dword ptr [ecx + ebx + 0x110], edx
        jmp physics_425fc3
    physics_425ef2:
        mov edx, dword ptr [ecx + 0x554]
        lea eax, [ecx + 0x554]
        xor esi, esi
        test edx, edx
        jle physics_425f9e
        inc edx
        mov dword ptr [eax], edx
        /* Compiler-private FMOD consumes the original extended operand order; retain its native turn constant. */
        fld qword ptr [g_physicsTurn]
        mov edi, dword ptr [g_pGameRacerStates]
        add edi, ebx
        mov ecx, dword ptr [edi + 0x554]
        mov dword ptr [esp + PT_PACKETS + 16], ecx
        fild dword ptr [esp + PT_PACKETS + 16]
        fmul qword ptr [g_physicsSpinStep]
        fxch st(1)
        call _CIfmod
        fstp qword ptr [edi + 0x110]
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ebx
        mov ecx, dword ptr [eax + 0x554]
        cmp ecx, 0x50
        jle physics_425fc3
        fld qword ptr [eax + 0x108]
        fmul qword ptr [g_physicsDegrees]
        fmul qword ptr [g_physicsDegreesTenths]
        fstp qword ptr [eax + 0x584]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x58c], esi
        mov dword ptr [eax + ebx + 0x590], esi
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x110], esi
        mov dword ptr [eax + ebx + 0x114], esi
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x554], esi
        jmp physics_425fc3
    physics_425f9e:
        fld qword ptr [ecx + 0x110]
        fcomp qword ptr [g_physicsRollLimit]
        fnstsw ax
        test ah, 1
        je physics_425fc3
        fld qword ptr [ecx + 0x130]
        fadd qword ptr [ecx + 0x110]
        fstp qword ptr [ecx + 0x110]
        /* Impact/event particles publish the existing canonical100-byte scratch without clearing untouched fields. */
    physics_425fc3:
        mov eax, dword ptr [esp + PT_IMPACT + 16]
        test eax, eax
        jle physics_42611a
        mov esi, 1
        cmp eax, esi
        jne physics_42605f
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x354], esi
        mov dword ptr [g_raceParticleScratch], 3
        mov edi, dword ptr [g_pGameRacerStates]
        add edi, ebx
        fld qword ptr [edi + 0x48]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 4], eax
        fld qword ptr [edi + 8]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        fld qword ptr [edi + 0x50]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov edx, dword ptr [esp + 556]
        mov dword ptr [g_raceParticleScratch + 12], eax
        mov dword ptr [g_raceParticleScratch + 16], edx
        mov dword ptr [g_raceParticleScratch + 28], esi
        mov dword ptr [g_raceParticleScratch + 20], 0
        mov dword ptr [g_raceParticleScratch + 24], 0x50
        jmp physics_42610d
    physics_42605f:
        mov eax, dword ptr [esp + PT_IMPACT + 16]
        cmp eax, 2
        jne physics_426084
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x358], 1
        mov dword ptr [g_raceParticleScratch], 7
        jmp physics_4260ab
    physics_426084:
        mov eax, dword ptr [esp + PT_IMPACT + 16]
        cmp eax, 3
        jne physics_42611a
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x35c], 1
        mov dword ptr [g_raceParticleScratch], 0xa
    physics_4260ab:
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, ebx
        fld qword ptr [esi + 0x48]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 4], eax
        fld qword ptr [esi + 8]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        fld qword ptr [esi + 0x50]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov edx, dword ptr [esp + 556]
        mov dword ptr [g_raceParticleScratch + 12], eax
        mov dword ptr [g_raceParticleScratch + 20], 0
        mov dword ptr [g_raceParticleScratch + 24], 0x50
        mov dword ptr [g_raceParticleScratch + 16], edx
    physics_42610d:
        push OFFSET g_raceParticleScratch
        call sub_00434380
        add esp, 4
    physics_42611a:
        mov eax, dword ptr [esp + PT_TERRAIN_EVENT + 16]
        test eax, eax
        jle physics_4264d9
        cmp eax, 1
        jne physics_426311
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ebx
        mov ecx, dword ptr [eax + 0x270]
        test ecx, ecx
        jne physics_426311
        mov ecx, dword ptr [eax + 0x554]
        test ecx, ecx
        jne physics_426311
        mov dword ptr [eax + 0x554], 1
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx + 0x20]
        fsub qword ptr [g_physicsCrashLoss]
        lea eax, [eax + ebx + 0x20]
        fstp qword ptr [eax]
        mov edx, dword ptr [g_pGameRacerStates]
        fld qword ptr [edx + ebx + 0x20]
        fcomp qword ptr [g_physicsMinimumSpeed]
        lea ecx, [edx + ebx + 0x20]
        fnstsw ax
        test ah, 1
        je physics_426199
        mov dword ptr [ecx], 0
        mov dword ptr [ecx + 4], 0xc0240000
    physics_426199:
        mov esi, 1
        xor edi, edi
    physics_4261a0:
        mov dword ptr [g_raceParticleScratch], 5
        mov ebp, dword ptr [g_pGameRacerStates]
        add ebp, ebx
        fld qword ptr [ebp]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 4], eax
        fld qword ptr [ebp + 8]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        fld qword ptr [ebp + 0x10]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 12], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_physicsImpactRangeFour]
        fsub qword ptr [g_physicsTwo]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 16], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_physicsThree]
        fadd qword ptr [g_physicsThree]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 20], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_physicsImpactRangeFour]
        fsub qword ptr [g_physicsTwo]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 24], eax
        mov dword ptr [g_raceParticleScratch + 36], edi
        mov dword ptr [g_raceParticleScratch + 40], edi
        mov dword ptr [g_raceParticleScratch + 44], edi
        mov dword ptr [g_raceParticleScratch + 28], 0x400
        mov dword ptr [g_raceParticleScratch + 32], 0xfffffe34
        call Random_GetUnitFloat
        fmul qword ptr [g_physicsSuspensionBias]
        fsub qword ptr [g_physicsRayHeight]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 48], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_physicsSuspensionBias]
        fsub qword ptr [g_physicsRayHeight]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 52], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_physicsSuspensionBias]
        fsub qword ptr [g_physicsRayHeight]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 56], eax
        mov dword ptr [g_raceParticleScratch + 60], edi
        mov dword ptr [g_raceParticleScratch + 68], edi
        mov dword ptr [g_raceParticleScratch + 72], edi
        mov dword ptr [g_raceParticleScratch + 64], 1
        mov dword ptr [g_raceParticleScratch + 76], 0x1e
        push OFFSET g_raceParticleScratch
        call sub_00434380
        add esp, 4
        dec esi
        jne physics_4261a0
    physics_426311:
        mov eax, dword ptr [esp + PT_TERRAIN_EVENT + 16]
        cmp eax, 2
        jne physics_426445
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, ebx
        mov ecx, dword ptr [esi + 0x270]
        test ecx, ecx
        jne physics_426445
        fld qword ptr [esi + 8]
        fsub qword ptr [esi + 0x120]
        fabs
        fcomp qword ptr [g_physicsRayHeight]
        fnstsw ax
        test ah, 1
        je physics_426445
        call Random_GetUnitFloat
        fmul qword ptr [g_physicsNegativeThree]
        mov ecx, dword ptr [esp + 556]
        mov eax, dword ptr [esp + 556]
        shl ecx, 3
        fadd qword ptr [esi + 0x20]
        sub ecx, eax
        fsub qword ptr [g_physicsParticleBias]
        lea ecx, [eax + ecx*4]
        fstp qword ptr [esi + 0x20]
        mov eax, dword ptr [g_pVehicleCameraStates]
        shl ecx, 4
        lea esi, [ecx + eax + 0x30]
        call Random_GetUnitFloat
        fmul qword ptr [g_physicsParticleReverse]
        fadd qword ptr [esi]
        fsub qword ptr [g_physicsParticleSecondBias]
        fstp qword ptr [esi]
        mov ecx, dword ptr [g_pGameRacerStates]
        mov dword ptr [ecx + ebx + 0x270], 1
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx + 0x20]
        fcomp qword ptr [g_physicsMinimumSpeed]
        lea ecx, [eax + ebx + 0x20]
        fnstsw ax
        test ah, 1
        je physics_4263d6
        mov dword ptr [ecx], 0
        mov dword ptr [ecx + 4], 0xc0240000
        /* Transformation audio uses the shared countdown; expiry/proximity/mesh restoration preserve native loops. */
    physics_4263d6:
        mov eax, dword ptr [g_physicsTransformSoundCooldown]
        test eax, eax
        jne physics_426445
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, ebx
        fld qword ptr [esi + 0x10]
        call _ftol
        mov dword ptr [esp + PT_PACKETS + 16], eax
        sub esp, 4
        fld qword ptr [esi]
        fild dword ptr [esp + PT_PACKETS + 20]
        fstp dword ptr [esp]
        call _ftol
        mov dword ptr [esp + PT_PACKETS + 20], eax
        sub esp, 4
        fild dword ptr [esp + PT_PACKETS + 24]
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
    physics_426445:
        mov eax, dword ptr [esp + PT_TERRAIN_EVENT + 16]
        cmp eax, 3
        jne physics_42645e
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + ebx + 0x558]
        test ecx, ecx
        je physics_42647a
    physics_42645e:
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ebx
        mov ecx, dword ptr [eax + 0x55c]
        test ecx, ecx
        jne physics_4264d9
        mov ecx, dword ptr [eax + 0x560]
        cmp ecx, 1
        jne physics_4264d9
    physics_42647a:
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [esp + 556]
        mov dword ptr [eax + ebx + 0x55c], 1
        lea ecx, [edx + edx*8]
        mov eax, dword ptr [g_pGamePlayers]
        lea ebp, [edx + ecx*2]
        mov eax, dword ptr [eax + ebp*4 + 4]
        cmp eax, 2
        jne physics_4264a9
        test edx, edx
        jne physics_4264b9
    physics_4264a9:
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x560], 1
    physics_4264b9:
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [esp + 556]
        push edx
        mov dword ptr [eax + ebx + 0x558], 1
        call sub_004269A0
        add esp, 4
    physics_4264d9:
        mov eax, dword ptr [g_physicsTransformSoundCooldown]
        test eax, eax
        jle physics_4264e8
        dec eax
        mov dword ptr [g_physicsTransformSoundCooldown], eax
    physics_4264e8:
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + ebx + 0x558]
        lea eax, [eax + ebx + 0x558]
        test ecx, ecx
        jle physics_42694e
        inc ecx
        mov dword ptr [eax], ecx
        mov ebp, dword ptr [g_pGameRacerStates]
        add ebp, ebx
        mov esi, dword ptr [ebp + 0x558]
        lea edx, [ebp + 0x558]
        cmp esi, 0xc8
        jge physics_42653f
        mov eax, dword ptr [ebp + 0x55c]
        cmp eax, 1
        jne physics_4267b0
        mov eax, dword ptr [ebp + 0x560]
        test eax, eax
        jne physics_4267b0
    physics_42653f:
        xor ecx, ecx
        xor edi, edi
        cmp dword ptr [g_NumRacers], ecx
        jle physics_42659b
        mov esi, dword ptr [g_pGameRacerStates]
    physics_426551:
        fld qword ptr [ebp]
        fsub qword ptr [esi]
        fabs
        fcomp qword ptr [g_physicsContactRange]
        fnstsw ax
        test ah, 1
        je physics_426585
        fld qword ptr [ebp + 0x10]
        fsub qword ptr [esi + 0x10]
        fabs
        fcomp qword ptr [g_physicsContactRange]
        fnstsw ax
        test ah, 1
        je physics_426585
        mov eax, dword ptr [esp + 556]
        cmp edi, eax
        jne physics_426596
    physics_426585:
        add esi, 0x484c
        inc edi
        cmp dword ptr [g_NumRacers], edi
        jg physics_426551
        jmp physics_42659b
    physics_426596:
        mov ecx, 1
    physics_42659b:
        test ecx, ecx
        jne physics_4267aa
        mov edx, dword ptr [esp + 556]
        mov dword ptr [ebp + 0x55c], 0
        lea eax, [edx + edx*8]
        lea ecx, [edx + eax*2]
        mov eax, dword ptr [g_pGamePlayers]
        mov eax, dword ptr [eax + ecx*4 + 4]
        lea esi, [ecx*4]
        cmp eax, 2
        jne physics_4265d3
        test edx, edx
        jne physics_4265e3
    physics_4265d3:
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x560], 0
    physics_4265e3:
        mov eax, dword ptr [esp + 556]
        push 0
        add ax, 0x64
        push -1
        push 0
        mov ecx, dword ptr [g_pGamePlayers]
        mov edx, dword ptr [ecx + esi]
        mov ebp, dword ptr [g_pRaceCarDescriptors5DB02C]
        push eax
        push 1
        mov eax, dword ptr [g_ghostCarModels5DB000 + edx*4]
        push eax
        mov eax, dword ptr [esp + 580]
        shl eax, 5
        add eax, ebp
        push eax
        call Lisa_SetDynamicObjectMesh
        add esp, 0x1c
        test eax, eax
        je physics_42663e
        push OFFSET g_raceRoadResetMeshError
        call Log_Printf
        add esp, 4
        /* The real fatal exit is followed by its original unreachable stack cleanup; do not trim it. */
        push 1
        call exit
        add esp, 4
        /* Restore each wheel mesh through native strides and unbounded original vertex counts. */
    physics_42663e:
        xor ecx, ecx
        mov eax, dword ptr [esp + 556]
        shl eax, 6
        mov edx, dword ptr [esp + 556]
        add eax, edx
        mov dword ptr [esp + PT_RACER_OFFSET + 16], ebx
        shl eax, 7
        add eax, OFFSET g_raceWheelGeometryScratch + 8
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 16], eax
        mov eax, dword ptr [g_pGamePlayers]
        add eax, esi
        mov dword ptr [esp + PT_TEMPORARY + 16], eax
    physics_426671:
        mov eax, dword ptr [esp + PT_TEMPORARY + 16]
        mov edx, dword ptr [eax]
        lea eax, [ecx + edx*4]
        mov edx, dword ptr [g_ghostWheelModels552E60 + eax*4]
        lea esi, [eax + eax*2]
        mov dword ptr [esp + PT_TILT_WORK + 16], 0
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        cmp dword ptr [eax + esi*4], 0
        jle physics_426700
        add edx, 8
        mov esi, dword ptr [esp + PT_WHEEL_HEIGHTS + 16]
    physics_42669e:
        mov eax, dword ptr [esp + PT_TEMPORARY + 16]
        add edx, 0xc
        add esi, 0xc
        mov ebp, dword ptr [eax]
        lea edi, [ecx + ebp*4]
        mov ebp, dword ptr [edx - 0xc]
        mov eax, dword ptr [g_ghostWheelOffsetX5533B0 + edi*4]
        add eax, ebp
        mov dword ptr [esi - 0xc], eax
        mov eax, dword ptr [esp + PT_TEMPORARY + 16]
        mov edi, dword ptr [edx - 8]
        mov dword ptr [esi - 8], edi
        mov ebp, dword ptr [eax]
        lea edi, [ecx + ebp*4]
        mov ebp, dword ptr [edx - 4]
        mov eax, dword ptr [g_ghostWheelOffsetZ553300 + edi*4]
        add eax, ebp
        mov ebp, dword ptr [esp + PT_TEMPORARY + 16]
        mov dword ptr [esi - 4], eax
        mov eax, dword ptr [esp + PT_TILT_WORK + 16]
        inc eax
        mov dword ptr [esp + PT_TILT_WORK + 16], eax
        mov edi, dword ptr [ebp]
        mov ebp, dword ptr [g_pRaceWheelModelGeometry563DA4]
        lea eax, [ecx + edi*4]
        lea edi, [eax + eax*2]
        mov eax, dword ptr [esp + PT_TILT_WORK + 16]
        cmp dword ptr [ebp + edi*4], eax
        jg physics_42669e
    physics_426700:
        mov ebx, dword ptr [esp + PT_WHEEL_HEIGHTS + 16]
        inc ecx
        add ebx, 0x820
        cmp ecx, 4
        mov dword ptr [esp + PT_WHEEL_HEIGHTS + 16], ebx
        jl physics_426671
        mov ebx, dword ptr [esp + PT_RACER_OFFSET + 16]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx + 0x558], 0
        mov eax, dword ptr [g_pGameRacerStates]
        add eax, ebx
        mov ecx, dword ptr [eax + 0x270]
        test ecx, ecx
        jne physics_42674c
        fld qword ptr [eax + 0x20]
        fsub qword ptr [g_physicsLandingLoss]
        fstp qword ptr [eax + 0x20]
    physics_42674c:
        mov esi, dword ptr [g_pGameRacerStates]
        add esi, ebx
        fld qword ptr [esi + 0x10]
        call _ftol
        mov dword ptr [esp + PT_PACKETS + 16], eax
        sub esp, 4
        fld qword ptr [esi]
        fild dword ptr [esp + PT_PACKETS + 20]
        fstp dword ptr [esp]
        call _ftol
        mov dword ptr [esp + PT_PACKETS + 20], eax
        sub esp, 4
        fild dword ptr [esp + PT_PACKETS + 24]
        push 0
        push 0x55f0
        push 0x10000
        push 0
        push 7
        push 2
        fstp dword ptr [esp + 0x18]
        push 0
        call Race_PlaySpatialSound
        add esp, 0x24
        jmp physics_4267b0
    physics_4267aa:
        mov dword ptr [edx], 0xc8
    physics_4267b0:
        call Random_GetUnitFloat
        fmul qword ptr [g_physicsLandingLoss]
        call _ftol
        test eax, eax
        jne physics_42694e
        mov dword ptr [g_raceParticleScratch], 1
        call Random_GetUnitFloat
        fmul qword ptr [g_physicsRayHeight]
        mov eax, dword ptr [g_pGameRacerStates]
        fadd qword ptr [eax + ebx]
        fsub qword ptr [g_physicsWheelScale]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov esi, dword ptr [g_pGameRacerStates]
        mov dword ptr [g_raceParticleScratch + 4], eax
        add esi, ebx
        fld qword ptr [esi + 8]
        fadd qword ptr [g_physicsDegreesTenths]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_physicsRayHeight]
        fadd qword ptr [esi + 0x10]
        fsub qword ptr [g_physicsWheelScale]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 12], eax
        call Random_GetUnitFloat
        fsub qword ptr [g_physicsHalf]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 16], eax
        call Random_GetUnitFloat
        fadd qword ptr [g_physicsOne]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 20], eax
        call Random_GetUnitFloat
        fsub qword ptr [g_physicsHalf]
        xor esi, esi
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 24], eax
        mov dword ptr [g_raceParticleScratch + 32], esi
        mov dword ptr [g_raceParticleScratch + 28], 0x400
        mov dword ptr [g_raceParticleScratch + 36], 5
        mov dword ptr [g_raceParticleScratch + 40], 0xc00
        mov dword ptr [g_raceParticleScratch + 44], 0x66
        call Random_GetUnitFloat
        fmul qword ptr [g_physicsParticleVerticalScale]
        fadd qword ptr [g_physicsParticleVerticalScale]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 48], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_physicsThree]
        fadd qword ptr [g_physicsThree]
        fmul qword ptr [g_physicsFixedScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 52], eax
        mov dword ptr [g_raceParticleScratch + 60], esi
        mov dword ptr [g_raceParticleScratch + 64], esi
        mov dword ptr [g_raceParticleScratch + 68], esi
        mov dword ptr [g_raceParticleScratch + 56], OFFSET g_raceSmokeFrames
        mov dword ptr [g_raceParticleScratch + 72], esi
        push OFFSET g_raceParticleScratch
        mov dword ptr [g_raceParticleScratch + 76], esi
        mov dword ptr [g_raceParticleScratch + 80], esi
        mov dword ptr [g_raceParticleScratch + 84], esi
        mov dword ptr [g_raceParticleScratch + 88], 0x32
        call sub_00434380
        add esp, 4
    physics_42694e:
        mov eax, dword ptr [g_raceNetworkState]
        cmp eax, 2
        je physics_42698f
        mov eax, dword ptr [esp + PT_IMPACT + 16]
        test eax, eax
        jle physics_42697a
        mov ecx, dword ptr [g_pGameRacerStates]
        pop ebp
        neg eax
        pop edi
        mov dword ptr [ecx + ebx + 0x4844], eax
        pop esi
        pop ebx
        add esp, 0x218
        ret
    physics_42697a:
        mov eax, dword ptr [esp + PT_TERRAIN_EVENT + 16]
        test eax, eax
        jle physics_42698f
        mov ecx, dword ptr [g_pGameRacerStates]
        mov dword ptr [ecx + ebx + 0x4844], eax
    physics_42698f:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x218
        ret
    }
}
