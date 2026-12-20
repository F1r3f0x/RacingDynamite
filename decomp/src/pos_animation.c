/* Original cyclic POS keyframe delta preparation; source filename unknown. */
#include "pos_animation.h"
#include <stdint.h>
#include <stddef.h>
#include "log.h"

extern uint32_t * volatile g_pActivePLC; /* VA 0x0054F9CC; race owner. */
extern uint8_t * volatile g_raceTrackPositions553064; /* VA 0x00553064; race owner. */
typedef char Pos_WordSize[(sizeof(uint32_t) == 4) ? 1 : -1];
typedef char Pos_PointerSize[(sizeof(void *) == 4) ? 1 : -1];

/* @original PosAnim_PrepareKeyframes (IGN_WIN.EXE @ 0x004356D0) */
void PosAnim_PrepareKeyframes(void)
{
    int32_t i;

    for (i = 0; i < *(volatile int32_t *)g_pActivePLC; ++i) {
        uint32_t offset = ((volatile uint32_t *)g_raceTrackPositions553064)[i];
        volatile uint32_t *track, *frame;
        volatile uint32_t x, y, z;
        int32_t j;

        if (offset == 0xffffffffu)
            continue;
        track = (volatile uint32_t *)((uintptr_t)g_raceTrackPositions553064 + 4u * (offset + i));
        frame = track + 2;
        x = frame[0];
        y = frame[1];
        z = frame[2];

        /* Playback subtracts these deltas. Preserve all three angles and
         * close the cycle with the first position saved before any edits. */
        for (j = 0; j < (int32_t)(track[0] - 1u); ++j, frame += 6) {
            volatile uint32_t next_x = frame[6];
            volatile uint32_t current;
            frame[0] -= next_x;
            current = frame[1];
            frame[1] = current - frame[7];
            current = frame[2];
            frame[2] = current - frame[8];
        }
        frame[0] -= x;
        frame[1] -= y;
        frame[2] -= z;
    }
}

extern LisaObjectDescriptor * volatile g_posAnimatedDescriptors; /* VA 0x0054F908. */
typedef char Pos_DescriptorSize[(sizeof(LisaObjectDescriptor) == 32) ? 1 : -1];
typedef char Pos_DescriptorState[(offsetof(LisaObjectDescriptor, runtime_state) == 28) ? 1 : -1];
typedef char Pos_DescriptorX[(offsetof(LisaObjectDescriptor, position_x) == 4) ? 1 : -1];
typedef char Pos_DescriptorAngle[(offsetof(LisaObjectDescriptor, parameter_x) == 16) ? 1 : -1];

enum { PosDescriptorStride = sizeof(LisaObjectDescriptor) };
char g_posAnimateMoveError[] = "FEL VID LI_MOVEOBJECT ANIM OBJ\n"; /* VA 0x004994AC */

/* @original PosAnim_UpdatePlayback (IGN_WIN.EXE @ 0x004357A0) */
void PosAnim_UpdatePlayback(void)
{
    int32_t i;

    for (i = 0; i < *(volatile int32_t *)g_pActivePLC; ++i) {
        uint32_t offset = ((volatile uint32_t *)g_raceTrackPositions553064)[i];
        volatile uint32_t *track, *frame;
        volatile LisaObjectDescriptor *volatile object;
        volatile uint32_t cursor, delta;
        volatile int32_t angle;

        if (offset == 0xffffffffu || g_posAnimatedDescriptors[i].runtime_state != 1)
            continue;
        track = (volatile uint32_t *)((uintptr_t)g_raceTrackPositions553064 + 4u * (offset + i));
        cursor = track[1];
        if (cursor == track[0])
            track[1] = 0;
        cursor = track[1];
        frame = (volatile uint32_t *)((uintptr_t)track + 8u + cursor * 24u);

        /* Each position uses the descriptor selected before reading its
         * delta. For the three angles the game reads the frame first. */
        object = g_posAnimatedDescriptors + i;
        delta = frame[0];
        object->position_x = (int32_t)((uint32_t)object->position_x - delta);
        object = g_posAnimatedDescriptors + i;
        delta = frame[1];
        object->position_y = (int32_t)((uint32_t)object->position_y - delta);
        object = g_posAnimatedDescriptors + i;
        delta = frame[2];
        object->position_z = (int32_t)((uint32_t)object->position_z - delta);

        angle = (int32_t)frame[3];
        g_posAnimatedDescriptors[i].parameter_x = angle;
        angle = (int32_t)frame[4];
        g_posAnimatedDescriptors[i].parameter_y = angle;
        angle = (int32_t)frame[5];
        g_posAnimatedDescriptors[i].parameter_z = angle;

        /* Subtract one revolution at most, leaving negatives alone. */
        object = g_posAnimatedDescriptors + i;
        angle = object->parameter_x;
        if (angle >= 3600)
            object->parameter_x = angle - 3600;
        object = g_posAnimatedDescriptors + i;
        angle = object->parameter_y;
        if (angle >= 3600)
            object->parameter_y = angle - 3600;
        object = g_posAnimatedDescriptors + i;
        angle = object->parameter_z;
        if (angle >= 3600)
            object->parameter_z = angle - 3600;

        if (Lisa_UpdateObjectSpatialGrid(g_posAnimatedDescriptors + i) != 0)
            Log_Printf(g_posAnimateMoveError);
        ++track[1];
    }
}
