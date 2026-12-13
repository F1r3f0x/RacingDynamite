/* Complete Windows vehicle-effects driver; original source filename unknown.
 * The private x87/cursor/fault schedule is documented in
 * windows_vehicle_effects_reconstruction.md. No instruction-byte producer.
 */
#include "race_vehicle_effects.h"
#include "platform.h"
#include "race_object_state.h"
#include "race_vehicle_wreck.h"
#include "lisa_dynamic_object.h"
#include "audio.h"
#include "random.h"
#include "log.h"
#include "crt_float_to_integer.h"
#include "crt_fmod.h"

extern volatile int32_t g_raceSetting563BE0;
extern int32_t g_raceSmokeFrames[18][4];
const double g_skidSlipFirstLow=0.392699081698725; /* VA 0047A058 */
const double g_skidSlipFirstHigh=2.748893571891075; /* VA 0047A060 */
const double g_skidSlipSecondLow=3.5342917352885252; /* VA 0047A068 */
const double g_skidSlipSecondHigh=5.890486225480876; /* VA 0047A070 */
const double g_skidSpeedThreshold=8.0; /* VA 0047A078 */
const double g_skidHalfPi=1.5707963267949; /* VA 0047A080 */
const double g_skidRandomSpan=0.4; /* VA 0047A088 */
const double g_skidRandomBase=0.2; /* VA 0047A090 */
const double g_skidPositionScale=1024.0; /* VA 0047A098 */
const double g_skidRandomVelocityScale=2048.0; /* VA 0047A0A0 */
const double g_skidAudioSpeedScale=100.0; /* VA 0047A0A8 */
const double g_skidParticleVerticalBase=50.0; /* VA 0047A0B0 */
const double g_skidParticleDrag=4.0; /* VA 0047A0B8 */
const double g_skidSegmentDistance=30.0; /* VA 0047A0C0 */
const double g_skidHeightOffset=20.0; /* VA 0047A0C8 */
const double g_skidUpdateRemainder=9.0; /* VA 0047A0D0 */
const double g_skidAudioUpdateScale=25.0; /* VA 0047A0D8 */
const double g_skidInitialRemainder=10.0; /* VA 0047A0E0 */

/* Physical numeric view through the last bounded audio-volume read.
 * Material indices 38/39 intentionally alias the first two frequency cells. */
#pragma data_seg(".RTEXT$V0")
int32_t g_skidMaterialAudioData[57]={
    38,92,92,38,42,38,-1,42,-1,0,
    38,92,92,38,42,38,-1,42,-1,0,
    38,92,92,38,42,38,-1,42,-1,0,
    16777472,1,16777216,65792,0,16777472,1,0,10000,12000,
    0,0,12000,0,0,10000,0,0,65536,32768,
    0,0,32768,0,0,65536,0
}; /* VA 004973C0, frequency +152, volume +192 */
#pragma data_seg()
char g_skidSecondMoveError[]="FEL VID LI_MOVEOBJECT SLADD OBJ 2\n"; /* VA 0049936C */
char g_skidFirstMoveError[]="FEL VID LI_MOVEOBJECT SLADD OBJ 1\n"; /* VA 00499390 */

/* @original sub_0042BC80 (IGN_WIN.EXE @ 0x0042BC80, original source unknown)
 * Documented assembly exception: 179 private _ftol calls, three _CIfmod
 * boundaries and live extended stacks are interleaved with ordered memory
 * publications. VC4.2 long double is binary64. Preserve the whole schedule.
 */
