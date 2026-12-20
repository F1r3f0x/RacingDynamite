/* Windows road construction; original source filename unknown. */
#include "race_road_sequence.h"
#include "race.h"
#include "menu.h"
#include "mem.h"
#include <math.h>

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

#define ROAD_PLC_COUNT() (*(const int32_t *)g_pActivePLC)
#define ROAD_PLCS()      ((RoadPlacement *)((uint8_t *)g_pActivePLC + 4))
#define ROAD_MESH(word)  ((int32_t *)g_pActiveMSH + (word))

#define ROAD_IS_NAN_BITS(u0, u1) \
    ((((u1) & 0x7ff00000u) == 0x7ff00000u) && (((u1) & 0x000fffffu) != 0 || (u0) != 0))
#define ROAD_LT_OR_UNORD(a, b) \
    ((cmp_a.d = (a)), (cmp_b.d = (b)), \
     (ROAD_IS_NAN_BITS(cmp_a.u[0], cmp_a.u[1]) || ROAD_IS_NAN_BITS(cmp_b.u[0], cmp_b.u[1]) || (cmp_a.d < cmp_b.d)))

#define ROAD_COMPUTE_ANGLE(from_idx, to_idx, out_angle) \
    do { \
        const RoadPlacement *a_p0 = &ROAD_PLCS()[(from_idx)]; \
        const RoadPlacement *a_p1 = &ROAD_PLCS()[(to_idx)]; \
        double a_dx = (double)(a_p0->x - a_p1->x); \
        double a_dz = (double)(a_p0->z - a_p1->z); \
        double a_val = -atan2(a_dx, a_dz); \
        if (ROAD_LT_OR_UNORD(a_val, g_roadAngleZero)) { \
            a_val += g_roadAngleTurn; \
        } \
        if (!ROAD_LT_OR_UNORD(a_val, g_roadAngleTurn)) { \
            a_val -= g_roadAngleTurn; \
        } \
        (out_angle) = a_val; \
    } while (0)

#define ROAD_SET_DOUBLE_BITS(dst, lo, hi) \
    do { \
        volatile uint32_t *db_p = (volatile uint32_t *)&(dst); \
        db_p[0] = (lo); \
        db_p[1] = (hi); \
    } while (0)

#define ROAD_DIST_INIT(best_var) \
    do { \
        volatile union { double d; uint32_t u[2]; } init_d; \
        init_d.u[0] = 0xfc000000u; \
        init_d.u[1] = 0x4197d783u; \
        (best_var) = init_d.d; \
    } while (0)

#define ROAD_DIST_CALC(from_idx, to_idx, out_dist) \
    do { \
        const RoadPlacement *d_p0 = &ROAD_PLCS()[(from_idx)]; \
        const RoadPlacement *d_p1 = &ROAD_PLCS()[(to_idx)]; \
        double d_x = (double)(d_p0->x - d_p1->x); \
        double d_y = (double)((d_p0->y - d_p1->y) * 2); \
        double d_z = (double)(d_p0->z - d_p1->z); \
        (out_dist) = sqrt(d_x * d_x + d_y * d_y + d_z * d_z); \
    } while (0)

/* @original Race_BuildRoadSequence (IGN_WIN.EXE @ 0x00416250, original source unknown)
 * Pure C behavioral port; preserves vertex shift/unshift ordering, face
 * centroid fallback rules, doubled Y distance metric, split-rail reverse
 * sequencing, jump/bridge pairs, and original angle normalization. */
