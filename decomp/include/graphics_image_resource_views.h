#ifndef IGNITION_GRAPHICS_IMAGE_RESOURCE_VIEWS_H
#define IGNITION_GRAPHICS_IMAGE_RESOURCE_VIEWS_H
#include <stdint.h>
#include <stddef.h>
typedef struct GfxImageResourceListsView {
    uint32_t opaque0;
    uint32_t *named_ids;
    uint32_t opaque8[2];
    uint32_t *image_ids;
} GfxImageResourceListsView;
typedef struct GfxImageResourceCountsView {
    int32_t opaque0;
    int32_t named_count;
    int32_t opaque8[2];
    int32_t image_count;
} GfxImageResourceCountsView;
#endif
