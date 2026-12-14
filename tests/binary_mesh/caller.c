#include "geputget.h"
#include "graphics_mesh_reader.h"
#include "platform.h"
#include <stdio.h>
#include <string.h>

#include "graphics_chunk_parser_views.h"

GfxImageResourceListsView __cdecl Gfx_LoadMeshByFormat(int32_t format,
    uint8_t *input, const double *position, const GfxSecondaryDescriptorTriple *offset,
    const char *prefix);

static uint32_t records[5], pairs[32], lines[10];
static uint32_t mesh[] = {
    1, 3, 1,
    0, 0, 0, 0, 0,
    1, 0, 0, 0x3f800000, 0x3f000000,
    0, 1, 0, 0, 0,
    0, 1, 2, 0x49582e58, 0x0000004d
};
static uint8_t image[0x34e + 7];
static uint8_t data[7] = {1, 0, 1, 0, 1, 0, 0xff};

int main(void)
{
    FILE *file;
    GfxPrimitiveDescriptorView *primitive;
    GfxPrimitiveKind1Parameters *mesh_data;
    float *coords;
    GfxSpriteDescriptor *stored;
    uint8_t *pixels;
    GfxNamedPrimitiveDefault *named;
    uint32_t *packet;
    GfxImageResourceListsView lists;
    image[6] = 3;
    image[8] = 2;
    memcpy(image + 0x34e, data, sizeof(data));
    file = fopen("X.XIM", "wb");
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
    lists = Gfx_LoadMeshByFormat(3, (uint8_t *)mesh, 0, 0, "");
    if (!lists.image_ids || lists.image_ids[0] != 1 || lists.image_ids[1] ||
        !lists.named_ids || lists.named_ids[0] != 2 || lists.named_ids[1] ||
        !lists.opaque8[1] || *(uint32_t *)lists.opaque8[1] != 8)
        ExitProcess(43);
    primitive = (GfxPrimitiveDescriptorView *)lines[8];
    if (!primitive || primitive->kind != 1 || !primitive->parameters)
        ExitProcess(48);
    mesh_data = (GfxPrimitiveKind1Parameters *)primitive->parameters;
    packet = (uint32_t *)mesh_data->storage16;
    coords = (float *)mesh_data->storage20;
    if (mesh_data->count0 != 3 || mesh_data->count12 != 1 ||
        !packet || packet[0] != 3 || packet[1] || packet[2] != 1 || packet[3] != 2)
        ExitProcess(41);
    if (!coords || coords[0] || coords[1] != 65535.0f/65536 ||
        coords[2] != 65535.0f/65536 || coords[3] != 32767.0f/65536 ||
        !mesh_data->storage28 || *(uint32_t *)mesh_data->storage28 != 2)
        ExitProcess(49);
    stored = g_nativeImageRecords[1];
    if (!stored || stored->words[1] != 3 || stored->words[2] != 2 || stored->words[5] != 256)
        ExitProcess(44);
    pixels = (uint8_t *)stored->words[4];
    if (!pixels || memcmp(pixels, data, 3) || memcmp(pixels + 256, data + 3, 3))
        ExitProcess(50);
    named = (GfxNamedPrimitiveDefault *)records[2];
    if (!named || strcmp(named->name, "X.XIM"))
        ExitProcess(45);
    packet = (uint32_t *)named->parameters;
    if (!packet || packet[0] != 12 || packet[1] != 1 || packet[2] != 1 || packet[3])
        ExitProcess(46);
    return 0;
}