#ifndef IGNITION_RACE_PLAYER_HUD_H
#define IGNITION_RACE_PLAYER_HUD_H
#include "race.h"
#include <stddef.h>
#pragma pack(push,4)
typedef struct RacePlayerHudFrame {
    int32_t racer_offset;
    Point2D position;
    uint32_t retained_gap;
    int32_t top, temporary, bottom, player_offset, progress_height;
    double progress[8];
    char text[32];
} RacePlayerHudFrame;
#pragma pack(pop)
typedef char HudFrame132[(sizeof(RacePlayerHudFrame)==132)?1:-1];
typedef char HudPoint4[(offsetof(RacePlayerHudFrame,position)==4)?1:-1];
typedef char HudProgress36[(offsetof(RacePlayerHudFrame,progress)==36)?1:-1];
typedef char HudText100[(offsetof(RacePlayerHudFrame,text)==100)?1:-1];
typedef char HudBinary32Transform8[(sizeof(GfxSpriteTransform)==8 && offsetof(GfxSpriteTransform,angle_radians)==4)?1:-1];
typedef char HudNoExtendedC[(sizeof(long double)==8)?1:-1];
void Race_DrawPlayerHud(int32_t player_index, uint32_t forwarded_word);
extern volatile int32_t g_hudFinishX[];
extern volatile int32_t g_hudFinishY[];
extern volatile GfxSpriteTransform g_hudFinishTransform;
extern int32_t g_hudRoadIcons[80];
#endif
