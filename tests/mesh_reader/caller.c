#include "geputget.h"
#include "graphics_mesh_reader.h"
#include "platform.h"
#include <stdio.h>
#include <string.h>

extern volatile int32_t g_gfxMeshCurrentId;
extern const char *volatile g_gfxMeshPrefix;
extern volatile GfxImageResourceCountsView g_gfxMeshCounts;
extern volatile GfxImageResourceListsView g_gfxMeshLists;

GfxImageResourceListsView __cdecl Gfx_LoadMeshByFormat(int32_t format,
    uint8_t *input, const double *position, const struct GfxSecondaryDescriptorTriple *offset,
    const char *prefix);

static uint32_t records[5], pairs[32], lines[10];
static uint8_t empty[6] = {0x4d, 0x4d, 6};
static uint8_t chunk[] = {
    0x4d, 0x4d, 106, 0, 0, 0,         /* Root with a material and an object. */
    0xff, 0xaf, 26, 0, 0, 0,
    0, 0xa0, 8, 0, 0, 0, 'A', 0,
    0, 0xa3, 12, 0, 0, 0, 'X', '.', 'b', 'm', 'p', 0,
    0, 0x40, 74, 0, 0, 0, 'B', 0,
    0, 0x41, 66, 0, 0, 0,
    0x10, 0x41, 44, 0, 0, 0, 3, 0,    /* Three vertices. */
    0, 0, 0, 0,    0, 0, 0, 0,    0, 0, 0, 0,
    0, 0, 128, 63, 0, 0, 0, 0,    0, 0, 0, 0,
    0, 0, 0, 0,    0, 0, 128, 63, 0, 0, 0, 0,
    0x20, 0x41, 16, 0, 0, 0, 1, 0,    /* One face. */
    0, 0, 1, 0, 2, 0, 0, 0
};
static uint8_t image[] = {
    2, 1, 1, 0, 0, 2, 0, 24, 0, 0, 0, 0, 3, 0, 2, 0, 8, 0,
    'i', 'd', 10, 11, 12, 20, 21, 22,
    1, 0, 1, 0, 1, 0, 0xff
};

int main(void)
{
    GfxImageResourceListsView lists;
    FILE *file;
    GfxSpriteDescriptor *stored;
    uint8_t *pixels;
    GfxNamedPrimitiveDefault *named;
    uint32_t *packet;
    file = fopen("X.TGA", "wb");
    if (!file || fwrite(image, 1, sizeof(image), file) != sizeof(image) || fclose(file))
        ExitProcess(47);

    Gfx_InitSpritePackingState();
    g_nativeNextImageId = 1;
    g_nativeNamedControl.records = records;
    g_nativeNamedControl.capacity = 5;
    g_nativeNamedControl.opaque_prefix[0] = 2;
    g_nativeNamedPairStorage.storage = pairs;
    g_nativeNamedPairStorage.limit = 15;
    g_nativeNamedPairStorage.opaque_prefix[0] = 16;
    g_nativeNamedPairStorage.opaque_prefix[1] = 0;
    g_nativeLineControl.records = lines;
    g_nativeLineControl.capacity = 10;
    g_nativeLineControl.opaque_prefix[0] = 8;
    lists = Gfx_LoadMeshByFormat(4, chunk, 0, 0, "");
    if (!lists.image_ids || !lists.named_ids || !lists.opaque8[1])
        ExitProcess(41);
    if (lists.opaque0 || lists.opaque8[0] || *(uint32_t *)lists.opaque8[1] != 8 ||
        lists.image_ids != g_gfxMeshLists.image_ids || lists.named_ids != g_gfxMeshLists.named_ids)
        ExitProcess(48);
    if (g_gfxMeshReadCursor != chunk + sizeof(chunk) ||
        strcmp((const char *)chunk + 26, "X.TGA") || g_gfxMeshCurrentId != 8)
        ExitProcess(42);
    if (g_gfxMeshCounts.image_count != 1 || g_gfxMeshCounts.named_count != 1 ||
        g_gfxMeshLists.image_ids[0] != 1 || g_gfxMeshLists.named_ids[0] != 2)
        ExitProcess(43);
    stored = g_nativeImageRecords[1];
    if (!stored || stored->words[1] != 3 || stored->words[2] != 2 || stored->words[5] != 256)
        ExitProcess(44);
    pixels = (uint8_t *)stored->words[4];
    if (!pixels || memcmp(pixels, image + 26, 3) || memcmp(pixels + 256, image + 29, 3))
        ExitProcess(49);
    named = (GfxNamedPrimitiveDefault *)records[2];
    if (!named || strcmp(named->name, "X.TGA"))
        ExitProcess(45);
    packet = (uint32_t *)named->parameters;
    if (!packet || packet[0] != 12 || packet[1] != 1 || packet[2] != 1 || packet[3])
        ExitProcess(46);
    lists = Gfx_LoadMeshByFormat(4, empty, 0, 0, "");
    if (lists.opaque0 || lists.opaque8[0] || lists.opaque8[1] ||
        lists.image_ids || lists.named_ids || g_gfxMeshCounts.image_count ||
        g_gfxMeshCounts.named_count || g_gfxMeshReadCursor != empty + 6)
        ExitProcess(50);
    return 0;
}