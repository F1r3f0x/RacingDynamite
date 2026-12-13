/* Complete native track-following/control consumer; original filename unknown. */
#include "race_ai_control.h"
#include "menu.h"
#include "race.h"
#include "race_vehicle_control_sink.h"
#include "crt_float_to_integer.h"
#include "crt_random.h"
extern int32_t g_CurrentTrackIndex;
extern int32_t g_NumRacers;
extern int16_t g_SplineResultRail;
extern int16_t g_SplineResultSection;
extern int32_t g_TrackSplineCount;
extern volatile int32_t g_menuDebugY;
extern uint8_t * volatile g_pGamePlayers;
extern uint8_t * volatile g_pGameRacerStates;
extern uint8_t *g_pRacerStats;
extern void *g_pTrackRoadSequence;
extern void **g_pTrackSplinePointers;
extern void **g_pTrackSplinePointersB;
extern uint8_t * volatile g_pVehicleCameraStates;
extern volatile int16_t g_trackSplineOrder[7];
extern double g_physicsGroundGrip[30];
const double g_aiControlZero=0.0;
const double g_aiControlRandomScale=3.0517578125e-05;
const double g_aiControlDecisionBias=0.7;
const double g_aiControlDecisionBase=0.3;
const double g_aiControlDecisionPercent=0.01;
const double g_aiControlDecisionThreshold=0.125;
const double g_aiControlOne=1.0;
const double g_aiControlNegativePi=-3.141596;
const double g_aiControlTurn=6.283192;
const double g_aiControlPi=3.141596;
const double g_aiControlLookaheadScale=8.0;
const double g_aiControlGripScale=0.4;
const double g_aiControlCurvatureBase=0.6;
const double g_aiControlCurvatureScale=1.6;
const double g_aiControlGripBase=0.8;
const double g_aiControlSegmentLength=40.0;
const double g_aiControlSlopeScale=1.1;
const double g_aiControlHalf=0.5;
const double g_aiControlSpeedScale=6.0;
const double g_aiControlMinimumSpeed=60.0;
const double g_aiControlSpeedRange=120.0;
const double g_aiControlAccelerationScale=1.5;
const double g_aiControlQuarter=0.25;
const double g_aiControlHundred=100.0;
const double g_aiControlNoSpeedLimit=-1.0;
const double g_aiControlSpecialSpeedLimit=500.0;
const double g_aiControlKphScale=0.2777777777777778;
const double g_aiControlHeadingBlend=0.15;
const double g_aiControlHeadingDifferenceLimit=0.785399;
const double g_aiControlModelSteeringScale=75.0;
const double g_aiControlAlternateModelScale=1.2;
const double g_aiControlDifficultyOneScale=0.9;
const double g_aiControlDifficultyThreeScale=0.75;
const double g_aiControlNegativeHundred=-100.0;
const double g_aiControlHalfPi=1.570798;
const double g_aiControlOvertakeMinimumAngle=1.2707979999999999;
const double g_aiControlOvertakeMaximumAngle=1.870798;
const double g_aiControlOvertakeRange=800.0;
const double g_aiControlNegativeThree=-3.0;
const double g_aiControlOvertakeSteeringScale=-40.0;
const double g_aiControlOppositeLine=-1.9;
const double g_aiControlSameLine=1.9;
const double g_aiControlTurnFactorLimit=2.0;
const double g_aiControlTurnTarget=50.0;
const double g_aiControlPositiveTurnDivisor=2.5;
const double g_aiControlNegativeTurnTarget=-50.0;
const double g_aiControlNegativeTurnDivisor=-2.5;
const double g_aiControlReverseSteeringStep=-9.0;
const double g_aiControlReverseSteeringBase=32.4;
const double g_aiControlRecoveryAngleLimit=1.4;
const double g_aiControlRecoverySpeedLimit=6.944444444444445;
const double g_aiControlRecoveryStart=43.199999999999996;
const double g_aiControlRecoveryReset=151.2;
const double g_aiControlRecoveryReverse=97.19999999999999;
const double g_aiControlRecoveryStraight=53.99999999999999;
const double g_aiControlNegativeRecoverySteering=-70.0;
const double g_aiControlRecoverySteering=70.0;
const double g_aiControlRecoveryEnd=107.99999999999999;
const double g_aiControlActionCurvatureScale=0.13;
const double g_aiControlActionCurvatureBase=1.07;
const double g_aiControlActionSteeringScale=5.0;
const double g_aiControlActionSteeringBase=3.0;
#pragma data_seg(".RTEXT$1")
int16_t g_aiLookaheadOffsets[6]={1,2,3,4,6,8};
RaceAiDecisionPoint g_aiDecisionPoints[7][4]={
    {{50,50,0},{90,50,0},{2,50,0},{2,50,0}},
    {{10,60,0},{130,40,0},{2,50,0},{2,50,0}},
    {{5,50,0},{90,50,0},{2,50,0},{2,50,0}},
    {{50,40,0},{2,50,0},{2,50,0},{2,50,0}},
    {{5,100,0},{33,50,0},{110,50,0},{2,50,0}},
    {{10,60,0},{190,0,1},{2,50,0},{2,50,0}},
    {{15,35,0},{55,45,0},{2,50,0},{2,50,0}},
};
RaceAiSpeedLimit g_aiSpeedLimits[7][8]={
    {{-84,500},{-118,500},{-999,0},{-999,0},{-999,0},{-999,0},{-999,0},{-999,0}},
    {{104,500},{140,110},{142,90},{144,90},{146,90},{148,110},{-999,0},{-999,0}},
    {{78,500},{-999,0},{-999,0},{-999,0},{-999,0},{-999,0},{-999,0},{-999,0}},
    {{-180,500},{174,500},{90,110},{92,80},{94,80},{-999,0},{-999,0},{-999,0}},
    {{48,120},{50,90},{-52,90},{-54,130},{-78,500},{-186,500},{100,110},{106,110}},
    {{100,500},{-999,0},{-999,0},{-999,0},{-999,0},{-999,0},{-999,0},{-999,0}},
    {{154,100},{192,500},{114,100},{116,110},{-999,0},{-999,0},{-999,0},{-999,0}},
};
#pragma data_seg()

/* @original sub_004134E0 (IGN_WIN.EXE @ 0x004134E0, original source unknown)
 * @fidelity EXACT
 * Original-evidence132-byte frame/access/private-x87 exception; see windows_race_ai_control.md. */
