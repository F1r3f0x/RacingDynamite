#include "race_hud_load.h"
#include "race.h"
#include "geputget.h"
#include "mem.h"
#include <string.h>
__declspec(dllimport) void __stdcall ExitProcess(unsigned long code);
static const unsigned slots[9]={17,23,26,18,24,27,19,25,28};

int main(void)
{
    unsigned i,j,selected;
    Mem_InitPools();
    Mem_InitHandles();
    g_variable55307C=Mem_CreatePool("HUD fixture");
    if(g_variable55307C!=1)ExitProcess(11);
    RACE_LIVE_ALLOCATION_BYTES=(int32_t)0xfffffff0u;
    for(i=0;i<49;++i)g_raceHudAssetHandles[i]=(GfxSpriteHandle *)(uintptr_t)(0xa5000000u+i);
    Race_LoadHudFonts();
    if((uint32_t)RACE_LIVE_ALLOCATION_BYTES!=16u || !g_pHudFontData525E58)ExitProcess(12);
    for(i=0;i<32;++i)if(g_pHudFontData525E58[i]!=(uint8_t)i)ExitProcess(13);
    for(i=0;i<9;++i){
        if((uint32_t)(uintptr_t)g_raceHudAssetHandles[slots[i]]!=i)ExitProcess(42);
        if(g_fonts[i].in_use!=1 || g_fonts[i].height!=16+i || g_fonts[i].spacing!=32+i ||
           g_fonts[i].field_18!=256+i || g_fonts[i].widths[0]!=i+1 ||
           g_fonts[i].widths[223]!=i+1 || g_fonts[i].glyph_present[0]!=0 ||
           g_fonts[i].glyph_present[223]!=0 || g_fonts[i].glyph_handles[0]!=0)ExitProcess(14);
    }
    for(i=0;i<49;++i){
        selected=0;
        for(j=0;j<9;++j)if(slots[j]==i)selected=1;
        if(!selected && (uint32_t)(uintptr_t)g_raceHudAssetHandles[i]!=0xa5000000u+i)ExitProcess(15);
    }
    return 0;
}
