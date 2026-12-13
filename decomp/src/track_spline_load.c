/* Complete Windows spline/tuning/AI producer; original source filename unknown. */
#include "track_spline_load.h"
#include "race.h"
#include "menu.h"
#include "platform.h"
#include "game_saved_settings.h"
#include "crt_float_to_integer.h"
#include "file.h"
#include <stdlib.h>
#include <stdio.h>

/* Numeric source initializers, authenticated independently against VA493960. */
#define MODEL_TUNING_ROW {{ {0.9}, {0.8}, {0.4}, {0.6}, {0.75}, {0.5}, {5.0}, {0.6}, {0.6} }}
#pragma data_seg(".RTEXT$2")
TrackSplineModelTuning g_trackSplineModelTuning[11] = {
    MODEL_TUNING_ROW, MODEL_TUNING_ROW, MODEL_TUNING_ROW, MODEL_TUNING_ROW,
    MODEL_TUNING_ROW, MODEL_TUNING_ROW, MODEL_TUNING_ROW, MODEL_TUNING_ROW,
    MODEL_TUNING_ROW, MODEL_TUNING_ROW, MODEL_TUNING_ROW
};
#pragma data_seg()

#undef MODEL_TUNING_ROW
const double g_trackSplineDifficultyScaleA = 0.7;
const double g_trackSplineDifficultyScaleB = 0.4;
const double g_trackSplineInsetRadius = 18.0;
char g_trackSplineTriPathFormat[16] = "LEVELS\\%s%s.TRI";

/* Reuse the exact existing menu-owned views. */
extern uint8_t *g_pRacerStats;
extern uint8_t *g_pTrackSplineNodes;
extern void *g_pTrackSplineBufferA;
extern void *g_pTrackSplineBufferB;
extern void **g_pTrackSplinePointers;
extern void **g_pTrackSplinePointersB;
extern const int32_t *g_pTrackModelHeader;
extern const int32_t *g_pTrackVertexCoords;
extern const int32_t *g_pTrackWorldCoords;
extern const void *g_pTrackTriangles;
extern int32_t g_AverageTrackPositionX;
extern int32_t g_AverageTrackPositionZ;
extern int16_t g_SplineResultSection;
extern int16_t g_SplineResultRail;

#define TRACK_ADD(a,b) ((int32_t)((uint32_t)(a)+(uint32_t)(b)))
#define TRACK_SUB(a,b) ((int32_t)((uint32_t)(a)-(uint32_t)(b)))
#define ROAD_AT(offset) (*(const volatile int32_t *)((const uint8_t *)g_pTrackRoadSequence+(offset)))
#define PLAYER_MODEL (*(const volatile int32_t *)(g_pGamePlayers+player_offset))
#define STATS (*(uint8_t * volatile *)&g_pRacerStats)
#define STAT_WORD(offset) (*(volatile uint32_t *)(stats+(offset)))
#define NODE ((volatile TrackSplineNode *)(void *)g_trackSplineNodeCursor)
#define TRI(index) (g_trackSplineTriLookup[(index)])
#define POINTERS ((uint8_t **)g_pTrackSplineBufferB)
#define COPY_TUNING(source_index,target_offset) \
    model=PLAYER_MODEL; stats=STATS+stats_offset; \
    STAT_WORD((target_offset)+4)=g_trackSplineModelTuning[model].values[(source_index)].words.high; \
    STAT_WORD(target_offset)=g_trackSplineModelTuning[model].values[(source_index)].words.low
#define SELECT_ROAD_MODEL(index) \
    g_pTrackWorldCoords=(const int32_t *)(g_pActivePLC+(index)*5+3); \
    g_pTrackModelHeader=(const int32_t *)(g_pActiveMSH+g_pActivePLC[(index)*5+1]); \
    g_pTrackVertexCoords=g_pTrackModelHeader+2; \
    g_pTrackTriangles=g_pTrackModelHeader+(uint32_t)g_pTrackModelHeader[0]*3u+2
#define EMIT_NODE(index) \
    first_vertex=*(const int16_t *)(TRI(index)+1); \
    second_vertex=*(const int16_t *)(TRI(index)+23); \
    NODE->kind=0; NODE->tag=TRI(index)[0]; \
    NODE->x=TRACK_ADD(TRACK_ADD(g_pTrackVertexCoords[first_vertex*3],g_pTrackWorldCoords[0]),0x6400); \
    NODE->y=TRACK_ADD(g_pTrackVertexCoords[first_vertex*3+1],g_pTrackWorldCoords[1]); \
    NODE->z=TRACK_ADD(TRACK_ADD(g_pTrackVertexCoords[first_vertex*3+2],g_pTrackWorldCoords[2]),0x6400); \
    NODE->end_x=TRACK_ADD(TRACK_ADD(g_pTrackVertexCoords[second_vertex*3],g_pTrackWorldCoords[0]),0x6400); \
    NODE->end_y=TRACK_ADD(g_pTrackVertexCoords[second_vertex*3+1],g_pTrackWorldCoords[1]); \
    NODE->end_z=TRACK_ADD(TRACK_ADD(g_pTrackVertexCoords[second_vertex*3+2],g_pTrackWorldCoords[2]),0x6400); \
    NODE->split=TRI(index)[109]

