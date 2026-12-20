#include "lisa3d.h"

extern void Lisa_EmitAdaptiveTexturedBatch(void);
extern void (*g_lisaScenePolygonDispatch[])(void);
extern volatile int32_t g_lisaScenePolygonsRemaining;
extern volatile int32_t g_lisaAdaptiveBatchScreenArea;
extern volatile int32_t g_lisaAdaptiveBatchUvOrSelectedMip;
extern volatile int32_t g_lisaAdaptiveBatchDepth;
extern volatile int32_t g_lisaAdaptiveBatchQuantizedU, g_lisaAdaptiveBatchQuantizedV;
__declspec(dllimport) void __stdcall ExitProcess(unsigned long code);

struct MeshFixture {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex vertices[12];
    uint32_t polygons[5][11];
};

static struct MeshFixture mesh;
static LisaObjectVertex projected[12];
static LisaSpatialObject object;
static LisaCamera camera;
static void *objects[1], *bindings[2];
static uint32_t mip[6], packets[28];
static uint8_t *sheets[1];
static LisaDepthCommand commands[5];
static LisaDepthCommand *buckets[6000];

int main(void)
{
    static const int32_t x[] = {256, 256, 1280}, y[] = {256, 1280, 256};
    static const int32_t z[] = {2501, 2600, 2611};
    /* Screen area 24, first U and V floor to -1 and -2, final UV area is 16*24. */
    static const uint32_t uvs[4][6] = {
        {-1, -16385, -1, -15361, 1023, -16385},
        {0, 0, 0, 1024, 1024, 0},
        {0, 0, 0, 2048, 2048, 0},
        {0, 0, 0, 4096, 6144, 0},
    };
    static const uint32_t expected_tex[3] = {
        0x1ffe00d0u, /* mip[-4] + (0x34 - 32768) * 4 */
        0x20000036u, /* mip[-4] = 0x20000000 + 0x36 */
        0x40000037u, /* mip[-2] + 0x37 */
    };
    static const unsigned poly_index[3] = {0, 2, 3};
    unsigned i, j;

    mesh.vertex_count = 12;
    mesh.polygon_count = 4;
    for (i = 0; i < 4; ++i) {
        mesh.polygons[i][0] = 17;
        for (j = 0; j < 3; ++j) {
            unsigned index = i * 3 + j;
            mesh.polygons[i][1 + j] = index;
            projected[index].x = x[j] - (i == 1 ? 2048 : 0);
            projected[index].y = y[j];
            projected[index].z = z[j];
        }
        for (j = 0; j < 6; ++j)
            mesh.polygons[i][4 + j] = uvs[i][j];
        mesh.polygons[i][10] = 0x34 + i;
    }
    mesh.polygons[4][0] = 17;
    mip[0] = 0xfffffff0u;
    mip[1] = 0x20000000u;
    mip[2] = 0x30000000u;
    mip[3] = 0x40000000u;
    sheets[0] = (uint8_t *)(mip + 5);
    objects[0] = &object;
    bindings[0] = &mesh;
    bindings[1] = projected;
    *(int16_t *)((uint8_t *)&object + 30) = 210;
    camera.visible_object_count = 1;
    camera.render_pass_options[8] = 0;
    g_lisaCamera = &camera;
    g_lisaVisibleObjects = objects;
    g_lisaVisibleSubmeshes = bindings;
    g_lisaTextureSheets = sheets;
    g_lisaDepthCommands = commands;
    g_lisaRasterPacketStorage = (uint8_t *)packets;
    g_lisaDepthBuckets = buckets;
    g_lisaRasterClipLeftFixed = g_lisaRasterClipTopBound = 0;
    g_lisaRasterClipRightBound = g_lisaRasterClipBottomBound = 4096;
    g_lisaTextureExpansionMode = 0;
    g_lisaSceneResetState = 1;
    g_lisaSceneOrientationMask = 0;
    packets[27] = 0xdeadbeef;
    if (Lisa_RenderVisibleSubmeshes() != 0 || g_lisaScenePolygonDispatch[17] != Lisa_EmitAdaptiveTexturedBatch)
        ExitProcess(11);
    if (camera.depth_command_count != 3 || g_lisaScenePolygonsRemaining != 0)
        ExitProcess(12);
    if (commands[0].packet != packets || commands[1].packet != packets + 9 ||
        commands[2].packet != packets + 18 || commands[3].packet)
        ExitProcess(13);
    if (buckets[398] != commands + 2 || commands[2].next != commands + 1 ||
        commands[1].next != commands || commands[0].next || g_lisaAdaptiveBatchDepth != 398)
        ExitProcess(14);
    if (g_lisaAdaptiveBatchScreenArea != 24 || g_lisaAdaptiveBatchUvOrSelectedMip != -2)
        ExitProcess(186);
    if (g_lisaAdaptiveBatchQuantizedU != -1 || g_lisaAdaptiveBatchQuantizedV != -2)
        ExitProcess(18);
    for (i = 0; i < 3; ++i) {
        const uint32_t *packet = packets + i * 9;
        if (packet[0] != (i ? 17u : 22u) || packet[7] != (uint32_t)(uintptr_t)&mesh.polygons[poly_index[i]][4])
            ExitProcess(15);
        if (packet[8] != expected_tex[i])
            ExitProcess(186);
        for (j = 0; j < 3; ++j)
            if (packet[1 + j * 2] != (uint32_t)x[j] || packet[2 + j * 2] != (uint32_t)y[j])
                ExitProcess(16);
    }
    if (packets[27] != 0xdeadbeef)
        ExitProcess(17);
    /* Identical descriptors keep the fine triangle on opcode 17. */
    mip[5] = mip[0];
    buckets[398] = 0;
    if (Lisa_RenderVisibleSubmeshes() || packets[0] != 17 || packets[8] != 0x24)
        ExitProcess(19);
    return 0;
}
