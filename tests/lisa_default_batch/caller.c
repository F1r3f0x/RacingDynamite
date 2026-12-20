#include "lisa3d.h"

extern void Lisa_EmitDefaultTexturedBatch(void);
extern void (*g_lisaScenePolygonDispatch[])(void);
extern volatile int32_t g_lisaScenePolygonsRemaining;
extern volatile int32_t g_lisaDefaultDepth;
__declspec(dllimport) void __stdcall ExitProcess(unsigned long code);

struct MeshFixture {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex vertices[9];
    uint32_t polygons[4][11];
};

static struct MeshFixture mesh;
static LisaObjectVertex projected[9];
static LisaSpatialObject object;
static LisaCamera camera;
static void *objects[1], *bindings[2];
static uint32_t mip[5], packets[19];
static uint8_t *sheets[1];
static LisaDepthCommand commands[4];
static LisaDepthCommand *buckets[6000];

int main(void)
{
    static const int32_t x[] = {256, 256, 1280}, y[] = {256, 1280, 256};
    static const int32_t z[] = {2501, 2600, 2611};
    unsigned i, j;
    mesh.vertex_count = 9;
    mesh.polygon_count = 3;
    for (i = 0; i < 3; ++i) {
        mesh.polygons[i][0] = 17;
        for (j = 0; j < 3; ++j) {
            unsigned index = i * 3 + j;
            mesh.polygons[i][1 + j] = index;
            projected[index].x = x[j] - (i == 1 ? 2048 : 0);
            projected[index].y = y[j];
            projected[index].z = z[j];
        }
        mesh.polygons[i][7] = mesh.polygons[i][8] = 512;
        mesh.polygons[i][10] = 0x34 + i;
    }
    mesh.polygons[3][0] = 17;
    mip[0] = 0xfffffff0u;
    sheets[0] = (uint8_t *)(mip + 5);
    objects[0] = &object;
    bindings[0] = &mesh;
    bindings[1] = projected;
    *(int16_t *)((uint8_t *)&object + 30) = 210;
    camera.visible_object_count = 1;
    g_lisaCamera = &camera;
    g_lisaVisibleObjects = objects;
    g_lisaVisibleSubmeshes = bindings;
    g_lisaTextureSheets = sheets;
    g_lisaDepthCommands = commands;
    g_lisaRasterPacketStorage = (uint8_t *)packets;
    g_lisaDepthBuckets = buckets;
    g_lisaRasterClipLeftFixed = g_lisaRasterClipTopBound = 0;
    g_lisaRasterClipRightBound = g_lisaRasterClipBottomBound = 4096;
    g_lisaSceneResetState = g_lisaTextureExpansionMode = g_lisaSceneOrientationMask = 0;
    packets[18] = 0xdeadbeef;
    if (Lisa_RenderVisibleSubmeshes() != 0 || g_lisaScenePolygonDispatch[17] != Lisa_EmitDefaultTexturedBatch)
        ExitProcess(11);
    if (camera.depth_command_count != 2 || g_lisaScenePolygonsRemaining != 0)
        ExitProcess(12);
    if (commands[0].packet != packets || commands[1].packet != packets + 9 || commands[2].packet)
        ExitProcess(13);
    if (buckets[398] != commands + 1 || commands[1].next != commands ||
        commands[0].next || g_lisaDefaultDepth != 398)
        ExitProcess(184);
    for (i = 0; i < 2; ++i) {
        const uint32_t *packet = packets + i * 9;
        if (packet[0] != 17 || packet[7] != (uint32_t)(uintptr_t)&mesh.polygons[2 * i][4] ||
            packet[8] != 0x24 + 2 * i)
            ExitProcess(14);
        for (j = 0; j < 3; ++j)
            if (packet[1 + j * 2] != (uint32_t)x[j] || packet[2 + j * 2] != (uint32_t)y[j])
                ExitProcess(15);
    }
    if (packets[18] != 0xdeadbeef)
        ExitProcess(16);
    return 0;
}
