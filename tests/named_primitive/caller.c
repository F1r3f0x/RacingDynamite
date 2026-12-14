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

int32_t Gfx_NamedPrimitiveOpNative(const GfxNamedPrimitiveDescriptor *descriptor, int32_t id);
void Gfx_CopyNamedPrimitiveDescriptor(GfxNamedPrimitiveDescriptor *descriptor, int32_t id);
void Gfx_CopyNamedPrimitiveByStem(GfxNamedPrimitiveDescriptor *output, const char *name);
void Gfx_FreeNamedPrimitiveDescriptor(GfxNamedPrimitiveDescriptor *descriptor);
void Gfx_TickNamedPrimitivePrefix(uint32_t unused_word);
int32_t Gfx_FindNamedResource(const char *name);

static uint32_t packet[] = { 12, 0x11223344, 0xfff, 0 };
static uint32_t records[5], primitive[] = { 0, 0, 1 }, pairs[32];
static GfxNamedPrimitiveDescriptor first, input;

int main(void)
{
    GfxNamedPrimitiveDescriptor *record;
    GfxNamedPrimitiveDescriptor copy;

    records[0] = (uint32_t)&first;
    first.prefix.opaque4 = 4;
    g_nativePrimitiveControl.records = primitive;
    g_nativeNamedControl.records = records;
    g_nativeNamedControl.capacity = 5;
    g_nativeNamedControl.opaque_prefix[0] = 1;
    g_nativeNamedPairStorage.storage = pairs;
    g_nativeNamedPairStorage.limit = 15;
    g_nativeNamedPairStorage.opaque_prefix[0] = 16;
    g_nativeNamedPairStorage.opaque_prefix[1] = 0;

    input.prefix.opaque4 = 1;
    input.prefix.opaque8 = 1;
    input.prefix.parameters = packet;
    input.prefix.name = "A";
    input.opaque_tail[31] = 0x73;
    if (Gfx_NamedPrimitiveOpNative(&input, 0) != 1 || !records[1])
        ExitProcess(41);
    record = (GfxNamedPrimitiveDescriptor *)records[1];
    if (record->prefix.name == input.prefix.name || Gfx_FindNamedResource("A") != 1 ||
        record->prefix.parameters == packet || !record->prefix.parameters ||
        memcmp(record->prefix.parameters, packet, sizeof(packet)) || record->opaque_tail[31] != 0x73)
        ExitProcess(42);

    memcpy((void *)g_nativeNamedPrimitiveDefault, &input, sizeof(input));
    Gfx_CopyNamedPrimitiveDescriptor(&copy, 0);
    if (!copy.owned_name || copy.owned_name != copy.prefix.name || copy.owned_name == input.prefix.name)
        ExitProcess(47);
    Gfx_FreeNamedPrimitiveDescriptor(&copy);

    /* The stem scan dereferences every slot, so expose just the two live entries. */
    first.prefix.name = "first";
    g_nativeNamedControl.capacity = 2;
    memset(&copy, 0, sizeof(copy));
    Gfx_CopyNamedPrimitiveByStem(&copy, "A.bmp");
    if (!copy.owned_parameters || copy.owned_parameters != copy.prefix.parameters ||
        copy.owned_parameters == record->prefix.parameters || memcmp(copy.owned_parameters, packet, sizeof(packet)))
        ExitProcess(48);
    Gfx_FreeNamedPrimitiveDescriptor(&copy);
    g_nativeNamedControl.capacity = 5;

    /* Q collides with A. After A expires the strict gap test leaves Q behind. */
    input.prefix.name = "Q";
    if (Gfx_NamedPrimitiveOpNative(&input, 0) != 2 || Gfx_FindNamedResource("Q") != 2)
        ExitProcess(45);
    Gfx_TickNamedPrimitivePrefix(0);
    if (first.prefix.opaque4 != 3 || records[1] || g_nativeNamedPairStorage.opaque_prefix[1] != 1 ||
        pairs[2] || pairs[3] || pairs[4] != 'Q' || pairs[5] != 2 || Gfx_FindNamedResource("Q"))
        ExitProcess(43);
    if (g_nativeNamedControl.opaque_prefix[0] != 1)
        ExitProcess(44);
    if (Gfx_NamedPrimitiveOpNative(0, 2) != 0 || records[2])
        ExitProcess(46);
    return 0;
}