__declspec(naked)
void sub_004134E0(int8_t racer_index)
{
    RaceAiControlFrame frame;
    enum {
        AI_TEMPORARY_A = offsetof(RaceAiControlFrame,temporary_a),
        AI_TEMPORARY_B = offsetof(RaceAiControlFrame,temporary_b),
        AI_RACER_INDEX = offsetof(RaceAiControlFrame,racer_index),
        AI_STATS_OFFSET = offsetof(RaceAiControlFrame,stats_offset),
        AI_NODE_OR_STEERING = offsetof(RaceAiControlFrame,node_or_steering),
        AI_LOOKAHEAD = offsetof(RaceAiControlFrame,lookahead),
        AI_TEMPORARY_C = offsetof(RaceAiControlFrame,temporary_c),
        AI_TEMPORARY_D = offsetof(RaceAiControlFrame,temporary_d),
        AI_SECTION = offsetof(RaceAiControlFrame,section),
        AI_TEMPORARY_E = offsetof(RaceAiControlFrame,temporary_e),
        AI_BRAKE = offsetof(RaceAiControlFrame,brake),
        AI_CURVATURE = offsetof(RaceAiControlFrame,curvature),
        AI_LONGITUDINAL = offsetof(RaceAiControlFrame,longitudinal),
        AI_NEAREST_RACER = offsetof(RaceAiControlFrame,nearest_racer),
        AI_TEMPORARY_F = offsetof(RaceAiControlFrame,temporary_f),
        AI_RACER_OFFSET = offsetof(RaceAiControlFrame,racer_offset),
        AI_TURN_SIDE = offsetof(RaceAiControlFrame,turn_side),
        AI_LOOKAHEAD_OFFSET = offsetof(RaceAiControlFrame,lookahead_offset),
        AI_SPECIAL_ACTION = offsetof(RaceAiControlFrame,special_action)
    };
    __asm {
        /* Reset the shared debug counter before reading only the signed low argument byte and allocating the native frame. */
        mov dword ptr [g_menuDebugY], 0
        movsx ecx, byte ptr [esp + 4]
        sub esp, 0x84
        mov eax, ecx
        shl eax, 8
        add eax, ecx
        push ebx
        mov dword ptr [esp + AI_RACER_INDEX + 4], ecx
        push esi
        push edi
        push ebp
        lea edx, [eax + eax*8]
        mov ebx, dword ptr [g_TrackSplineCount]
        lea eax, [ecx + edx*2]
        mov ecx, dword ptr [g_pGameRacerStates]
        shl eax, 2
        mov dword ptr [esp + AI_RACER_OFFSET + 16], eax
        mov esi, dword ptr [ecx + eax + 0x364]
        cmp ebx, esi
        jg ai_413571
        mov eax, dword ptr [g_CurrentTrackIndex]
        test eax, eax
        jne ai_41355a
        mov eax, dword ptr [esp + AI_RACER_INDEX + 16]
        mov ecx, dword ptr [esp + AI_RACER_INDEX + 16]
        shl eax, 5
        mov edx, dword ptr [g_pRacerStats]
        sub eax, ecx
        mov eax, dword ptr [edx + eax*4 + 0x68]
        cmp eax, 0x50
        jle ai_41355a
        mov esi, 0x5e
        cmp eax, 0x5e
        jl ai_413571
    ai_41355a:
        mov eax, dword ptr [esp + AI_RACER_INDEX + 16]
        mov ecx, dword ptr [esp + AI_RACER_INDEX + 16]
        shl eax, 5
        mov edx, dword ptr [g_pRacerStats]
        sub eax, ecx
        mov esi, dword ptr [edx + eax*4 + 0x68]
        /* Select signed section/rail, retaining the original no-progress fallback and live road/spline reads. */
    ai_413571:
        mov edi, 0
        mov dword ptr [esp + AI_SECTION + 16], esi
        test esi, esi
        jge ai_413585
        neg esi
        mov edi, 1
    ai_413585:
        mov eax, dword ptr [g_pTrackSplinePointers]
        mov ecx, dword ptr [eax + esi*4]
        mov edx, dword ptr [ecx + 4]
        test edx, edx
        je ai_413648
        mov eax, dword ptr [g_pTrackSplinePointersB]
        mov ecx, dword ptr [eax + esi*4]
        mov eax, dword ptr [ecx + 4]
        cmp byte ptr [eax], 0
        jne ai_413648
        mov al, byte ptr [eax + 0x4a]
        cmp al, 1
        jne ai_4135f5
        mov eax, dword ptr [esp + AI_RACER_INDEX + 16]
        mov ecx, dword ptr [esp + AI_RACER_INDEX + 16]
        shl eax, 5
        mov edx, dword ptr [g_pRacerStats]
        sub eax, ecx
        lea ecx, [edx + eax*4]
        cmp word ptr [ecx + 0x66], 0
        jne ai_413644
        lea eax, [esi + esi*2]
        mov edx, dword ptr [g_pTrackRoadSequence]
        mov ebx, dword ptr [edx + eax*8]
        mov ebp, dword ptr [edx + eax*8 + 0xc]
        lea eax, [edx + eax*8]
        cmp ebp, ebx
        jne ai_413644
        fldz
        fcomp qword ptr [ecx + 0x58]
        fnstsw ax
        test ah, 0x41
        jne ai_41363f
        jmp ai_413639
    ai_4135f5:
        cmp al, 2
        jne ai_413648
        mov eax, dword ptr [esp + AI_RACER_INDEX + 16]
        mov ecx, dword ptr [esp + AI_RACER_INDEX + 16]
        shl eax, 5
        mov edx, dword ptr [g_pRacerStats]
        sub eax, ecx
        lea ecx, [edx + eax*4]
        cmp word ptr [ecx + 0x66], 0
        jne ai_413644
        lea eax, [esi + esi*2]
        mov edx, dword ptr [g_pTrackRoadSequence]
        mov ebx, dword ptr [edx + eax*8]
        mov ebp, dword ptr [edx + eax*8 + 0xc]
        lea eax, [edx + eax*8]
        cmp ebp, ebx
        jne ai_413644
        fldz
        fcomp qword ptr [ecx + 0x58]
        fnstsw ax
        test ah, 1
        je ai_41363f
    ai_413639:
        mov di, 1
        jmp ai_413648
    ai_41363f:
        xor di, di
        jmp ai_413648
    ai_413644:
        mov di, word ptr [ecx + 0x64]
        /* Search four decision triples using reordered track for search but native current-track index for mode lookup. */
    ai_413648:
        xor ebx, ebx
        mov eax, dword ptr [g_CurrentTrackIndex]
        movsx ecx, word ptr [g_trackSplineOrder + eax*2]
        lea edx, [ecx + ecx*2]
        lea eax, [g_aiDecisionPoints + edx*8]
    ai_413661:
        movsx ecx, word ptr [eax]
        cmp ecx, esi
        je ai_413676
        add eax, 6
        inc ebx
        cmp ebx, 4
        jl ai_413661
        jmp ai_41374e
    ai_413676:
        mov eax, dword ptr [esp + AI_RACER_INDEX + 16]
        mov ecx, dword ptr [esp + AI_RACER_INDEX + 16]
        shl eax, 5
        sub eax, ecx
        lea ebp, [eax*4]
        mov eax, dword ptr [g_CurrentTrackIndex]
        lea ecx, [ebx + eax*4]
        lea edx, [ecx + ecx*2]
        mov ecx, dword ptr [g_pRacerStats]
        mov ax, word ptr [g_aiDecisionPoints + edx*2 + 4]
        mov word ptr [ebp + ecx + 0x66], ax
        /* Use the actual CRT RNG and original extended percentage/probability schedule. */
        call Crt_Random
        mov ecx, dword ptr [g_pRacerStats]
        mov dword ptr [esp + AI_LOOKAHEAD + 16], eax
        fild dword ptr [esp + AI_LOOKAHEAD + 16]
        fmul qword ptr [g_aiControlRandomScale]
        fstp qword ptr [ebp + ecx + 0x6c]
        mov edx, dword ptr [g_CurrentTrackIndex]
        movsx eax, word ptr [g_trackSplineOrder + edx*2]
        lea ecx, [ebx + eax*4]
        lea edx, [ecx + ecx*2]
        mov ax, word ptr [g_aiDecisionPoints + edx*2 + 2]
        test ax, ax
        jne ai_4136f4
        mov eax, dword ptr [g_pRacerStats]
        mov word ptr [ebp + eax + 0x64], 0
        jmp ai_41374e
    ai_4136f4:
        cmp ax, 0x64
        jne ai_413708
        mov eax, dword ptr [g_pRacerStats]
        mov word ptr [ebp + eax + 0x64], 1
        jmp ai_41374e
    ai_413708:
        movsx eax, ax
        mov ecx, dword ptr [g_pRacerStats]
        mov dword ptr [esp + AI_LOOKAHEAD + 16], eax
        fild dword ptr [esp + AI_LOOKAHEAD + 16]
        add ebp, ecx
        fld qword ptr [ebp + 0x20]
        fmul qword ptr [g_aiControlDecisionBias]
        fadd qword ptr [g_aiControlDecisionBase]
        fmulp st(1), st(0)
        fmul qword ptr [ebp + 0x6c]
        mov word ptr [ebp + 0x64], 1
        fmul qword ptr [g_aiControlDecisionPercent]
        fcomp qword ptr [g_aiControlDecisionThreshold]
        fnstsw ax
        test ah, 0x41
        je ai_41374e
        mov word ptr [ebp + 0x64], 0
        /* Resolve six unchecked native lookahead offsets through the production spline lookup; pass native partial-register words. */
    ai_41374e:
        lea ebx, [esp + AI_LOOKAHEAD + 16]
        mov ebp, OFFSET g_aiLookaheadOffsets
    ai_413757:
        movsx eax, word ptr [ebp]
        lea ecx, [eax + esi]
        mov eax, dword ptr [g_TrackSplineCount]
        cmp ecx, eax
        jl ai_413769
        sub ecx, eax
    ai_413769:
        mov eax, dword ptr [g_TrackSplineCount]
        sub eax, 3
        cmp eax, ecx
        jg ai_41377c
        mov ecx, dword ptr [g_TrackSplineCount]
        dec ecx
    ai_41377c:
        mov eax, dword ptr [g_pTrackSplinePointers]
        mov edx, dword ptr [eax + esi*4]
        mov eax, dword ptr [edx + 4]
        test eax, eax
        jne ai_4137a8
        mov eax, dword ptr [esp + AI_RACER_INDEX + 16]
        mov edx, dword ptr [esp + AI_RACER_INDEX + 16]
        shl eax, 5
        push 1
        sub eax, edx
        mov edx, dword ptr [g_pRacerStats]
        mov ax, word ptr [edx + eax*4 + 0x64]
        push eax
        jmp ai_4137ab
    ai_4137a8:
        push 1
        push edi
    ai_4137ab:
        push ecx
        add ebx, 4
        add ebp, 2
        call Menu_FindTrackSplineNode
        add esp, 0xc
        mov eax, dword ptr [g_pTrackSplinePointers]
        movsx ecx, word ptr [g_SplineResultSection]
        cmp ebp, OFFSET g_aiLookaheadOffsets + 12
        mov edx, dword ptr [eax + ecx*4]
        movsx ecx, word ptr [g_SplineResultRail]
        mov eax, dword ptr [edx + ecx*4]
        mov dword ptr [ebx - 4], eax
        jb ai_413757
        /* Read packed road endpoints and switching-node fields at the original unaligned offsets. */
        movsx edx, di
        shl edx, 2
        mov eax, dword ptr [g_pTrackSplinePointersB]
        mov dword ptr [esp + AI_LONGITUDINAL + 16], edx
        mov ebx, dword ptr [eax + esi*4]
        mov eax, dword ptr [edx + ebx]
        mov dword ptr [esp + AI_NODE_OR_STEERING + 16], eax
        nop
        mov ecx, dword ptr [eax + 0xa]
        mov edi, dword ptr [eax + 2]
        mov eax, dword ptr [eax + 0xe]
        mov edx, dword ptr [esp + AI_NODE_OR_STEERING + 16]
        mov ebp, dword ptr [edx + 0x16]
        mov edx, dword ptr [esp + AI_LOOKAHEAD + 16]
        mov dword ptr [esp + AI_TEMPORARY_A + 16], ebp
        mov ebp, dword ptr [edx + 2]
        mov dword ptr [esp + AI_TEMPORARY_D + 16], ebp
        mov ebp, dword ptr [edx + 0xa]
        mov dword ptr [esp + AI_TEMPORARY_C + 16], ebp
        mov ebp, dword ptr [edx + 0xe]
        mov dword ptr [esp + AI_TEMPORARY_F + 16], ebp
        mov ebp, dword ptr [edx + 0x16]
        mov edx, dword ptr [esp + AI_NODE_OR_STEERING + 16]
        mov dword ptr [esp + AI_TEMPORARY_E + 16], ebp
        mov dl, byte ptr [edx + 0x4a]
        mov byte ptr [esp + AI_TEMPORARY_B + 16], dl
        cmp dl, 1
        jne ai_41384d
        mov eax, dword ptr [ebx + 4]
        mov edx, dword ptr [ebx]
        mov edi, dword ptr [eax + 2]
        mov ecx, dword ptr [eax + 0xa]
        jmp ai_413861
    ai_41384d:
        mov dl, byte ptr [esp + AI_TEMPORARY_B + 16]
        cmp dl, 2
        jne ai_41386b
        mov eax, dword ptr [ebx]
        mov edx, dword ptr [ebx + 4]
        mov edi, dword ptr [eax + 2]
        mov ecx, dword ptr [eax + 0xa]
    ai_413861:
        mov eax, dword ptr [edx + 0xe]
        mov ebp, dword ptr [edx + 0x16]
        mov dword ptr [esp + AI_TEMPORARY_A + 16], ebp
    ai_41386b:
        lea ebx, [esi + 1]
        mov edx, dword ptr [g_TrackSplineCount]
        cmp ebx, edx
        jl ai_41387a
        sub ebx, edx
    ai_41387a:
        mov edx, dword ptr [esp + AI_LOOKAHEAD + 16]
        mov dl, byte ptr [edx + 0x4a]
        mov byte ptr [esp + AI_TEMPORARY_B + 16], dl
        cmp dl, 1
        jne ai_4138a8
        mov edx, dword ptr [g_pTrackSplinePointersB]
        mov edx, dword ptr [edx + ebx*4]
        mov ebx, dword ptr [edx + 4]
        mov edx, dword ptr [edx]
        mov ebp, dword ptr [ebx + 2]
        mov ebx, dword ptr [ebx + 0xa]
        mov dword ptr [esp + AI_TEMPORARY_D + 16], ebp
        mov dword ptr [esp + AI_TEMPORARY_C + 16], ebx
        jmp ai_4138cd
    ai_4138a8:
        mov dl, byte ptr [esp + AI_TEMPORARY_B + 16]
        cmp dl, 2
        jne ai_4138db
        mov edx, dword ptr [g_pTrackSplinePointersB]
        mov edx, dword ptr [edx + ebx*4]
        mov ebx, dword ptr [edx]
        mov edx, dword ptr [edx + 4]
        mov ebp, dword ptr [ebx + 2]
        mov ebx, dword ptr [ebx + 0xa]
        mov dword ptr [esp + AI_TEMPORARY_D + 16], ebp
        mov dword ptr [esp + AI_TEMPORARY_C + 16], ebx
    ai_4138cd:
        mov ebp, dword ptr [edx + 0xe]
        mov ebx, dword ptr [edx + 0x16]
        mov dword ptr [esp + AI_TEMPORARY_F + 16], ebp
        mov dword ptr [esp + AI_TEMPORARY_E + 16], ebx
        /* Keep the extended distance-ratio FSQRT schedule and reused pointer/scalar frame aliases. */
    ai_4138db:
        fild dword ptr [esp + AI_TEMPORARY_C + 16]
        fild dword ptr [esp + AI_TEMPORARY_D + 16]
        mov edx, dword ptr [esp + AI_RACER_OFFSET + 16]
        mov ebp, dword ptr [esp + AI_TEMPORARY_C + 16]
        add edx, dword ptr [g_pGameRacerStates]
        mov dword ptr [esp + AI_TEMPORARY_B + 16], ecx
        fild dword ptr [esp + AI_TEMPORARY_B + 16]
        fild dword ptr [esp + AI_TEMPORARY_E + 16]
        fxch st(1)
        fsub qword ptr [edx + 0x10]
        fxch st(3)
        fsub qword ptr [edx + 0x10]
        fxch st(2)
        fsub qword ptr [edx]
        fxch st(1)
        fsub qword ptr [edx + 0x10]
        mov ebp, dword ptr [esp + AI_TEMPORARY_F + 16]
        mov dword ptr [esp + AI_TEMPORARY_B + 16], edi
        fild dword ptr [esp + AI_TEMPORARY_B + 16]
        fild dword ptr [esp + AI_TEMPORARY_F + 16]
        fxch st(1)
        fsub qword ptr [edx]
        fxch st(1)
        fsub qword ptr [edx]
        mov dword ptr [esp + AI_TEMPORARY_B + 16], eax
        fild dword ptr [esp + AI_TEMPORARY_A + 16]
        fxch st(1)
        fstp qword ptr [esp + AI_TEMPORARY_D + 16]
        fsub qword ptr [edx + 0x10]
        fxch st(4)
        fmul st(0), st(0)
        fild dword ptr [esp + AI_TEMPORARY_B + 16]
        fxch st(5)
        fstp qword ptr [esp + AI_TEMPORARY_E + 16]
        fxch st(4)
        fsub qword ptr [edx]
        fld st(3)
        fmul st(0), st(4)
        fxch st(1)
        fstp qword ptr [esp + AI_TEMPORARY_F + 16]
        faddp st(4), st(0)
        fmul st(0), st(0)
        fxch st(3)
        fsqrt
        fxch st(4)
        fmul st(0), st(0)
        fxch st(4)
        fstp qword ptr [esp + AI_TEMPORARY_B + 16]
        fmul st(0), st(0)
        fxch st(2)
        faddp st(3), st(0)
        fld qword ptr [esp + AI_TEMPORARY_D + 16]
        fmul qword ptr [esp + AI_TEMPORARY_D + 16]
        fxch st(3)
        fsqrt
        fadd qword ptr [esp + AI_TEMPORARY_B + 16]
        fxch st(3)
        faddp st(2), st(0)
        fld qword ptr [esp + AI_TEMPORARY_E + 16]
        fmul qword ptr [esp + AI_TEMPORARY_E + 16]
        fxch st(3)
        fstp qword ptr [esp + AI_TEMPORARY_C + 16]
        fld qword ptr [esp + AI_TEMPORARY_F + 16]
        fmul qword ptr [esp + AI_TEMPORARY_F + 16]
        fxch st(2)
        fsqrt
        fstp qword ptr [esp + AI_TEMPORARY_B + 16]
        fxch st(1)
        faddp st(2), st(0)
        fxch st(1)
        fsqrt
        fadd qword ptr [esp + AI_TEMPORARY_B + 16]
        fdivr qword ptr [esp + AI_TEMPORARY_C + 16]
        fcom qword ptr [g_aiControlOne]
        fstp qword ptr [esp + AI_TEMPORARY_B + 16]
        fnstsw ax
        fstp st(0)
        test ah, 1
        je ai_4139d1
        fld1
        fdiv qword ptr [esp + AI_TEMPORARY_B + 16]
        fchs
        fstp qword ptr [esp + AI_TEMPORARY_B + 16]
    ai_4139d1:
        mov eax, dword ptr [esp + AI_RACER_INDEX + 16]
        mov ecx, dword ptr [esp + AI_RACER_INDEX + 16]
        shl eax, 5
        mov edx, dword ptr [g_pRacerStats]
        sub eax, ecx
        mov ebx, dword ptr [esp + AI_TEMPORARY_B + 20]
        shl eax, 2
        mov ebp, dword ptr [esp + AI_TEMPORARY_B + 16]
        mov ecx, dword ptr [esp + AI_LOOKAHEAD + 16]
        mov dword ptr [esp + AI_STATS_OFFSET + 16], eax
        mov dword ptr [eax + edx + 0x5c], ebx
        mov dword ptr [eax + edx + 0x58], ebp
        mov edx, dword ptr [esp + AI_NODE_OR_STEERING + 16]
        fld dword ptr [ecx + 0x2e]
        fsub dword ptr [edx + 0x2e]
        fcom qword ptr [g_aiControlNegativePi]
        fstp qword ptr [esp + AI_TEMPORARY_F + 16]
        fnstsw ax
        test ah, 1
        je ai_413a28
        fld qword ptr [esp + AI_TEMPORARY_F + 16]
        fadd qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_TEMPORARY_F + 16]
    ai_413a28:
        fld qword ptr [esp + AI_TEMPORARY_F + 16]
        fcomp qword ptr [g_aiControlPi]
        fnstsw ax
        test ah, 0x41
        jne ai_413a47
        fld qword ptr [esp + AI_TEMPORARY_F + 16]
        fsub qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_TEMPORARY_F + 16]
    ai_413a47:
        mov edi, dword ptr [g_pGameRacerStates]
        mov ecx, 4
        add edi, dword ptr [esp + AI_RACER_OFFSET + 16]
        lea eax, [edi + 0x150]
    ai_413a5f:
        add eax, 4
        dec ecx
        jne ai_413a5f
        /* Choose the furthest admissible lookahead through original FPATAN edge-side tests and unordered comparisons. */
        mov ebp, 5
        lea eax, [esp + AI_LOOKAHEAD + 36]
        mov dword ptr [esp + AI_TURN_SIDE + 16], 0
        mov dword ptr [esp + AI_CURVATURE + 16], eax
    ai_413a7d:
        mov eax, dword ptr [esp + AI_CURVATURE + 16]
        mov ecx, dword ptr [eax]
        mov ebx, dword ptr [ecx + 2]
        mov eax, dword ptr [ecx + 0xe]
        sub eax, ebx
        cdq
        sub eax, edx
        sar eax, 1
        add eax, ebx
        mov ebx, dword ptr [ecx + 0xa]
        mov dword ptr [esp + AI_TEMPORARY_B + 16], eax
        mov eax, dword ptr [ecx + 0x16]
        fild dword ptr [esp + AI_TEMPORARY_B + 16]
        sub eax, ebx
        cdq
        fstp qword ptr [esp + AI_TEMPORARY_E + 16]
        sub eax, edx
        fld qword ptr [esp + AI_TEMPORARY_E + 16]
        fsub qword ptr [edi]
        sar eax, 1
        add eax, ebx
        xor ecx, ecx
        lea edx, [esp + AI_LOOKAHEAD + 16]
        mov dword ptr [esp + AI_TEMPORARY_B + 16], eax
        fild dword ptr [esp + AI_TEMPORARY_B + 16]
        cmp dword ptr [esp + AI_CURVATURE + 16], edx
        fst qword ptr [esp + AI_TEMPORARY_D + 16]
        fsub qword ptr [edi + 0x10]
        fxch st(1)
        fpatan
        fstp qword ptr [esp + AI_TEMPORARY_B + 16]
        jb ai_413bfa
    ai_413ada:
        mov eax, dword ptr [edx]
        fild dword ptr [eax + 0x1e]
        fild dword ptr [eax + 0x1a]
        fild dword ptr [eax + 0x26]
        fxch st(1)
        fsubr qword ptr [esp + AI_TEMPORARY_E + 16]
        fxch st(2)
        fsubr qword ptr [esp + AI_TEMPORARY_D + 16]
        fxch st(1)
        fsubr qword ptr [esp + AI_TEMPORARY_D + 16]
        fxch st(2)
        fpatan
        mov eax, dword ptr [eax + 0x22]
        mov dword ptr [esp + AI_TEMPORARY_C + 16], eax
        fsub qword ptr [esp + AI_TEMPORARY_B + 16]
        fild dword ptr [esp + AI_TEMPORARY_C + 16]
        fsubr qword ptr [esp + AI_TEMPORARY_E + 16]
        fxch st(1)
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
        fpatan
        fsub qword ptr [esp + AI_TEMPORARY_B + 16]
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fxch st(1)
        fstp qword ptr [esp + AI_TEMPORARY_C + 16]
        fcomp qword ptr [g_aiControlNegativePi]
        fnstsw ax
        test ah, 1
        je ai_413b3f
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fadd qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_413b3f:
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fcomp qword ptr [g_aiControlPi]
        fnstsw ax
        test ah, 0x41
        jne ai_413b5e
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fsub qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_413b5e:
        fld qword ptr [esp + AI_TEMPORARY_C + 16]
        fcomp qword ptr [g_aiControlNegativePi]
        fnstsw ax
        test ah, 1
        je ai_413b7d
        fld qword ptr [esp + AI_TEMPORARY_C + 16]
        fadd qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_TEMPORARY_C + 16]
    ai_413b7d:
        fld qword ptr [esp + AI_TEMPORARY_C + 16]
        fcomp qword ptr [g_aiControlPi]
        fnstsw ax
        test ah, 0x41
        jne ai_413b9c
        fld qword ptr [esp + AI_TEMPORARY_C + 16]
        fsub qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_TEMPORARY_C + 16]
    ai_413b9c:
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fmul qword ptr [esp + AI_TEMPORARY_C + 16]
        fcomp qword ptr [g_aiControlZero]
        fnstsw ax
        test ah, 1
        je ai_413bbf
        add edx, 4
        inc ecx
        cmp ebp, ecx
        jge ai_413ada
        jmp ai_413bfa
    ai_413bbf:
        fldz
        fcomp qword ptr [esp + AI_TEMPORARY_A + 16]
        mov dword ptr [esp + AI_TURN_SIDE + 16], 0xffffffff
        fnstsw ax
        test ah, 0x41
        je ai_413be2
        mov dword ptr [esp + AI_TURN_SIDE + 16], 1
    ai_413be2:
        mov eax, dword ptr [esp + AI_CURVATURE + 16]
        dec ebp
        sub eax, 4
        lea ecx, [esp + AI_LOOKAHEAD + 16]
        mov dword ptr [esp + AI_CURVATURE + 16], eax
        cmp eax, ecx
        ja ai_413a7d
        /* Material grip, curvature and slope feed target speed and longitudinal request in native x87 order. */
    ai_413bfa:
        movsx eax, word ptr [g_aiLookaheadOffsets + ebp*2]
        mov ecx, dword ptr [g_TrackSplineCount]
        mov dword ptr [esp + AI_LOOKAHEAD_OFFSET + 16], eax
        add eax, esi
        mov dword ptr [esp + AI_TEMPORARY_A + 16], eax
        cmp eax, ecx
        jl ai_413c1f
        sub eax, ecx
        mov dword ptr [esp + AI_TEMPORARY_A + 16], eax
    ai_413c1f:
        fld qword ptr [g_aiControlLookaheadScale]
        mov edx, dword ptr [esp + AI_NODE_OR_STEERING + 16]
        movsx eax, byte ptr [edx + 1]
        fsub qword ptr [g_physicsGroundGrip + eax*8]
        fmul qword ptr [g_aiControlDecisionThreshold]
        fcom qword ptr [g_aiControlZero]
        fstp qword ptr [esp + AI_TEMPORARY_C + 16]
        fnstsw ax
        test ah, 1
        je ai_413c55
        xor eax, eax
        mov dword ptr [esp + AI_TEMPORARY_C + 16], eax
        mov dword ptr [esp + AI_TEMPORARY_C + 20], eax
    ai_413c55:
        xor eax, eax
        lea edx, [ebp + 1]
        mov dword ptr [esp + AI_CURVATURE + 16], eax
        cmp edx, 5
        mov dword ptr [esp + AI_CURVATURE + 20], eax
        jle ai_413c6c
        mov edx, 5
    ai_413c6c:
        test edx, edx
        jle ai_413cea
        lea eax, [esp + AI_LOOKAHEAD + 16]
        mov ebx, dword ptr [g_pRacerStats]
        mov ecx, dword ptr [esp + AI_STATS_OFFSET + 16]
        mov dword ptr [esp + AI_TEMPORARY_B + 16], edx
        fld qword ptr [ecx + ebx + 0x38]
        fmul qword ptr [g_aiControlGripScale]
        fadd qword ptr [g_aiControlCurvatureBase]
        fild dword ptr [esp + AI_TEMPORARY_B + 16]
        fdivp st(1), st(0)
        fstp qword ptr [esp + AI_TEMPORARY_B + 16]
        fldz
        fld qword ptr [esp + AI_CURVATURE + 16]
    ai_413ca2:
        mov ebx, dword ptr [eax + 4]
        lea ecx, [eax + 4]
        mov eax, dword ptr [eax]
        fld dword ptr [eax + 0x2e]
        fsub dword ptr [ebx + 0x2e]
        fabs
        fcom qword ptr [g_aiControlPi]
        fstp st(2)
        fnstsw ax
        test ah, 0x41
        jne ai_413ccd
        fld qword ptr [g_aiControlTurn]
        fsubr st(0), st(2)
        fabs
        fstp st(2)
    ai_413ccd:
        fld st(1)
        fmul st(0), st(2)
        mov eax, ecx
        dec edx
        fmul qword ptr [esp + AI_TEMPORARY_B + 16]
        fmul qword ptr [g_aiControlCurvatureScale]
        faddp st(1), st(0)
        jne ai_413ca2
        fstp qword ptr [esp + AI_CURVATURE + 16]
        fstp qword ptr [esp + AI_TEMPORARY_B + 16]
    ai_413cea:
        fld qword ptr [esp + AI_TEMPORARY_C + 16]
        fadd qword ptr [g_aiControlGripBase]
        mov eax, dword ptr [g_pTrackSplinePointers]
        mov edx, dword ptr [esp + AI_TEMPORARY_A + 16]
        mov ecx, dword ptr [esp + AI_LONGITUDINAL + 16]
        fmul qword ptr [esp + AI_CURVATURE + 16]
        fild dword ptr [esp + AI_LOOKAHEAD_OFFSET + 16]
        fxch st(1)
        fadd qword ptr [g_aiControlOne]
        fxch st(1)
        fmul qword ptr [g_aiControlSegmentLength]
        mov ebx, dword ptr [eax + edx*4]
        fxch st(1)
        fstp qword ptr [esp + AI_CURVATURE + 16]
        mov eax, dword ptr [ebx + ecx]
        mov ecx, dword ptr [g_pTrackSplinePointersB]
        mov edx, dword ptr [ecx + esi*4]
        mov ebx, dword ptr [esp + AI_LONGITUDINAL + 16]
        test eax, eax
        mov eax, dword ptr [edx + ebx]
        jne ai_413d5b
        mov edx, dword ptr [esp + AI_TEMPORARY_A + 16]
        mov ecx, dword ptr [eax + 6]
        mov ebx, dword ptr [g_pTrackSplinePointersB]
        mov eax, dword ptr [ebx + edx*4]
        mov ebx, dword ptr [eax]
        sub ecx, dword ptr [ebx + 6]
        mov dword ptr [esp + AI_LOOKAHEAD + 16], ecx
        fild dword ptr [esp + AI_LOOKAHEAD + 16]
        jmp ai_413d77
    ai_413d5b:
        mov ebx, dword ptr [eax + 6]
        mov edx, dword ptr [esp + AI_TEMPORARY_A + 16]
        mov eax, dword ptr [ecx + edx*4]
        mov ecx, dword ptr [esp + AI_LONGITUDINAL + 16]
        mov edx, dword ptr [eax + ecx]
        sub ebx, dword ptr [edx + 6]
        mov dword ptr [esp + AI_LOOKAHEAD + 16], ebx
        fild dword ptr [esp + AI_LOOKAHEAD + 16]
    ai_413d77:
        fdivrp st(1), st(0)
        mov ecx, dword ptr [esp + AI_STATS_OFFSET + 16]
        mov edx, dword ptr [g_pRacerStats]
        fmul qword ptr [ecx + edx + 0x40]
        fmul qword ptr [g_aiControlSlopeScale]
        fstp qword ptr [esp + AI_LOOKAHEAD + 16]
        fld1
        fadd qword ptr [esp + AI_LOOKAHEAD + 16]
        fcom qword ptr [g_aiControlOne]
        fstp qword ptr [esp + AI_LOOKAHEAD + 16]
        fnstsw ax
        test ah, 1
        je ai_413db8
        mov dword ptr [esp + AI_LOOKAHEAD + 16], 0
        mov dword ptr [esp + AI_LOOKAHEAD + 20], 0x3ff00000
    ai_413db8:
        fld1
        fcomp qword ptr [esp + AI_LOOKAHEAD + 16]
        fnstsw ax
        test ah, 1
        je ai_413dcf
        fld qword ptr [esp + AI_LOOKAHEAD + 16]
        fsqrt
        fstp qword ptr [esp + AI_LOOKAHEAD + 16]
    ai_413dcf:
        fld1
        fsubr qword ptr [esp + AI_CURVATURE + 16]
        fld1
        mov ebx, dword ptr [esp + AI_STATS_OFFSET + 16]
        mov eax, dword ptr [g_pRacerStats]
        fxch st(1)
        fstp qword ptr [esp + AI_TEMPORARY_C + 16]
        add ebx, eax
        lea ecx, [ebp + ebp*2 + 6]
        fadd qword ptr [ebx]
        fmul qword ptr [g_aiControlHalf]
        fadd qword ptr [g_aiControlDecisionBase]
        fmul qword ptr [esp + AI_LOOKAHEAD + 16]
        fld qword ptr [esp + AI_TEMPORARY_C + 16]
        fmul qword ptr [g_aiControlGripScale]
        mov dword ptr [esp + AI_LOOKAHEAD + 16], ecx
        fild dword ptr [esp + AI_LOOKAHEAD + 16]
        fxch st(1)
        fadd qword ptr [g_aiControlOne]
        fxch st(1)
        fdivr qword ptr [ebx + 0x10]
        fmul qword ptr [g_aiControlSpeedScale]
        fld qword ptr [ebx + 0x18]
        fmul qword ptr [g_aiControlMinimumSpeed]
        fxch st(1)
        fadd qword ptr [g_aiControlOne]
        fxch st(1)
        fadd qword ptr [g_aiControlSpeedRange]
        fxch st(1)
        fdivp st(3), st(0)
        fxch st(1)
        fdivp st(2), st(0)
        fst qword ptr [esp + AI_LOOKAHEAD + 16]
        fsub qword ptr [edi + 0x118]
        fxch st(1)
        fstp qword ptr [esp + AI_LONGITUDINAL + 16]
        fcom qword ptr [g_aiControlZero]
        fstp qword ptr [esp + AI_TEMPORARY_B + 16]
        fnstsw ax
        test ah, 1
        je ai_413e6f
        xor eax, eax
        mov dword ptr [esp + AI_TEMPORARY_B + 16], eax
        mov dword ptr [esp + AI_TEMPORARY_B + 20], eax
    ai_413e6f:
        fld qword ptr [esp + AI_TEMPORARY_B + 16]
        fdiv qword ptr [esp + AI_LOOKAHEAD + 16]
        fmul qword ptr [ebx + 0x18]
        fld qword ptr [esp + AI_LONGITUDINAL + 16]
        fxch st(1)
        fmul qword ptr [g_aiControlAccelerationScale]
        fadd qword ptr [g_aiControlOne]
        fmul st(1), st(0)
        fsub qword ptr [g_aiControlOne]
        fmul qword ptr [g_aiControlQuarter]
        faddp st(1), st(0)
        fmul qword ptr [g_aiControlHundred]
        fcom qword ptr [g_aiControlHundred]
        fstp qword ptr [esp + AI_LONGITUDINAL + 16]
        fnstsw ax
        test ah, 0x41
        jne ai_413ec3
        mov dword ptr [esp + AI_LONGITUDINAL + 16], 0
        mov dword ptr [esp + AI_LONGITUDINAL + 20], 0x40590000
        /* Eight per-track speed entries retain last-match-wins order, signed short values and sentinel500 handling. */
    ai_413ec3:
        mov ecx, dword ptr [esp + AI_SECTION + 16]
        mov eax, dword ptr [g_CurrentTrackIndex]
        mov dword ptr [esp + AI_TEMPORARY_A + 16], 0
        mov dword ptr [esp + AI_TEMPORARY_A + 20], 0xbff00000
        movsx eax, word ptr [g_trackSplineOrder + eax*2]
        shl eax, 5
        and ecx, 0xfffffffe
        movsx edx, word ptr [g_aiSpeedLimits + eax]
        cmp edx, ecx
        jne ai_413f08
        movsx edx, word ptr [g_aiSpeedLimits + eax + 2]
        mov dword ptr [esp + AI_LOOKAHEAD + 16], edx
        fild dword ptr [esp + AI_LOOKAHEAD + 16]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_413f08:
        movsx edx, word ptr [g_aiSpeedLimits + eax + 4]
        cmp edx, ecx
        jne ai_413f26
        movsx edx, word ptr [g_aiSpeedLimits + eax + 6]
        mov dword ptr [esp + AI_LOOKAHEAD + 16], edx
        fild dword ptr [esp + AI_LOOKAHEAD + 16]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_413f26:
        movsx edx, word ptr [g_aiSpeedLimits + eax + 8]
        cmp edx, ecx
        jne ai_413f44
        movsx edx, word ptr [g_aiSpeedLimits + eax + 10]
        mov dword ptr [esp + AI_LOOKAHEAD + 16], edx
        fild dword ptr [esp + AI_LOOKAHEAD + 16]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_413f44:
        movsx edx, word ptr [g_aiSpeedLimits + eax + 12]
        cmp edx, ecx
        jne ai_413f62
        movsx edx, word ptr [g_aiSpeedLimits + eax + 14]
        mov dword ptr [esp + AI_LOOKAHEAD + 16], edx
        fild dword ptr [esp + AI_LOOKAHEAD + 16]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_413f62:
        movsx edx, word ptr [g_aiSpeedLimits + eax + 16]
        cmp edx, ecx
        jne ai_413f80
        movsx edx, word ptr [g_aiSpeedLimits + eax + 18]
        mov dword ptr [esp + AI_LOOKAHEAD + 16], edx
        fild dword ptr [esp + AI_LOOKAHEAD + 16]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_413f80:
        movsx edx, word ptr [g_aiSpeedLimits + eax + 20]
        cmp edx, ecx
        jne ai_413f9e
        movsx edx, word ptr [g_aiSpeedLimits + eax + 22]
        mov dword ptr [esp + AI_LOOKAHEAD + 16], edx
        fild dword ptr [esp + AI_LOOKAHEAD + 16]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_413f9e:
        movsx edx, word ptr [g_aiSpeedLimits + eax + 24]
        cmp edx, ecx
        jne ai_413fbc
        movsx edx, word ptr [g_aiSpeedLimits + eax + 26]
        mov dword ptr [esp + AI_LOOKAHEAD + 16], edx
        fild dword ptr [esp + AI_LOOKAHEAD + 16]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_413fbc:
        movsx edx, word ptr [g_aiSpeedLimits + eax + 28]
        cmp edx, ecx
        jne ai_413fda
        movsx eax, word ptr [g_aiSpeedLimits + eax + 30]
        mov dword ptr [esp + AI_LOOKAHEAD + 16], eax
        fild dword ptr [esp + AI_LOOKAHEAD + 16]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_413fda:
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fcomp qword ptr [g_aiControlNoSpeedLimit]
        mov dword ptr [esp + AI_BRAKE + 16], 0
        fnstsw ax
        test ah, 0x40
        jne ai_41406e
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fcomp qword ptr [g_aiControlSpecialSpeedLimit]
        fnstsw ax
        test ah, 0x40
        jne ai_41406e
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fmul qword ptr [g_aiControlKphScale]
        mov edx, dword ptr [esp + AI_RACER_INDEX + 16]
        mov ecx, dword ptr [esp + AI_RACER_INDEX + 16]
        shl edx, 3
        mov eax, dword ptr [g_pVehicleCameraStates]
        sub edx, ecx
        lea edx, [ecx + edx*4]
        shl edx, 4
        fcomp qword ptr [edx + eax + 0x98]
        fnstsw ax
        test ah, 1
        je ai_41404d
        fld qword ptr [edi + 0x118]
        fsub qword ptr [esp + AI_TEMPORARY_A + 16]
        fmul qword ptr [g_aiControlHalf]
        call _ftol
        mov dword ptr [esp + AI_BRAKE + 16], eax
    ai_41404d:
        mov eax, dword ptr [esp + AI_BRAKE + 16]
        cmp eax, 0x32
        jle ai_41405e
        mov dword ptr [esp + AI_BRAKE + 16], 0x32
    ai_41405e:
        mov eax, dword ptr [esp + AI_BRAKE + 16]
        test eax, eax
        jge ai_41406e
        mov dword ptr [esp + AI_BRAKE + 16], 0
    ai_41406e:
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fcomp qword ptr [g_aiControlSpecialSpeedLimit]
        xor ecx, ecx
        mov dword ptr [esp + AI_SPECIAL_ACTION + 16], ecx
        fnstsw ax
        test ah, 0x40
        je ai_4140a9
        mov eax, dword ptr [g_gameSavedSettings + 12]
        mov dword ptr [esp + AI_LONGITUDINAL + 16], ecx
        mov dword ptr [esp + AI_LONGITUDINAL + 20], 0x40590000
        cmp eax, 1
        jge ai_4140a9
        mov dword ptr [esp + AI_SPECIAL_ACTION + 16], 1
    ai_4140a9:
        fld qword ptr [esp + AI_LONGITUDINAL + 16]
        fmul qword ptr [g_aiControlAccelerationScale]
        fcom qword ptr [g_aiControlHundred]
        fstp qword ptr [esp + AI_TEMPORARY_B + 16]
        fnstsw ax
        test ah, 0x41
        jne ai_4140d4
        mov dword ptr [esp + AI_TEMPORARY_B + 16], 0
        mov dword ptr [esp + AI_TEMPORARY_B + 20], 0x40590000
        /* Compute heading and steering with the original approximate pi/turn constants and extended FPATAN operands. */
    ai_4140d4:
        fld qword ptr [esp + AI_TEMPORARY_D + 16]
        fsub qword ptr [edi + 0x10]
        fld qword ptr [esp + AI_TEMPORARY_E + 16]
        fsub qword ptr [edi]
        fld qword ptr [edi + 0x100]
        fsub qword ptr [edi + 0xf8]
        fxch st(2)
        fxch st(1)
        fpatan
        fstp qword ptr [esp + AI_LOOKAHEAD + 16]
        fcom qword ptr [g_aiControlNegativePi]
        fstp qword ptr [esp + AI_TEMPORARY_D + 16]
        fnstsw ax
        test ah, 1
        je ai_414116
        fld qword ptr [esp + AI_TEMPORARY_D + 16]
        fadd qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_TEMPORARY_D + 16]
    ai_414116:
        fld qword ptr [esp + AI_TEMPORARY_D + 16]
        fcomp qword ptr [g_aiControlPi]
        fnstsw ax
        test ah, 0x41
        jne ai_414135
        fld qword ptr [esp + AI_TEMPORARY_D + 16]
        fsub qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_TEMPORARY_D + 16]
    ai_414135:
        fld qword ptr [esp + AI_TEMPORARY_D + 16]
        fmul qword ptr [g_aiControlHeadingBlend]
        fadd qword ptr [edi + 0xf8]
        fcom qword ptr [g_aiControlNegativePi]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
        fnstsw ax
        test ah, 1
        je ai_414164
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fadd qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_414164:
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fcomp qword ptr [g_aiControlPi]
        fnstsw ax
        test ah, 0x41
        jne ai_414183
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fsub qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_414183:
        fld qword ptr [edi + 0xf8]
        fsub qword ptr [edi + 0x100]
        fabs
        fcom qword ptr [g_aiControlPi]
        fstp qword ptr [esp + AI_TEMPORARY_D + 16]
        fnstsw ax
        test ah, 0x41
        jne ai_4141b2
        fld qword ptr [esp + AI_TEMPORARY_D + 16]
        fsub qword ptr [g_aiControlTurn]
        fchs
        fstp qword ptr [esp + AI_TEMPORARY_D + 16]
    ai_4141b2:
        fld qword ptr [esp + AI_TEMPORARY_D + 16]
        fcomp qword ptr [g_aiControlHeadingDifferenceLimit]
        fnstsw ax
        test ah, 0x41
        jne ai_4141d7
        mov eax, dword ptr [edi + 0xfc]
        mov ecx, dword ptr [edi + 0xf8]
        mov dword ptr [esp + AI_TEMPORARY_A + 20], eax
        mov dword ptr [esp + AI_TEMPORARY_A + 16], ecx
    ai_4141d7:
        fld qword ptr [esp + AI_LOOKAHEAD + 16]
        fsub qword ptr [esp + AI_TEMPORARY_A + 16]
        fcom qword ptr [g_aiControlPi]
        fstp qword ptr [esp + AI_LOOKAHEAD + 16]
        fnstsw ax
        test ah, 0x41
        jne ai_4141fe
        fld qword ptr [esp + AI_LOOKAHEAD + 16]
        fsub qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_LOOKAHEAD + 16]
    ai_4141fe:
        fld qword ptr [esp + AI_LOOKAHEAD + 16]
        fcomp qword ptr [g_aiControlNegativePi]
        fnstsw ax
        test ah, 1
        je ai_41421d
        fld qword ptr [esp + AI_LOOKAHEAD + 16]
        fadd qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_LOOKAHEAD + 16]
    ai_41421d:
        mov edx, dword ptr [esp + AI_NODE_OR_STEERING + 16]
        fld dword ptr [edx + 0x2e]
        fsub qword ptr [esp + AI_TEMPORARY_A + 16]
        fcom qword ptr [g_aiControlNegativePi]
        fstp qword ptr [esp + AI_TEMPORARY_E + 16]
        fnstsw ax
        test ah, 1
        je ai_414247
        fld qword ptr [esp + AI_TEMPORARY_E + 16]
        fadd qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_TEMPORARY_E + 16]
    ai_414247:
        fld qword ptr [esp + AI_TEMPORARY_E + 16]
        fcomp qword ptr [g_aiControlPi]
        fnstsw ax
        test ah, 0x41
        jne ai_414266
        fld qword ptr [esp + AI_TEMPORARY_E + 16]
        fsub qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_TEMPORARY_E + 16]
    ai_414266:
        fld qword ptr [esp + AI_TEMPORARY_C + 16]
        fmul qword ptr [g_aiControlQuarter]
        mov ecx, dword ptr [esp + AI_RACER_INDEX + 16]
        mov eax, dword ptr [g_pGamePlayers]
        fadd qword ptr [g_aiControlOne]
        lea edx, [ecx + ecx*8]
        fmul qword ptr [esp + AI_LOOKAHEAD + 16]
        lea edx, [ecx + edx*2]
        fmul qword ptr [g_aiControlModelSteeringScale]
        mov eax, dword ptr [eax + edx*4]
        cmp eax, 5
        fstp qword ptr [esp + AI_NODE_OR_STEERING + 16]
        je ai_4142a0
        cmp eax, 8
        jne ai_4142ae
    ai_4142a0:
        fld qword ptr [esp + AI_NODE_OR_STEERING + 16]
        fmul qword ptr [g_aiControlAlternateModelScale]
        fstp qword ptr [esp + AI_NODE_OR_STEERING + 16]
    ai_4142ae:
        mov eax, dword ptr [g_gameSavedSettings + 12]
        cmp eax, 1
        jne ai_4142c6
        fld qword ptr [esp + AI_NODE_OR_STEERING + 16]
        fmul qword ptr [g_aiControlDifficultyOneScale]
        fstp qword ptr [esp + AI_NODE_OR_STEERING + 16]
    ai_4142c6:
        mov eax, dword ptr [g_gameSavedSettings + 12]
        cmp eax, 2
        jne ai_4142de
        fld qword ptr [esp + AI_NODE_OR_STEERING + 16]
        fmul qword ptr [g_aiControlGripBase]
        fstp qword ptr [esp + AI_NODE_OR_STEERING + 16]
    ai_4142de:
        mov eax, dword ptr [g_gameSavedSettings + 12]
        cmp eax, 3
        jne ai_4142f6
        fld qword ptr [esp + AI_NODE_OR_STEERING + 16]
        fmul qword ptr [g_aiControlDifficultyThreeScale]
        fstp qword ptr [esp + AI_NODE_OR_STEERING + 16]
    ai_4142f6:
        fld qword ptr [esp + AI_NODE_OR_STEERING + 16]
        fcomp qword ptr [g_aiControlHundred]
        fnstsw ax
        test ah, 0x41
        jne ai_414319
        mov dword ptr [esp + AI_NODE_OR_STEERING + 16], 0
        mov dword ptr [esp + AI_NODE_OR_STEERING + 20], 0x40590000
        jmp ai_41433a
    ai_414319:
        fld qword ptr [esp + AI_NODE_OR_STEERING + 16]
        fcomp qword ptr [g_aiControlNegativeHundred]
        fnstsw ax
        test ah, 1
        je ai_41433a
        mov dword ptr [esp + AI_NODE_OR_STEERING + 16], 0
        mov dword ptr [esp + AI_NODE_OR_STEERING + 20], 0xc0590000
        /* Find the nearest other racer through live count/base reads; retain unchecked wrap and repeated angle normalization. */
    ai_41433a:
        xor ecx, ecx
        mov eax, dword ptr [g_NumRacers]
        mov dword ptr [esp + AI_TEMPORARY_D + 16], ecx
        cmp eax, ecx
        mov dword ptr [esp + AI_TEMPORARY_D + 20], 0x40f86a00
        mov dword ptr [esp + AI_NEAREST_RACER + 16], 0xffffffff
        jle ai_4143b2
        mov edx, dword ptr [g_pGameRacerStates]
        add edx, 0x10
    ai_414362:
        mov eax, dword ptr [esp + AI_RACER_INDEX + 16]
        cmp ecx, eax
        je ai_4143a3
        fld qword ptr [edi + 0x10]
        fsub qword ptr [edx]
        fld qword ptr [edi]
        fsub qword ptr [edx - 0x10]
        fxch st(1)
        fmul st(0), st(0)
        fxch st(1)
        fmul st(0), st(0)
        faddp st(1), st(0)
        fsqrt
        fcom qword ptr [esp + AI_TEMPORARY_D + 16]
        fstp qword ptr [esp + AI_LOOKAHEAD + 16]
        fnstsw ax
        test ah, 1
        je ai_4143a3
        mov eax, dword ptr [esp + AI_LOOKAHEAD + 20]
        mov dword ptr [esp + AI_NEAREST_RACER + 16], ecx
        mov dword ptr [esp + AI_TEMPORARY_D + 20], eax
        mov eax, dword ptr [esp + AI_LOOKAHEAD + 16]
        mov dword ptr [esp + AI_TEMPORARY_D + 16], eax
    ai_4143a3:
        add edx, 0x484c
        inc ecx
        cmp dword ptr [g_NumRacers], ecx
        jg ai_414362
    ai_4143b2:
        mov eax, dword ptr [esp + AI_NEAREST_RACER + 16]
        cmp eax, -1
        je ai_4145ad
        mov ecx, eax
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ecx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ecx*4 + 0x50]
        fsub qword ptr [edi + 0x70]
        fld qword ptr [eax + ecx*4 + 0x48]
        fsub qword ptr [edi + 0x68]
        lea ecx, [eax + ecx*4]
        fpatan
        fsub qword ptr [esp + AI_TEMPORARY_A + 16]
        fadd qword ptr [g_aiControlHalfPi]
        fcom qword ptr [g_aiControlNegativePi]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
        fnstsw ax
        test ah, 1
        je ai_41441c
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_414403:
        fadd qword ptr [g_aiControlTurn]
        fld st(0)
        fcomp qword ptr [g_aiControlNegativePi]
        fnstsw ax
        test ah, 1
        jne ai_414403
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_41441c:
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fcomp qword ptr [g_aiControlPi]
        fnstsw ax
        test ah, 0x41
        jne ai_41444a
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_414431:
        fsub qword ptr [g_aiControlTurn]
        fld st(0)
        fcomp qword ptr [g_aiControlPi]
        fnstsw ax
        test ah, 0x41
        je ai_414431
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_41444a:
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fcomp qword ptr [g_aiControlOvertakeMinimumAngle]
        fnstsw ax
        test ah, 0x41
        jne ai_4145ad
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fcomp qword ptr [g_aiControlOvertakeMaximumAngle]
        fnstsw ax
        test ah, 1
        je ai_4145ad
        fld qword ptr [ebx + 0x28]
        fmul qword ptr [g_aiControlOvertakeRange]
        fcom qword ptr [esp + AI_TEMPORARY_D + 16]
        fstp qword ptr [esp + AI_LOOKAHEAD + 16]
        fnstsw ax
        test ah, 0x41
        jne ai_4145ad
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fsub qword ptr [g_aiControlHalfPi]
        fcom qword ptr [g_aiControlNegativePi]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
        fnstsw ax
        test ah, 1
        je ai_4144b9
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fadd qword ptr [g_aiControlTurn]
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_4144b9:
        fldz
        fcomp qword ptr [esp + AI_TEMPORARY_A + 16]
        fnstsw ax
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fmul qword ptr [g_aiControlNegativeThree]
        test ah, 0x41
        jne ai_4144d8
        fsub qword ptr [g_aiControlHalfPi]
        jmp ai_4144de
    ai_4144d8:
        fadd qword ptr [g_aiControlHalfPi]
    ai_4144de:
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
        fld qword ptr [esp + AI_LOOKAHEAD + 16]
        fsub qword ptr [esp + AI_TEMPORARY_D + 16]
        fld qword ptr [esp + AI_TEMPORARY_A + 16]
        fmul qword ptr [g_aiControlOvertakeSteeringScale]
        fmulp st(1), st(0)
        fdiv qword ptr [esp + AI_LOOKAHEAD + 16]
        fcom qword ptr [g_aiControlHundred]
        fstp qword ptr [esp + AI_LOOKAHEAD + 16]
        fnstsw ax
        test ah, 0x41
        jne ai_41451d
        mov dword ptr [esp + AI_LOOKAHEAD + 16], 0
        mov dword ptr [esp + AI_LOOKAHEAD + 20], 0x40590000
        jmp ai_41453e
    ai_41451d:
        fld qword ptr [esp + AI_LOOKAHEAD + 16]
        fcomp qword ptr [g_aiControlNegativeHundred]
        fnstsw ax
        test ah, 1
        je ai_41453e
        mov dword ptr [esp + AI_LOOKAHEAD + 16], 0
        mov dword ptr [esp + AI_LOOKAHEAD + 20], 0xc0590000
    ai_41453e:
        mov eax, dword ptr [esp + AI_NEAREST_RACER + 16]
        mov ecx, dword ptr [esp + AI_NEAREST_RACER + 16]
        shl eax, 5
        mov edx, dword ptr [g_pRacerStats]
        sub eax, ecx
        fld qword ptr [edx + eax*4 + 0x58]
        fcomp qword ptr [g_aiControlOppositeLine]
        lea ecx, [edx + eax*4 + 0x58]
        fnstsw ax
        test ah, 1
        je ai_414573
        fldz
        fcomp qword ptr [esp + AI_LOOKAHEAD + 16]
        fnstsw ax
        test ah, 0x41
        je ai_41458f
    ai_414573:
        fld qword ptr [ecx]
        fcomp qword ptr [g_aiControlSameLine]
        fnstsw ax
        test ah, 0x41
        jne ai_414599
        fldz
        fcomp qword ptr [esp + AI_LOOKAHEAD + 16]
        fnstsw ax
        test ah, 1
        je ai_414599
    ai_41458f:
        fld qword ptr [esp + AI_LOOKAHEAD + 16]
        fchs
        fstp qword ptr [esp + AI_LOOKAHEAD + 16]
    ai_414599:
        fld qword ptr [esp + AI_LOOKAHEAD + 16]
        fsub qword ptr [esp + AI_NODE_OR_STEERING + 16]
        fdiv qword ptr [esp + AI_CURVATURE + 16]
        fadd qword ptr [esp + AI_NODE_OR_STEERING + 16]
        fstp qword ptr [esp + AI_NODE_OR_STEERING + 16]
        /* Turn-side correction, transformed steering reversal and native recovery timer transitions remain ordered. */
    ai_4145ad:
        mov eax, dword ptr [esp + AI_TURN_SIDE + 16]
        cmp eax, -1
        jne ai_414640
        cmp ebp, 2
        jle ai_414640
        fld qword ptr [esp + AI_CURVATURE + 16]
        fcomp qword ptr [g_aiControlTurnFactorLimit]
        fnstsw ax
        test ah, 1
        je ai_414640
        fld qword ptr [esp + AI_TEMPORARY_F + 16]
        fabs
        fcomp qword ptr [g_aiControlDecisionBase]
        fnstsw ax
        test ah, 1
        je ai_414640
        fld qword ptr [esp + AI_TEMPORARY_C + 16]
        fmul qword ptr [g_aiControlTurnTarget]
        fcom qword ptr [g_aiControlTurnTarget]
        fstp qword ptr [esp + AI_LOOKAHEAD + 16]
        fnstsw ax
        test ah, 0x41
        jne ai_414611
        mov dword ptr [esp + AI_LOOKAHEAD + 16], 0
        mov dword ptr [esp + AI_LOOKAHEAD + 20], 0x40490000
    ai_414611:
        fldz
        fcomp qword ptr [ebx + 0x58]
        fnstsw ax
        test ah, 0x41
        jne ai_414632
        mov dword ptr [esp + AI_TEMPORARY_A + 16], 0
        mov dword ptr [esp + AI_TEMPORARY_A + 20], 0x40040000
        jmp ai_4146d5
    ai_414632:
        fld qword ptr [ebx + 0x58]
        fmul qword ptr [g_aiControlPositiveTurnDivisor]
        jmp ai_4146d1
    ai_414640:
        mov eax, dword ptr [esp + AI_TURN_SIDE + 16]
        cmp eax, 1
        jne ai_4146e9
        cmp ebp, 2
        jle ai_4146e9
        fld qword ptr [esp + AI_CURVATURE + 16]
        fcomp qword ptr [g_aiControlTurnFactorLimit]
        fnstsw ax
        test ah, 1
        je ai_4146e9
        fld qword ptr [esp + AI_TEMPORARY_F + 16]
        fabs
        fcomp qword ptr [g_aiControlDecisionBase]
        fnstsw ax
        test ah, 1
        je ai_4146e9
        fld qword ptr [esp + AI_TEMPORARY_C + 16]
        fmul qword ptr [g_aiControlNegativeTurnTarget]
        fcom qword ptr [g_aiControlNegativeTurnTarget]
        fstp qword ptr [esp + AI_LOOKAHEAD + 16]
        fnstsw ax
        test ah, 1
        je ai_4146a8
        mov dword ptr [esp + AI_LOOKAHEAD + 16], 0
        mov dword ptr [esp + AI_LOOKAHEAD + 20], 0xc0490000
    ai_4146a8:
        fldz
        fcomp qword ptr [ebx + 0x58]
        lea ecx, [ebx + 0x58]
        fnstsw ax
        test ah, 1
        je ai_4146c9
        mov dword ptr [esp + AI_TEMPORARY_A + 16], 0
        mov dword ptr [esp + AI_TEMPORARY_A + 20], 0x40040000
        jmp ai_4146d5
    ai_4146c9:
        fld qword ptr [ecx]
        fmul qword ptr [g_aiControlNegativeTurnDivisor]
    ai_4146d1:
        fstp qword ptr [esp + AI_TEMPORARY_A + 16]
    ai_4146d5:
        fld qword ptr [esp + AI_LOOKAHEAD + 16]
        fsub qword ptr [esp + AI_NODE_OR_STEERING + 16]
        fdiv qword ptr [esp + AI_TEMPORARY_A + 16]
        fadd qword ptr [esp + AI_NODE_OR_STEERING + 16]
        fstp qword ptr [esp + AI_NODE_OR_STEERING + 16]
    ai_4146e9:
        mov eax, dword ptr [edi + 0x558]
        test eax, eax
        je ai_414722
        fild dword ptr [g_gameSavedSettings + 12]
        fild dword ptr [edi + 0x558]
        fxch st(1)
        fmul qword ptr [g_aiControlReverseSteeringStep]
        fadd qword ptr [g_aiControlReverseSteeringBase]
        fxch st(1)
        fcompp
        fnstsw ax
        test ah, 1
        je ai_414722
        fld qword ptr [esp + AI_NODE_OR_STEERING + 16]
        fchs
        fstp qword ptr [esp + AI_NODE_OR_STEERING + 16]
        /* Publish steering, advance/reset recovery using track-specific sections and native literal thresholds. */
    ai_414722:
        fld qword ptr [esp + AI_TEMPORARY_E + 16]
        fabs
        fcomp qword ptr [g_aiControlRecoveryAngleLimit]
        mov eax, dword ptr [esp + AI_NODE_OR_STEERING + 20]
        mov ecx, dword ptr [esp + AI_NODE_OR_STEERING + 16]
        mov dword ptr [ebx + 0x78], eax
        mov dword ptr [ebx + 0x74], ecx
        fnstsw ax
        test ah, 0x41
        je ai_414801
        mov eax, dword ptr [esp + AI_RACER_INDEX + 16]
        mov ecx, dword ptr [esp + AI_RACER_INDEX + 16]
        shl eax, 3
        sub eax, ecx
        lea eax, [ecx + eax*4]
        mov ecx, dword ptr [g_pVehicleCameraStates]
        shl eax, 4
        fld qword ptr [eax + ecx + 0x98]
        fcomp qword ptr [g_aiControlRecoverySpeedLimit]
        fnstsw ax
        test ah, 1
        je ai_41478b
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [esp + AI_RACER_OFFSET + 16]
        mov ecx, dword ptr [eax + edx + 0x270]
        test ecx, ecx
        je ai_414801
    ai_41478b:
        mov ecx, dword ptr [esp + AI_STATS_OFFSET + 16]
        mov eax, dword ptr [g_pRacerStats]
        add ecx, eax
        fild dword ptr [ecx + 0x60]
        fcomp qword ptr [g_aiControlRecoveryStart]
        fnstsw ax
        test ah, 0x41
        jne ai_4147f8
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 1
        jne ai_4147c6
        cmp esi, 0x54
        jle ai_4147c6
        cmp esi, 0x5f
        jge ai_4147c6
        fldz
        fcomp qword ptr [ecx + 0x58]
        fnstsw ax
        test ah, 0x41
        je ai_414801
    ai_4147c6:
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 4
        jne ai_4147de
        mov eax, dword ptr [esp + AI_SECTION + 16]
        cmp eax, 0x3d
        jle ai_4147de
        cmp eax, 0x41
        jl ai_414801
    ai_4147de:
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 5
        jne ai_4147f8
        cmp esi, 0x92
        jl ai_4147f8
        cmp esi, 0x94
        jle ai_414801
    ai_4147f8:
        mov dword ptr [ecx + 0x60], 0
        jmp ai_414814
    ai_414801:
        mov ecx, dword ptr [esp + AI_STATS_OFFSET + 16]
        mov edx, dword ptr [g_pRacerStats]
        mov eax, dword ptr [g_NumRacers]
        add dword ptr [ecx + edx + 0x60], eax
    ai_414814:
        mov eax, dword ptr [g_pRacerStats]
        mov ecx, dword ptr [esp + AI_STATS_OFFSET + 16]
        fild dword ptr [ecx + eax + 0x60]
        lea ecx, [ecx + eax + 0x60]
        fcomp qword ptr [g_aiControlRecoveryReset]
        fnstsw ax
        test ah, 1
        jne ai_414838
        mov dword ptr [ecx], 0
    ai_414838:
        mov ecx, dword ptr [esp + AI_STATS_OFFSET + 16]
        mov eax, dword ptr [g_pRacerStats]
        add ecx, eax
        fild dword ptr [ecx + 0x60]
        fcom qword ptr [g_aiControlRecoveryStart]
        fstp qword ptr [esp + AI_LOOKAHEAD + 16]
        fnstsw ax
        test ah, 0x41
        jne ai_414994
        fld qword ptr [esp + AI_LOOKAHEAD + 16]
        fcomp qword ptr [g_aiControlRecoveryReverse]
        fnstsw ax
        test ah, 1
        je ai_414994
        fld qword ptr [esp + AI_LOOKAHEAD + 16]
        fcomp qword ptr [g_aiControlRecoveryStraight]
        fnstsw ax
        test ah, 1
        je ai_414894
        mov dword ptr [ecx + 0x74], 0
        mov dword ptr [ecx + 0x78], 0
        jmp ai_41496e
    ai_414894:
        fldz
        fcomp qword ptr [ecx + 0x74]
        add ecx, 0x74
        fnstsw ax
        test ah, 0x41
        jne ai_4148c1
        fld qword ptr [ecx]
        fcomp qword ptr [g_aiControlNegativeRecoverySteering]
        fnstsw ax
        test ah, 0x41
        jne ai_4148c1
        mov dword ptr [ecx], 0
        mov dword ptr [ecx + 4], 0xc0518000
        jmp ai_4148e8
    ai_4148c1:
        fldz
        fcomp qword ptr [ecx]
        fnstsw ax
        test ah, 0x41
        je ai_4148e8
        fld qword ptr [ecx]
        fcomp qword ptr [g_aiControlRecoverySteering]
        fnstsw ax
        test ah, 1
        je ai_4148e8
        mov dword ptr [ecx], 0
        mov dword ptr [ecx + 4], 0x40518000
    ai_4148e8:
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 1
        jne ai_414923
        cmp esi, 0x54
        jle ai_414923
        cmp esi, 0x5f
        jge ai_414923
        fldz
        mov ecx, dword ptr [esp + AI_STATS_OFFSET + 16]
        mov eax, dword ptr [g_pRacerStats]
        add ecx, eax
        fcomp qword ptr [ecx + 0x58]
        fnstsw ax
        test ah, 0x41
        jne ai_414923
        mov dword ptr [ecx + 0x74], 0
        mov dword ptr [ecx + 0x78], 0xc0590000
        jmp ai_41496e
    ai_414923:
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 4
        jne ai_41493b
        mov eax, dword ptr [esp + AI_SECTION + 16]
        cmp eax, 0x3d
        jle ai_41493b
        cmp eax, 0x41
        jl ai_414955
    ai_41493b:
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 5
        jne ai_41496e
        cmp esi, 0x92
        jl ai_41496e
        cmp esi, 0x94
        jg ai_41496e
    ai_414955:
        mov eax, dword ptr [g_pRacerStats]
        mov ecx, dword ptr [esp + AI_STATS_OFFSET + 16]
        mov dword ptr [ecx + eax + 0x74], 0
        mov dword ptr [ecx + eax + 0x78], 0xc0590000
        /* Recovery control uses the original negative steering and longitudinal conversion order. */
    ai_41496e:
        push 0
        mov eax, dword ptr [g_pRacerStats]
        mov ecx, dword ptr [esp + AI_STATS_OFFSET + 20]
        fld qword ptr [ecx + eax + 0x74]
        fchs
        call _ftol
        fld qword ptr [esp + AI_TEMPORARY_B + 20]
        push eax
        call _ftol
        push eax
        jmp ai_414b1c
    ai_414994:
        fld qword ptr [esp + AI_LOOKAHEAD + 16]
        fcomp qword ptr [g_aiControlRecoveryReverse]
        fnstsw ax
        test ah, 0x41
        jne ai_4149be
        fld qword ptr [esp + AI_LOOKAHEAD + 16]
        fcomp qword ptr [g_aiControlRecoveryEnd]
        fnstsw ax
        test ah, 1
        je ai_4149be
        xor eax, eax
        mov dword ptr [ecx + 0x74], eax
        mov dword ptr [ecx + 0x78], eax
        /* Ordinary/action/brake routes retain the physical four-word control-sink interface and final post-call FTOL. */
    ai_4149be:
        mov edx, dword ptr [esp + AI_RACER_OFFSET + 16]
        mov eax, dword ptr [g_pGameRacerStates]
        xor edi, edi
        cmp dword ptr [eax + edx + 0x270], edi
        je ai_4149e6
        mov eax, dword ptr [g_pRacerStats]
        mov ecx, dword ptr [esp + AI_STATS_OFFSET + 16]
        mov dword ptr [ecx + eax + 0x74], edi
        mov dword ptr [ecx + eax + 0x78], edi
    ai_4149e6:
        mov ecx, dword ptr [g_pGameRacerStates]
        add ecx, dword ptr [esp + AI_RACER_OFFSET + 16]
        fld qword ptr [ecx + 0x534]
        fcomp qword ptr [g_aiControlHundred]
        fnstsw ax
        test ah, 0x40
        je ai_414ad7
        mov eax, dword ptr [ecx + 0x270]
        test eax, eax
        jne ai_414ad7
        mov eax, dword ptr [esp + AI_BRAKE + 16]
        test eax, eax
        jne ai_414b02
        mov ecx, dword ptr [esp + AI_STATS_OFFSET + 16]
        mov eax, dword ptr [g_pRacerStats]
        add ecx, eax
        fld qword ptr [ecx + 0x20]
        fmul qword ptr [g_aiControlActionCurvatureScale]
        fadd qword ptr [g_aiControlActionCurvatureBase]
        fcomp qword ptr [esp + AI_CURVATURE + 16]
        fnstsw ax
        test ah, 0x41
        jne ai_414a76
        mov eax, dword ptr [esp + AI_LOOKAHEAD_OFFSET + 16]
        cmp eax, 3
        jle ai_414a76
        fld qword ptr [ecx + 0x20]
        fmul qword ptr [g_aiControlActionSteeringScale]
        fld qword ptr [ecx + 0x74]
        fabs
        fxch st(1)
        fadd qword ptr [g_aiControlActionSteeringBase]
        fxch st(1)
        fcompp
        fnstsw ax
        test ah, 1
        jne ai_414a81
    ai_414a76:
        mov eax, dword ptr [esp + AI_SPECIAL_ACTION + 16]
        test eax, eax
        je ai_414ad7
    ai_414a81:
        mov eax, dword ptr [g_CurrentTrackIndex]
        cmp eax, 4
        jne ai_414a95
        cmp esi, 0x28
        jle ai_414a95
        cmp esi, 0x36
        jl ai_414ad7
    ai_414a95:
        mov eax, dword ptr [g_CurrentTrackIndex]
        test eax, eax
        jne ai_414abe
        mov eax, dword ptr [esp + AI_SECTION + 16]
        cmp eax, 0xffffff64
        jge ai_414ab0
        cmp eax, 0xffffff5e
        jg ai_414ad7
    ai_414ab0:
        mov eax, dword ptr [esp + AI_SECTION + 16]
        cmp eax, 0x66
        jge ai_414abe
        cmp eax, 0x5a
        jg ai_414ad7
    ai_414abe:
        fld qword ptr [ecx + 0x74]
        push 1
        call _ftol
        fld qword ptr [esp + AI_LONGITUDINAL + 20]
        push eax
        push 0
        call _ftol
        push eax
        jmp ai_414b1e
    ai_414ad7:
        mov eax, dword ptr [esp + AI_BRAKE + 16]
        test eax, eax
        jne ai_414b02
        push 0
        mov eax, dword ptr [g_pRacerStats]
        mov ecx, dword ptr [esp + AI_STATS_OFFSET + 20]
        fld qword ptr [ecx + eax + 0x74]
        call _ftol
        fld qword ptr [esp + AI_LONGITUDINAL + 20]
        push eax
        push 0
        call _ftol
        push eax
        jmp ai_414b1e
    ai_414b02:
        push 0
        mov eax, dword ptr [g_pRacerStats]
        mov ecx, dword ptr [esp + AI_STATS_OFFSET + 20]
        fld qword ptr [ecx + eax + 0x74]
        call _ftol
        mov ecx, dword ptr [esp + AI_BRAKE + 20]
        push eax
        push ecx
    ai_414b1c:
        push 0
    ai_414b1e:
        call sub_00442030
        /* Publish final longitudinal statistic and section after the real control sink, then restore borrowed registers/frame. */
        fld qword ptr [esp + AI_LONGITUDINAL + 32]
        add esp, 0x10
        call _ftol
        mov edx, dword ptr [g_pRacerStats]
        mov ecx, dword ptr [esp + AI_STATS_OFFSET + 16]
        mov dword ptr [ecx + edx + 0x54], eax
        mov edx, dword ptr [g_pRacerStats]
        pop ebp
        pop edi
        mov dword ptr [ecx + edx + 0x68], esi
        pop esi
        pop ebx
        add esp, 0x84
        ret
    }
}
