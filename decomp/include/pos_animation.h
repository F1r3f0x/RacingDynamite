#ifndef IGNITION_POS_ANIMATION_H
#define IGNITION_POS_ANIMATION_H
#include "lisa3d.h"
extern LisaObjectDescriptor * volatile g_posAnimatedDescriptors; /* VA 0x0054F908. */
void PosAnim_PrepareKeyframes(void);
void PosAnim_UpdatePlayback(void);
#endif
