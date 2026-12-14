#include "race.h"
#include "menu.h"
#include "crt_float_env.h"

/* Retain the game call site for the link check even under /OPT:REF.
 * Full menu startup needs the installed data and is covered in game smoke. */
static int32_t (*volatile menu_startup)(void) = Menu_InitMenuData;

static LisaCamera camera;
static uint32_t commands[2], packet[16];
static uint8_t lookup[65536];

static int check_precision(void)
{
    static const unsigned precisions[] = {CrtFpPrecision24, CrtFpPrecision53, 0};
    static const unsigned raw[] = {0, 0x200, 0x300};
    unsigned saved = _control87(0, 0);
    unsigned precision, round, flags, expected, infinity;
    int i;
    LisaRasterPerspectiveScratch value;

    for (precision = 0; precision < 3; ++precision) {
        for (round = 0; round < 4; ++round) {
            for (infinity = 0; infinity < 2; ++infinity) {
                flags = precisions[precision] | (round << 8) | (infinity * CrtFpInfinity);
                flags = _control87(flags, CrtFpPrecisionMask | CrtFpRoundingMask | CrtFpInfinity);
                expected = 0x7f | raw[precision] | (round << 10) | (infinity << 12);
                Lisa_InitRasterizerBridge(320, 200, -1);
                if (g_lisaSavedControlWord != expected ||
                    g_lisaPrecisionControlWord != (expected & 0xfcff) || _control87(0, 0) != flags)
                    return 81;
                for (i = 1; i <= 16; ++i)
                    if (g_lisaPerspectiveSteps[i] != 15 * (16 - i))
                        return 71;
                value.real = g_lisaPerspectiveReciprocals[3];
                if (value.bits != ((round == 1 || round == 3) ? 0x3eaaaaaau : 0x3eaaaaabu))
                    return 82;
                if (g_lisaPerspectiveSteps[0] || g_lisaPerspectiveReciprocals[0] != 0 ||
                    g_lisaPerspectiveScratch.integer != 4096 || g_lisaPerspectiveScale != 4096)
                    return 83;
            }
        }
    }
    _control87(saved, CrtFpPrecisionMask | CrtFpRoundingMask | CrtFpInfinity);
    return 0;
}

int main(void)
{
    int i;
    if (menu_startup != Menu_InitMenuData)
        return 84;
    g_NumRacers = 0;
    g_ScreenSizeSetting = g_IsSplitScreen = 0;
    g_gameWidth553000 = 320;
    g_gameHeight563C10 = 200;
    g_lisaCamera = &camera;
    g_lisaDrawCommands = commands;
    g_lisaRasterPacketStorage = (uint8_t *)packet;
    g_pActiveTAB = lookup;
    Race_InitGraphicsScene();
    if (g_lisaRasterizerWidth != 320 || g_lisaRasterizerHeight != 200)
        return 76;
    if (Menu_InitRasterizer(640, 480, 8) != 1 || g_lisaRasterizerWidth != 640 || g_lisaRasterizerHeight != 480)
        return 77;
    if (g_lisaWidthStepsA.step_forward != 641 || g_lisaWidthStepsA.step_backward != -639)
        return 72;
    if (g_lisaWidthStepsB.step_forward != 641 || g_lisaWidthStepsB.step_backward != -639)
        return 73;
    if (g_lisaWidthStepsC.step_forward != 641 || g_lisaWidthStepsC.step_backward != -639)
        return 74;
    for (i = 1; i <= 15002; ++i)
        if (g_lisaReciprocalTable[i-1] != 65536u / i - 1u)
            return 75;
    for (i = 0; i < 600; ++i)
        if (g_lisaRowOffsets[i] != 640*i)
            return 78;
    if (Menu_InitRasterizer(1401, 1, 8) != 1 || Lisa_InitRasterizerBridge(1, 601, 8) != 1 ||
        g_lisaRasterizerWidth != 640 || g_lisaRasterizerHeight != 480)
        return 79;
    if (Lisa_InitRasterizerBridge(-3, 0, 8) != 1 || g_lisaRowOffsets[599] != -1797)
        return 80;
    return check_precision();
}