/* Hardware FPATAN and live extended FCOS/FSIN -> _ftol sequences have no
 * ordinary VC4.2 C value equivalent: long double is only binary64. These
 * symbolic exceptions preserve original x87 operations without a math shim.
 * See windows_track_spline_load_matching.md. Integer/control work stays C. */
#define WRITE_HEADING(offset,dy,dx) \
    direction_y=(dy); direction_x=(dx); \
    __asm { fild direction_y } \
    __asm { fild direction_x } \
    __asm { fpatan } \
    __asm { mov eax, node } \
    __asm { fstp dword ptr [eax+offset] }
#define WRITE_INSET(output_offset,coordinate_offset,heading_offset,trig_instruction) \
    __asm { mov ecx, node } \
    __asm { fild dword ptr [ecx+coordinate_offset] } \
    __asm { fld dword ptr [ecx+heading_offset] } \
    __asm { trig_instruction } \
    __asm { fmul qword ptr g_trackSplineInsetRadius } \
    __asm { faddp st(1), st(0) } \
    __asm { call _ftol } \
    __asm { mov ecx, node } \
    __asm { mov dword ptr [ecx+output_offset], eax }
#define COMPLETE_DIRECTIONS() \
    WRITE_HEADING(42,TRACK_SUB(next->z,node->z),TRACK_SUB(next->x,node->x)); \
    WRITE_HEADING(46,TRACK_ADD(TRACK_SUB(TRACK_ADD(TRACK_SUB(next->end_z,next->z)/2,TRACK_SUB(node->z,node->end_z)/2),node->z),next->z),TRACK_ADD(TRACK_SUB(TRACK_ADD(TRACK_SUB(node->x,node->end_x)/2,TRACK_SUB(next->end_x,next->x)/2),node->x),next->x)); \
    WRITE_HEADING(50,TRACK_SUB(next->end_z,node->end_z),TRACK_SUB(next->end_x,node->end_x)); \
    WRITE_HEADING(54,TRACK_SUB(next->y,node->y),TRACK_SUB(next->x,node->x)); \
    WRITE_HEADING(58,TRACK_ADD(TRACK_SUB(TRACK_ADD(TRACK_SUB(node->y,node->end_y)/2,TRACK_SUB(next->end_y,next->y)/2),node->y),next->y),TRACK_ADD(TRACK_SUB(TRACK_ADD(TRACK_SUB(node->x,node->end_x)/2,TRACK_SUB(next->end_x,next->x)/2),node->x),next->x)); \
    WRITE_HEADING(62,TRACK_SUB(next->end_y,node->end_y),TRACK_SUB(next->end_x,node->end_x)); \
    WRITE_HEADING(66,TRACK_SUB(node->end_z,node->z),TRACK_SUB(node->end_x,node->x)); \
    WRITE_HEADING(70,TRACK_SUB(node->z,node->end_z),TRACK_SUB(node->x,node->end_x)); \
    WRITE_INSET(26,2,66,fcos); WRITE_INSET(30,10,66,fsin); \
    WRITE_INSET(34,14,70,fcos); WRITE_INSET(38,22,70,fsin)

/* @original sub_00414E40 (IGN_WIN.EXE @ 0x00414E40, original source unknown)
 * Complete4164-byte producer including its original switch-table region.
 */
