#ifndef IGNITION_RACE_AI_CONTROL_H
#define IGNITION_RACE_AI_CONTROL_H
#include <stdint.h>
#include <stddef.h>
#pragma pack(push,4)
typedef union RaceAiScalar { double value; uint32_t words[2]; } RaceAiScalar;
typedef union RaceAiLookaheadWork { uint32_t nodes[6]; RaceAiScalar scalars[3]; } RaceAiLookaheadWork;
typedef struct RaceAiControlFrame {
    RaceAiScalar temporary_a, temporary_b;
    int32_t racer_index;
    uint32_t stats_offset;
    RaceAiScalar node_or_steering;
    RaceAiLookaheadWork lookahead;
    RaceAiScalar temporary_c, temporary_d;
    int32_t section;
    RaceAiScalar temporary_e;
    int32_t brake;
    RaceAiScalar curvature, longitudinal;
    int32_t nearest_racer;
    RaceAiScalar temporary_f;
    uint32_t racer_offset;
    int32_t turn_side, lookahead_offset, special_action;
} RaceAiControlFrame;
typedef struct RaceAiDecisionPoint { int16_t section, probability, mode; } RaceAiDecisionPoint;
typedef struct RaceAiSpeedLimit { int16_t section, speed; } RaceAiSpeedLimit;
#pragma pack(pop)
/* Observed numeric views, not checked index domains or original allocation ends. */
extern int16_t g_aiLookaheadOffsets[6];
extern RaceAiDecisionPoint g_aiDecisionPoints[7][4];
extern RaceAiSpeedLimit g_aiSpeedLimits[7][8];
void Race_UpdateAiController(int8_t racer_index);
typedef char AiControlFrame132[(sizeof(RaceAiControlFrame)==132)?1:-1];
typedef char AiControlIndex16[(offsetof(RaceAiControlFrame,racer_index)==16)?1:-1];
typedef char AiControlLookahead32[(offsetof(RaceAiControlFrame,lookahead)==32)?1:-1];
typedef char AiControlSection72[(offsetof(RaceAiControlFrame,section)==72)?1:-1];
typedef char AiControlCurvature88[(offsetof(RaceAiControlFrame,curvature)==88)?1:-1];
typedef char AiControlRacerOffset116[(offsetof(RaceAiControlFrame,racer_offset)==116)?1:-1];
typedef char AiControlDecision6[(sizeof(RaceAiDecisionPoint)==6 && offsetof(RaceAiDecisionPoint,mode)==4)?1:-1];
typedef char AiControlSpeedLimit4[(sizeof(RaceAiSpeedLimit)==4 && offsetof(RaceAiSpeedLimit,speed)==2)?1:-1];
typedef char AiControlWidths[(sizeof(void*)==4 && sizeof(long double)==8 && sizeof(int8_t)==1)?1:-1];
#endif
