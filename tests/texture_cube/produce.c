/* Exercise the linked race setup, producer, both filters and real allocator.
 * The zero-key collision cases distinguish a hit from a generated pattern. */
#include "race.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern volatile uint32_t g_raceTrackTextureBytes54F974;
typedef int32_t (__cdecl *Build)(void);
static uint8_t *sheets[9], track[776], pixels[256*128];
static void *owned[16];

static Build race_span(void)
{
    char offset[24];
    const uint8_t *source;
    uint8_t *span;
    if (!GetEnvironmentVariableA("RACING_MIP_START",offset,sizeof(offset)))
        ExitProcess(193);
    source = (const uint8_t *)Race_InitSceneAndCars + atoi(offset);
    if (source[53] != 0xe8 ||
        source+58+*(int32_t *)(source+54) != (const uint8_t *)Lisa_GenerateMipmaps)
        ExitProcess(194);
    span = VirtualAlloc(NULL,64,MEM_COMMIT | MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    if (!span)
        ExitProcess(195);
    /* The surrounding caller normally saves EBX. Preserve it across the
       captured range, which sets the index of the next texture sheet. */
    span[0] = 0x53;
    memcpy(span+1,source,61);
    *(uint32_t *)(span+55) = (uint32_t)Lisa_GenerateMipmaps-(uint32_t)(span+59);
    span[62] = 0x5b;
    span[63] = 0xc3;
    FlushInstructionCache(GetCurrentProcess(),span,64);
    return (Build)span;
}

static uint8_t *plane(int slot, int length)
{
    uint8_t *raw = (uint8_t *)owned[slot];
    uint8_t *aligned = (uint8_t *)(((uint32_t)raw+65535u) & 0xffff0000u);
    int i;
    if (!raw || g_lisaMemoryTouchRegions[slot-1].base != aligned ||
        g_lisaMemoryTouchRegions[slot-1].sample_span != (uint32_t)length)
        ExitProcess(196);
    for (i = 0; i < length+65535; ++i) {
        if ((raw+i < aligned || raw+i >= aligned+length) && raw[i])
            ExitProcess(197);
    }
    return aligned;
}

static int run(Build build, int test, int height)
{
    int expand = test != 0;
    int i,j,k,n,strip;
    uint8_t *p;
    LisaTextureBinding *binding;

    memset(owned,0,sizeof(owned));
    memset(sheets,0,sizeof(sheets));
    memset(track,0,sizeof(track));
    memset(track,0xfc,8);
    memset(pixels,test >= 4 ? 0 : 7,sizeof(pixels));
    if (test >= 4) {
        pixels[2] = test == 4 ? 34 : 32;
        pixels[3] = test == 4 ? 254 : 255;
        pixels[258] = 64;
        pixels[259] = 1;
    }
    /* With black palette entries the original error recurrence remains
       below 16. A different rounding bias escapes lookup cell zero. */
    memset((void *)g_lisaRgbPaletteLookup,199,LISA_RGB_PALETTE_LOOKUP_SIZE);
    g_lisaRgbPaletteLookup[0] = 65;
    g_lisaTextureExpansionMode = expand ? 0 : 0x13131313;
    g_lisaOwnedAllocations = owned;
    g_lisaOwnedAllocationCount = 0;
    g_lisaMemoryTouchWordCount = 0;
    g_lisaMemoryTouchIteration = 5;
    g_lisaSceneResetState = 6;
    g_lisaTextureSheets = sheets;
    sheets[0] = pixels;
    g_pTrackCOL = track;
    g_raceTrackTextureBytes54F974 = height*256;
    if (build() != 0)
        return 190;
    n = expand ? 7 : 3;
    if (g_lisaOwnedAllocationCount != n || g_lisaMemoryTouchWordCount != 2*(n-1) ||
        g_lisaMemoryTouchIteration != 1 || g_lisaSceneResetState != 1)
        return 191;
    binding = (LisaTextureBinding *)owned[0];
    if (!binding || sheets[0] != (uint8_t *)binding->expanded_planes ||
        binding->mip_levels[0] != pixels)
        return 192;
    for (i = 1; i <= 2; ++i) {
        p = plane(i,height*256);
        if (binding->mip_levels[i] != p)
            return 193;
        for (j = 0; j < height*256; ++j) {
            if (p[j] != (j/256 < height/64*64 ? 65 : 0))
                return 194;
        }
    }
    if (binding->mip_levels[3] != p || binding->mip_levels[4] != p)
        return 195;
    if (!expand) {
        if (binding->expanded_planes[0] != pixels) {
            printf("binding mismatch %d\n",test);
            return 181;
        }
        for (j = 1; j < 16; ++j) {
            if (binding->expanded_planes[j])
                return 196;
        }
    } else {
        for (strip = 0; strip < 4; ++strip) {
            p = plane(3+strip,height*1024);
            for (j = 0; j < 4; ++j) {
                if (binding->expanded_planes[strip*4+j] != p)
                    return 197;
            }
            for (j = 0; j < height*1024; ++j) {
                k = (j%256)/4;
                if (test == 4)
                    i = !strip && j < 1024 && !k ? 0 : 65;
                else if (test == 5)
                    i = !strip && k >= 1 && k <= 3 ? 65 : 0;
                else
                    i = 65;
                if (p[j] != i) {
                    printf("pattern mismatch %d %d %d\n",test,strip,j);
                    return 181;
                }
            }
        }
    }
    for (i = 0; i < n; ++i)
        free(owned[i]);
    return 0;
}

int main(void)
{
    int heights[] = {128,128,100,0,2,2};
    int i, result;
    Build build = race_span();
    for (i = 0; i < 6; ++i) {
        result = run(build,i,heights[i]);
        if (result)
            return result;
    }
    puts("producer scenarios 6");
    return 0;
}
