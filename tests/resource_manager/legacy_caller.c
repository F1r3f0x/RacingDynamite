#include "geputget.h"
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#pragma pack(push, 1)
typedef struct GfxNamedPrimitiveDescriptor {
    GfxNamedPrimitiveDefault prefix;
    void *owned_name;
    void *owned_parameters;
    unsigned char opaque_tail[32];
} GfxNamedPrimitiveDescriptor;
#pragma pack(pop)

int32_t Gfx_LegacyNamedPrimitiveOpNative(const GfxNamedPrimitiveDescriptor *descriptor, int32_t id);

int main(void)
{
    static uint32_t packet[] = {12, 1, 5, 0}, slots[4];
    static GfxNamedPrimitiveDescriptor input;
    GfxNamedPrimitiveDescriptor *record;

    record = malloc(sizeof(*record));
    if (!record)
        ExitProcess(113);
    memset(record, 0, sizeof(*record));
    record->prefix.name = malloc(4);
    record->prefix.parameters = malloc(sizeof(packet));
    if (!record->prefix.name || !record->prefix.parameters)
        ExitProcess(113);
    memcpy((void *)record->prefix.name, "old", 4);
    memcpy(record->prefix.parameters, packet, sizeof(packet));

    input.prefix.name = "new";
    input.prefix.parameters = packet;
    input.opaque_tail[31] = 0xc5;
    slots[1] = (uintptr_t)record;
    g_nativeNamedControl.records = slots;
    g_nativeNamedControl.capacity = 4;
    g_nativeNamedControl.opaque_prefix[0] = 2;

    if (Gfx_LegacyNamedPrimitiveOpNative(&input, 0) != 1 ||
        g_nativeNamedControl.opaque_prefix[0] != 2 || slots[1] != (uintptr_t)record ||
        record->prefix.name == input.prefix.name || strcmp(record->prefix.name, input.prefix.name) ||
        record->prefix.parameters == input.prefix.parameters ||
        memcmp(record->prefix.parameters, input.prefix.parameters, sizeof(packet)) ||
        record->opaque_tail[31] != 0xc5)
        ExitProcess(111);

    if (Gfx_LegacyNamedPrimitiveOpNative(NULL, 1) != 0 ||
        g_nativeNamedControl.records != NULL || slots[1] != (uintptr_t)record ||
        g_nativeNamedControl.opaque_prefix[0] != 1)
        ExitProcess(112);
    return 0;
}
