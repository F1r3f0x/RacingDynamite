/* Original spatial-bucket visibility removal; source filename unknown. */
#include "lisa_object_visibility.h"
#include "lisa3d.h"
#include <stddef.h>

typedef char Lisa_HideDescriptorSize[(sizeof(LisaObjectDescriptor) == 32) ? 1 : -1];
typedef char Lisa_HideObjectSize[(sizeof(LisaSpatialObject) == 42) ? 1 : -1];
typedef char Lisa_HideStateOffset[(offsetof(LisaObjectDescriptor, runtime_state) == 28) ? 1 : -1];
typedef char Lisa_HideXOffset[(offsetof(LisaSpatialObject, position_x) == 12) ? 1 : -1];
typedef char Lisa_HideZOffset[(offsetof(LisaSpatialObject, position_z) == 20) ? 1 : -1];
typedef char Lisa_HideLinkOffset[(offsetof(LisaSpatialObject, spatial_link) == 38) ? 1 : -1];

typedef char Lisa_HideCellWidth[(sizeof(LisaSpatialObject *) == 4 &&
    offsetof(LisaObjectDescriptor, object) == 0) ? 1 : -1];

/* @original Lisa_RemoveObjectFromCell (IGN_WIN.EXE @ 0x00447150) */
int32_t Lisa_RemoveObjectFromCell(uint8_t *handle)
{
    volatile LisaObjectDescriptor *descriptor = (LisaObjectDescriptor *)handle;
    volatile LisaSpatialObject *object, *previous;
    volatile int32_t x, z;
    uint32_t index;
    volatile uint32_t *head;

    if (descriptor->runtime_state != 1)
        return 0;

    object = descriptor->object;
    z = object->position_z;
    x = object->position_x;
    index = (z / 256) * (uint32_t)g_lisaGridColumns + x / 256;
    head = (volatile uint32_t *)((uintptr_t)g_lisaGridCells + index * sizeof(void *));
    previous = (LisaSpatialObject *)*head;
    if (previous == object) {
        *head = object->spatial_link;
    } else {
        /* An active object is assumed to be present. Each advance
         * reloads the link, and a missing predecessor can fault. */
        while (previous->spatial_link != (uintptr_t)object)
            previous = (LisaSpatialObject *)previous->spatial_link;
        previous->spatial_link = object->spatial_link;
    }
    /* The detached object retains its link and its descriptor. */
    descriptor->runtime_state = 0;
    return 0;
}
