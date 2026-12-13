/* Windows chase-camera update; original source filename unknown. */
#include "race_chase_camera.h"
#include "race.h"
#include "platform.h"
#include "crt_float_to_integer.h"
#include <stddef.h>
#include <math.h>
/* Pinned VC4.2 expands these to FSIN/FCOS without narrowing the argument. */
#pragma intrinsic(sin, cos)

const volatile double g_chaseNegativeHalf = -0.5; /* VA 0x0047A6E0 */
const volatile double g_chaseHalf = 0.5; /* VA 0x0047A6E8 */
const volatile double g_chasePi = 3.1415926535898; /* VA 0x0047A6F0 */
const volatile double g_chaseDecay = 0.98; /* VA 0x0047A6F8 */
const volatile double g_chaseRollTarget = 150.0; /* VA 0x0047A700 */
const volatile double g_chaseRollRate = 0.03333333333333333; /* VA 0x0047A708 */
const volatile double g_chaseTwoPi = 6.2831853071796; /* VA 0x0047A710 */
const volatile double g_chaseNegativePi = -3.1415926535898; /* VA 0x0047A718 */
const volatile double g_chaseAngleRate = -0.125; /* VA 0x0047A720 */
const volatile double g_chaseAngleScale = -572.957795130822; /* VA 0x0047A728 */
const volatile double g_chaseAngleOrigin = 900.0; /* VA 0x0047A730 */
const volatile double g_chaseFullTurn = 3600.0; /* VA 0x0047A738 */
const volatile double g_chaseLastAngle = 3599.0; /* VA 0x0047A740 */
const volatile double g_chaseHalfPi = 1.5707963267949; /* VA 0x0047A748 */
const volatile double g_chaseTwo = 2.0; /* VA 0x0047A750 */
const volatile double g_chaseOne = 1.0; /* VA 0x0047A758 */
const volatile double g_chaseLookaheadScale = 50.0; /* VA 0x0047A760 */
const volatile double g_chasePitchScale = 114.59155902616439; /* VA 0x0047A768 */
const volatile double g_chaseNegativeFullTurn = -3600.0; /* VA 0x0047A770 */
const volatile double g_chaseThree = 3.0; /* VA 0x0047A778 */
const volatile double g_chaseThird = 0.3333333333333333; /* VA 0x0047A780 */
const volatile double g_chaseNegativeThird = -0.3333333333333333; /* VA 0x0047A788 */
const volatile double g_chaseNegativeTwo = -2.0; /* VA 0x0047A790 */
const volatile double g_chaseHeightFloor = 200.0; /* VA 0x0047A798 */
const volatile double g_chaseDistanceTarget = 400.0; /* VA 0x0047A7A0 */
const volatile double g_chaseDistanceRate = 0.1; /* VA 0x0047A7A8 */

#pragma pack(push, 1)
typedef union ChaseDouble {
    double value;
    struct { uint32_t low, high; } words;
} ChaseDouble;
typedef struct ChaseConfig {
    ChaseDouble height;                   /* +00 */
    double yaw;                           /* +08 */
    uint8_t opaque10[0x18];
    double reverse_yaw;                   /* +28 */
    double roll_offset;                   /* +30 */
    uint8_t opaque38[0x10];
    double smoothing_offset;              /* +48 */
    int32_t minimum_height, distance;      /* +50,54 */
    uint8_t opaque58[0x10];
    double converted_yaw, converted_reverse_yaw; /* +68,70 */
    double target_x;                      /* +78 */
    ChaseDouble target_y;                 /* +80 */
    double target_z, reverse_x;           /* +88,90 */
    ChaseDouble reverse_y;                /* +98 */
    double reverse_z;                     /* +A0 */
    ChaseDouble target_yaw, target_pitch; /* +A8,B0 */
    double target_reverse_yaw;            /* +B8 */
    double terrain_offset;                /* +C0 */
} ChaseConfig;
typedef struct ChaseRacer {
    double x;
    ChaseDouble y;
    double z;
    uint8_t opaque18[0xE0];
    ChaseDouble yaw;
    uint8_t opaque100[0x10];
    ChaseDouble pitch;
    double velocity_delta;
    uint8_t opaque120[0x150];
    int32_t state270;
    uint8_t opaque274[0xE0];
    int32_t state354, state358, state35c;
    uint8_t opaque360[4];
    int32_t road_index;
    uint8_t opaque368[4];
    int32_t road_mode;
    uint8_t opaque370[0x1B8];
    int32_t special;
    uint8_t opaque52c[0x28];
    int32_t pitch_frozen;
    uint8_t opaque558[0xAC];
    int32_t special_state;
} ChaseRacer;
typedef struct ChaseRoad {
    int32_t forward_segment;
    ChaseDouble forward_angle;
    int32_t reverse_segment;
    ChaseDouble reverse_angle;
} ChaseRoad;
#pragma pack(pop)
typedef char ChaseDouble8[(sizeof(ChaseDouble) == 8) ? 1 : -1];
typedef char ChaseWord4[(sizeof(uint32_t) == 4) ? 1 : -1];
typedef char ChaseConfig200[(sizeof(ChaseConfig) == 200) ? 1 : -1];
typedef char ChaseRoad24[(sizeof(ChaseRoad) == 24) ? 1 : -1];
#define CHASE_OFFSET(type, field, offset) \
    typedef char type##_##field[(offsetof(type, field) == offset) ? 1 : -1]
