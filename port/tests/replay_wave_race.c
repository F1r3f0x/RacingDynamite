/* Run the reviewed race body through the same VC4.2 CRT as the game. */
#include <float.h>
#include <fcntl.h>
#include <io.h>
#include <math.h>
#include <stdio.h>

typedef unsigned char uint8_t;
typedef long int32_t;
typedef unsigned long uint32_t;

static uint8_t g_gameSurfaceBuffer[480000], texture[328000], shade[65536];
static uint8_t *g_gameViewGradientTable = texture, *g_pShadeTable = shade;
static int32_t g_gameWidth, g_gameHeight;

/* RACE_WAVE_BODY */

static uint32_t crc_table[256];

static uint8_t seed(uint32_t i) {
    i &= 65535;
    return (uint8_t)(i*37 + (i>>8)*59 + 13);
}

static uint32_t signature(void) {
    uint32_t i, value = 0xffffffffUL;
    for (i=0; i<sizeof(g_gameSurfaceBuffer); ++i)
        value = (value >> 8) ^ crc_table[(value ^ g_gameSurfaceBuffer[i]) & 255];
    return ~value;
}

static uint32_t frame(int progress) {
    uint32_t i;
    for (i=0; i<sizeof(g_gameSurfaceBuffer); ++i)
        g_gameSurfaceBuffer[i] = seed(i);
    Race_DrawTransitionWave(progress);
    return signature();
}

int main(void) {
    static const int dims[3][2] = {{320,200}, {640,480}, {800,600}};
    int mode, progress;
    uint32_t i, bit, value;

    for (i=0; i<256; ++i) {
        value = i;
        for (bit=0; bit<8; ++bit)
            value = (value >> 1) ^ ((value & 1) ? 0xedb88320UL : 0);
        crc_table[i] = value;
    }
    for (i=0; i<sizeof(texture); ++i)
        texture[i] = seed(65535-i);
    for (i=0; i<sizeof(shade); ++i)
        shade[i] = (uint8_t)(i*7 + ((i>>8)^0x6a)*5 + 31);

    _controlfp(_PC_64, _MCW_PC | _MCW_RC);
    g_gameWidth = 640;
    g_gameHeight = 480;
    printf("%lu\n", frame(25));
    if (_setmode(_fileno(stdin), _O_BINARY) == -1 ||
        fread(texture, 1, 324000, stdin) != 324000)
        return 1;

    for (mode=0; mode<3; ++mode) {
        g_gameWidth = dims[mode][0];
        g_gameHeight = dims[mode][1];
        for (progress=-1; progress<=100; ++progress)
            printf("%ld %ld %d %lu\n", g_gameWidth, g_gameHeight, progress, frame(progress));
    }
    return 0;
}
