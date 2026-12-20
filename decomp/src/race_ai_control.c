/* Complete pure C track-following/AI control consumer; original filename unknown. */
#include "race_ai_control.h"
#include "menu.h"
#include "race.h"
#include "race_vehicle_control_sink.h"
#include "game_saved_settings.h"
#include "crt_float_to_integer.h"
#include "crt_random.h"
#include <math.h>
#include <stdlib.h>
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

/* @original Race_UpdateAiController (IGN_WIN.EXE @ 0x004134E0, original source unknown)
 * Pure C AI track-following, lookahead curvature, overtaking, recovery, and control output.
 */
void Race_UpdateAiController(int8_t racer_index_arg)
{
    int32_t racer_index = (int32_t)racer_index_arg;
    uint32_t racer_off = (uint32_t)racer_index * 0x484cu;
    uint32_t stats_off = (uint32_t)racer_index * 0x7cu;
    uint32_t cam_off = (uint32_t)racer_index * 0x1d0u;
    uint8_t *racer = g_pGameRacerStates + racer_off;
    uint8_t *stats = g_pRacerStats + stats_off;
    int32_t signed_sec, abs_sec;
    int16_t rail = 0;
    uint8_t *lookahead[6];
    uint8_t *cur_node, *next_node;
    int32_t x0, z0, x1, z1, nx0, nz0, nx1, nz1;
    double dx0, dz0, dx1, dz1, ndx0, ndz0, ndx1, ndz1;
    double prog, heading_delta;
    double tx, tz, target_ang, seg_ang_diff, blend_hdg, aim_err;
    double grip_penalty, curvature, slope_factor, target_speed, accel, long_req, long_scaled;
    double speed_limit = g_aiControlNoSpeedLimit;
    int32_t brake = 0, special_action = 0;
    double steering;
    int32_t i, best_idx, turn_side = 0, lookahead_off;
    int32_t nearest = -1;
    double nearest_dist = 100000.0;
    int32_t diff_level;
    int32_t y_delta;

    g_menuDebugY = 0;

    signed_sec = *(int32_t *)(racer + 0x364);
    if (signed_sec >= g_TrackSplineCount) {
        int32_t prev_sec = *(int32_t *)(stats + 0x68);
        if (g_CurrentTrackIndex == 0 && prev_sec > 0x50 && prev_sec < 0x5e) {
            signed_sec = 0x5e;
        } else {
            signed_sec = prev_sec;
        }
    }

    abs_sec = signed_sec;
    if (abs_sec < 0) {
        abs_sec = -abs_sec;
        rail = 1;
    }

    {
        uint8_t **sec_ptrs = (uint8_t **)g_pTrackSplinePointers[abs_sec];
        if (sec_ptrs[1] != 0) {
            uint8_t **sec_b = (uint8_t **)g_pTrackSplinePointersB[abs_sec];
            uint8_t *n1 = sec_b[1];
            if (n1[0] == 0) {
                uint8_t mode = n1[0x4a];
                if (mode == 1) {
                    if (*(int16_t *)(stats + 0x66) == 0 &&
                        *(int32_t *)((uint8_t *)g_pTrackRoadSequence + abs_sec * 24 + 12) ==
                        *(int32_t *)((uint8_t *)g_pTrackRoadSequence + abs_sec * 24)) {
                        rail = !(0.0 > *(double *)(stats + 0x58)) ? 0 : 1;
                    } else {
                        rail = *(int16_t *)(stats + 0x64);
                    }
                } else if (mode == 2) {
                    if (*(int16_t *)(stats + 0x66) == 0 &&
                        *(int32_t *)((uint8_t *)g_pTrackRoadSequence + abs_sec * 24 + 12) ==
                        *(int32_t *)((uint8_t *)g_pTrackRoadSequence + abs_sec * 24)) {
                        rail = (0.0 < *(double *)(stats + 0x58)) ? 1 : 0;
                    } else {
                        rail = *(int16_t *)(stats + 0x64);
                    }
                }
            }
        }
    }

    {
        int32_t ord_track = g_trackSplineOrder[g_CurrentTrackIndex];
        for (i = 0; i < 4; ++i) {
            if ((int32_t)g_aiDecisionPoints[ord_track][i].section == abs_sec) {
                int16_t prob;
                *(int16_t *)(stats + 0x66) = g_aiDecisionPoints[g_CurrentTrackIndex][i].mode;
                *(double *)(stats + 0x6c) = (double)rand() * g_aiControlRandomScale;
                prob = g_aiDecisionPoints[ord_track][i].probability;
                if (prob == 0) {
                    *(int16_t *)(stats + 0x64) = 0;
                } else if (prob == 100) {
                    *(int16_t *)(stats + 0x64) = 1;
                } else {
                    double roll = (double)prob * (*(double *)(stats + 0x20) * g_aiControlDecisionBias + g_aiControlDecisionBase) *
                                  *(double *)(stats + 0x6c) * g_aiControlDecisionPercent;
                    *(int16_t *)(stats + 0x64) = (roll > g_aiControlDecisionThreshold) ? 1 : 0;
                }
                break;
            }
        }
    }

    for (i = 0; i < 6; ++i) {
        int32_t target_sec = abs_sec + (int32_t)g_aiLookaheadOffsets[i];
        int16_t query_rail;
        uint8_t **sec_ptrs;
        if (target_sec >= g_TrackSplineCount) {
            target_sec -= g_TrackSplineCount;
        }
        if (target_sec >= g_TrackSplineCount - 3) {
            target_sec = g_TrackSplineCount - 1;
        }
        sec_ptrs = (uint8_t **)g_pTrackSplinePointers[abs_sec];
        query_rail = (sec_ptrs[1] == 0) ? *(int16_t *)(stats + 0x64) : rail;
        Menu_FindTrackSplineNode((int16_t)target_sec, query_rail, 1);
        lookahead[i] = ((uint8_t **)g_pTrackSplinePointers[g_SplineResultSection])[g_SplineResultRail];
    }

    {
        uint8_t **cur_b = (uint8_t **)g_pTrackSplinePointersB[abs_sec];
        uint8_t sw;
        cur_node = cur_b[rail];
        next_node = lookahead[0];
        x0 = *(int32_t *)(cur_node + 0x02);
        z0 = *(int32_t *)(cur_node + 0x0a);
        x1 = *(int32_t *)(cur_node + 0x0e);
        z1 = *(int32_t *)(cur_node + 0x16);
        nx0 = *(int32_t *)(next_node + 0x02);
        nz0 = *(int32_t *)(next_node + 0x0a);
        nx1 = *(int32_t *)(next_node + 0x0e);
        nz1 = *(int32_t *)(next_node + 0x16);
        sw = cur_node[0x4a];
        if (sw == 1) {
            x0 = *(int32_t *)(cur_b[1] + 0x02);
            z0 = *(int32_t *)(cur_b[1] + 0x0a);
            x1 = *(int32_t *)(cur_b[0] + 0x0e);
            z1 = *(int32_t *)(cur_b[0] + 0x16);
        } else if (sw == 2) {
            x0 = *(int32_t *)(cur_b[0] + 0x02);
            z0 = *(int32_t *)(cur_b[0] + 0x0a);
            x1 = *(int32_t *)(cur_b[1] + 0x0e);
            z1 = *(int32_t *)(cur_b[1] + 0x16);
        }
        {
            int32_t ns = abs_sec + 1;
            uint8_t nsw;
            if (ns >= g_TrackSplineCount) {
                ns -= g_TrackSplineCount;
            }
            nsw = next_node[0x4a];
            if (nsw == 1) {
                uint8_t **nb = (uint8_t **)g_pTrackSplinePointersB[ns];
                nx0 = *(int32_t *)(nb[1] + 0x02);
                nz0 = *(int32_t *)(nb[1] + 0x0a);
                nx1 = *(int32_t *)(nb[0] + 0x0e);
                nz1 = *(int32_t *)(nb[0] + 0x16);
            } else if (nsw == 2) {
                uint8_t **nb = (uint8_t **)g_pTrackSplinePointersB[ns];
                nx0 = *(int32_t *)(nb[0] + 0x02);
                nz0 = *(int32_t *)(nb[0] + 0x0a);
                nx1 = *(int32_t *)(nb[1] + 0x0e);
                nz1 = *(int32_t *)(nb[1] + 0x16);
            }
        }
    }

    racer = g_pGameRacerStates + racer_off;
    dx0 = (double)x0 - *(double *)(racer + 0x00);
    dz0 = (double)z0 - *(double *)(racer + 0x10);
    dx1 = (double)x1 - *(double *)(racer + 0x00);
    dz1 = (double)z1 - *(double *)(racer + 0x10);
    ndx0 = (double)nx0 - *(double *)(racer + 0x00);
    ndz0 = (double)nz0 - *(double *)(racer + 0x10);
    ndx1 = (double)nx1 - *(double *)(racer + 0x00);
    ndz1 = (double)nz1 - *(double *)(racer + 0x10);
    prog = (sqrt(ndx0 * ndx0 + ndz0 * ndz0) + sqrt(dx0 * dx0 + dz0 * dz0)) /
           (sqrt(dx1 * dx1 + dz1 * dz1) + sqrt(ndx1 * ndx1 + ndz1 * ndz1));
    if (prog < g_aiControlOne) {
        prog = -(g_aiControlOne / prog);
    }
    *(double *)(stats + 0x58) = prog;

    heading_delta = (double)*(float *)(next_node + 0x2e) - (double)*(float *)(cur_node + 0x2e);
    if (heading_delta < g_aiControlNegativePi) {
        heading_delta += g_aiControlTurn;
    }
    if (heading_delta >= g_aiControlPi) {
        heading_delta -= g_aiControlTurn;
    }

    best_idx = 5;
    for (; best_idx > 0; --best_idx) {
        uint8_t *ln = lookahead[best_idx];
        int32_t lx0 = *(int32_t *)(ln + 0x02);
        int32_t lx1 = *(int32_t *)(ln + 0x0e);
        int32_t lz0 = *(int32_t *)(ln + 0x0a);
        int32_t lz1 = *(int32_t *)(ln + 0x16);
        int32_t blocked = 0;
        tx = (double)(lx0 + (lx1 - lx0) / 2);
        tz = (double)(lz0 + (lz1 - lz0) / 2);
        target_ang = atan2(tz - *(double *)(racer + 0x10), tx - *(double *)(racer + 0x00));
        for (i = 0; i <= best_idx; ++i) {
            uint8_t *gate = lookahead[i];
            double a1 = atan2(tz - (double)*(int32_t *)(gate + 0x1e), tx - (double)*(int32_t *)(gate + 0x1a)) - target_ang;
            double a2 = atan2(tz - (double)*(int32_t *)(gate + 0x26), tx - (double)*(int32_t *)(gate + 0x22)) - target_ang;
            if (a1 < g_aiControlNegativePi) a1 += g_aiControlTurn;
            if (a1 >= g_aiControlPi) a1 -= g_aiControlTurn;
            if (a2 < g_aiControlNegativePi) a2 += g_aiControlTurn;
            if (a2 >= g_aiControlPi) a2 -= g_aiControlTurn;
            if (!(a1 * a2 < g_aiControlZero)) {
                turn_side = (0.0 > a1) ? 1 : -1;
                blocked = 1;
                break;
            }
        }
        if (!blocked) {
            break;
        }
    }
    if (best_idx == 0) {
        uint8_t *ln = lookahead[0];
        int32_t lx0 = *(int32_t *)(ln + 0x02);
        int32_t lx1 = *(int32_t *)(ln + 0x0e);
        int32_t lz0 = *(int32_t *)(ln + 0x0a);
        int32_t lz1 = *(int32_t *)(ln + 0x16);
        tx = (double)(lx0 + (lx1 - lx0) / 2);
        tz = (double)(lz0 + (lz1 - lz0) / 2);
    }

    lookahead_off = (int32_t)g_aiLookaheadOffsets[best_idx];
    {
        int32_t far_sec = abs_sec + lookahead_off;
        int8_t mat;
        if (far_sec >= g_TrackSplineCount) {
            far_sec -= g_TrackSplineCount;
        }
        mat = (int8_t)cur_node[1];
        grip_penalty = (g_aiControlLookaheadScale - g_physicsGroundGrip[(int32_t)mat]) * g_aiControlDecisionThreshold;
        if (grip_penalty < g_aiControlZero) {
            grip_penalty = g_aiControlZero;
        }
        curvature = 0.0;
        {
            int32_t steps = best_idx + 1;
            double weight;
            if (steps > 5) steps = 5;
            weight = (*(double *)(stats + 0x38) * g_aiControlGripScale + g_aiControlCurvatureBase) / (double)steps;
            for (i = 0; i < steps; ++i) {
                double d = fabs((double)*(float *)(lookahead[i] + 0x2e) - (double)*(float *)(lookahead[i + 1] + 0x2e));
                if (d >= g_aiControlPi) {
                    d = fabs(d - g_aiControlTurn);
                }
                curvature += d * d * weight * g_aiControlCurvatureScale;
            }
        }
        curvature = (grip_penalty + g_aiControlGripBase) * curvature + g_aiControlOne;

        {
            uint8_t **cur_b = (uint8_t **)g_pTrackSplinePointersB[abs_sec];
            uint8_t **far_p = (uint8_t **)g_pTrackSplinePointers[far_sec];
            if (far_p[rail] == 0) {
                uint8_t **far_b = (uint8_t **)g_pTrackSplinePointersB[far_sec];
                y_delta = *(int32_t *)(cur_b[rail] + 6) - *(int32_t *)(far_b[0] + 6);
            } else {
                y_delta = *(int32_t *)(cur_b[rail] + 6) - *(int32_t *)(far_p[rail] + 6);
            }
            slope_factor = g_aiControlOne + ((double)y_delta / ((double)lookahead_off * g_aiControlSegmentLength)) *
                           *(double *)(stats + 0x40) * g_aiControlSlopeScale;
            if (slope_factor < g_aiControlOne) {
                slope_factor = g_aiControlOne;
            }
            if (slope_factor > g_aiControlOne) {
                slope_factor = sqrt(slope_factor);
            }
        }
    }

    target_speed = (*(double *)(stats + 0x18) * g_aiControlMinimumSpeed + g_aiControlSpeedRange) /
                   (((*(double *)(stats + 0x00) + g_aiControlOne) * g_aiControlHalf + g_aiControlDecisionBase) * slope_factor) /
                   ((curvature - g_aiControlOne) * g_aiControlGripScale + g_aiControlOne);
    long_req = (*(double *)(stats + 0x10) / (double)(best_idx * 3 + 6)) * g_aiControlSpeedScale + g_aiControlOne;
    accel = target_speed - *(double *)(racer + 0x118);
    if (accel < g_aiControlZero) {
        accel = g_aiControlZero;
    }
    long_scaled = (((accel / target_speed) * *(double *)(stats + 0x18) * g_aiControlAccelerationScale + g_aiControlOne) * long_req -
                   g_aiControlOne) * g_aiControlQuarter + long_req;
    long_scaled *= g_aiControlHundred;
    if (long_scaled >= g_aiControlHundred) {
        long_scaled = g_aiControlHundred;
    }

    {
        int32_t ord_track = g_trackSplineOrder[g_CurrentTrackIndex];
        int32_t even_sec = signed_sec & ~1;
        if ((int32_t)g_aiSpeedLimits[ord_track][0].section == even_sec) speed_limit = (double)g_aiSpeedLimits[ord_track][0].speed;
        if ((int32_t)g_aiSpeedLimits[ord_track][1].section == even_sec) speed_limit = (double)g_aiSpeedLimits[ord_track][1].speed;
        if ((int32_t)g_aiSpeedLimits[ord_track][2].section == even_sec) speed_limit = (double)g_aiSpeedLimits[ord_track][2].speed;
        if ((int32_t)g_aiSpeedLimits[ord_track][3].section == even_sec) speed_limit = (double)g_aiSpeedLimits[ord_track][3].speed;
        if ((int32_t)g_aiSpeedLimits[ord_track][4].section == even_sec) speed_limit = (double)g_aiSpeedLimits[ord_track][4].speed;
        if ((int32_t)g_aiSpeedLimits[ord_track][5].section == even_sec) speed_limit = (double)g_aiSpeedLimits[ord_track][5].speed;
        if ((int32_t)g_aiSpeedLimits[ord_track][6].section == even_sec) speed_limit = (double)g_aiSpeedLimits[ord_track][6].speed;
        if ((int32_t)g_aiSpeedLimits[ord_track][7].section == even_sec) speed_limit = (double)g_aiSpeedLimits[ord_track][7].speed;
    }

    if (speed_limit != g_aiControlNoSpeedLimit && speed_limit != g_aiControlSpecialSpeedLimit) {
        if (speed_limit * g_aiControlKphScale < *(double *)(g_pVehicleCameraStates + cam_off + 0x98)) {
            brake = (int32_t)((*(double *)(racer + 0x118) - speed_limit) * g_aiControlHalf);
        }
        if (brake > 0x32) brake = 0x32;
        if (brake < 0) brake = 0;
    }

    diff_level = *(const volatile int32_t *)((const volatile uint8_t *)&g_gameSavedSettings + 12);
    if (speed_limit == g_aiControlSpecialSpeedLimit) {
        long_scaled = g_aiControlHundred;
        if (diff_level < 1) {
            special_action = 1;
        }
    }

    {
        double throttle = long_scaled * g_aiControlAccelerationScale;
        double steer_ang, rel_hdg, diff_hdg, cur_err;
        if (throttle >= g_aiControlHundred) {
            throttle = g_aiControlHundred;
        }

        steer_ang = atan2(tz - *(double *)(racer + 0x10), tx - *(double *)(racer + 0x00));
        rel_hdg = *(double *)(racer + 0x100) - *(double *)(racer + 0xf8);
        if (rel_hdg < g_aiControlNegativePi) rel_hdg += g_aiControlTurn;
        if (rel_hdg >= g_aiControlPi) rel_hdg -= g_aiControlTurn;

        blend_hdg = rel_hdg * g_aiControlHeadingBlend + *(double *)(racer + 0xf8);
        if (blend_hdg < g_aiControlNegativePi) blend_hdg += g_aiControlTurn;
        if (blend_hdg >= g_aiControlPi) blend_hdg -= g_aiControlTurn;

        diff_hdg = fabs(*(double *)(racer + 0xf8) - *(double *)(racer + 0x100));
        if (diff_hdg >= g_aiControlPi) {
            diff_hdg = -(diff_hdg - g_aiControlTurn);
        }
        if (diff_hdg >= g_aiControlHeadingDifferenceLimit) {
            blend_hdg = *(double *)(racer + 0xf8);
        }

        aim_err = steer_ang - blend_hdg;
        if (aim_err >= g_aiControlPi) aim_err -= g_aiControlTurn;
        if (aim_err < g_aiControlNegativePi) aim_err += g_aiControlTurn;

        cur_err = (double)*(float *)(cur_node + 0x2e) - blend_hdg;
        if (cur_err < g_aiControlNegativePi) cur_err += g_aiControlTurn;
        if (cur_err >= g_aiControlPi) cur_err -= g_aiControlTurn;

        {
            int32_t model_id = *(int32_t *)(g_pGamePlayers + (uint32_t)racer_index * 0x4cu);
            steering = ((curvature - g_aiControlOne) * g_aiControlQuarter + g_aiControlOne) * aim_err * g_aiControlModelSteeringScale;
            if (model_id == 5 || model_id == 8) {
                steering *= g_aiControlAlternateModelScale;
            }
            if (diff_level == 1) steering *= g_aiControlDifficultyOneScale;
            if (diff_level == 2) steering *= g_aiControlGripBase;
            if (diff_level == 3) steering *= g_aiControlDifficultyThreeScale;
            if (steering >= g_aiControlHundred) steering = g_aiControlHundred;
            else if (steering < g_aiControlNegativeHundred) steering = g_aiControlNegativeHundred;
        }

        for (i = 0; i < g_NumRacers; ++i) {
            if (i != racer_index) {
                const uint8_t *o = g_pGameRacerStates + (uint32_t)i * 0x484cu;
                double ddx = *(double *)(racer + 0x00) - *(double *)(o + 0x00);
                double ddz = *(double *)(racer + 0x10) - *(double *)(o + 0x10);
                double dist = sqrt(ddx * ddx + ddz * ddz);
                if (dist < nearest_dist) {
                    nearest_dist = dist;
                    nearest = i;
                }
            }
        }

        if (nearest != -1) {
            const uint8_t *o = g_pGameRacerStates + (uint32_t)nearest * 0x484cu;
            double ang = atan2(*(double *)(o + 0x50) - *(double *)(racer + 0x70),
                               *(double *)(o + 0x48) - *(double *)(racer + 0x68)) - blend_hdg + g_aiControlHalfPi;
            double ov_range;
            if (ang < g_aiControlNegativePi) {
                do { ang += g_aiControlTurn; } while (ang < g_aiControlNegativePi);
            }
            if (ang >= g_aiControlPi) {
                do { ang -= g_aiControlTurn; } while (ang >= g_aiControlPi);
            }
            ov_range = *(double *)(stats + 0x28) * g_aiControlOvertakeRange;
            if (ang > g_aiControlOvertakeMinimumAngle && ang < g_aiControlOvertakeMaximumAngle &&
                ov_range > nearest_dist) {
                double ov_steer;
                double o_prog = *(double *)(g_pRacerStats + (uint32_t)nearest * 0x7cu + 0x58);
                ang -= g_aiControlHalfPi;
                if (ang < g_aiControlNegativePi) ang += g_aiControlTurn;
                if (ang <= g_aiControlZero) {
                    ang = ang * g_aiControlNegativeThree - g_aiControlHalfPi;
                } else {
                    ang = ang * g_aiControlNegativeThree + g_aiControlHalfPi;
                }
                ov_steer = ((ov_range - nearest_dist) * (ang * g_aiControlOvertakeSteeringScale)) / ov_range;
                if (ov_steer >= g_aiControlHundred) ov_steer = g_aiControlHundred;
                else if (ov_steer < g_aiControlNegativeHundred) ov_steer = g_aiControlNegativeHundred;
                if ((o_prog < g_aiControlOppositeLine && ov_steer > g_aiControlZero) ||
                    (o_prog >= g_aiControlSameLine && ov_steer < g_aiControlZero)) {
                    ov_steer = -ov_steer;
                }
                steering = (ov_steer - steering) / curvature + steering;
            }
        }

        if (turn_side == -1 && best_idx > 2 && curvature < g_aiControlTurnFactorLimit && fabs(heading_delta) < g_aiControlDecisionBase) {
            double target = (curvature - g_aiControlOne) * g_aiControlTurnTarget;
            double div;
            if (target >= g_aiControlTurnTarget) target = g_aiControlTurnTarget;
            div = (*(double *)(stats + 0x58) <= 0.0) ? g_aiControlPositiveTurnDivisor : (*(double *)(stats + 0x58) * g_aiControlPositiveTurnDivisor);
            steering = (target - steering) / div + steering;
        } else if (turn_side == 1 && best_idx > 2 && curvature < g_aiControlTurnFactorLimit && fabs(heading_delta) < g_aiControlDecisionBase) {
            double target = (curvature - g_aiControlOne) * g_aiControlNegativeTurnTarget;
            double div;
            if (target < g_aiControlNegativeTurnTarget) target = g_aiControlNegativeTurnTarget;
            div = (*(double *)(stats + 0x58) < 0.0) ? g_aiControlPositiveTurnDivisor : (*(double *)(stats + 0x58) * g_aiControlNegativeTurnDivisor);
            steering = (target - steering) / div + steering;
        }

        if (*(int32_t *)(racer + 0x558) != 0) {
            double thresh = (double)diff_level * g_aiControlReverseSteeringStep + g_aiControlReverseSteeringBase;
            if ((double)*(int32_t *)(racer + 0x558) < thresh) {
                steering = -steering;
            }
        }

        *(double *)(stats + 0x74) = steering;

        {
            double cam_spd = *(double *)(g_pVehicleCameraStates + cam_off + 0x98);
            int32_t recov = *(int32_t *)(stats + 0x60);
            int32_t stuck_ok = 0;
            if (fabs(cur_err) >= g_aiControlRecoveryAngleLimit ||
                (cam_spd < g_aiControlRecoverySpeedLimit && *(int32_t *)(racer + 0x270) == 0)) {
                stuck_ok = 1;
            } else if ((double)recov >= g_aiControlRecoveryStart) {
                if (g_CurrentTrackIndex == 1 && abs_sec > 0x54 && abs_sec < 0x5f && *(double *)(stats + 0x58) <= 0.0) {
                    stuck_ok = 1;
                } else if (g_CurrentTrackIndex == 4 && signed_sec > 0x3d && signed_sec < 0x41) {
                    stuck_ok = 1;
                } else if (g_CurrentTrackIndex == 5 && abs_sec >= 0x92 && abs_sec <= 0x94) {
                    stuck_ok = 1;
                }
            }
            if (stuck_ok) {
                *(int32_t *)(stats + 0x60) += g_NumRacers;
            } else {
                *(int32_t *)(stats + 0x60) = 0;
            }
            if ((double)*(int32_t *)(stats + 0x60) >= g_aiControlRecoveryReset) {
                *(int32_t *)(stats + 0x60) = 0;
            }
        }

        {
            double recov_d = (double)*(int32_t *)(stats + 0x60);
            if (recov_d >= g_aiControlRecoveryStart && recov_d < g_aiControlRecoveryReverse) {
                if (recov_d < g_aiControlRecoveryStraight) {
                    *(double *)(stats + 0x74) = 0.0;
                } else {
                    double s = *(double *)(stats + 0x74);
                    if (s >= g_aiControlNegativeRecoverySteering && s <= 0.0) {
                        *(double *)(stats + 0x74) = g_aiControlNegativeRecoverySteering;
                    } else if (s > 0.0 && s < g_aiControlRecoverySteering) {
                        *(double *)(stats + 0x74) = g_aiControlRecoverySteering;
                    }
                    if ((g_CurrentTrackIndex == 1 && abs_sec > 0x54 && abs_sec < 0x5f && *(double *)(stats + 0x58) <= 0.0) ||
                        (g_CurrentTrackIndex == 4 && signed_sec > 0x3d && signed_sec < 0x41) ||
                        (g_CurrentTrackIndex == 5 && abs_sec >= 0x92 && abs_sec <= 0x94)) {
                        *(double *)(stats + 0x74) = -100.0;
                    }
                }
                Race_ApplyVehicleControlSink(0, (uint32_t)(int32_t)throttle, (int32_t)(-*(double *)(stats + 0x74)), 0);
            } else {
                if (recov_d >= g_aiControlRecoveryReverse && recov_d < g_aiControlRecoveryEnd) {
                    *(double *)(stats + 0x74) = 0.0;
                }
                if (*(int32_t *)(racer + 0x270) != 0) {
                    *(double *)(stats + 0x74) = 0.0;
                }
                if (*(double *)(racer + 0x534) == g_aiControlHundred && *(int32_t *)(racer + 0x270) == 0 && brake == 0) {
                    int32_t do_act = 0;
                    if (*(double *)(stats + 0x20) * g_aiControlActionCurvatureScale + g_aiControlActionCurvatureBase >= curvature &&
                        lookahead_off > 3 &&
                        fabs(*(double *)(stats + 0x74)) < (*(double *)(stats + 0x20) * g_aiControlActionSteeringScale + g_aiControlActionSteeringBase)) {
                        do_act = 1;
                    }
                    if (special_action) {
                        do_act = 1;
                    }
                    if (do_act) {
                        if (g_CurrentTrackIndex == 4 && abs_sec > 0x28 && abs_sec < 0x36) {
                            do_act = 0;
                        }
                        if (g_CurrentTrackIndex == 0 &&
                            ((signed_sec < -0x9c && signed_sec > -0xa2) || (signed_sec < 0x66 && signed_sec > 0x5a))) {
                            do_act = 0;
                        }
                    }
                    if (do_act) {
                        Race_ApplyVehicleControlSink((uint32_t)(int32_t)long_scaled, 0, (int32_t)*(double *)(stats + 0x74), 1);
                    } else {
                        Race_ApplyVehicleControlSink((uint32_t)(int32_t)long_scaled, 0, (int32_t)*(double *)(stats + 0x74), 0);
                    }
                } else if (brake != 0) {
                    Race_ApplyVehicleControlSink(0, (uint32_t)brake, (int32_t)*(double *)(stats + 0x74), 0);
                } else {
                    Race_ApplyVehicleControlSink((uint32_t)(int32_t)long_scaled, 0, (int32_t)*(double *)(stats + 0x74), 0);
                }
            }
        }
    }

    *(int32_t *)(stats + 0x54) = (int32_t)long_scaled;
    *(int32_t *)(stats + 0x68) = abs_sec;
}
