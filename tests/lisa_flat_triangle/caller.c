/* Native caller for Lisa_DrawRasterFlatTriangle (0x50693). */
#include <stdint.h>
#include <string.h>

typedef struct {
    uint32_t x8_8;
    uint32_t y8_8;
    uint32_t opaque_word;
} LocalEndpoint;

typedef struct {
    uint32_t opcode;
    LocalEndpoint vertices[3];
    uint32_t color_index_word;
    uint32_t shading_word;
} LocalFlatTriCmd;

typedef struct {
    uint32_t left;
    uint32_t top;
    uint32_t right;
    uint32_t bottom;
} LocalClip;

extern void Lisa_DrawRasterFlatTriangle(const LocalFlatTriCmd *command);
void Lisa_RasterPacketLoop(void) {}
extern volatile LocalClip g_lisaRasterCommandClip;
extern volatile uint32_t g_lisaRasterCommandFrame;
extern volatile uint32_t g_lisaRasterCommandLookup;
extern volatile int32_t g_lisaRasterizerWidth;
extern volatile uint32_t g_lisaReciprocalTableAddressA;
extern volatile uint32_t g_lisaRowOffsets[512];

static uint8_t s_frame[64 * 64];
static uint8_t s_lookup[4096];
static uint32_t s_recip[128];

int main(void)
{
    LocalFlatTriCmd cmd;
    uint32_t i;
    uint32_t lit = 0;

    memset(s_frame, 0, sizeof(s_frame));
    for (i = 0; i < sizeof(s_lookup); ++i) {
        s_lookup[i] = (uint8_t)((i & 0x7fu) + 1u);
    }
    s_recip[0] = 0u;
    for (i = 1; i < 128; ++i) {
        s_recip[i] = 65536u / i;
    }
    for (i = 0; i < 64; ++i) {
        g_lisaRowOffsets[i] = i * 64u;
    }
    g_lisaRasterizerWidth = 64;
    g_lisaRasterCommandFrame = (uint32_t)(uintptr_t)s_frame;
    g_lisaRasterCommandLookup = (uint32_t)(uintptr_t)s_lookup;
    g_lisaReciprocalTableAddressA = ((uint32_t)(uintptr_t)s_recip) >> 2;
    g_lisaRasterCommandClip.left = 0;
    g_lisaRasterCommandClip.top = 0;
    g_lisaRasterCommandClip.right = 63;
    g_lisaRasterCommandClip.bottom = 63;

    memset(&cmd, 0, sizeof(cmd));
    cmd.vertices[0].x8_8 = 20u << 8;
    cmd.vertices[0].y8_8 = 10u << 8;
    cmd.vertices[1].x8_8 = 30u << 8;
    cmd.vertices[1].y8_8 = 20u << 8;
    cmd.vertices[2].x8_8 = 12u << 8;
    cmd.vertices[2].y8_8 = 28u << 8;
    cmd.color_index_word = 0x01u;
    cmd.shading_word = 0x0200u;

    Lisa_DrawRasterFlatTriangle(&cmd);
    for (i = 0; i < sizeof(s_frame); ++i) {
        if (s_frame[i] != 0) {
            lit++;
        }
    }
    if (lit < 50u) {
        return 86;
    }
    return 0;
}
