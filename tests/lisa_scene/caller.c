/* Run the production menu car caller, submesh emitter and point renderer. */
#include "menu.h"
#include "lisa_utilities.h"
#include <stdlib.h>
#include <string.h>

extern volatile uint32_t g_lisaMemoryTouchChecksum;

static struct {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex vertices[2];
    uint32_t polygons[6];
} mesh = { 2, 2, {{0, 0, 0}, {0, 0, 0}}, {1, 0, 0x31, 1, 1, 0x72} };
static LisaObjectVertex projected[2];
static LisaCamera camera;
static LisaObjectDescriptor descriptor[11];
static LisaSpatialObject object;
static uint32_t placements[11][5];
static void *visible[1], *submeshes[2];
static uint8_t lookup[65536], frame[4096], *sheets[1];
static uint32_t packets[16], draw[4];
static LisaDepthCommand commands[3], *buckets[6000];
static uint8_t samples[2][257];
static uint32_t expected_seed, expected_checksum;

static uint32_t next_random(void)
{
    expected_seed = expected_seed * 214013u + 2531011u;
    return (expected_seed >> 16) & 32767u;
}

static void prepare_stream(uint32_t seed, int32_t iterations)
{
    int32_t i, j, byte;
    uint32_t region, index;

    g_lisaMemoryTouchWordCount = 5;
    for (i = 0; i < 2; ++i) {
        for (j = 0; j < 257; ++j)
            samples[i][j] = (uint8_t)(j * 73 + i * 19 + 129);
        g_lisaMemoryTouchRegions[i].base = samples[i];
        g_lisaMemoryTouchRegions[i].sample_span = i ? (uint32_t)-127 : 257u;
    }
    expected_seed = seed;
    srand(seed);
    g_lisaMemoryTouchChecksum = expected_checksum = 0xfffffffcu;
    for (i = 0; i < iterations; ++i) {
        region = next_random() & 1u;
        for (j = 0; j < 3; ++j) {
            index = (next_random() * 1024u) % (region ? 127u : 257u);
            byte = samples[region][index];
            expected_checksum += (uint32_t)(byte < 128 ? byte : byte - 256);
        }
    }
}

static int stream_matches(void)
{
    return g_lisaMemoryTouchChecksum == expected_checksum &&
           (uint32_t)rand() == next_random();
}

static int car_case(int32_t iteration, int32_t depth0, int32_t depth1)
{
    int32_t first, last, i;
    uint8_t expected;
    memset(frame, 0x55, sizeof(frame));
    memset(packets, 0xa5, sizeof(packets));
    memset(draw, 0xcc, sizeof(draw));
    memset(&camera, 0, sizeof(camera));
    camera.render_pass_options[6] = 1;
    camera.render_pass_options[7] = 1;
    projected[0].x = projected[1].x = 7 * 256;
    projected[0].y = projected[1].y = 5 * 256;
    projected[0].z = depth0;
    projected[1].z = depth1;
    g_lisaMemoryTouchIteration = iteration;
    prepare_stream(0xf7b1560bu, iteration ? (iteration < 10 ? 40 : 2) : 0);

    if (Menu_DrawCarModel(42, 27, 2.0, 32, 32) != 0)
        return 180;
    if (!stream_matches())
        return 181;
    if (g_lisaMemoryTouchIteration != (iteration == 99 || !iteration ? 0 : iteration + 1))
        return 182;
    if (camera.visible_object_count != 1 || camera.depth_command_count != 2 ||
        camera.secondary_command_count || visible[0] != &object ||
        g_lisaRasterClipLeftFixed || g_lisaRasterClipTopBound ||
        g_lisaRasterClipRightBound != 64 * 256 || g_lisaRasterClipBottomBound != 64 * 256)
        return 183;
    /* Deeper first. Equal depths prepend the second command in the same bucket. */
    first = depth0 > depth1 ? 0 : 1;
    last = 1 - first;
    if (draw[0] != (uintptr_t)(packets + first * 6) ||
        draw[1] != (uintptr_t)(packets + last * 6) || draw[2] || draw[3] != 0xccccccccu)
        return 184;
    for (i = 0; i < 6000; ++i)
        if (buckets[i] != NULL)
            return 185;
    for (i = 0; i < 4096; ++i) {
        expected = i == 5 * 64 + 7 ? (last ? 0x92 : 0x4c) : 0x55;
        if (frame[i] != expected)
            return 186;
    }
    return 0;
}

int main(void)
{
    static const int32_t trials[][3] = {
        {9, 240, 720}, {10, 720, 240}, {99, 240, 240}, {0, 240, 720}, {-1, 240, 720}
    };
    static const int32_t direct[] = {-1, 0, 1, 2, 3, 40};
    unsigned i;
    int status;

    if (Lisa_InitRasterizerBridge(64, 64, 8) != 1)
        return 187;
    g_menuResolutionMode = 0;
    g_menuStartupTables.resolution_slots[0].width = 64;
    g_menuStartupTables.resolution_slots[0].height = 64;
    g_menuCarPlacementsBuffer = (uint8_t *)placements;
    placements[0][2] = 42;
    descriptor[0].object = &object;
    object.self = &object;
    g_menuModelObjects = descriptor;
    g_menuCameraObject = g_lisaCamera = &camera;
    g_lisaVisibleObjects = visible;
    submeshes[0] = &mesh;
    submeshes[1] = projected;
    g_lisaVisibleSubmeshes = submeshes;
    g_lisaDepthBuckets = buckets;
    g_lisaDepthCommands = commands;
    g_lisaDrawCommands = draw;
    g_lisaRasterPacketStorage = (uint8_t *)packets;
    g_lisaTextureSheets = sheets;
    g_lisaTextureExpansionMode = g_lisaSceneResetState = 0;
    g_lisaWorldWidth = g_lisaWorldHeight = 511;
    g_menuFrameBuffer = frame;
    g_menuShadeTablePtr = lookup;
    lookup[0x3100] = 0x4c;
    lookup[0x7200] = 0x92;
    for (i = 0; i < sizeof(trials) / sizeof(trials[0]); ++i) {
        status = car_case(trials[i][0], trials[i][1], trials[i][2]);
        if (status)
            return status;
    }
    for (i = 0; i < sizeof(direct) / sizeof(direct[0]); ++i) {
        prepare_stream(i, direct[i]);
        Lisa_TouchRandomMemory(direct[i]);
        if (!stream_matches())
            return 188;
    }
    return 0;
}
