#ifndef IGNITION_GRAPHICS_PRIMITIVE_DESCRIPTOR_H
#define IGNITION_GRAPHICS_PRIMITIVE_DESCRIPTOR_H
#include <stdint.h>
#include <stddef.h>
typedef struct GfxPrimitiveDescriptorView {
    void *name;
    uint32_t scalar_bits;
    uint32_t flags;
    void *owned_name;
    void *owned_parameters;
    void *owned_auxiliary[6];
    uint32_t opaque44[2];
    uint32_t kind;
    void *parameters;
} GfxPrimitiveDescriptorView;
#endif