int32_t sub_00414E40(void)
{
    int32_t racer, model, stats_offset, player_offset, section, road_offset;
    int32_t pointer_offset, road_index, first_vertex, second_vertex, split;
    int32_t saved_x, saved_y, saved_z, direction_y, direction_x;
    uint8_t *stats;
    volatile TrackSplineNode *node, *next;

    g_trackSplineOrder[5]=0;
    g_trackSplineOrder[1]=2;
    g_trackSplineOrder[2]=3;
    g_trackSplineOrder[0]=1;
    g_trackSplineOrder[4]=4;
    g_trackSplineOrder[6]=5;
    g_trackSplineOrder[3]=6;
    g_pRacerStats=(uint8_t *)calloc(g_NumRacers,124);
    player_offset=76; stats_offset=124;
    for(racer=1;racer<g_NumRacers;++racer) {
        /* The selector is saved-settings+12, not its named difficulty+8. */
        switch(g_gameSavedSettings.unknown_4bf58c) {
        case 0: COPY_TUNING(0,0); break;
        case 1:
            model=PLAYER_MODEL;
            *(volatile double *)(STATS+stats_offset)=g_trackSplineModelTuning[model].values[0].value*g_trackSplineDifficultyScaleA;
            break;
        case 2: case 3:
            model=PLAYER_MODEL;
            *(volatile double *)(STATS+stats_offset)=g_trackSplineModelTuning[model].values[0].value*g_trackSplineDifficultyScaleB;
            break;
        }
        COPY_TUNING(1,8); COPY_TUNING(2,16); COPY_TUNING(3,24);
        COPY_TUNING(4,32); COPY_TUNING(5,40); COPY_TUNING(6,56); COPY_TUNING(7,64);
        model=PLAYER_MODEL;
        *(volatile int32_t *)(STATS+stats_offset+72)=(int32_t)g_trackSplineModelTuning[model].values[8].value;
        player_offset+=76; stats_offset+=124;
        *(volatile uint32_t *)(STATS+stats_offset-28)=0;
        *(volatile uint16_t *)(STATS+stats_offset-24)=0;
        *(volatile uint32_t *)(STATS+stats_offset-20)=0;
        stats=STATS;
        *(volatile uint32_t *)(stats+stats_offset-16)=0;
        *(volatile uint32_t *)(stats+stats_offset-12)=0;
        stats=STATS;
        *(volatile uint32_t *)(stats+stats_offset-8)=0;
        *(volatile uint32_t *)(stats+stats_offset-4)=0;
    }
    Crt_SeedRandom((int16_t)(int32_t)*(const volatile double *)g_pGameRacerStates);
    g_pTrackSplineNodes=(uint8_t *)calloc(1500,75);
    g_pTrackSplineBufferA=calloc(50,1);
    g_pTrackSplineBufferB=calloc(3000,4);
    g_pTrackSplinePointers=(void **)calloc(g_TrackSplineCount,4);
    g_trackSplineNodeCursor=g_pTrackSplineNodes;
    g_trackSplineMarkerCursor=(uint8_t *)g_pTrackSplineBufferA;
    road_index=ROAD_AT((g_TrackSplineCount-1)*24);
    *(void ** volatile *)&g_pTrackSplinePointersB=g_pTrackSplinePointers;
    SELECT_ROAD_MODEL(road_index);
    Menu_ComputeTrackCentroid();
    g_trackSplinePreviousX=g_AverageTrackPositionX;
    g_trackSplinePreviousZ=g_AverageTrackPositionZ;
    sprintf(g_trackSplineFileName,g_trackSplineTriPathFormat,g_variable553790,g_variable552F40);
    g_trackSplineTriByteSize=g_pActivePLC[0]*500u+4u;
    g_trackSplineTriData=(uint8_t *)malloc(g_trackSplineTriByteSize);
    g_trackSplineTriLookup=(uint8_t **)malloc(g_pActivePLC[0]<<2);
    for(section=0;section<(int32_t)g_pActivePLC[0];++section)
        g_trackSplineTriLookup[section]=g_trackSplineTriData+(uint32_t)section*500u+4u;
    File_ReadAt(g_trackSplineFileName,g_trackSplineTriData,g_trackSplineTriByteSize,0);

    road_offset=0; pointer_offset=0;
    for(section=0;section<g_TrackSplineCount;++section) {
        g_pTrackSplinePointers[section]=POINTERS+pointer_offset;
        road_index=ROAD_AT(road_offset);
        if(road_index>=0) {
            SELECT_ROAD_MODEL(road_index);
            Menu_ComputeTrackCentroid();
            if(section!=0)Menu_FindTrackSplineNode((int16_t)(section-1),0,-1);
            road_index=ROAD_AT(road_offset);
            EMIT_NODE(road_index);
            POINTERS[pointer_offset]=g_trackSplineNodeCursor;
            POINTERS[pointer_offset+1]=0;
            split=(int8_t)TRI(road_index)[109];
            if(split==1) {
                saved_x=NODE->x; saved_y=NODE->y; saved_z=NODE->z;
                NODE->x=TRACK_ADD(saved_x,TRACK_SUB(NODE->end_x,saved_x)/2);
                NODE->y=TRACK_ADD(TRACK_SUB(NODE->end_y,saved_y)/2,saved_y);
                NODE->z=TRACK_ADD(TRACK_SUB(NODE->end_z,saved_z)/2,saved_z);
                g_trackSplineNodeCursor+=75;
                NODE->kind=0; NODE->tag=TRI(road_index)[0];
                NODE->x=saved_x; NODE->y=saved_y; NODE->z=saved_z;
                node=(volatile TrackSplineNode *)(void *)(g_trackSplineNodeCursor-75);
                NODE->end_x=TRACK_ADD(saved_x,TRACK_SUB(node->end_x,saved_x)/2);
                NODE->end_y=TRACK_ADD(TRACK_SUB(node->end_y,saved_y)/2,saved_y);
                NODE->end_z=TRACK_ADD(TRACK_SUB(node->end_z,saved_z)/2,saved_z);
                NODE->split=TRI(road_index)[109];
                pointer_offset+=3;
                POINTERS[pointer_offset-2]=g_trackSplineNodeCursor;
                POINTERS[pointer_offset-1]=0;
                g_trackSplineNodeCursor+=75;
                goto spline_section_done;
            } else if(split==2) {
                saved_x=NODE->end_x; saved_y=NODE->end_y; saved_z=NODE->end_z;
                NODE->end_x=TRACK_ADD(TRACK_SUB(saved_x,NODE->x)/2,NODE->x);
                NODE->end_y=TRACK_ADD(TRACK_SUB(saved_y,NODE->y)/2,NODE->y);
                NODE->end_z=TRACK_ADD(TRACK_SUB(saved_z,NODE->z)/2,NODE->z);
                g_trackSplineNodeCursor+=75;
                NODE->kind=0; NODE->tag=TRI(road_index)[0];
                node=(volatile TrackSplineNode *)(void *)(g_trackSplineNodeCursor-75);
                NODE->x=TRACK_ADD(TRACK_SUB(saved_x,node->x)/2,node->x);
                NODE->y=TRACK_ADD(TRACK_SUB(saved_y,node->y)/2,node->y);
                NODE->z=TRACK_ADD(TRACK_SUB(saved_z,node->z)/2,node->z);
                NODE->end_x=saved_x; NODE->end_y=saved_y; NODE->end_z=saved_z;
                NODE->split=TRI(road_index)[109];
                pointer_offset+=3;
                POINTERS[pointer_offset-2]=g_trackSplineNodeCursor;
                POINTERS[pointer_offset-1]=0;
                g_trackSplineNodeCursor+=75;
                goto spline_section_done;
            } else { pointer_offset+=2; g_trackSplineNodeCursor+=75; }
        } else if(road_index==-2) {
            *g_trackSplineMarkerCursor=1;
            POINTERS[pointer_offset]=g_trackSplineMarkerCursor;
            pointer_offset+=2;
            POINTERS[pointer_offset-1]=0;
            ++g_trackSplineMarkerCursor;
        }
        road_index=ROAD_AT(road_offset+12);
        if(road_index>=0) {
            SELECT_ROAD_MODEL(road_index);
            Menu_ComputeTrackCentroid();
            if(section!=0)Menu_FindTrackSplineNode((int16_t)(section-1),1,-1);
            road_index=ROAD_AT(road_offset+12);
            EMIT_NODE(road_index);
            ++pointer_offset;
            POINTERS[pointer_offset-2]=g_trackSplineNodeCursor;
            POINTERS[pointer_offset-1]=0;
            g_trackSplineNodeCursor+=75;
        } else if(road_index==-2) {
            ++pointer_offset;
            *g_trackSplineMarkerCursor=1;
            POINTERS[pointer_offset-2]=g_trackSplineMarkerCursor;
            POINTERS[pointer_offset-1]=0;
            ++g_trackSplineMarkerCursor;
        }
spline_section_done:
        road_offset+=24;
    }
    for(section=0;section<g_TrackSplineCount;++section) {
        node=(volatile TrackSplineNode *)(void *)((uint8_t **)g_pTrackSplinePointers[section])[0];
        /* Left is deliberately dereferenced even when the list entry is NULL. */
        if(node->kind==0) {
            Menu_FindTrackSplineNode((int16_t)(section+1),0,1);
            next=(volatile TrackSplineNode *)(void *)((uint8_t **)g_pTrackSplinePointers[g_SplineResultSection])[g_SplineResultRail];
            COMPLETE_DIRECTIONS();
        }
        node=(volatile TrackSplineNode *)(void *)((uint8_t **)g_pTrackSplinePointers[section])[1];
        if(node!=0 && node->kind==0) {
            Menu_FindTrackSplineNode((int16_t)(section+1),1,1);
            next=(volatile TrackSplineNode *)(void *)((uint8_t **)g_pTrackSplinePointers[g_SplineResultSection])[g_SplineResultRail];
            COMPLETE_DIRECTIONS();
        }
    }
    free(g_trackSplineTriData);
    free(g_trackSplineTriLookup);
    return 1;
}