__declspec(naked)
void __cdecl sub_0042BC80(void)
{
    __asm {
        sub esp, 0x3c
        push ebx
        push esi
        push edi
        mov ebx, dword ptr [g_ActiveVehicleIndex]
        push ebp
        mov eax, ebx
        shl ebx, 8
        add ebx, eax
        lea ecx, [ebx + ebx*8]
        lea ebx, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + ebx*4 + 0x158]
        lea ebx, [eax + ebx*4]
        test ecx, ecx
        jl first_invalid_material
        cmp ecx, 0x28
        jge first_invalid_material
        mov edx, dword ptr [g_skidMaterialAudioData + ecx*4]
        mov dword ptr [esp + 0x2c], edx
        jmp first_slip_gate
    first_invalid_material:
        mov dword ptr [esp + 0x2c], 0xffffffff
    first_slip_gate:
        fld qword ptr [ebx + 0x90]
        fcomp qword ptr [g_skidSlipFirstLow]
        fnstsw ax
        test ah, 0x41
        jne first_second_slip_window
        fld qword ptr [ebx + 0x90]
        fcomp qword ptr [g_skidSlipFirstHigh]
        fnstsw ax
        test ah, 1
        jne first_speed_gate
    first_second_slip_window:
        fld qword ptr [ebx + 0x90]
        fcomp qword ptr [g_skidSlipSecondLow]
        fnstsw ax
        test ah, 0x41
        jne first_force_gate
        fld qword ptr [ebx + 0x90]
        fcomp qword ptr [g_skidSlipSecondHigh]
        fnstsw ax
        test ah, 1
        je first_force_gate
    first_speed_gate:
        fld qword ptr [ebx + 0x118]
        fcomp qword ptr [g_skidSpeedThreshold]
        fnstsw ax
        test ah, 0x41
        je first_enable_gate
    first_force_gate:
        mov eax, dword ptr [ebx + 0x2f8]
        test eax, eax
        je first_stop_skid
    first_enable_gate:
        xor edi, edi
        mov eax, dword ptr [ebx + 0x270]
        cmp eax, edi
        jne first_stop_skid
        mov eax, dword ptr [esp + 0x2c]
        cmp eax, -1
        je first_stop_skid
        mov eax, dword ptr [ebx + 0x298]
        lea esi, [ebx + 0x298]
        mov ebp, 1
        cmp eax, ebp
        jne first_begin_skid
        cmp ecx, 5
        je first_segment_distance
        mov eax, dword ptr [ebx + 0x15c]
        cmp eax, 5
        je first_segment_distance
        cmp ecx, 0xf
        je first_segment_distance
        cmp eax, 0xf
        je first_segment_distance
        cmp ecx, 0x19
        je first_segment_distance
        cmp eax, 0x19
        je first_segment_distance
        mov eax, dword ptr [g_raceSetting563BE0]
        cmp eax, ebp
        jne first_segment_distance
        /* First pair: emit the two randomized wheel particles. Ten RNG calls; private ST0 conversions. */
        fld qword ptr [ebx + 0xf8]
        fadd qword ptr [g_skidHalfPi]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, dword ptr [g_pGamePlayers]
        lea edx, [ecx + ecx*8]
        fld st(0)
        fcos
        lea ecx, [ecx + edx*2]
        mov ecx, dword ptr [eax + ecx*4]
        shl ecx, 4
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 8]
        fxch st(2)
        fsin
        fxch st(1)
        fmul st(0), st(2)
        fstp qword ptr [esp + 0x10]
        fmulp st(1), st(0)
        fstp qword ptr [esp + 0x24]
        call Random_GetUnitFloat
        fmul qword ptr [g_skidRandomSpan]
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov dword ptr [g_raceParticleScratch], ebp
        mov eax, esi
        fadd qword ptr [g_skidRandomBase]
        shl esi, 8
        add esi, eax
        fstp qword ptr [esp + 0x1c]
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + esi*4 + 0x48]
        fadd qword ptr [esp + 0x10]
        lea esi, [eax + esi*4]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 4], eax
        fld qword ptr [esi + 8]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        fld qword ptr [esi + 0x50]
        fadd qword ptr [esp + 0x24]
        fmul qword ptr [g_skidPositionScale]
        mov esi, 0x400
        call _ftol
        mov dword ptr [g_raceParticleScratch + 12], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_skidRandomVelocityScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 16], eax
        mov dword ptr [g_raceParticleScratch + 20], esi
        call Random_GetUnitFloat
        fmul qword ptr [g_skidRandomVelocityScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 24], eax
        mov dword ptr [g_raceParticleScratch + 32], edi
        fld qword ptr [esp + 0x1c]
        fmul qword ptr [g_skidPositionScale]
        mov dword ptr [g_raceParticleScratch + 28], 0x200
        mov dword ptr [g_raceParticleScratch + 36], 4
        mov dword ptr [g_raceParticleScratch + 40], edi
        call _ftol
        mov dword ptr [g_raceParticleScratch + 44], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_skidAudioSpeedScale]
        fadd qword ptr [g_skidParticleVerticalBase]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 48], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_skidParticleDrag]
        fadd qword ptr [g_skidParticleDrag]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 52], eax
        mov dword ptr [g_raceParticleScratch + 60], edi
        mov dword ptr [g_raceParticleScratch + 64], edi
        mov dword ptr [g_raceParticleScratch + 68], edi
        mov dword ptr [g_raceParticleScratch + 72], edi
        mov dword ptr [g_raceParticleScratch + 76], edi
        fld qword ptr [g_skidSpeedThreshold]
        fdiv qword ptr [esp + 0x1c]
        mov dword ptr [g_raceParticleScratch + 84], edi
        mov dword ptr [g_raceParticleScratch + 80], edi
        mov dword ptr [g_raceParticleScratch + 56], offset g_raceSmokeFrames
        call _ftol
        push offset g_raceParticleScratch
        mov dword ptr [g_raceParticleScratch + 88], eax
        call sub_00434380
        add esp, 4
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [g_pGamePlayers]
        fld qword ptr [eax + ebx*4 + 0xf8]
        fsub qword ptr [g_skidHalfPi]
        lea eax, [ecx + ecx*8]
        fld st(0)
        fcos
        lea ecx, [ecx + eax*2]
        mov eax, dword ptr [edx + ecx*4]
        shl eax, 4
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 8]
        fxch st(2)
        fsin
        fxch st(1)
        fmul st(0), st(2)
        fstp qword ptr [esp + 0x10]
        fmulp st(1), st(0)
        fstp qword ptr [esp + 0x24]
        call Random_GetUnitFloat
        fmul qword ptr [g_skidRandomSpan]
        mov ebx, dword ptr [g_ActiveVehicleIndex]
        mov dword ptr [g_raceParticleScratch], ebp
        mov eax, ebx
        fadd qword ptr [g_skidRandomBase]
        fstp qword ptr [esp + 0x1c]
        shl ebx, 8
        add ebx, eax
        lea ecx, [ebx + ebx*8]
        lea ebx, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4 + 0x48]
        fadd qword ptr [esp + 0x10]
        lea ebx, [eax + ebx*4]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 4], eax
        fld qword ptr [ebx + 8]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        fld qword ptr [ebx + 0x50]
        fadd qword ptr [esp + 0x24]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 12], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_skidRandomVelocityScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 16], eax
        mov dword ptr [g_raceParticleScratch + 20], esi
        call Random_GetUnitFloat
        fmul qword ptr [g_skidRandomVelocityScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 24], eax
        mov dword ptr [g_raceParticleScratch + 32], edi
        fld qword ptr [esp + 0x1c]
        fmul qword ptr [g_skidPositionScale]
        mov dword ptr [g_raceParticleScratch + 28], 0x200
        mov dword ptr [g_raceParticleScratch + 36], 4
        mov dword ptr [g_raceParticleScratch + 40], edi
        call _ftol
        mov dword ptr [g_raceParticleScratch + 44], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_skidAudioSpeedScale]
        fadd qword ptr [g_skidParticleVerticalBase]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 48], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_skidParticleDrag]
        fadd qword ptr [g_skidParticleDrag]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 52], eax
        mov dword ptr [g_raceParticleScratch + 60], edi
        mov dword ptr [g_raceParticleScratch + 64], edi
        mov dword ptr [g_raceParticleScratch + 68], edi
        mov dword ptr [g_raceParticleScratch + 72], edi
        mov dword ptr [g_raceParticleScratch + 76], edi
        mov dword ptr [g_raceParticleScratch + 80], edi
        mov dword ptr [g_raceParticleScratch + 84], edi
        mov dword ptr [g_raceParticleScratch + 56], offset g_raceSmokeFrames
        fld qword ptr [g_skidSpeedThreshold]
        fdiv qword ptr [esp + 0x1c]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 88], eax
        push offset g_raceParticleScratch
        call sub_00434380
        add esp, 4
        /* First pair: compare movement, produce eight vertices and four triangles, publish the ring record. */
    first_segment_distance:
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fild dword ptr [eax + esi*4 + 0x2c4]
        fild dword ptr [eax + esi*4 + 0x2c8]
        fxch st(1)
        fsubr qword ptr [eax + esi*4 + 0x48]
        fxch st(1)
        fsubr qword ptr [eax + esi*4 + 0x50]
        lea esi, [eax + esi*4]
        fxch st(1)
        fst qword ptr [esp + 0x24]
        fmul st(0), st(0)
        fxch st(1)
        fst qword ptr [esp + 0x10]
        fmul st(0), st(0)
        faddp st(1), st(0)
        fsqrt
        fcomp qword ptr [g_skidSegmentDistance]
        fnstsw ax
        test ah, 0x41
        jne first_update_sound
        mov eax, dword ptr [g_raceSetting552E58]
        cmp eax, 1
        jne first_update_sound
        fld qword ptr [esi + 0xf8]
        fadd qword ptr [g_skidHalfPi]
        mov ebx, dword ptr [g_ActiveVehicleIndex]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ebx + ebx*8]
        lea ebx, [ebx + ecx*2]
        fld st(0)
        fcos
        lea ebx, [eax + ebx*4]
        mov ecx, dword ptr [ebx]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 8]
        fmul st(1), st(0)
        fld st(1)
        call _ftol
        fxch st(2)
        fsin
        mov ebp, eax
        fmul st(0), st(2)
        fst st(2)
        call _ftol
        fchs
        mov dword ptr [esp + 0x1c], eax
        call _ftol
        fchs
        mov dword ptr [esp + 0x30], eax
        call _ftol
        mov dword ptr [esp + 0x18], eax
        fld qword ptr [esp + 0x10]
        fld qword ptr [esp + 0x24]
        fpatan
        fld qword ptr [esi + 0x110]
        fsin
        fmul qword ptr [g_skidHeightOffset]
        fadd qword ptr [esi + 8]
        call _ftol
        sub eax, dword ptr [esi + 0x2b0]
        mov dword ptr [esp + 0x38], eax
        mov eax, dword ptr [g_skidObjectCursor]
        mov edx, eax
        fadd qword ptr [g_skidHalfPi]
        shl eax, 2
        lea ecx, [eax + eax*2]
        lea edx, [edx + ecx*4]
        mov dword ptr [esp + 0x10], ebp
        lea edi, [edx*4]
        mov dword ptr [g_skidGeometryRecords + edi], 8
        mov dword ptr [g_skidGeometryRecords + edi + 4], 4
        mov ecx, dword ptr [ebx]
        shl ecx, 4
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        lea edx, [ecx + ecx*2]
        fild dword ptr [esp + 0x10]
        fild dword ptr [edx + eax + 4]
        fld st(2)
        fcos
        fstp qword ptr [esp + 0x3c]
        fmul qword ptr [esp + 0x3c]
        fxch st(1)
        fstp qword ptr [esp + 0x10]
        fadd qword ptr [esp + 0x10]
        call _ftol
        fsin
        mov dword ptr [g_skidGeometryRecords + edi + 8], eax
        mov dword ptr [g_skidGeometryRecords + edi + 12], 0
        fild dword ptr [esp + 0x1c]
        fxch st(1)
        fstp qword ptr [esp + 0x44]
        fstp qword ptr [esp + 0x24]
        mov eax, dword ptr [ebx]
        shl eax, 4
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul qword ptr [esp + 0x44]
        fadd qword ptr [esp + 0x24]
        call _ftol
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        mov dword ptr [g_skidGeometryRecords + edi + 16], eax
        mov eax, dword ptr [ebx]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul qword ptr [esp + 0x3c]
        fsubr qword ptr [esp + 0x10]
        call _ftol
        mov dword ptr [g_skidGeometryRecords + edi + 20], eax
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        mov dword ptr [g_skidGeometryRecords + edi + 24], 0
        mov ecx, dword ptr [ebx]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x44]
        fsubr qword ptr [esp + 0x24]
        call _ftol
        mov dword ptr [g_skidGeometryRecords + edi + 28], eax
        fld qword ptr [esi + 0x48]
        mov ebp, dword ptr [esi + 0x2a0]
        call _ftol
        sub ebp, eax
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [g_skidGeometryRecords + edi + 32], ebp
        mov dword ptr [g_skidGeometryRecords + edi + 36], eax
        mov ebp, dword ptr [esi + 0x2b4]
        fld qword ptr [esi + 0x50]
        call _ftol
        sub ebp, eax
        mov dword ptr [g_skidGeometryRecords + edi + 40], ebp
        mov ebp, dword ptr [esi + 0x2a4]
        fld qword ptr [esi + 0x48]
        call _ftol
        sub ebp, eax
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [g_skidGeometryRecords + edi + 44], ebp
        mov dword ptr [g_skidGeometryRecords + edi + 48], eax
        mov ebp, dword ptr [esi + 0x2b8]
        fld qword ptr [esi + 0x50]
        call _ftol
        sub ebp, eax
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        mov dword ptr [g_skidGeometryRecords + edi + 52], ebp
        mov eax, dword ptr [ebx]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [esp + 0x30]
        fild dword ptr [edx + ecx + 4]
        fmul qword ptr [esp + 0x3c]
        fxch st(1)
        fstp qword ptr [esp + 0x1c]
        fadd qword ptr [esp + 0x1c]
        call _ftol
        mov dword ptr [g_skidGeometryRecords + edi + 56], eax
        fild dword ptr [esp + 0x18]
        mov dword ptr [g_skidGeometryRecords + edi + 60], 0
        mov eax, dword ptr [ebx]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        fstp qword ptr [esp + 0x30]
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul qword ptr [esp + 0x44]
        fadd qword ptr [esp + 0x30]
        call _ftol
        mov dword ptr [g_skidGeometryRecords + edi + 64], eax
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        mov ecx, dword ptr [ebx]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x3c]
        fsubr qword ptr [esp + 0x1c]
        call _ftol
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        mov dword ptr [g_skidGeometryRecords + edi + 68], eax
        mov dword ptr [g_skidGeometryRecords + edi + 72], 0
        mov eax, dword ptr [ebx]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul qword ptr [esp + 0x44]
        fsubr qword ptr [esp + 0x30]
        call _ftol
        mov dword ptr [g_skidGeometryRecords + edi + 76], eax
        fld qword ptr [esi + 0x48]
        mov ebx, dword ptr [esi + 0x2a8]
        call _ftol
        sub ebx, eax
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [g_skidGeometryRecords + edi + 80], ebx
        mov dword ptr [g_skidGeometryRecords + edi + 84], eax
        mov ebx, dword ptr [esi + 0x2bc]
        fld qword ptr [esi + 0x50]
        call _ftol
        sub ebx, eax
        mov dword ptr [g_skidGeometryRecords + edi + 88], ebx
        mov ebx, dword ptr [esi + 0x2ac]
        fld qword ptr [esi + 0x48]
        call _ftol
        sub ebx, eax
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [g_skidGeometryRecords + edi + 92], ebx
        mov dword ptr [g_skidGeometryRecords + edi + 96], eax
        mov ebx, dword ptr [esi + 0x2c0]
        fld qword ptr [esi + 0x50]
        mov esi, 0x14
        call _ftol
        sub ebx, eax
        mov eax, 2
        mov dword ptr [g_skidGeometryRecords + edi + 100], ebx
        mov dword ptr [g_skidGeometryRecords + edi + 104], esi
        mov dword ptr [g_skidGeometryRecords + edi + 108], 0
        mov dword ptr [g_skidGeometryRecords + edi + 112], 1
        mov dword ptr [g_skidGeometryRecords + edi + 116], eax
        mov edx, dword ptr [esp + 0x2c]
        mov dword ptr [g_skidGeometryRecords + edi + 120], edx
        mov dword ptr [g_skidGeometryRecords + edi + 124], esi
        mov dword ptr [g_skidGeometryRecords + edi + 128], eax
        mov eax, 5
        mov dword ptr [g_skidGeometryRecords + edi + 132], 1
        mov dword ptr [g_skidGeometryRecords + edi + 136], 3
        mov ecx, 6
        mov dword ptr [g_skidGeometryRecords + edi + 140], edx
        mov dword ptr [g_skidGeometryRecords + edi + 144], esi
        mov dword ptr [g_skidGeometryRecords + edi + 148], 4
        mov dword ptr [g_skidGeometryRecords + edi + 152], eax
        mov dword ptr [g_skidGeometryRecords + edi + 156], ecx
        push 0
        push esi
        mov dword ptr [g_skidGeometryRecords + edi + 160], edx
        push 0
        mov dword ptr [g_skidGeometryRecords + edi + 164], esi
        push 0xc8
        mov dword ptr [g_skidGeometryRecords + edi + 168], ecx
        push 0
        mov dword ptr [g_skidGeometryRecords + edi + 172], eax
        mov eax, dword ptr [g_skidObjectCursor]
        mov ecx, dword ptr [g_pSkidObjectDescriptors]
        mov dword ptr [g_skidGeometryRecords + edi + 176], 7
        shl eax, 5
        mov dword ptr [g_skidGeometryRecords + edi + 180], edx
        add edi, offset g_skidGeometryRecords
        add eax, ecx
        push edi
        push eax
        call Lisa_SetDynamicObjectMesh
        add esp, 0x1c
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4 + 0x48]
        call _ftol
        mov edx, dword ptr [g_skidObjectCursor]
        mov ecx, dword ptr [g_pSkidObjectDescriptors]
        shl edx, 5
        mov dword ptr [edx + ecx + 4], eax
        mov eax, dword ptr [g_ActiveVehicleIndex]
        mov ecx, eax
        shl eax, 8
        add eax, ecx
        lea edx, [eax + eax*8]
        lea eax, [ecx + edx*2]
        mov ecx, dword ptr [g_pGameRacerStates]
        fld qword ptr [ecx + eax*4 + 0x110]
        fsin
        lea eax, [ecx + eax*4]
        fmul qword ptr [g_skidHeightOffset]
        fld qword ptr [eax + 8]
        call _ftol
        mov dword ptr [esp + 0x18], eax
        fild dword ptr [esp + 0x18]
        faddp st(1), st(0)
        call _ftol
        mov ecx, dword ptr [g_skidObjectCursor]
        shl ecx, 5
        mov edx, dword ptr [g_pSkidObjectDescriptors]
        mov dword ptr [ecx + edx + 8], eax
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4 + 0x50]
        call _ftol
        mov ecx, dword ptr [g_skidObjectCursor]
        mov edx, dword ptr [g_pSkidObjectDescriptors]
        shl ecx, 5
        mov dword ptr [ecx + edx + 0xc], eax
        mov ecx, dword ptr [g_skidObjectCursor]
        shl ecx, 5
        mov edx, dword ptr [g_pSkidObjectDescriptors]
        mov dword ptr [ecx + edx + 0x10], 0
        mov ecx, dword ptr [g_skidObjectCursor]
        mov edx, dword ptr [g_pSkidObjectDescriptors]
        shl ecx, 5
        mov dword ptr [ecx + edx + 0x14], 0
        mov ecx, dword ptr [g_skidObjectCursor]
        mov edx, dword ptr [g_pSkidObjectDescriptors]
        shl ecx, 5
        mov dword ptr [ecx + edx + 0x18], 0
        mov eax, dword ptr [g_skidObjectCursor]
        mov edx, dword ptr [g_pSkidObjectDescriptors]
        shl eax, 5
        add eax, edx
        push eax
        mov ecx, dword ptr [eax + 0x1c]
        test ecx, ecx
        je first_move_object
        call Lisa_UpdateObjectSpatialGrid
        add esp, 4
        test eax, eax
        je first_advance_cursor
        push offset g_skidFirstMoveError
        call Log_Printf
        jmp first_move_cleanup
    first_move_object:
        call Lisa_MoveDynamicObject
    first_move_cleanup:
        add esp, 4
    first_advance_cursor:
        mov eax, dword ptr [g_skidObjectCursor]
        inc eax
        mov dword ptr [g_skidObjectCursor], eax
        cmp eax, 0x2bc
        jl first_save_corners
        mov dword ptr [g_skidObjectCursor], 0
        /* First pair: save four new corners and the last integer X/Z position. */
    first_save_corners:
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + esi*4 + 0x110]
        fsin
        lea esi, [eax + esi*4]
        fmul qword ptr [g_skidHeightOffset]
        fadd qword ptr [esi + 8]
        call _ftol
        mov dword ptr [esi + 0x2b0], eax
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        mov edx, dword ptr [g_pGameRacerStates]
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        lea esi, [edx + esi*4]
        lea edx, [ecx + ecx*8]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul qword ptr [esp + 0x3c]
        fadd qword ptr [esp + 0x10]
        call _ftol
        fld qword ptr [esi + 0x48]
        mov edi, eax
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2a0], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul qword ptr [esp + 0x44]
        fadd qword ptr [esp + 0x24]
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x50]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2b4], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul qword ptr [esp + 0x3c]
        fsubr qword ptr [esp + 0x10]
        call _ftol
        fld qword ptr [esi + 0x48]
        mov edi, eax
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2a4], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul qword ptr [esp + 0x44]
        fsubr qword ptr [esp + 0x24]
        call _ftol
        fld qword ptr [esi + 0x50]
        mov edi, eax
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2b8], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea esi, [eax + esi*4]
        lea edx, [ecx + ecx*8]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [g_pGamePlayers]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul qword ptr [esp + 0x3c]
        fadd qword ptr [esp + 0x1c]
        call _ftol
        fld qword ptr [esi + 0x48]
        mov edi, eax
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2a8], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul qword ptr [esp + 0x44]
        fadd qword ptr [esp + 0x30]
        call _ftol
        fld qword ptr [esi + 0x50]
        mov edi, eax
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2bc], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul qword ptr [esp + 0x3c]
        fsubr qword ptr [esp + 0x1c]
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x48]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2ac], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov ecx, dword ptr [eax + ecx*4]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x44]
        fsubr qword ptr [esp + 0x30]
        call _ftol
        fld qword ptr [esi + 0x50]
        mov edi, eax
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2c0], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + esi*4 + 0x48]
        lea esi, [eax + esi*4]
        call _ftol
        mov dword ptr [esi + 0x2c4], eax
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        mov edx, dword ptr [g_pGameRacerStates]
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        lea esi, [edx + esi*4]
        fld qword ptr [esi + 0x50]
        call _ftol
        mov dword ptr [esi + 0x2c8], eax
        /* Audio continuation uses surface modulo nine and preserves the original equality status gate. */
    first_update_sound:
        mov edi, dword ptr [g_ActiveVehicleIndex]
        mov eax, edi
        shl edi, 8
        fld qword ptr [g_skidUpdateRemainder]
        add edi, eax
        lea ecx, [edi + edi*8]
        lea edi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fild dword ptr [eax + edi*4 + 0x158]
        lea edi, [eax + edi*4]
        fxch st(1)
        call _CIfmod
        call _ftol
        fild dword ptr [edi + 0x168]
        fld qword ptr [g_skidUpdateRemainder]
        mov esi, eax
        call _CIfmod
        mov dword ptr [esp + 0x10], esi
        fild dword ptr [esp + 0x10]
        fcompp
        fnstsw ax
        test ah, 0x40
        mov eax, dword ptr [edi + 0x99c]
        push eax
        je first_replace_voice
        call Audio_ResolveVoiceHandle
        add esp, 4
        mov edi, eax
        test edi, edi
        je second_material
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        fild dword ptr [g_skidMaterialAudioData + esi*4 + 152]
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4 + 0x118]
        fmul qword ptr [g_skidAudioUpdateScale]
        faddp st(1), st(0)
        call _ftol
        mov dword ptr [edi + 0x10], eax
        jmp second_material
    first_replace_voice:
        call Audio_ResolveVoiceHandle
        add esp, 4
        test eax, eax
        je first_start_sound
        mov dword ptr [eax + 0x10], 0
    first_start_sound:
        mov edi, dword ptr [g_ActiveVehicleIndex]
        mov eax, edi
        shl edi, 8
        add edi, eax
        lea ecx, [edi + edi*8]
        lea edi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + edi*4 + 0x50]
        lea edi, [eax + edi*4]
        call _ftol
        mov dword ptr [esp + 0x10], eax
        sub esp, 4
        fld qword ptr [edi + 0x48]
        fild dword ptr [esp + 0x14]
        fstp dword ptr [esp]
        call _ftol
        fld qword ptr [edi + 0x118]
        fmul qword ptr [g_skidAudioSpeedScale]
        fild dword ptr [g_skidMaterialAudioData + esi*4 + 152]
        mov dword ptr [esp + 0x14], eax
        sub esp, 4
        push 0
        fild dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 4]
        faddp st(1), st(0)
        call _ftol
        push eax
        mov eax, dword ptr [g_skidMaterialAudioData + esi*4 + 192]
        push eax
        push -1
        push esi
        push 1
        push 0
        call Race_PlaySpatialSound
        add esp, 0x24
        mov dword ptr [edi + 0x99c], eax
        jmp second_material
        /* First activation: seed corners with live extended operands, start sound (sample nine becomes four). */
    first_begin_skid:
        fld qword ptr [ebx + 0xf8]
        fadd qword ptr [g_skidHalfPi]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, dword ptr [g_pGamePlayers]
        lea edx, [ecx + ecx*8]
        fld st(0)
        fcos
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        shl eax, 4
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 8]
        fmul st(1), st(0)
        fld st(1)
        call _ftol
        fxch st(2)
        fsin
        mov ebp, eax
        fmul st(0), st(2)
        fst st(2)
        call _ftol
        fchs
        mov edi, eax
        call _ftol
        fchs
        mov dword ptr [esp + 0x30], eax
        call _ftol
        mov dword ptr [esp + 0x18], eax
        fild dword ptr [ebx + 0x2c8]
        fild dword ptr [ebx + 0x2c4]
        fxch st(1)
        fsubr qword ptr [ebx + 0x50]
        fxch st(1)
        fsubr qword ptr [ebx + 0x48]
        mov dword ptr [esi], 1
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        mov edx, dword ptr [g_pGameRacerStates]
        fpatan
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        lea esi, [edx + esi*4]
        fld qword ptr [esi + 0x110]
        fsin
        fmul qword ptr [g_skidHeightOffset]
        fadd qword ptr [esi + 8]
        call _ftol
        mov dword ptr [esi + 0x2b0], eax
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        mov edx, dword ptr [g_pGameRacerStates]
        fadd qword ptr [g_skidHalfPi]
        shl esi, 8
        mov dword ptr [esp + 0x10], ebp
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        lea esi, [edx + esi*4]
        lea edx, [ecx + ecx*8]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [esp + 0x10]
        fild dword ptr [edx + ecx + 4]
        fld st(2)
        fcos
        fmul st(1), st(0)
        fxch st(1)
        fadd st(0), st(2)
        call _ftol
        mov ebx, eax
        fld qword ptr [esi + 0x48]
        call _ftol
        add ebx, eax
        mov dword ptr [esi + 0x2a0], ebx
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        fxch st(2)
        fsin
        add esi, eax
        mov dword ptr [esp + 0x10], edi
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        lea esi, [eax + esi*4]
        lea edx, [ecx + ecx*8]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        shl eax, 4
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        lea edx, [eax + eax*2]
        fild dword ptr [esp + 0x10]
        fild dword ptr [edx + ecx + 4]
        fmul st(0), st(2)
        fadd st(0), st(1)
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x50]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2b4], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul st(0), st(4)
        fsubr st(0), st(3)
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x48]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2a4], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul st(0), st(2)
        fsubp st(1), st(0)
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x50]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2b8], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [esp + 0x30]
        fild dword ptr [edx + ecx + 4]
        fmul st(0), st(4)
        fadd st(0), st(1)
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x48]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2a8], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [esp + 0x18]
        fild dword ptr [edx + ecx + 4]
        fmul st(0), st(3)
        fxch st(1)
        fstp qword ptr [esp + 0x10]
        fadd qword ptr [esp + 0x10]
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x50]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2bc], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov ecx, dword ptr [eax + ecx*4]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fxch st(3)
        fimul dword ptr [edx + eax + 4]
        fsubr st(0), st(3)
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x48]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2ac], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov ecx, dword ptr [eax + ecx*4]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmulp st(1), st(0)
        fsubr qword ptr [esp + 0x10]
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x50]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2c0], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        lea esi, [eax + esi*4]
        fld qword ptr [esi + 0x48]
        call _ftol
        mov dword ptr [esi + 0x2c4], eax
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        mov edx, dword ptr [g_pGameRacerStates]
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        lea esi, [edx + esi*4]
        fld qword ptr [esi + 0x50]
        call _ftol
        mov dword ptr [esi + 0x2c8], eax
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        mov edx, dword ptr [g_pGameRacerStates]
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        lea esi, [edx + esi*4]
        fld qword ptr [g_skidInitialRemainder]
        fild dword ptr [esi + 0x158]
        fxch st(1)
        call _CIfmod
        call _ftol
        fstp st(0)
        fstp st(0)
        cmp eax, 9
        mov edi, eax
        jne first_initial_sample
        mov edi, 4
    first_initial_sample:
        fld qword ptr [esi + 0x50]
        call _ftol
        fld qword ptr [esi + 0x48]
        mov dword ptr [esp + 0x10], eax
        sub esp, 4
        fild dword ptr [esp + 0x14]
        fstp dword ptr [esp]
        call _ftol
        fld qword ptr [esi + 0x118]
        fmul qword ptr [g_skidAudioSpeedScale]
        fild dword ptr [g_skidMaterialAudioData + edi*4 + 152]
        mov dword ptr [esp + 0x14], eax
        sub esp, 4
        push 0
        fild dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 4]
        faddp st(1), st(0)
        call _ftol
        push eax
        mov eax, dword ptr [g_skidMaterialAudioData + edi*4 + 192]
        push eax
        push -1
        push edi
        push 1
        push 0
        call Race_PlaySpatialSound
        add esp, 0x24
        mov dword ptr [esi + 0x99c], eax
        jmp second_material
    first_stop_skid:
        mov eax, dword ptr [ebx + 0x298]
        cmp eax, 1
        jne first_clear_skid
        mov eax, dword ptr [ebx + 0x99c]
        push eax
        call Audio_ResolveVoiceHandle
        add esp, 4
        test eax, eax
        je first_clear_skid
        mov dword ptr [eax + 0x10], 0
    first_clear_skid:
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov dword ptr [eax + ebx*4 + 0x298], 0
        /* Second pair: an independent material/slip path; no first-pair force flag override. */
    second_material:
        mov ebx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ebx
        shl ebx, 8
        add ebx, eax
        lea ecx, [ebx + ebx*8]
        lea ebx, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [eax + ebx*4 + 0x150]
        lea ebx, [eax + ebx*4]
        test ecx, ecx
        jl second_invalid_material
        cmp ecx, 0x28
        jge second_invalid_material
        mov edx, dword ptr [g_skidMaterialAudioData + ecx*4]
        mov dword ptr [esp + 0x2c], edx
        jmp second_slip_gate
    second_invalid_material:
        mov dword ptr [esp + 0x2c], 0xffffffff
    second_slip_gate:
        fld qword ptr [ebx + 0xa0]
        fcomp qword ptr [g_skidSlipFirstLow]
        fnstsw ax
        test ah, 0x41
        jne second_enable_gate
        fld qword ptr [ebx + 0xa0]
        fcomp qword ptr [g_skidSlipFirstHigh]
        fnstsw ax
        test ah, 1
        jne second_active_skid
    second_enable_gate:
        fld qword ptr [ebx + 0xa0]
        fcomp qword ptr [g_skidSlipSecondLow]
        fnstsw ax
        test ah, 0x41
        jne second_stop_skid
        fld qword ptr [ebx + 0xa0]
        fcomp qword ptr [g_skidSlipSecondHigh]
        fnstsw ax
        test ah, 1
        je second_stop_skid
        /* Second active pair: optional two particles, with the original random and store order. */
    second_active_skid:
        fld qword ptr [ebx + 0x118]
        fcomp qword ptr [g_skidInitialRemainder]
        fnstsw ax
        test ah, 0x41
        jne second_stop_skid
        xor esi, esi
        mov eax, dword ptr [ebx + 0x270]
        cmp eax, esi
        jne second_stop_skid
        mov eax, dword ptr [esp + 0x2c]
        cmp eax, -1
        je second_stop_skid
        mov eax, dword ptr [ebx + 0x29c]
        lea ebp, [ebx + 0x29c]
        mov edi, 1
        cmp eax, edi
        jne second_begin_skid
        cmp ecx, 5
        je second_segment_distance
        mov eax, dword ptr [ebx + 0x154]
        cmp eax, 5
        je second_segment_distance
        cmp ecx, 0xf
        je second_segment_distance
        cmp eax, 0xf
        je second_segment_distance
        cmp ecx, 0x19
        je second_segment_distance
        cmp eax, 0x19
        je second_segment_distance
        mov eax, dword ptr [g_raceSetting563BE0]
        cmp eax, edi
        jne second_segment_distance
        fld qword ptr [ebx + 0xf8]
        fadd qword ptr [g_skidHalfPi]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, dword ptr [g_pGamePlayers]
        lea edx, [ecx + ecx*8]
        fld st(0)
        fcos
        lea ecx, [ecx + edx*2]
        mov ecx, dword ptr [eax + ecx*4]
        shl ecx, 4
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 8]
        fxch st(2)
        fsin
        fxch st(1)
        fmul st(0), st(2)
        fstp qword ptr [esp + 0x10]
        fmulp st(1), st(0)
        fstp qword ptr [esp + 0x24]
        call Random_GetUnitFloat
        fmul qword ptr [g_skidRandomSpan]
        mov ebx, dword ptr [g_ActiveVehicleIndex]
        mov dword ptr [g_raceParticleScratch], edi
        mov eax, ebx
        fadd qword ptr [g_skidRandomBase]
        shl ebx, 8
        add ebx, eax
        fstp qword ptr [esp + 0x1c]
        lea ecx, [ebx + ebx*8]
        lea ebx, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4 + 0x68]
        fadd qword ptr [esp + 0x10]
        lea ebx, [eax + ebx*4]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 4], eax
        fld qword ptr [ebx + 8]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        fld qword ptr [ebx + 0x70]
        fadd qword ptr [esp + 0x24]
        fmul qword ptr [g_skidPositionScale]
        mov ebx, 0x400
        call _ftol
        mov dword ptr [g_raceParticleScratch + 12], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_skidRandomVelocityScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 16], eax
        mov dword ptr [g_raceParticleScratch + 20], ebx
        call Random_GetUnitFloat
        fmul qword ptr [g_skidRandomVelocityScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 24], eax
        mov dword ptr [g_raceParticleScratch + 32], esi
        fld qword ptr [esp + 0x1c]
        fmul qword ptr [g_skidPositionScale]
        mov dword ptr [g_raceParticleScratch + 28], 0x200
        mov dword ptr [g_raceParticleScratch + 36], 4
        mov dword ptr [g_raceParticleScratch + 40], esi
        call _ftol
        mov dword ptr [g_raceParticleScratch + 44], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_skidAudioSpeedScale]
        fadd qword ptr [g_skidParticleVerticalBase]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 48], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_skidParticleDrag]
        fadd qword ptr [g_skidParticleDrag]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 52], eax
        mov dword ptr [g_raceParticleScratch + 60], esi
        mov dword ptr [g_raceParticleScratch + 64], esi
        mov dword ptr [g_raceParticleScratch + 68], esi
        mov dword ptr [g_raceParticleScratch + 72], esi
        mov dword ptr [g_raceParticleScratch + 76], esi
        fld qword ptr [g_skidSpeedThreshold]
        fdiv qword ptr [esp + 0x1c]
        mov dword ptr [g_raceParticleScratch + 84], esi
        mov dword ptr [g_raceParticleScratch + 80], esi
        mov dword ptr [g_raceParticleScratch + 56], offset g_raceSmokeFrames
        call _ftol
        push offset g_raceParticleScratch
        mov dword ptr [g_raceParticleScratch + 88], eax
        call sub_00434380
        add esp, 4
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        lea ebp, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov edx, dword ptr [g_pGamePlayers]
        fld qword ptr [eax + ebp*4 + 0xf8]
        fsub qword ptr [g_skidHalfPi]
        lea eax, [ecx + ecx*8]
        fld st(0)
        fcos
        lea ecx, [ecx + eax*2]
        mov ecx, dword ptr [edx + ecx*4]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 8]
        fxch st(2)
        fsin
        fxch st(1)
        fmul st(0), st(2)
        fstp qword ptr [esp + 0x10]
        fmulp st(1), st(0)
        fstp qword ptr [esp + 0x24]
        call Random_GetUnitFloat
        fmul qword ptr [g_skidRandomSpan]
        mov dword ptr [g_raceParticleScratch], edi
        mov edi, dword ptr [g_ActiveVehicleIndex]
        mov eax, edi
        fadd qword ptr [g_skidRandomBase]
        fstp qword ptr [esp + 0x1c]
        shl edi, 8
        add edi, eax
        lea ecx, [edi + edi*8]
        lea edi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + edi*4 + 0x68]
        fadd qword ptr [esp + 0x10]
        lea edi, [eax + edi*4]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 4], eax
        fld qword ptr [edi + 8]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 8], eax
        fld qword ptr [edi + 0x70]
        fadd qword ptr [esp + 0x24]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 12], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_skidRandomVelocityScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 16], eax
        mov dword ptr [g_raceParticleScratch + 20], ebx
        call Random_GetUnitFloat
        fmul qword ptr [g_skidRandomVelocityScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 24], eax
        mov dword ptr [g_raceParticleScratch + 32], esi
        fld qword ptr [esp + 0x1c]
        fmul qword ptr [g_skidPositionScale]
        mov dword ptr [g_raceParticleScratch + 28], 0x200
        mov dword ptr [g_raceParticleScratch + 36], 4
        mov dword ptr [g_raceParticleScratch + 40], esi
        call _ftol
        mov dword ptr [g_raceParticleScratch + 44], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_skidAudioSpeedScale]
        fadd qword ptr [g_skidParticleVerticalBase]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 48], eax
        call Random_GetUnitFloat
        fmul qword ptr [g_skidParticleDrag]
        fadd qword ptr [g_skidParticleDrag]
        fmul qword ptr [g_skidPositionScale]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 52], eax
        mov dword ptr [g_raceParticleScratch + 60], esi
        mov dword ptr [g_raceParticleScratch + 64], esi
        mov dword ptr [g_raceParticleScratch + 68], esi
        mov dword ptr [g_raceParticleScratch + 72], esi
        mov dword ptr [g_raceParticleScratch + 76], esi
        mov dword ptr [g_raceParticleScratch + 80], esi
        mov dword ptr [g_raceParticleScratch + 84], esi
        mov dword ptr [g_raceParticleScratch + 56], offset g_raceSmokeFrames
        fld qword ptr [g_skidSpeedThreshold]
        fdiv qword ptr [esp + 0x1c]
        call _ftol
        mov dword ptr [g_raceParticleScratch + 88], eax
        push offset g_raceParticleScratch
        call sub_00434380
        add esp, 4
        /* Second movement/ring path; its x87 retained operands differ from the first path. */
    second_segment_distance:
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fild dword ptr [eax + esi*4 + 0x2f4]
        fild dword ptr [eax + esi*4 + 0x2f0]
        fxch st(1)
        fsubr qword ptr [eax + esi*4 + 0x70]
        fxch st(1)
        fsubr qword ptr [eax + esi*4 + 0x68]
        lea esi, [eax + esi*4]
        fxch st(1)
        fst qword ptr [esp + 0x10]
        fmul st(0), st(0)
        fxch st(1)
        fst qword ptr [esp + 0x24]
        fmul st(0), st(0)
        faddp st(1), st(0)
        fsqrt
        fcomp qword ptr [g_skidSegmentDistance]
        fnstsw ax
        test ah, 0x41
        jne effects_return
        mov eax, dword ptr [g_raceSetting552E58]
        cmp eax, 1
        jne effects_return
        fld qword ptr [esi + 0xf8]
        fadd qword ptr [g_skidHalfPi]
        mov ebx, dword ptr [g_ActiveVehicleIndex]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ebx + ebx*8]
        lea ebx, [ebx + ecx*2]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        fld st(0)
        fcos
        lea ebx, [eax + ebx*4]
        mov eax, dword ptr [ebx]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 8]
        fmul st(1), st(0)
        fld st(1)
        call _ftol
        fxch st(2)
        fsin
        mov ebp, eax
        fmul st(0), st(2)
        fst st(2)
        call _ftol
        fchs
        mov dword ptr [esp + 0x1c], eax
        call _ftol
        fchs
        mov dword ptr [esp + 0x30], eax
        call _ftol
        mov dword ptr [esp + 0x18], eax
        fld qword ptr [esp + 0x10]
        fld qword ptr [esp + 0x24]
        fpatan
        fld qword ptr [esi + 0x110]
        fsin
        fmul qword ptr [g_skidHeightOffset]
        fadd qword ptr [esi + 8]
        call _ftol
        sub eax, dword ptr [esi + 0x2dc]
        mov dword ptr [esp + 0x38], eax
        mov eax, dword ptr [g_skidObjectCursor]
        mov edx, eax
        fadd qword ptr [g_skidHalfPi]
        shl eax, 2
        lea ecx, [eax + eax*2]
        lea edx, [edx + ecx*4]
        mov dword ptr [esp + 0x10], ebp
        lea edi, [edx*4]
        mov dword ptr [g_skidGeometryRecords + edi], 8
        mov dword ptr [g_skidGeometryRecords + edi + 4], 4
        mov eax, dword ptr [ebx]
        shl eax, 4
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        lea edx, [eax + eax*2]
        fild dword ptr [esp + 0x10]
        fild dword ptr [edx + ecx + 4]
        fld st(2)
        fcos
        fstp qword ptr [esp + 0x3c]
        fmul qword ptr [esp + 0x3c]
        fxch st(1)
        fstp qword ptr [esp + 0x10]
        fadd qword ptr [esp + 0x10]
        call _ftol
        fsin
        mov dword ptr [g_skidGeometryRecords + edi + 8], eax
        mov dword ptr [g_skidGeometryRecords + edi + 12], 0
        fild dword ptr [esp + 0x1c]
        fxch st(1)
        fstp qword ptr [esp + 0x44]
        fstp qword ptr [esp + 0x24]
        mov ecx, dword ptr [ebx]
        shl ecx, 4
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x44]
        fadd qword ptr [esp + 0x24]
        call _ftol
        mov dword ptr [g_skidGeometryRecords + edi + 16], eax
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        mov ecx, dword ptr [ebx]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x3c]
        fsubr qword ptr [esp + 0x10]
        call _ftol
        mov dword ptr [g_skidGeometryRecords + edi + 20], eax
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        mov dword ptr [g_skidGeometryRecords + edi + 24], 0
        mov ecx, dword ptr [ebx]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x44]
        fsubr qword ptr [esp + 0x24]
        call _ftol
        mov dword ptr [g_skidGeometryRecords + edi + 28], eax
        fld qword ptr [esi + 0x68]
        mov ebp, dword ptr [esi + 0x2cc]
        call _ftol
        sub ebp, eax
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [g_skidGeometryRecords + edi + 32], ebp
        mov dword ptr [g_skidGeometryRecords + edi + 36], eax
        mov ebp, dword ptr [esi + 0x2e0]
        fld qword ptr [esi + 0x70]
        call _ftol
        sub ebp, eax
        mov dword ptr [g_skidGeometryRecords + edi + 40], ebp
        mov ebp, dword ptr [esi + 0x2d0]
        fld qword ptr [esi + 0x68]
        call _ftol
        sub ebp, eax
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [g_skidGeometryRecords + edi + 44], ebp
        mov dword ptr [g_skidGeometryRecords + edi + 48], eax
        mov ebp, dword ptr [esi + 0x2e4]
        fld qword ptr [esi + 0x70]
        call _ftol
        sub ebp, eax
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        mov dword ptr [g_skidGeometryRecords + edi + 52], ebp
        mov ecx, dword ptr [ebx]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [esp + 0x30]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x3c]
        fxch st(1)
        fstp qword ptr [esp + 0x1c]
        fadd qword ptr [esp + 0x1c]
        call _ftol
        mov dword ptr [g_skidGeometryRecords + edi + 56], eax
        fild dword ptr [esp + 0x18]
        mov dword ptr [g_skidGeometryRecords + edi + 60], 0
        mov ecx, dword ptr [ebx]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl ecx, 4
        fstp qword ptr [esp + 0x30]
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x44]
        fadd qword ptr [esp + 0x30]
        call _ftol
        mov dword ptr [g_skidGeometryRecords + edi + 64], eax
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        mov ecx, dword ptr [ebx]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x3c]
        fsubr qword ptr [esp + 0x1c]
        call _ftol
        mov dword ptr [g_skidGeometryRecords + edi + 68], eax
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        mov dword ptr [g_skidGeometryRecords + edi + 72], 0
        mov ecx, dword ptr [ebx]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x44]
        fsubr qword ptr [esp + 0x30]
        call _ftol
        mov dword ptr [g_skidGeometryRecords + edi + 76], eax
        fld qword ptr [esi + 0x68]
        mov ebx, dword ptr [esi + 0x2d4]
        call _ftol
        sub ebx, eax
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [g_skidGeometryRecords + edi + 80], ebx
        mov dword ptr [g_skidGeometryRecords + edi + 84], eax
        mov ebx, dword ptr [esi + 0x2e8]
        fld qword ptr [esi + 0x70]
        call _ftol
        sub ebx, eax
        mov dword ptr [g_skidGeometryRecords + edi + 88], ebx
        mov ebx, dword ptr [esi + 0x2d8]
        fld qword ptr [esi + 0x68]
        call _ftol
        sub ebx, eax
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [g_skidGeometryRecords + edi + 92], ebx
        mov dword ptr [g_skidGeometryRecords + edi + 96], eax
        mov ebx, dword ptr [esi + 0x2ec]
        fld qword ptr [esi + 0x70]
        mov esi, 0x14
        call _ftol
        sub ebx, eax
        mov eax, 2
        mov dword ptr [g_skidGeometryRecords + edi + 100], ebx
        mov dword ptr [g_skidGeometryRecords + edi + 104], esi
        mov dword ptr [g_skidGeometryRecords + edi + 108], 0
        mov dword ptr [g_skidGeometryRecords + edi + 112], 1
        mov dword ptr [g_skidGeometryRecords + edi + 116], eax
        mov edx, dword ptr [esp + 0x2c]
        mov dword ptr [g_skidGeometryRecords + edi + 120], edx
        mov dword ptr [g_skidGeometryRecords + edi + 124], esi
        mov dword ptr [g_skidGeometryRecords + edi + 128], eax
        mov eax, 5
        mov dword ptr [g_skidGeometryRecords + edi + 132], 1
        mov dword ptr [g_skidGeometryRecords + edi + 136], 3
        mov ecx, 6
        mov dword ptr [g_skidGeometryRecords + edi + 140], edx
        mov dword ptr [g_skidGeometryRecords + edi + 144], esi
        mov dword ptr [g_skidGeometryRecords + edi + 148], 4
        mov dword ptr [g_skidGeometryRecords + edi + 152], eax
        mov dword ptr [g_skidGeometryRecords + edi + 156], ecx
        push 0
        push esi
        mov dword ptr [g_skidGeometryRecords + edi + 160], edx
        push 0
        mov dword ptr [g_skidGeometryRecords + edi + 164], esi
        push 0xc8
        mov dword ptr [g_skidGeometryRecords + edi + 168], ecx
        push 0
        mov dword ptr [g_skidGeometryRecords + edi + 172], eax
        mov eax, dword ptr [g_skidObjectCursor]
        mov ecx, dword ptr [g_pSkidObjectDescriptors]
        mov dword ptr [g_skidGeometryRecords + edi + 176], 7
        shl eax, 5
        mov dword ptr [g_skidGeometryRecords + edi + 180], edx
        add edi, offset g_skidGeometryRecords
        add eax, ecx
        push edi
        push eax
        call Lisa_SetDynamicObjectMesh
        add esp, 0x1c
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4 + 0x68]
        call _ftol
        mov edx, dword ptr [g_skidObjectCursor]
        mov ecx, dword ptr [g_pSkidObjectDescriptors]
        shl edx, 5
        mov dword ptr [edx + ecx + 4], eax
        mov eax, dword ptr [g_ActiveVehicleIndex]
        mov ecx, eax
        shl eax, 8
        add eax, ecx
        lea edx, [eax + eax*8]
        lea eax, [ecx + edx*2]
        mov ecx, dword ptr [g_pGameRacerStates]
        fld qword ptr [ecx + eax*4 + 0x110]
        fsin
        lea eax, [ecx + eax*4]
        fmul qword ptr [g_skidHeightOffset]
        fld qword ptr [eax + 8]
        call _ftol
        mov dword ptr [esp + 0x18], eax
        fild dword ptr [esp + 0x18]
        faddp st(1), st(0)
        call _ftol
        mov edx, dword ptr [g_skidObjectCursor]
        shl edx, 5
        mov ecx, dword ptr [g_pSkidObjectDescriptors]
        mov dword ptr [edx + ecx + 8], eax
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ecx
        shl ecx, 8
        add ecx, eax
        lea edx, [ecx + ecx*8]
        lea ebx, [eax + edx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + ebx*4 + 0x70]
        call _ftol
        mov edx, dword ptr [g_skidObjectCursor]
        mov ecx, dword ptr [g_pSkidObjectDescriptors]
        shl edx, 5
        mov dword ptr [edx + ecx + 0xc], eax
        mov eax, dword ptr [g_skidObjectCursor]
        shl eax, 5
        mov ecx, dword ptr [g_pSkidObjectDescriptors]
        mov dword ptr [eax + ecx + 0x10], 0
        mov eax, dword ptr [g_skidObjectCursor]
        mov ecx, dword ptr [g_pSkidObjectDescriptors]
        shl eax, 5
        mov dword ptr [eax + ecx + 0x14], 0
        mov ecx, dword ptr [g_skidObjectCursor]
        mov eax, dword ptr [g_pSkidObjectDescriptors]
        shl ecx, 5
        mov dword ptr [ecx + eax + 0x18], 0
        mov eax, dword ptr [g_skidObjectCursor]
        mov ecx, dword ptr [g_pSkidObjectDescriptors]
        shl eax, 5
        add eax, ecx
        push eax
        mov ecx, dword ptr [eax + 0x1c]
        test ecx, ecx
        je second_move_object
        call Lisa_UpdateObjectSpatialGrid
        add esp, 4
        test eax, eax
        je second_advance_cursor
        push offset g_skidSecondMoveError
        call Log_Printf
        jmp second_move_cleanup
    second_move_object:
        call Lisa_MoveDynamicObject
    second_move_cleanup:
        add esp, 4
    second_advance_cursor:
        mov eax, dword ptr [g_skidObjectCursor]
        inc eax
        mov dword ptr [g_skidObjectCursor], eax
        cmp eax, 0x2bc
        jl second_save_corners
        mov dword ptr [g_skidObjectCursor], 0
        /* Second pair: save corners after publishing and wrapping the ring cursor. */
    second_save_corners:
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + esi*4 + 0x110]
        fsin
        lea esi, [eax + esi*4]
        fmul qword ptr [g_skidHeightOffset]
        fadd qword ptr [esi + 8]
        call _ftol
        mov dword ptr [esi + 0x2dc], eax
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        mov edx, dword ptr [g_pGameRacerStates]
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        lea esi, [edx + esi*4]
        lea edx, [ecx + ecx*8]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov ecx, dword ptr [eax + ecx*4]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x3c]
        fadd qword ptr [esp + 0x10]
        call _ftol
        fld qword ptr [esi + 0x68]
        mov edi, eax
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2cc], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov ecx, dword ptr [eax + ecx*4]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x44]
        fadd qword ptr [esp + 0x24]
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x70]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2e0], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov ecx, dword ptr [eax + ecx*4]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x3c]
        fsubr qword ptr [esp + 0x10]
        call _ftol
        fld qword ptr [esi + 0x68]
        mov edi, eax
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2d0], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul qword ptr [esp + 0x44]
        fsubr qword ptr [esp + 0x24]
        call _ftol
        fld qword ptr [esi + 0x70]
        mov edi, eax
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2e4], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea esi, [eax + esi*4]
        lea edx, [ecx + ecx*8]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [g_pGamePlayers]
        mov ecx, dword ptr [eax + ecx*4]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x3c]
        fadd qword ptr [esp + 0x1c]
        call _ftol
        fld qword ptr [esi + 0x68]
        mov edi, eax
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2d4], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul qword ptr [esp + 0x44]
        fadd qword ptr [esp + 0x30]
        call _ftol
        fld qword ptr [esi + 0x70]
        mov edi, eax
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2e8], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov ecx, dword ptr [eax + ecx*4]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x3c]
        fsubr qword ptr [esp + 0x1c]
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x68]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2d8], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov ecx, dword ptr [eax + ecx*4]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul qword ptr [esp + 0x44]
        fsubr qword ptr [esp + 0x30]
        call _ftol
        fld qword ptr [esi + 0x70]
        mov edi, eax
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2ec], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        fld qword ptr [eax + esi*4 + 0x68]
        lea esi, [eax + esi*4]
        call _ftol
        mov dword ptr [esi + 0x2f0], eax
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        mov edx, dword ptr [g_pGameRacerStates]
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        lea esi, [edx + esi*4]
        fld qword ptr [esi + 0x70]
        call _ftol
        pop ebp
        mov dword ptr [esi + 0x2f4], eax
        pop edi
        pop esi
        pop ebx
        add esp, 0x3c
        ret
        /* Second activation initializes its own corner history, then returns. */
    second_begin_skid:
        fld qword ptr [ebx + 0xf8]
        fadd qword ptr [g_skidHalfPi]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        mov eax, dword ptr [g_pGamePlayers]
        lea edx, [ecx + ecx*8]
        fld st(0)
        fcos
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        shl eax, 4
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 8]
        fmul st(1), st(0)
        fld st(1)
        call _ftol
        fxch st(2)
        fsin
        mov esi, eax
        fmul st(0), st(2)
        fst st(2)
        call _ftol
        fchs
        mov edi, eax
        call _ftol
        fchs
        mov dword ptr [esp + 0x30], eax
        call _ftol
        mov dword ptr [esp + 0x18], eax
        fild dword ptr [ebx + 0x2f4]
        fild dword ptr [ebx + 0x2f0]
        fxch st(1)
        fsubr qword ptr [ebx + 0x70]
        fxch st(1)
        fsubr qword ptr [ebx + 0x68]
        mov dword ptr [ebp], 1
        mov ebx, dword ptr [g_ActiveVehicleIndex]
        mov edx, dword ptr [g_pGameRacerStates]
        fpatan
        mov eax, ebx
        shl ebx, 8
        add ebx, eax
        lea ecx, [ebx + ebx*8]
        lea ebx, [eax + ecx*2]
        lea ebx, [edx + ebx*4]
        fld qword ptr [ebx + 0x110]
        fsin
        fmul qword ptr [g_skidHeightOffset]
        fadd qword ptr [ebx + 8]
        call _ftol
        mov dword ptr [ebx + 0x2dc], eax
        mov ebx, dword ptr [g_ActiveVehicleIndex]
        mov eax, ebx
        mov edx, dword ptr [g_pGameRacerStates]
        fadd qword ptr [g_skidHalfPi]
        shl ebx, 8
        mov dword ptr [esp + 0x10], esi
        add ebx, eax
        lea ecx, [ebx + ebx*8]
        lea ebx, [eax + ecx*2]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        lea ebx, [edx + ebx*4]
        lea edx, [ecx + ecx*8]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov ecx, dword ptr [eax + ecx*4]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [esp + 0x10]
        fild dword ptr [edx + eax + 4]
        fld st(2)
        fcos
        fmul st(1), st(0)
        fxch st(1)
        fadd st(0), st(2)
        call _ftol
        mov esi, eax
        fld qword ptr [ebx + 0x68]
        call _ftol
        add esi, eax
        mov dword ptr [ebx + 0x2cc], esi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        fxch st(2)
        fsin
        add esi, eax
        mov dword ptr [esp + 0x10], edi
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        lea esi, [eax + esi*4]
        lea edx, [ecx + ecx*8]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        shl eax, 4
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        lea edx, [eax + eax*2]
        fild dword ptr [esp + 0x10]
        fild dword ptr [edx + ecx + 4]
        fmul st(0), st(2)
        fadd st(0), st(1)
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x70]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2e0], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov ecx, dword ptr [eax + ecx*4]
        mov eax, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl ecx, 4
        lea edx, [ecx + ecx*2]
        fild dword ptr [edx + eax + 4]
        fmul st(0), st(4)
        fsubr st(0), st(3)
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x68]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2d0], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmul st(0), st(2)
        fsubp st(1), st(0)
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x70]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2e4], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [esp + 0x30]
        fild dword ptr [edx + ecx + 4]
        fmul st(0), st(4)
        fadd st(0), st(1)
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x68]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2d4], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [esp + 0x18]
        fild dword ptr [edx + ecx + 4]
        fmul st(0), st(3)
        fadd st(0), st(1)
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x70]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2e8], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fxch st(4)
        fimul dword ptr [edx + ecx + 4]
        fsubp st(1), st(0)
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x68]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2d8], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        mov ecx, dword ptr [g_ActiveVehicleIndex]
        nop
        lea edx, [ecx + ecx*8]
        lea esi, [eax + esi*4]
        mov eax, dword ptr [g_pGamePlayers]
        lea ecx, [ecx + edx*2]
        mov eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [g_pRaceWheelModelGeometry563DA4]
        shl eax, 4
        lea edx, [eax + eax*2]
        fild dword ptr [edx + ecx + 4]
        fmulp st(1), st(0)
        fsubp st(2), st(0)
        fxch st(1)
        call _ftol
        mov edi, eax
        fld qword ptr [esi + 0x70]
        call _ftol
        add edi, eax
        mov dword ptr [esi + 0x2ec], edi
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        mov eax, dword ptr [g_pGameRacerStates]
        lea esi, [eax + esi*4]
        fld qword ptr [esi + 0x68]
        call _ftol
        mov dword ptr [esi + 0x2f0], eax
        mov esi, dword ptr [g_ActiveVehicleIndex]
        mov eax, esi
        mov edx, dword ptr [g_pGameRacerStates]
        shl esi, 8
        add esi, eax
        lea ecx, [esi + esi*8]
        lea esi, [eax + ecx*2]
        lea esi, [edx + esi*4]
        fld qword ptr [esi + 0x70]
        call _ftol
        fstp st(0)
        mov dword ptr [esi + 0x2f4], eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x3c
        ret
    second_stop_skid:
        mov dword ptr [ebx + 0x29c], 0
    effects_return:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x3c
        ret
    }
}