CHASE_OFFSET(ChaseConfig, height, 0);
CHASE_OFFSET(ChaseConfig, yaw, 8);
CHASE_OFFSET(ChaseConfig, reverse_yaw, 0x28);
CHASE_OFFSET(ChaseConfig, roll_offset, 0x30);
CHASE_OFFSET(ChaseConfig, smoothing_offset, 0x48);
CHASE_OFFSET(ChaseConfig, minimum_height, 0x50);
CHASE_OFFSET(ChaseConfig, distance, 0x54);
CHASE_OFFSET(ChaseConfig, converted_yaw, 0x68);
CHASE_OFFSET(ChaseConfig, converted_reverse_yaw, 0x70);
CHASE_OFFSET(ChaseConfig, target_x, 0x78);
CHASE_OFFSET(ChaseConfig, target_y, 0x80);
CHASE_OFFSET(ChaseConfig, target_z, 0x88);
CHASE_OFFSET(ChaseConfig, reverse_x, 0x90);
CHASE_OFFSET(ChaseConfig, reverse_y, 0x98);
CHASE_OFFSET(ChaseConfig, reverse_z, 0xA0);
CHASE_OFFSET(ChaseConfig, target_yaw, 0xA8);
CHASE_OFFSET(ChaseConfig, target_pitch, 0xB0);
CHASE_OFFSET(ChaseConfig, target_reverse_yaw, 0xB8);
CHASE_OFFSET(ChaseConfig, terrain_offset, 0xC0);
CHASE_OFFSET(ChaseRacer, y, 8);
CHASE_OFFSET(ChaseRacer, z, 0x10);
CHASE_OFFSET(ChaseRacer, yaw, 0xF8);
CHASE_OFFSET(ChaseRacer, pitch, 0x110);
CHASE_OFFSET(ChaseRacer, velocity_delta, 0x118);
CHASE_OFFSET(ChaseRacer, state270, 0x270);
CHASE_OFFSET(ChaseRacer, state354, 0x354);
CHASE_OFFSET(ChaseRacer, state358, 0x358);
CHASE_OFFSET(ChaseRacer, state35c, 0x35C);
CHASE_OFFSET(ChaseRacer, road_index, 0x364);
CHASE_OFFSET(ChaseRacer, road_mode, 0x36C);
CHASE_OFFSET(ChaseRacer, special, 0x528);
CHASE_OFFSET(ChaseRacer, pitch_frozen, 0x554);
CHASE_OFFSET(ChaseRacer, special_state, 0x604);
CHASE_OFFSET(ChaseRoad, forward_angle, 4);
CHASE_OFFSET(ChaseRoad, reverse_segment, 12);
CHASE_OFFSET(ChaseRoad, reverse_angle, 16);
#undef CHASE_OFFSET

/* DWORD arithmetic preserves the native unchecked index and address wrapping. */
#define CHASE_CONFIG() ((volatile ChaseConfig *)(uintptr_t)( \
    (uint32_t)(uintptr_t)g_pVehicleConfigs + (uint32_t)g_ActiveVehicleIndex * 200u))
#define CHASE_RACER() ((volatile ChaseRacer *)(uintptr_t)( \
    (uint32_t)(uintptr_t)g_pGameRacerStates + (uint32_t)g_ActiveVehicleIndex * 0x484Cu))
#define CHASE_ROAD(index) ((volatile ChaseRoad *)(uintptr_t)( \
    (uint32_t)(uintptr_t)*(void * volatile *)&g_pTrackRoadSequence + (index) * 24u))

/* @original sub_0043C910 (IGN_WIN.EXE @ 0x0043C910, original source unknown)
 * C intrinsics retain FSIN/FCOS. The final private ftol expression retains
 * native operand order; VC4.2 otherwise reassociates it (see evidence).
 * See windows_race_chase_camera_matching.md for evidence and remaining differences.
 */
