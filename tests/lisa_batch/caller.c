#include "expected.h"
#include "lisa3d.h"

extern void Lisa_EmitTexturedPolygonBatch(void);
extern void (*g_lisaScenePolygonDispatch[])(void);
extern int32_t volatile g_lisaScenePolygonsRemaining;
__declspec(dllimport) void __stdcall ExitProcess(unsigned long code);

struct MeshFixture {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex object_vertices[9];
    uint32_t polys[4][11];
};
static struct MeshFixture mesh;
static LisaObjectVertex projected[9];
static LisaSpatialObject object;
static LisaCamera camera;
static void *objects[1], *submeshes[2];
static uint32_t mip[5], packets[35];
static uint8_t *sheets[1];
static LisaDepthCommand commands[4];
static LisaDepthCommand *buckets[6000];

int main(void)
{
    unsigned i, j;
    static const int x[3] = {256, 256, 1280}, y[3] = {256, 1280, 256};
    static const int z[3] = {2501, 2600, 2611};
    static const int uv[6] = {0, 0, 0, 512, 512, 0};
    mesh.vertex_count = 9;
    mesh.polygon_count = 3;
    for (i = 0; i < 3; ++i) {
        mesh.polys[i][0] = 17;
        for (j = 0; j < 3; ++j) {
            unsigned index = i * 3 + j;
            mesh.polys[i][1 + j] = index;
            projected[index].x = x[j] - (i == 1 ? 2048 : 0);
            projected[index].y = y[j];
            projected[index].z = z[j];
        }
        for (j = 0; j < 6; ++j)
            mesh.polys[i][4 + j] = uv[j];
        mesh.polys[i][10] = 0x34 + i;
    }
    mesh.polys[3][0] = 17;
    for (i = 0; i < 5; ++i)
        mip[i] = 0x12340000 + 256 * i;
    sheets[0] = (uint8_t *)(mip + 5);
    objects[0] = &object;
    submeshes[0] = &mesh;
    submeshes[1] = projected;
    camera.render_pass_options[8] = 1;
    camera.visible_object_count = 1;
    g_lisaCamera = &camera;
    g_lisaVisibleObjects = objects;
    g_lisaVisibleSubmeshes = submeshes;
    g_lisaTextureSheets = sheets;
    g_lisaDepthCommands = commands;
    g_lisaRasterPacketStorage = (uint8_t *)packets;
    g_lisaDepthBuckets = buckets;
    g_lisaRasterClipLeftFixed = g_lisaRasterClipTopBound = 0;
    g_lisaRasterClipRightBound = g_lisaRasterClipBottomBound = 4096;
    g_lisaSceneResetState = g_lisaTextureExpansionMode = g_lisaSceneOrientationMask = 0;
    packets[34] = 0xdeadbeef;
    if (Lisa_RenderVisibleSubmeshes() != 0)
        ExitProcess(11);
    if (g_lisaScenePolygonDispatch[17] != Lisa_EmitTexturedPolygonBatch)
        ExitProcess(12);
    if (camera.depth_command_count != 2 || g_lisaScenePolygonsRemaining != 0)
        ExitProcess(13);
    if (commands[0].packet != packets || commands[1].packet != packets + 17 || commands[2].packet)
        ExitProcess(14);
    if (buckets[482] != commands + 1 || commands[1].next != commands || commands[0].next)
        ExitProcess(15);
    for (i = 0; i < 34; ++i)
        if (packets[i] != expected[i])
            ExitProcess(32 + i);
    if (packets[34] != 0xdeadbeef)
        ExitProcess(16);
    return 0;
}
