#ifndef IGNITION_LISA_DYNAMIC_OBJECT_H
#define IGNITION_LISA_DYNAMIC_OBJECT_H

#include "lisa3d.h"

/* Opt-in lifecycle additions preserve the established shared-header symbol
 * identities used by VC4.2. Types and backing belong to the existing Lisa unit. */
int32_t Lisa_SetDynamicObjectMesh(volatile LisaObjectDescriptor *descriptor,
    const volatile LisaObjectMesh *mesh, void *auxiliary, uint32_t option_a,
    uint32_t option_b, uint32_t radius, uint32_t option_c);
int32_t Lisa_ReturnDynamicObjectSlot(const volatile LisaObjectDescriptor *descriptor);

#endif
