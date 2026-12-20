#ifndef IGNITION_RACE_ELIMINATION_H
#define IGNITION_RACE_ELIMINATION_H
#include "race_vertical_body.h"
#include "race_state_reset.h"
#include "race_network_state.h"
#include "game_saved_settings.h"
#include "log.h"
#pragma pack(push, 4)
/* Borrowed fields in canonical484C-byte racer storage; no backing/count inferred. */
typedef struct RaceEliminationRacerView {
    unsigned char opaque0[0x374];int32_t lap;
    unsigned char opaque378[0x24];int32_t race_position,finished_position;
    unsigned char opaque3a4[0x184];int32_t finished;
    unsigned char opaque52c[0xe0];double elimination_delay;
} RaceEliminationRacerView;
/* Original100-byte union: candidate starts uninitialized, then text reuses it. */
typedef union RaceEliminationFrame { char text[100]; int32_t selected; } RaceEliminationFrame;
#pragma pack(pop)
extern volatile int32_t g_raceActiveRacerCount;
extern const double g_raceEliminationSpawnScale;
extern char g_raceEliminationFrench[],g_raceEliminationSwedish[],g_raceEliminationSpanish[],g_raceEliminationItalian[],g_raceEliminationGerman[],g_raceEliminationEnglish[],g_raceEliminationLogFormat[];
void Race_UpdateElimination(void);
typedef char RaceEliminationRacerLayout[(sizeof(RaceEliminationRacerView)==0x614 && offsetof(RaceEliminationRacerView,lap)==0x374 && offsetof(RaceEliminationRacerView,race_position)==0x39c && offsetof(RaceEliminationRacerView,finished_position)==0x3a0 && offsetof(RaceEliminationRacerView,finished)==0x528 && offsetof(RaceEliminationRacerView,elimination_delay)==0x60c && sizeof(RaceDynamicsRacerView)==0x484c)?1:-1];
typedef char RaceEliminationFrameLayout[(sizeof(RaceEliminationFrame)==100 && offsetof(RaceEliminationFrame,text)==0 && offsetof(RaceEliminationFrame,selected)==0)?1:-1];

#endif