int32_t Race_BuildRoadSequence(void)
{
    RoadVisited visited;
    volatile union {
        double d;
        uint32_t u[2];
    } cmp_a, cmp_b;
    int32_t count;
    int32_t i, v;
    int32_t road_count = 0;
    int32_t type0_idx = 0;
    int32_t cur_idx = 0;
    int32_t next_idx = 0;
    int32_t out_idx = 1;
    int32_t step = 0;
    double angle;
    RaceRoadAngle angle_bits;
    volatile RaceRoadPlacementIndex *lookup;
    RoadSequence *seq;

    /* Pass 1: temporarily shift/unshift type-300 meshes. */
    count = ROAD_PLC_COUNT();
    for (i = 0; i < count; ++i) {
        RoadPlacement *p = &ROAD_PLCS()[i];
        if (p->type == 0x12c) {
            int32_t *mesh = ROAD_MESH(p->mesh_word);
            int32_t vcnt = mesh[0];
            for (v = 0; v < vcnt; ++v) {
                int32_t *m = ROAD_MESH(ROAD_PLCS()[i].mesh_word + v * 3);
                m[2] += ROAD_PLCS()[i].x;
                m[3] -= ROAD_PLCS()[i].y;
                m[4] += ROAD_PLCS()[i].z;
            }
            for (v = 0; v < vcnt; ++v) {
                int32_t *m = ROAD_MESH(ROAD_PLCS()[i].mesh_word + v * 3);
                m[2] -= ROAD_PLCS()[i].x;
                m[3] += ROAD_PLCS()[i].y;
                m[4] -= ROAD_PLCS()[i].z;
            }
        }
        count = ROAD_PLC_COUNT();
    }

    g_roadPlacementLookup553784 = (volatile RaceRoadPlacementIndex *)Mem_Calloc(g_variable55307C, 0x4650);
    g_pTrackRoadSequence = (void *)Mem_Calloc(g_variable55307C, 0x8ca0);

    /* Pass 2: recenter placements with type <= 50 using triangle face centroids. */
    count = ROAD_PLC_COUNT();
    for (i = 0; i < count; ++i) {
        RoadPlacement *p = &ROAD_PLCS()[i];
        if (p->type <= 50) {
            uint32_t mesh_word = p->mesh_word;
            int32_t *mesh = ROAD_MESH(mesh_word);
            int32_t vcnt = mesh[0];
            int32_t fcnt = mesh[1];
            int32_t faces_off = mesh_word + 2 + vcnt * 3;
            int32_t sum_x = 0, sum_y = 0, sum_z = 0;
            int32_t used = 0;
            int32_t f;

            for (v = 0; v < vcnt; ++v) {
                int32_t *m = ROAD_MESH(ROAD_PLCS()[i].mesh_word + v * 3);
                m[2] += ROAD_PLCS()[i].x;
                m[3] -= ROAD_PLCS()[i].y;
                m[4] += ROAD_PLCS()[i].z;
            }

            /* Tier 1: faces whose (tex_word >> 16) < 40 gives %10 in {0..4, 6}, or >= 40. */
            for (f = 0; f < fcnt; ++f) {
                int32_t *face = (int32_t *)((uint8_t *)ROAD_MESH(faces_off) + f * 0x2c);
                int32_t mat = (int32_t)((uint32_t)face[0] >> 16);
                if (mat < 40) {
                    mat %= 10;
                }
                if (mat < 5 || mat == 6) {
                    int32_t k;
                    for (k = 1; k <= 3; ++k) {
                        int32_t *vt = ROAD_MESH(mesh_word + face[k] * 3);
                        sum_x += vt[2];
                        sum_y += vt[3];
                        sum_z += vt[4];
                    }
                    used += 3;
                }
            }

            /* Tier 2: fallback to all faces with (tex_word >> 16) < 40. */
            if (used == 0) {
                sum_x = 0;
                sum_y = 0;
                sum_z = 0;
                for (f = 0; f < fcnt; ++f) {
                    int32_t *face = (int32_t *)((uint8_t *)ROAD_MESH(faces_off) + f * 0x2c);
                    uint32_t mat = (uint32_t)face[0] >> 16;
                    if (mat < 40u) {
                        int32_t k;
                        for (k = 1; k <= 3; ++k) {
                            int32_t *vt = ROAD_MESH(mesh_word + face[k] * 3);
                            sum_x += vt[2];
                            sum_y += vt[3];
                            sum_z += vt[4];
                        }
                        used += 3;
                    }
                }
            }

            /* Tier 3: fallback to all faces. */
            if (used == 0) {
                sum_x = 0;
                sum_y = 0;
                sum_z = 0;
                used = fcnt * 3;
                for (f = 0; f < fcnt; ++f) {
                    int32_t *face = (int32_t *)((uint8_t *)ROAD_MESH(faces_off) + f * 0x2c);
                    int32_t k;
                    for (k = 1; k <= 3; ++k) {
                        int32_t *vt = ROAD_MESH(mesh_word + face[k] * 3);
                        sum_x += vt[2];
                        sum_y += vt[3];
                        sum_z += vt[4];
                    }
                }
            }

            p = &ROAD_PLCS()[i];
            p->x = sum_x / used;
            p->y = sum_y / used;
            p->z = sum_z / used;

            for (v = 0; v < vcnt; ++v) {
                int32_t *m = ROAD_MESH(ROAD_PLCS()[i].mesh_word + v * 3);
                m[2] -= ROAD_PLCS()[i].x;
                m[3] += ROAD_PLCS()[i].y;
                m[4] -= ROAD_PLCS()[i].z;
            }

            if (ROAD_PLCS()[i].type < 50 && ROAD_PLCS()[i].type != 8) {
                ++road_count;
            }
        }
        count = ROAD_PLC_COUNT();
    }

    for (i = 0; i < 375; ++i) {
        visited.words[i] = 0;
    }

    lookup = g_roadPlacementLookup553784;
    for (i = 0; i < 1500; ++i) {
        *(volatile int32_t *)((volatile uint8_t *)lookup + i * 12) = 10000;
    }

    /* Locate starting type-0 and type-1 placements (original unchecked scans). */
    while (ROAD_PLCS()[type0_idx].type != 0) {
        ++type0_idx;
    }
    while (ROAD_PLCS()[cur_idx].type != 1) {
        ++cur_idx;
    }

    ROAD_COMPUTE_ANGLE(type0_idx, cur_idx, angle);
    *(double *)&angle_bits = angle;
    visited.bytes[type0_idx] = 1;

    lookup = g_roadPlacementLookup553784;
    *(volatile int32_t *)((volatile uint8_t *)lookup + type0_idx * 12) = 0;
    *(volatile RaceRoadAngle *)((volatile uint8_t *)lookup + type0_idx * 12 + 4) = angle_bits;

    seq = (RoadSequence *)g_pTrackRoadSequence;
    seq[0].forward_node = type0_idx;
    seq[0].forward_angle = angle_bits;
    seq[0].reverse_node = -1;
    ROAD_SET_DOUBLE_BITS(seq[0].reverse_angle, 0x00000000u, 0xbff00000u);

    /* Main sequence chaining loop. */
    while (step < road_count - 3) {
        double best_dist;
        int32_t j;
        ROAD_DIST_INIT(best_dist);
        count = ROAD_PLC_COUNT();
        for (j = 0; j < count; ++j) {
            if (j != cur_idx && !visited.bytes[j]) {
                int32_t t = ROAD_PLCS()[j].type;
                if (t == 2 || t == 3 || t == 7 || t == 9) {
                    double d;
                    ROAD_DIST_CALC(cur_idx, j, d);
                    if (ROAD_LT_OR_UNORD(d, best_dist)) {
                        best_dist = d;
                        next_idx = j;
                    }
                }
            }
        }

        ROAD_COMPUTE_ANGLE(cur_idx, next_idx, angle);
        *(double *)&angle_bits = angle;
        visited.bytes[cur_idx] = 1;

        lookup = g_roadPlacementLookup553784;
        *(volatile int32_t *)((volatile uint8_t *)lookup + cur_idx * 12) = out_idx;
        *(volatile RaceRoadAngle *)((volatile uint8_t *)lookup + cur_idx * 12 + 4) = angle_bits;

        seq = (RoadSequence *)g_pTrackRoadSequence;
        seq[out_idx].forward_node = cur_idx;
        seq[out_idx].forward_angle = angle_bits;
        seq[out_idx].reverse_node = -1;
        ROAD_SET_DOUBLE_BITS(seq[out_idx].reverse_angle, 0x00000000u, 0xbff00000u);
        ++out_idx;
        cur_idx = next_idx;

        if (ROAD_PLCS()[cur_idx].type == 3) {
            int32_t branch_start_node = cur_idx;
            int32_t branch_start_out = out_idx;
            int32_t resume_out;

            /* Forward split rail (types 4 / 6). */
            for (;;) {
                ROAD_DIST_INIT(best_dist);
                count = ROAD_PLC_COUNT();
                for (j = 0; j < count; ++j) {
                    if (j != cur_idx && !visited.bytes[j]) {
                        int32_t t = ROAD_PLCS()[j].type;
                        if (t == 4 || t == 6) {
                            double d;
                            ROAD_DIST_CALC(cur_idx, j, d);
                            if (ROAD_LT_OR_UNORD(d, best_dist)) {
                                best_dist = d;
                                next_idx = j;
                            }
                        }
                    }
                }
                ROAD_COMPUTE_ANGLE(cur_idx, next_idx, angle);
                *(double *)&angle_bits = angle;
                visited.bytes[cur_idx] = 1;

                lookup = g_roadPlacementLookup553784;
                *(volatile int32_t *)((volatile uint8_t *)lookup + cur_idx * 12) = out_idx;
                *(volatile RaceRoadAngle *)((volatile uint8_t *)lookup + cur_idx * 12 + 4) = angle_bits;

                seq = (RoadSequence *)g_pTrackRoadSequence;
                seq[out_idx].forward_node = cur_idx;
                seq[out_idx].forward_angle = angle_bits;
                seq[out_idx].reverse_node = -2;
                ROAD_SET_DOUBLE_BITS(seq[out_idx].reverse_angle, 0x00000000u, 0xc0000000u);
                ++out_idx;
                cur_idx = next_idx;
                if (ROAD_PLCS()[next_idx].type == 6) {
                    break;
                }
                ++step;
            }

            /* Reverse split rail (types 5 / 6). */
            resume_out = out_idx;
            cur_idx = branch_start_node;
            out_idx = branch_start_out;
            for (;;) {
                ROAD_DIST_INIT(best_dist);
                count = ROAD_PLC_COUNT();
                for (j = 0; j < count; ++j) {
                    if (j != cur_idx && !visited.bytes[j]) {
                        int32_t t = ROAD_PLCS()[j].type;
                        if (t == 5 || t == 6) {
                            double d;
                            ROAD_DIST_CALC(cur_idx, j, d);
                            if (ROAD_LT_OR_UNORD(d, best_dist)) {
                                best_dist = d;
                                next_idx = j;
                            }
                        }
                    }
                }
                ROAD_COMPUTE_ANGLE(cur_idx, next_idx, angle);
                *(double *)&angle_bits = angle;
                visited.bytes[cur_idx] = 1;

                lookup = g_roadPlacementLookup553784;
                *(volatile int32_t *)((volatile uint8_t *)lookup + cur_idx * 12) = -out_idx;
                *(volatile RaceRoadAngle *)((volatile uint8_t *)lookup + cur_idx * 12 + 4) = angle_bits;

                seq = (RoadSequence *)g_pTrackRoadSequence;
                seq[out_idx].reverse_node = cur_idx;
                seq[out_idx].reverse_angle = angle_bits;
                ++out_idx;
                cur_idx = next_idx;
                if (ROAD_PLCS()[next_idx].type == 6) {
                    break;
                }
                ++step;
            }
            out_idx = resume_out;
        }

        if (ROAD_PLCS()[cur_idx].type == 7) {
            ROAD_DIST_INIT(best_dist);
            count = ROAD_PLC_COUNT();
            for (j = 0; j < count; ++j) {
                if (j != cur_idx && ROAD_PLCS()[j].type == 7 && !visited.bytes[j]) {
                    double d;
                    ROAD_DIST_CALC(cur_idx, j, d);
                    if (ROAD_LT_OR_UNORD(d, best_dist)) {
                        best_dist = d;
                        next_idx = j;
                    }
                }
            }
            ROAD_COMPUTE_ANGLE(cur_idx, next_idx, angle);
            *(double *)&angle_bits = angle;
            visited.bytes[cur_idx] = 1;

            lookup = g_roadPlacementLookup553784;
            *(volatile int32_t *)((volatile uint8_t *)lookup + cur_idx * 12) = out_idx;
            *(volatile RaceRoadAngle *)((volatile uint8_t *)lookup + cur_idx * 12 + 4) = angle_bits;

            seq = (RoadSequence *)g_pTrackRoadSequence;
            seq[out_idx].forward_node = cur_idx;
            seq[out_idx].forward_angle = angle_bits;
            seq[out_idx].reverse_node = -1;
            ROAD_SET_DOUBLE_BITS(seq[out_idx].reverse_angle, 0x00000000u, 0xbff00000u);
            ++out_idx;
            cur_idx = next_idx;
        }

        ++step;
    }

    /* Final link back to the first type-0 placement. */
    count = ROAD_PLC_COUNT();
    for (i = 0; i < count; ++i) {
        if (ROAD_PLCS()[i].type == 0) {
            next_idx = i;
            break;
        }
    }

    ROAD_COMPUTE_ANGLE(cur_idx, next_idx, angle);
    *(double *)&angle_bits = angle;
    visited.bytes[cur_idx] = 1;

    lookup = g_roadPlacementLookup553784;
    *(volatile int32_t *)((volatile uint8_t *)lookup + cur_idx * 12) = out_idx;
    *(volatile RaceRoadAngle *)((volatile uint8_t *)lookup + cur_idx * 12 + 4) = angle_bits;

    seq = (RoadSequence *)g_pTrackRoadSequence;
    seq[out_idx].forward_node = cur_idx;
    seq[out_idx].forward_angle = angle_bits;
    seq[out_idx].reverse_node = -1;
    ROAD_SET_DOUBLE_BITS(seq[out_idx].reverse_angle, 0x00000000u, 0xbff00000u);

    g_roadCandidateCount553074 = road_count;
    g_TrackSplineCount = out_idx + 1;
    return 0;
}
