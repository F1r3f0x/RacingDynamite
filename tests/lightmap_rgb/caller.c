#include "geputget.h"
#include "graphics_chunk_parser_views.h"
#include "platform.h"
#include <string.h>

typedef struct GfxResourceBakeControl {
    int32_t initialize, bake;
} GfxResourceBakeControl;

extern volatile GfxResourceBakeControl g_resourceBakeControl;
extern const uint8_t *volatile g_resourceBakePalette;
extern uint8_t *g_resourceBakeColorCube;
extern uint8_t g_resourceBakeScratch[];
void Gfx_BakeResourceLightmaps(GfxSecondaryDescriptor *camera);
int32_t Gfx_SecondaryResourceOpNative(const GfxSecondaryDescriptor *, int32_t);

static uint32_t lines[12], slots[5], names[5], pairs[32], primitive[] = {0, 0, 1};
static uint8_t palette[768], cube[32768];
static GfxSecondaryDescriptor camera, object;
static GfxPrimitiveDescriptorView record;
static GfxNamedPrimitiveDescriptor material;
static GfxPrimitiveKind1Parameters mesh;
static float vertices[] = {0,0,0, 6,0,0, 0,6,0};
static uint32_t indices[] = {3, 0, 1, 2}, materials[1];
static float uv[6];

int main(void)
{
    GfxSpriteDescriptor *image;
    const uint8_t *light = g_resourceBakeScratch;
    const uint8_t *expanded = light + 768;
    const uint8_t *modulated = expanded + 768;

    Gfx_InitSpritePackingState();
    g_nativeNextImageId = 1;
    g_nativeLineControl.records = lines;
    g_nativeLineControl.capacity = 12;
    g_nativeLineControl.opaque_prefix[0] = 9;
    g_nativeSecondaryControl.records = slots;
    g_nativeSecondaryControl.capacity = 5;
    g_nativeSecondaryControl.opaque_prefix[0] = 2;
    g_nativePrimitiveControl.records = primitive;
    g_nativeNamedControl.records = names;
    g_nativeNamedControl.capacity = 5;
    g_nativeNamedControl.opaque_prefix[0] = 1;
    g_nativeNamedPairStorage.storage = pairs;
    g_nativeNamedPairStorage.limit = 15;
    g_nativeNamedPairStorage.opaque_prefix[0] = 16;
    g_nativeNamedPairStorage.opaque_prefix[1] = 0;

    /* A six-unit triangle fits in one lighting cell. Leave the texture
     * unset to use the baker's one-pixel fallback texture, index 45. */
    material.prefix.name = "unlit";
    memcpy((void *)g_nativeNamedPrimitiveDefault, &material, sizeof(material));
    mesh.count0 = 3;
    mesh.count12 = 1;
    mesh.storage4 = vertices;
    mesh.storage16 = indices;
    mesh.storage20 = uv;
    mesh.storage28 = materials;
    record.kind = 1;
    record.parameters = &mesh;
    lines[8] = (uint32_t)&record;
    object.opaque36 = 8;
    if (Gfx_SecondaryResourceOpNative(&object, 0) != 2)
        ExitProcess(44);
    camera.opaque36 = 1;
    camera.opaque_prefix[5] = 0x40840000; /* z = 640.0 */
    palette[45 * 3] = 240;
    palette[45 * 3 + 1] = 128;
    palette[45 * 3 + 2] = 96;
    cube[2 * 1024 + 32 + 1] = 73;
    g_resourceBakePalette = palette;
    g_resourceBakeColorCube = cube;
    g_resourceBakeControl.bake = 1;
    Gfx_BakeResourceLightmaps(&camera);
    if (g_resourceBakeControl.bake || !lines[9] || !names[1])
        ExitProcess(45);
    if (light[0] != 12 || light[1] != 12 || light[2] != 12)
        ExitProcess(41);
    if (memcmp(expanded, palette + 45 * 3, 3))
        ExitProcess(42);
    if (modulated[0] != 22 || modulated[1] != 12 || modulated[2] != 9)
        ExitProcess(46);
    image = g_nativeImageRecords[2];
    if (!image || !image->words[4] || *(uint8_t *)image->words[4] != 73)
        ExitProcess(43);
    return 0;
}