void sub_0043C910(void)
{
    volatile ChaseConfig *cfg;
    volatile ChaseRacer *racer;
    volatile ChaseRoad *road;
    ChaseDouble work;
    volatile double divisor, vertical_divisor, lookahead;
    uint32_t road_index, absolute_index;
    int32_t terrain_class;

    divisor = (0.0 > g_RaceTimer_P2) ? 10.0 : 25.0;
    racer = CHASE_RACER();
    if (racer->special == 0 || racer->special_state == 1) {
        cfg = CHASE_CONFIG();
        cfg->target_x = cos(cfg->yaw) * (double)cfg->distance * g_chaseNegativeHalf + racer->x;
        racer = CHASE_RACER(); cfg = CHASE_CONFIG();
        cfg->target_y.words.high = racer->y.words.high;
        cfg->target_y.words.low = racer->y.words.low;
        cfg = CHASE_CONFIG(); racer = CHASE_RACER();
        cfg->target_z = sin(cfg->yaw) * (double)cfg->distance * g_chaseNegativeHalf + racer->z;
        racer = CHASE_RACER(); cfg = CHASE_CONFIG();
        cfg->target_yaw.words.high = racer->yaw.words.high;
        cfg->target_yaw.words.low = racer->yaw.words.low;
        cfg = CHASE_CONFIG(); racer = CHASE_RACER();
        if (racer->pitch_frozen == 0) {
            cfg->target_pitch.words.high = racer->pitch.words.high;
            cfg->target_pitch.words.low = racer->pitch.words.low;
        }
        cfg = CHASE_CONFIG(); racer = CHASE_RACER();
        cfg->reverse_x = cos(cfg->yaw) * (double)cfg->distance * g_chaseHalf + racer->x;
        racer = CHASE_RACER(); cfg = CHASE_CONFIG();
        cfg->reverse_y.words.high = racer->y.words.high;
        cfg->reverse_y.words.low = racer->y.words.low;
        cfg = CHASE_CONFIG(); racer = CHASE_RACER();
        cfg->reverse_z = sin(cfg->yaw) * (double)cfg->distance * g_chaseHalf + racer->z;
        racer = CHASE_RACER(); cfg = CHASE_CONFIG();
        cfg->target_reverse_yaw = racer->yaw.value + g_chasePi;
    }
    racer = CHASE_RACER(); cfg = CHASE_CONFIG();
    if (racer->state354 == 0 && racer->state358 == 0 && racer->state35c == 0) {
        cfg->roll_offset = cfg->roll_offset * g_chaseDecay;
    } else {
        cfg->roll_offset = (g_chaseRollTarget - cfg->roll_offset) * g_chaseRollRate + cfg->roll_offset;
    }
    cfg = CHASE_CONFIG();
    work.value = cfg->yaw - cfg->target_yaw.value;
    if (work.value > g_chasePi) work.value -= g_chaseTwoPi;
    if (work.value < g_chaseNegativePi) work.value += g_chaseTwoPi;
    cfg->yaw = work.value * g_chaseAngleRate + cfg->yaw;
    cfg = CHASE_CONFIG();
    if (cfg->yaw >= g_chaseTwoPi) cfg->yaw -= g_chaseTwoPi;
    cfg = CHASE_CONFIG();
    if (cfg->yaw <= 0.0) cfg->yaw += g_chaseTwoPi;
    cfg = CHASE_CONFIG();
    cfg->converted_yaw = cfg->yaw * g_chaseAngleScale + g_chaseAngleOrigin;
    cfg = CHASE_CONFIG();
    if (cfg->converted_yaw < 0.0) cfg->converted_yaw += g_chaseFullTurn;
    cfg = CHASE_CONFIG();
    if (cfg->converted_yaw > g_chaseLastAngle) cfg->converted_yaw -= g_chaseFullTurn;
    cfg = CHASE_CONFIG();
    work.value = cfg->reverse_yaw - cfg->target_reverse_yaw;
    if (work.value > g_chasePi) work.value -= g_chaseTwoPi;
    if (work.value < g_chaseNegativePi) work.value += g_chaseTwoPi;
    cfg->reverse_yaw = work.value * g_chaseAngleRate + cfg->reverse_yaw;
    cfg = CHASE_CONFIG();
    if (cfg->reverse_yaw >= g_chaseTwoPi) cfg->reverse_yaw -= g_chaseTwoPi;
    cfg = CHASE_CONFIG();
    if (cfg->reverse_yaw <= 0.0) cfg->reverse_yaw += g_chaseTwoPi;
    cfg = CHASE_CONFIG();
    cfg->converted_reverse_yaw = cfg->reverse_yaw * g_chaseAngleScale + g_chaseAngleOrigin;
    cfg = CHASE_CONFIG();
    if (cfg->converted_reverse_yaw < 0.0) cfg->converted_reverse_yaw += g_chaseFullTurn;
    cfg = CHASE_CONFIG();
    if (cfg->converted_reverse_yaw > g_chaseLastAngle) cfg->converted_reverse_yaw -= g_chaseFullTurn;

    racer = CHASE_RACER();
    road_index = (uint32_t)racer->road_index;
    absolute_index = (int32_t)road_index < 0 ? 0u - road_index : road_index;
    road = CHASE_ROAD(absolute_index);
    if (racer->road_mode == 3) {
        work.value = (road->forward_angle.value + road->reverse_angle.value) * g_chaseHalf;
    } else if ((int32_t)road_index < 0) {
        work.words.high = road->reverse_angle.words.high;
        work.words.low = road->reverse_angle.words.low;
    } else {
        work.words.high = road->forward_angle.words.high;
        work.words.low = road->forward_angle.words.low;
    }
    if (racer->special == 0) {
        cfg = CHASE_CONFIG();
        lookahead = (cos(((cfg->yaw - work.value) - g_chaseHalfPi) * g_chaseTwo + g_chasePi) + g_chaseOne) * g_chaseLookaheadScale;
    } else {
        lookahead = 0.0;
    }
    if (racer->state35c == 0) {
        work.value = CHASE_CONFIG()->target_pitch.value * g_chasePitchScale;
    } else {
        work.value = 0.0;
    }
    cfg = CHASE_CONFIG();
    if (cfg->smoothing_offset > g_chaseFullTurn || cfg->smoothing_offset < g_chaseNegativeFullTurn) {
        g_CameraShakeActive = 0;
    }
    cfg->smoothing_offset = (((cfg->height.value - (double)cfg->minimum_height - cfg->target_y.value) *
        g_chaseHalf + lookahead * g_chaseThree + work.value) - cfg->smoothing_offset) / divisor + cfg->smoothing_offset;
    racer = CHASE_RACER();
    /* Native dead comparison still reads these live state cells. */
    if (racer->state270 != 0) (void)(racer->special == 1);
    vertical_divisor = 10.0;
    if (!(0.0 > g_RaceTimer_P2)) vertical_divisor = divisor;
    road_index = (uint32_t)racer->road_index;
    absolute_index = (int32_t)road_index < 0 ? 0u - road_index : road_index;
    road = CHASE_ROAD(absolute_index);
    terrain_class = (int32_t)road_index < 0 ? road->reverse_segment : road->forward_segment;
    terrain_class = *(volatile int32_t *)(uintptr_t)((uint32_t)(uintptr_t)g_TrackSegmentTable +
        (uint32_t)terrain_class * 12u + 4u);
    if (terrain_class < 1) work.value = 0.0;
    else if (terrain_class < 11) work.value = (double)(terrain_class * -50);
    else if (terrain_class > 10 && terrain_class < 21) work.value = (double)((terrain_class * 5 - 50) * 10);
    /* Classes >=21 deliberately retain the pitch contribution in work. */
    cfg = CHASE_CONFIG();
    if (cfg->terrain_offset < work.value) {
        cfg->terrain_offset = racer->velocity_delta * g_chaseThird + cfg->terrain_offset;
    }
    cfg = CHASE_CONFIG();
    if (cfg->terrain_offset > work.value) {
        cfg->terrain_offset = CHASE_RACER()->velocity_delta * g_chaseNegativeThird + cfg->terrain_offset;
    }
    cfg = CHASE_CONFIG();
    cfg->height.value = ((double)cfg->minimum_height -
        ((lookahead * g_chaseNegativeTwo - cfg->target_y.value) + cfg->terrain_offset + cfg->height.value)) /
        vertical_divisor + cfg->height.value;
    cfg = CHASE_CONFIG();
    work.value = cfg->target_y.value + g_chaseHeightFloor;
    if (cfg->height.value < work.value) {
        cfg->height.words.high = work.words.high;
        cfg->height.words.low = work.words.low;
    }
    cfg = CHASE_CONFIG();
    /* Keep (400 - 2*lookahead) - old_distance in that order, and retain
     * the exact FILD old_distance beneath the rounded expression. */
    __asm {
        mov eax, cfg
        fld lookahead
        fmul g_chaseNegativeTwo
        fadd g_chaseDistanceTarget
        fild dword ptr [eax + 54h]
        fsub st(1), st(0)
        fxch st(1)
        fmul g_chaseDistanceRate
        faddp st(1), st(0)
    }
    cfg->distance = (int32_t)_ftol();
}
