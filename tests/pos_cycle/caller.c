#include <windows.h>
#include "platform.h"
#include "pos_animation.h"
#include "race.h"

extern uint8_t * volatile g_raceTrackPositions553064;
static void (*volatile stage)(void) = Race_LoadStage3;
static int32_t (*volatile dispatch)(void) = Game_StateDispatcher;
static uint32_t placements[1] = {2};
static uint32_t animation[] = {
    0xffffffffu, 1, 2, 0,
    80, 40, 10, 3600, 7201, 0xffffffffu,
    310, 27, 99, 200, 180, 3599
};
static LisaSpatialObject object, *cells[2];
static LisaObjectDescriptor descriptors[2];

int main(void)
{
    LisaObjectDescriptor *d = descriptors+1;
    if (stage != Race_LoadStage3 || dispatch != Game_StateDispatcher)
        return 40;
    g_pActivePLC = placements;
    g_raceTrackPositions553064 = (uint8_t *)animation;
    g_posAnimatedDescriptors = descriptors;
    g_lisaGridCells = cells;
    g_lisaGridColumns = 2;
    g_lisaWorldWidth = 511;
    g_lisaWorldHeight = 255;
    d->object = &object;
    d->position_x = 80;
    d->position_y = 40;
    d->position_z = 10;
    if (Lisa_MoveDynamicObject(d) || cells[0] != &object)
        return 41;
    PosAnim_PrepareKeyframes();
    if (animation[4] != (uint32_t)-230 || animation[5] != 13 || animation[6] != (uint32_t)-89 ||
        animation[10] != 230 || animation[11] != (uint32_t)-13 || animation[12] != 89)
        return 42;
    PosAnim_UpdatePlayback();
    if (cells[0] || cells[1] != &object || object.position_x != 310 || object.position_y != 27 ||
        object.position_z != 99 || d->parameter_x != 0 || d->parameter_y != 3601 ||
        d->parameter_z != -1 || animation[3] != 1)
        return 43;
    PosAnim_UpdatePlayback();
    if (cells[0] != &object || cells[1] || d->position_x != 80 || d->position_y != 40 ||
        d->position_z != 10 || object.parameter_z != 3599 || animation[3] != 2)
        return 44;
    PosAnim_UpdatePlayback();
    if (animation[3] != 1 || object.position_x != 310 || cells[1] != &object)
        return 45;
    return 0;
}
