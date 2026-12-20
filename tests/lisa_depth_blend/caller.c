/* Included after the authenticated original header generated for this run. */
#include "lisa3d.h"
#include <string.h>
#include <float.h>
#include <stdio.h>

extern void *volatile g_lisaActiveShadeTable;
extern void *volatile g_pLisaTransparencyLUT;
extern void Lisa_EmitTransparentDepthBlendTriangle(void),Lisa_EmitShadedDepthBlendTriangle(void);
extern void Lisa_EmitBiasedTransparentDepthBlendTriangle(void),Lisa_EmitBiasedShadedDepthBlendTriangle(void);
struct LisaScenePolygon;
extern struct LisaScenePolygon *volatile g_lisaScenePolygon;
extern LisaObjectVertex *volatile g_lisaSceneVertices;
extern LisaSpatialObject *volatile g_lisaSceneActiveObject;
extern uint32_t *volatile g_lisaSceneCommandCursor;
extern int32_t volatile g_lisaScenePolygonsRemaining;
extern void (*g_lisaScenePolygonDispatch[24])(void);

struct MeshFixture {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex object_vertices[9];
    uint32_t polygons[33];
};
typedef char PrimitiveMeshOffset[(offsetof(struct MeshFixture,polygons)==116)?1:-1];
static struct MeshFixture mesh;
static LisaObjectVertex projected[9];
static LisaSpatialObject object;
static LisaCamera camera;
static void *objects[1], *submeshes[2];
static uint32_t texture_stub[6];
static uint8_t *sheets[1];
static uint32_t packets[64];
static LisaDepthCommand commands[4];
static LisaDepthCommand *buckets[6000];

int main(void)
{
    const BlendCase *test;
    LisaDepthCommand *expected;
    uint32_t *poly;
    unsigned trial,i,j;
    unsigned int saved_control=_controlfp(0,0),control,status;
    void (*wrappers[4])(void)={Lisa_EmitTransparentDepthBlendTriangle,Lisa_EmitShadedDepthBlendTriangle,Lisa_EmitBiasedTransparentDepthBlendTriangle,Lisa_EmitBiasedShadedDepthBlendTriangle};
    for(trial=0;trial<sizeof(blend_cases)/sizeof(blend_cases[0]);++trial) {
        test=blend_cases+trial;
        memset(&mesh,0xa5,sizeof(mesh));
        memset(commands,0xa5,sizeof(commands));
        memset(packets,0xa5,sizeof(packets));
        memset(buckets,0,sizeof(buckets));
        memset(&camera,0,sizeof(camera));
        memset(&object,0,sizeof(object));
        mesh.vertex_count=9;
        mesh.polygon_count=(int32_t)test->count;
        for(i=0;i<3;++i)for(j=0;j<3;++j) {
            projected[i*3+j].x=i==1?-2048+(int32_t)j*256:test->coords[j*2];
            projected[i*3+j].y=test->coords[j*2+1];
            projected[i*3+j].z=test->depths[j];
        }
        for(i=0;i<test->count;++i) {
            poly=mesh.polygons+i*11;
            poly[0]=0xa5a50000u|test->slot;
            poly[1]=i*3;poly[2]=i*3+1;poly[3]=i*3+2;
            poly[4]=0x12345678u+i;poly[5]=0x87654321u+i;poly[6]=0xffff0001u+i;
            poly[7]=0x80000000u+i;poly[8]=0x7fffffffu+i;poly[9]=0x01020304u+i;
            poly[10]=0x1010u+i*0x101u;
        }
        object.option_a=(uint16_t)test->material;
        objects[0]=&object;
        submeshes[0]=&mesh;submeshes[1]=projected;
        texture_stub[0]=0x12340000u;
        sheets[0]=(uint8_t *)(texture_stub+5);
        camera.visible_object_count=1;
        camera.render_pass_options[8]=(int32_t)test->expanded;
        g_lisaCamera=&camera;
        g_lisaVisibleObjects=objects;g_lisaVisibleSubmeshes=submeshes;
        g_lisaTextureSheets=sheets;
        g_lisaDepthCommands=commands;g_lisaRasterPacketStorage=(uint8_t *)packets;
        g_lisaDepthBuckets=buckets;
        g_lisaActiveShadeTable=(void *)(uintptr_t)0x776000u;
        g_pLisaTransparencyLUT=(void *)(uintptr_t)0x777000u;
        g_lisaTextureExpansionMode=g_lisaSceneResetState=0;
        g_lisaSceneOrientationMask=(int32_t)test->mask;
        g_lisaRasterClipLeftFixed=g_lisaRasterClipTopBound=0;
        g_lisaRasterClipRightBound=g_lisaRasterClipBottomBound=4096;
        for(i=0;i<4;++i)if(g_lisaScenePolygonDispatch[i<2?18+i:20+i]!=wrappers[i])return 180;
        control=(test->control&0x300)==0?_PC_24:(test->control&0x300)==0x200?_PC_53:_PC_64;
        switch(test->control&0xc00) {
        case 0x400:control|=_RC_DOWN;break;case 0x800:control|=_RC_UP;break;
        case 0xc00:control|=_RC_CHOP;break;default:control|=_RC_NEAR;break;
        }
        _controlfp(control,_MCW_PC|_MCW_RC);_clearfp();
        if(Lisa_RenderVisibleSubmeshes()!=0)return 182;
        status=_statusfp();
        if(status!=original_fp_status[trial])return 191;
        if((_controlfp(0,0)&(_MCW_PC|_MCW_RC))!=control)return 190;
        printf("%u %08x %08x\n",trial,status,control);
        for(i=0;i<64;++i) {
            uint32_t value=test->pointers[i]<0?test->packet_words[i]:
                (uint32_t)(uintptr_t)((uint8_t *)&mesh+test->pointers[i]);
            if(packets[i]!=value)return 181;
        }
        if(camera.depth_command_count!=(int32_t)test->emitted ||
           camera.secondary_command_count || g_lisaScenePolygonsRemaining)return 183;
        if((void *)g_lisaScenePolygon!=(void *)(mesh.polygons+test->count*11) ||
           g_lisaSceneVertices!=projected || g_lisaSceneActiveObject!=&object ||
           g_lisaSceneCommandCursor!=(uint32_t *)(commands+test->emitted))return 184;
        for(i=0;i<4;++i) {
            if(i<test->emitted) {
                if(commands[i].packet!=packets+test->offsets[i])return 185;
                expected=test->next[i]<0?0:commands+test->next[i];
                if(commands[i].next!=expected)return 186;
            } else {
                if(commands[i].packet!=(i==test->emitted?0:(void *)(uintptr_t)0xa5a5a5a5u) ||
                   commands[i].next!=(void *)(uintptr_t)0xa5a5a5a5u)return 187;
            }
        }
        for(i=0;i<6000;++i) {
            expected=0;
            for(j=0;j<test->used_buckets;++j)
                if(i==(unsigned)test->bucket_index[j])expected=commands+test->bucket_head[j];
            if(buckets[i]!=expected)return 188;
        }
        for(i=0;i<4;++i)if(g_lisaScenePolygonDispatch[i<2?18+i:20+i]!=wrappers[i])return 189;
    }
    _controlfp(saved_control,_MCW_PC|_MCW_RC);
    return 0;
}
