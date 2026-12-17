/* Execute only the checked race caller's argument/call/cleanup span.
 * Test data, files and the synthetic palette are private to this run. */
#include "race.h"
#include "lisa_utilities.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <direct.h>

#define CUBE 262144
static uint8_t track[776], expected[CUBE], disk[CUBE], hit[CUBE];
static const char filename[] = ".\\levels\\8a83conv.tab";
typedef void (__cdecl *Setup)(void);

static Setup checked_span(void)
{
    const uint8_t *code;
    uint8_t *span;
    char offset[24];
    if (!GetEnvironmentVariableA("RACING_CUBE_START",offset,sizeof(offset)))
        ExitProcess(193);
    code = (const uint8_t *)Race_InitSceneAndCars + atoi(offset);
    if (code[0] != 0xa1 || *(uint32_t *)(code+1) != (uint32_t)&g_pTrackCOL ||
        code[10] != 0xe8 ||
        code+15+*(int32_t *)(code+11) != (const uint8_t *)Lisa_LoadOrCreateShadingTable)
        ExitProcess(194);
    span = VirtualAlloc(NULL,19,MEM_COMMIT | MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    if (!span)
        ExitProcess(195);
    memcpy(span,code,18);
    *(uint32_t *)(span+11) = (uint32_t)Lisa_LoadOrCreateShadingTable-(uint32_t)(span+15);
    span[18] = 0xc3;
    FlushInstructionCache(GetCurrentProcess(),span,19);
    return (Setup)span;
}

/* Exhaust all palette entries. No early channel exits or shared search body. */
static void reference(void)
{
    int i,j,k,x,y,z,score,minimum;
    const uint8_t *p;
    for (i = 0; i < CUBE; ++i) {
        minimum = 200000;
        p = track+8;
        for (j = 0; j < 256; ++j,p+=3) {
            x = i/4096*4 - p[0];
            y = (i/64)%64*4 - p[1];
            z = i%64*4 - p[2];
            score = x*x+y*y+z*z;
            if (score < minimum) {
                minimum = score;
                k = j;
            }
        }
        expected[i] = (uint8_t)k;
        hit[i] = (uint8_t)(i*47+(i>>8)+19);
    }
}

static int store(int length)
{
    FILE *f = fopen(filename,"wb");
    if (!f || fwrite(hit,1,length,f) != (size_t)length || fclose(f))
        return 0;
    return 1;
}

int main(void)
{
    int i, length;
    FILE *f;
    Setup setup = checked_span();
    for (i = 0; i < 767; ++i)
        track[8+i] = (uint8_t)(i*41+((i+3)>>3)*19+13);
    g_pTrackCOL = track;
    reference();
    /* Missing directory: neither the open failure nor failed output suppress
       table generation. Subsequent trials use the real CRT in the test cwd. */
    for (i = 0; i < 5; ++i) {
        if (i == 1 && _mkdir("levels") != 0)
            return 196;
        length = i == 2 ? 31 : i == 3 ? CUBE-1 : CUBE;
        if (i >= 2 && !store(length))
            return 197;
        memset((void *)g_lisaRgbPaletteLookup,0xa5,CUBE);
        setup();
        if (memcmp((const void *)g_lisaRgbPaletteLookup,i == 4 ? hit : expected,CUBE)) {
            printf("cube mismatch %d\n",i);
            return 181;
        }
        if (i == 0)
            continue;
        f = fopen(filename,"rb");
        if (!f) {
            printf("cache path mismatch %d\n",i);
            return 181;
        }
        if (fread(disk,1,CUBE,f) != CUBE || getc(f) != EOF || fclose(f) ||
            memcmp(disk,i == 4 ? hit : expected,CUBE))
            return 198;
    }
    printf("cache scenarios 5\n");
    return 0;
}
