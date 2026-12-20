#include "lisa3d.h"

extern void Lisa_EmitDefaultExtendedTexturedBatch(void);
extern void (*g_lisaScenePolygonDispatch[])(void);
extern volatile int32_t g_lisaScenePolygonsRemaining;
extern volatile int32_t g_lisaOp21BatchScreenArea;
extern volatile int32_t g_lisaOp21BatchUvOrSelectedMip;
extern volatile int32_t g_lisaOp21BatchDepth;
extern volatile int32_t g_lisaOp21BatchMeanDepth;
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
static uint32_t mip[6], packets[52];
static uint8_t *sheets[1];
static LisaDepthCommand commands[5];
static LisaDepthCommand *buckets[6000];

int main(void)
{
    static const int32_t x[] = {256, 256, 1280}, y[] = {256, 1280, 256};
    /* Depth 480 uses the original vertices, 600 interpolates, 720 uses the mean. */
    static const int32_t z[4][3] = {
        {2400, 2560, 2720}, {1000, 1000, 1000}, {3001, 3200, 3399}, {3500, 3840, 4180}
    };
    static const int32_t expected_z[3][3] = {
        {2400, 2560, 2720}, {3101, 3200, 3299}, {3840, 3840, 3840}
    };
    static const uint32_t uvs[4][6] = {
        {0, 0, 0, 1024, 1024, 0},
        {0, 0, 0, 1024, 1024, 0},
        {0, 0, 0, 2048, 2048, 0},
        {0, 0, 0, 2048, 3072, 0}
    };
    static const uint32_t expected_tex[3] = {0x24, 0x20000036, 0x30000037};
    static const unsigned poly_index[3] = {0, 2, 3};
    static const unsigned bucket[3] = {308, 428, 548};
    unsigned i, j;

    mesh.vertex_count = 12;
    mesh.polygon_count = 4;
    for (i = 0; i < 4; ++i) {
        mesh.polygons[i][0] = 21;
        for (j = 0; j < 3; ++j) {
            unsigned index = i * 3 + j;
            mesh.polygons[i][1 + j] = index;
            projected[index].x = x[j] - (i == 1 ? 2048 : 0);
            projected[index].y = y[j];
            projected[index].z = z[i][j];
        }
        for (j = 0; j < 6; ++j)
            mesh.polygons[i][4 + j] = uvs[i][j];
        mesh.polygons[i][10] = 0x34 + i;
    }
    mesh.polygons[4][0] = 21;
    mip[0] = 0xfffffff0u;
    mip[1] = 0x20000000u;
    mip[2] = 0x30000000u;
    mip[3] = 0x40000000u;
    sheets[0] = (uint8_t *)(mip + 5);
    objects[0] = &object;
    bindings[0] = &mesh;
    bindings[1] = projected;
    *(int16_t *)((uint8_t *)&object + 30) = 200;
    camera.visible_object_count = 1;
    camera.render_pass_options[8] = 1;
    g_lisaCamera = &camera;
    g_lisaVisibleObjects = objects;
    g_lisaVisibleSubmeshes = bindings;
    g_lisaTextureSheets = sheets;
    g_lisaDepthCommands = commands;
    g_lisaRasterPacketStorage = (uint8_t *)packets;
    g_lisaDepthBuckets = buckets;
    g_lisaRasterClipLeftFixed = g_lisaRasterClipTopBound = 0;
    g_lisaRasterClipRightBound = g_lisaRasterClipBottomBound = 4096;
    g_lisaTextureExpansionMode = 1;
    g_lisaSceneResetState = 1;
    g_lisaSceneOrientationMask = 0;
    packets[51] = 0xdeadbeef;
    if (Lisa_RenderVisibleSubmeshes() || g_lisaScenePolygonDispatch[21] != Lisa_EmitDefaultExtendedTexturedBatch)
        ExitProcess(11);
    if (camera.depth_command_count != 3 || g_lisaScenePolygonsRemaining || commands[3].packet)
        ExitProcess(12);
    if (packets[34] != 20)
        ExitProcess(187);
    if (g_lisaOp21BatchScreenArea != 24 || g_lisaOp21BatchUvOrSelectedMip != -3 ||
        g_lisaOp21BatchDepth != 548 || g_lisaOp21BatchMeanDepth != 3840)
        ExitProcess(13);
    for (i = 0; i < 3; ++i) {
        uint32_t *packet = packets + i * 17;
        if (commands[i].packet != packet || buckets[bucket[i]] != commands + i || commands[i].next)
            ExitProcess(14);
        if (packet[0] != 20 || packet[1] != expected_tex[i])
            ExitProcess(15);
        for (j = 0; j < 3; ++j)
            if (packet[2 + 3*j] != (uint32_t)x[j] || packet[3 + 3*j] != (uint32_t)y[j] ||
                packet[4 + 3*j] != (uint32_t)expected_z[i][j])
                ExitProcess(16);
        for (j = 0; j < 6; ++j)
            if (packet[11 + j] != uvs[poly_index[i]][j])
                ExitProcess(17);
        buckets[bucket[i]] = 0;
    }
    if (packets[51] != 0xdeadbeef)
        ExitProcess(18);

    /* The other selector branch keeps slot 21 but forces the base mip. */
    g_lisaTextureExpansionMode = 0;
    g_lisaSceneResetState = 0;
    camera.render_pass_options[8] = 0;
    packets[27] = 0xdeadbeef;
    if (Lisa_RenderVisibleSubmeshes() || g_lisaScenePolygonDispatch[21] != Lisa_EmitDefaultExtendedTexturedBatch ||
        camera.depth_command_count != 3 || commands[3].packet || packets[27] != 0xdeadbeef)
        ExitProcess(19);
    for (i = 0; i < 3; ++i) {
        uint32_t *packet = packets + i * 9;
        if (commands[i].packet != packet || buckets[bucket[i]] != commands + i ||
            packet[0] != 17 || packet[7] != (uint32_t)(uintptr_t)&mesh.polygons[poly_index[i]][4] ||
            packet[8] != 0x24 + poly_index[i])
            ExitProcess(20);
    }
    return 0;
}
