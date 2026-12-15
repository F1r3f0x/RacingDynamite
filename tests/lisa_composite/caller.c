#include "lisa3d.h"
#include <string.h>
#include <windows.h>
#include "../lisa_left_edges/expected_pixels.h"
#include "../lisa_gradient/expected_gradients.h"
#include "expected_vectors.h"
static unsigned char framebuffer[64*64];
static int check_span_vectors(void)
{
    unsigned char *memory;
    static unsigned char expected_memory[0x40000];
    LisaOpaqueSpanCursor span;
    const SpanNativeCase *test;
    uint32_t outputs[6], packed[3], offset;
    unsigned trial,i,j;
    memory=VirtualAlloc(0,0x40000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!memory || ((uintptr_t)memory&0xffffu))return 180;
    for(trial=0;trial<sizeof(span_cases)/sizeof(span_cases[0]);++trial) {
        test=span_cases+trial;
        for(i=0;i<sizeof(expected_memory);++i)
            expected_memory[i]=(unsigned char)((i*37u)^(i>>5)^0xa7u);
        for(j=0;j<test->rows;++j) {
            memcpy(expected_memory+test->left+j*4,&test->left_x,4);
            packed[0]=(17u+j)|((39u+j)<<8)|((211u-j)<<16);
            packed[1]=0x005a1234u+j;
            packed[2]=test->left_x+test->widths[j];
            memcpy(expected_memory+test->packet+j*12,packed,12);
        }
        memcpy(memory,expected_memory,sizeof(expected_memory));
        span.left_edges=(const int32_t *)(memory+test->left);
        span.packets=(const LisaOpaqueSpanPacket *)(memory+test->packet);
        span.frame_row=memory+test->frame;
        span.row_counter=test->count;
        span.texture_cursor=(unsigned char *)0x12345678u;
        span.fraction=0xfedcba98u;
        g_lisaOpaqueTexturePage=memory+test->page;
        g_lisaCompositingPage=memory+test->lookup;
        g_lisaOpaqueColumnStep=(unsigned char)test->column;
        g_lisaOpaqueFractionStep=test->step;
        g_lisaRasterizerWidth=(int32_t)test->stride;
        Lisa_DrawCompositedSpanRows(&span);
        for(i=0;i<test->patches;++i) {
            offset=test->first_patch+i;
            expected_memory[span_patches[offset].offset]=span_patches[offset].value;
        }
        if(memcmp(memory+24,expected_memory+24,sizeof(expected_memory)-24))return 184;
        memcpy(outputs,&span,sizeof(outputs));
        for(i=0;i<6;++i) {
            if(test->pointer_mask&(1u<<i))outputs[i]-=(uint32_t)(uintptr_t)memory;
            if(outputs[i]!=test->outputs[i])return 185;
        }
    }
    if(!VirtualFree(memory,0,MEM_RELEASE))return 186;
    return 0;
}

int main(void)
{
    LisaRasterCompositedCommand command;
    LisaRasterTexCoord uv[3];
    unsigned char *texture,*lookup;
    unsigned mode,trial,i,first,last,expected;
    const volatile unsigned char *initial=(const volatile unsigned char *)&g_lisaRasterEdgeState;
    for(i=0;i<96;++i)if(initial[i])return 162;
    if(sizeof(LisaRasterPacketCursor)!=24 || offsetof(LisaRasterPacketCursor,remaining)!=20)return 170;
    if(Lisa_InitRasterizerBridge(64,64,8)!=1)return 159;
    texture=VirtualAlloc(0,65536,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    lookup=VirtualAlloc(0,65536,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!texture||!lookup)return 160;
    memset(texture,42,65536);memset(lookup,42,65536);
    command.triangle.uv=uv;command.triangle.texture_page=texture;command.lookup_page=lookup;
    uv[0].u=uv[0].v=0;uv[1].u=16000;uv[1].v=2000;uv[2].u=3000;uv[2].v=16000;
    for(mode=0;mode<3;++mode)for(trial=0;trial<sizeof(triangle_coordinates)/sizeof(triangle_coordinates[0]);++trial) {
        g_lisaRasterCommandFrame=framebuffer;
        g_lisaRasterClipLeftBound=0;g_lisaRasterClipTopRow=0;g_lisaRasterClipBottomRow=64;
        g_lisaRasterClipLeftFixed=0;g_lisaRasterClipTopBound=0;
        g_lisaRasterClipRightBound=64*256;g_lisaRasterClipBottomBound=64*256;
        for(i=0;i<3;++i) {
            command.triangle.vertices[i].x8_8=triangle_coordinates[trial][i*2];
            command.triangle.vertices[i].y8_8=triangle_coordinates[trial][i*2+1];
        }
        memset(framebuffer,9,sizeof(framebuffer));
        if(mode==0) {command.triangle.opcode=18;Lisa_DrawRasterCompositedTriangle(&command);}
        else if(mode==1) {command.triangle.opcode=22;Lisa_DrawRasterWrappedUvTriangle(&command.triangle);}
        else {command.triangle.opcode=17;Lisa_DrawRasterTexturedTriangle(&command.triangle);}
        for(i=0;i<sizeof(framebuffer);++i) {
            first=triangle_pixels[mode][trial][i/64][0];last=triangle_pixels[mode][trial][i/64][1];
            expected=i%64>=first&&i%64<last?42:9;
            if(framebuffer[i]!=expected)return 161;
        }
        for(i=0;i<8;++i) {
            if(g_lisaRasterEdgeState.u_corrections[i]!=gradient_expected[mode][trial][i])return 171;
            if(g_lisaRasterEdgeState.v_corrections[i]!=gradient_expected[mode][trial][i+8])return 171;
        }
        if(g_lisaRasterGradientState.u_gradient!=gradient_expected[mode][trial][16] ||
           g_lisaRasterGradientState.v_gradient!=gradient_expected[mode][trial][17] ||
           g_lisaRasterGradientState.horizontal_denominator!=gradient_expected[mode][trial][18] ||
           g_lisaOpaqueColumnStep!=gradient_expected[mode][trial][19] ||
           g_lisaOpaqueFractionStep!=gradient_expected[mode][trial][20])return 172;
    }
    return check_span_vectors();
}
