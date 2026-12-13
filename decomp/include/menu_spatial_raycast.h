#ifndef IGNITION_MENU_SPATIAL_RAYCAST_H
#define IGNITION_MENU_SPATIAL_RAYCAST_H
#include "lisa3d.h"
#include <stddef.h>
#include <stdint.h>
/* Complete fixed result published by native412FC0; misses change kind only. */
typedef struct MenuSpatialRaycastResult {
    int32_t kind;
    int32_t normal_x, normal_y, normal_z;
    LisaObjectVertex vertices[3];
    const LisaSpatialObject *owner;
    int32_t option_b, option_a;
} MenuSpatialRaycastResult;
/* Consumed cell layout; counts do not establish candidate-buffer capacity. */
typedef struct MenuSpatialRaycastCell {
    const void * const *positive;
    const void * const *negative;
    uint16_t negative_count, positive_count;
} MenuSpatialRaycastCell;
typedef struct MenuSpatialRaycastScratch {
    const void *selected;
    int32_t kind;
    LisaObjectVertex translation;
    LisaObjectVertex vertices[3];
    const LisaSpatialObject *owner;
    int32_t option_b, option_a;
    int32_t score, query_z, query_x;
    const void *cursor;
    const MenuSpatialRaycastCell *cell;
} MenuSpatialRaycastScratch;
extern volatile MenuSpatialRaycastResult g_menuSpatialRayResult; /* VA004C53E0 */
extern volatile MenuSpatialRaycastScratch g_menuSpatialRayScratch; /* VA004C542C */
extern volatile uint8_t * volatile g_menuSpatialRayEnd; /* VA004C53D8 */
/* The base is evidenced; no static allocation end is known. */
/* Original image backing: windows_zero_fill_layout.md; individual end unknown. */
extern volatile uint8_t g_menuSpatialRayCandidates[]; /* VA0063A170 */
volatile MenuSpatialRaycastResult *Menu_RaycastSpatialGrid(int32_t x, int32_t y, int32_t z);
typedef char MenuRayResult64[(sizeof(MenuSpatialRaycastResult) == 64) ? 1 : -1];
typedef char MenuRayVertices16[(offsetof(MenuSpatialRaycastResult, vertices) == 16) ? 1 : -1];
typedef char MenuRayOwner52[(offsetof(MenuSpatialRaycastResult, owner) == 52) ? 1 : -1];
typedef char MenuRayOptions56[(offsetof(MenuSpatialRaycastResult, option_b) == 56 && offsetof(MenuSpatialRaycastResult, option_a) == 60) ? 1 : -1];
typedef char MenuRayCell12[(sizeof(MenuSpatialRaycastCell) == 12) ? 1 : -1];
typedef char MenuRayCellCounts8[(offsetof(MenuSpatialRaycastCell, negative_count) == 8 && offsetof(MenuSpatialRaycastCell, positive_count) == 10) ? 1 : -1];
typedef char MenuRayScratch88[(sizeof(MenuSpatialRaycastScratch) == 88) ? 1 : -1];
typedef char MenuRayScratchTranslation8[(offsetof(MenuSpatialRaycastScratch, translation) == 8) ? 1 : -1];
typedef char MenuRayScratchVertices20[(offsetof(MenuSpatialRaycastScratch, vertices) == 20) ? 1 : -1];
typedef char MenuRayScratchOwner56[(offsetof(MenuSpatialRaycastScratch, owner) == 56) ? 1 : -1];
typedef char MenuRayScratchOptions60[(offsetof(MenuSpatialRaycastScratch, option_b) == 60 && offsetof(MenuSpatialRaycastScratch, option_a) == 64) ? 1 : -1];
typedef char MenuRayScratchScore68[(offsetof(MenuSpatialRaycastScratch, score) == 68) ? 1 : -1];
typedef char MenuRayScratchZ72[(offsetof(MenuSpatialRaycastScratch, query_z) == 72 && offsetof(MenuSpatialRaycastScratch, query_x) == 76) ? 1 : -1];
typedef char MenuRayScratchCursor80[(offsetof(MenuSpatialRaycastScratch, cursor) == 80 && offsetof(MenuSpatialRaycastScratch, cell) == 84) ? 1 : -1];
typedef char MenuRayObjectPose12[(offsetof(LisaSpatialObject, position_x) == 12 && offsetof(LisaSpatialObject, position_y) == 16 && offsetof(LisaSpatialObject, position_z) == 20) ? 1 : -1];
typedef char MenuRayObjectOptions30[(offsetof(LisaSpatialObject, option_a) == 30 && offsetof(LisaSpatialObject, option_b) == 32) ? 1 : -1];
typedef char MenuRayVertex12[(sizeof(LisaObjectVertex) == 12 && offsetof(LisaObjectVertex, y) == 4 && offsetof(LisaObjectVertex, z) == 8) ? 1 : -1];
typedef char MenuRayPointer4[(sizeof(void *) == 4 && sizeof(int32_t) == 4 && sizeof(uint16_t) == 2) ? 1 : -1];
typedef char MenuRayResultNormal4[(offsetof(MenuSpatialRaycastResult, kind) == 0 && offsetof(MenuSpatialRaycastResult, normal_x) == 4 && offsetof(MenuSpatialRaycastResult, normal_y) == 8 && offsetof(MenuSpatialRaycastResult, normal_z) == 12) ? 1 : -1];
typedef char MenuRayCellPointers0[(offsetof(MenuSpatialRaycastCell, positive) == 0 && offsetof(MenuSpatialRaycastCell, negative) == 4) ? 1 : -1];
typedef char MenuRayScratchSelected0[(offsetof(MenuSpatialRaycastScratch, selected) == 0 && offsetof(MenuSpatialRaycastScratch, kind) == 4) ? 1 : -1];
#endif
