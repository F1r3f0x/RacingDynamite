/* Linked caller windows only: timed/menu scratch, viewport timer or
 * volume, the actual argument(s), call and cleanup. The runner verifies
 * every opcode and relocation before execution. */
#include "menu.h"
#include "platform.h"
#include "race.h"
#include "race_viewport.h"
#include "race_state_reset.h"
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern volatile int32_t g_menuAudioEnabled;
typedef void (__cdecl *CallWindow)(int32_t, int32_t, int32_t, double);
typedef struct Example {
    int width, height, progress;
    uint32_t expected[2];
} Example;
static const Example frames[] = {
    {320, 200, 0, {1928384670u, 1928384670u}},
    {320, 200, 11, {4268876145u, 4268876145u}},
    {640, 480, 25, {1395524009u, 2459273857u}},
    {800, 600, 100, {1118313071u, 1118313071u}},
    {321, 13, 1, {3601741461u, 3601741461u}},
    {800, 600, 21, {2577571032u, 2577571032u}},
    {320, 200, -1, {1928384670u, 1928384670u}},
    {640, 480, 45, {2304310092u, 2304310092u}},
};
static uint8_t gradient[328000], lookup[65536], initial[480000];
static uint32_t crc_table[256];

static void (*volatile s_keep_viewport)(double) = Race_RenderViewportFrame;

static void __cdecl race_wave_timer(int32_t a, int32_t b, int32_t c, double d)
{
    (void)a; (void)b; (void)c; (void)d;
    Race_DrawTransitionWave((int32_t)g_RaceTimer_P2);
}

static void __cdecl race_wave_volume(int32_t a, int32_t b, int32_t c, double d)
{
    (void)a; (void)b; (void)c; (void)d;
    Race_DrawTransitionWave((int32_t)g_resetMusicVolume552F4C);
}

static CallWindow window(int menu, int offset, int index)
{
    const uint8_t *original;
    int length = 18;
    uint8_t *code;
    if (!menu) {
        if (!s_keep_viewport)
            ExitProcess(187);
        return index ? race_wave_volume : race_wave_timer;
    }
    original = (const uint8_t *)Menu_Tick + offset;
    code = VirtualAlloc(NULL, length+1, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!code)
        ExitProcess(187);
    memcpy(code, original, length);
    *(uint32_t *)(code+length-7) += (uint32_t)original - (uint32_t)code;
    code[length] = 0xc3;
    {
        DWORD old;
        if (!VirtualProtect(code, length+1, PAGE_EXECUTE_READ, &old))
            ExitProcess(188);
    }
    FlushInstructionCache(GetCurrentProcess(), code, length+1);
    return (CallWindow)code;
}

static uint8_t seed(uint32_t i)
{
    i &= 65535;
    return (uint8_t)(i*37+(i>>8)*59+13);
}

static void init(void)
{
    uint32_t i, j, crc;
    for (i=0; i<256; ++i) {
        crc = i;
        for (j=0; j<8; ++j)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0);
        crc_table[i] = crc;
    }
    for (i=0; i<sizeof(initial); ++i)
        initial[i] = seed(i);
    for (i=0; i<sizeof(gradient); ++i)
        gradient[i] = seed(65535-i);
    for (i=0; i<sizeof(lookup); ++i)
        lookup[i] = (uint8_t)(i*7+((i>>8)^0x6a)*5+31);
    g_gameViewGradientTable = gradient;
    g_pShadeTable5DFE64 = lookup;
    g_menuUnknown4be610 = lookup;
    g_menuFrameBuffer = g_gameSurfaceBuffer563DB0;
    g_menuAudioEnabled = 0;
}

static uint32_t signature(void)
{
    uint32_t i, value = 0xffffffff;
    for (i=0; i<sizeof(initial); ++i)
        value = (value >> 8) ^ crc_table[(value ^ g_gameSurfaceBuffer563DB0[i]) & 255];
    return ~value;
}

int main(void)
{
    unsigned int saved = _controlfp(0, 0);
    int menu, offsets[3], site, i, pc;
    int cases = 0;
    char options[96];
    if (!GetEnvironmentVariableA("RACING_WAVE_OFFSETS", options, sizeof(options)) ||
        sscanf(options, "%d %d %d %d", &menu, offsets, offsets+1, offsets+2) != 4)
        ExitProcess(182);
    init();
    for (site=0; site < (menu ? 3 : 2); ++site) {
        CallWindow run = window(menu, offsets[site], site);
        for (i=0; i<sizeof(frames)/sizeof(frames[0]); ++i) {
            const Example *p = frames+i;
            int mode = p->width == 320 ? 0 : p->width == 640 ? 1 : 2;
            g_menuResolutionMode = mode;
            g_gameWidth553000 = g_screenResolutions[mode].width = p->width;
            g_gameHeight563C10 = g_screenResolutions[mode].height = p->height;
            g_RaceTimer_P2 = p->progress;
            g_resetMusicVolume552F4C = p->progress;
            for (pc=0; pc<2; ++pc) {
                uint32_t crc;
                unsigned int flags = pc ? _PC_53 : _PC_64;
                memcpy(g_gameSurfaceBuffer563DB0, initial, sizeof(initial));
                _controlfp(flags, _MCW_PC | _MCW_RC);
                _clearfp();
                run(0, 0, 0, (double)p->progress);
                if ((_controlfp(0,0) & (_MCW_PC | _MCW_RC)) != flags)
                    ExitProcess(184);
                crc = signature();
                if (crc != ((!menu && i == 2 && pc == 1) ? 2490615190u : p->expected[pc])) {
                    printf("wave mismatch %d %d %d %u\n", site, i, pc, crc);
                    fflush(stdout);
                    ExitProcess(181);
                }
                ++cases;
            }
        }
        if (menu)
            VirtualFree((void *)run, 0, MEM_RELEASE);
    }
    _controlfp(saved, _MCW_PC | _MCW_RC);
    printf("wave frames %d\n", cases);
    return 0;
}
