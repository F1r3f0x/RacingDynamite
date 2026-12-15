/* Included after per-run original numeric controls. */
#include "lisa3d.h"
#include <string.h>
#include <float.h>
#include <stdio.h>
extern void *volatile g_lisaActiveShadeTable;
extern uint8_t *volatile g_pLisaShadeTable63C5F4;
struct LisaScenePolygon;
extern struct LisaScenePolygon *volatile g_lisaScenePolygon;
extern LisaObjectVertex *volatile g_lisaSceneVertices;
extern LisaSpatialObject *volatile g_lisaSceneActiveObject;
extern uint32_t *volatile g_lisaSceneCommandCursor;
extern int32_t volatile g_lisaScenePolygonsRemaining;
extern void (*g_lisaScenePolygonDispatch[24])(void);
struct MeshFixture {
    int32_t vertex_count,polygon_count;
    LisaObjectVertex object_vertices[3];
    uint32_t polygons[27];
};
typedef char BillboardMeshOffset[(offsetof(struct MeshFixture,polygons)==44)?1:-1];
static struct MeshFixture mesh;
static LisaObjectVertex projected[3];
static LisaSpatialObject object;
static LisaCamera camera;
static void *objects[1],*submeshes[2];
static uint32_t texture_stub[6],packets[64];
static uint8_t *sheets[1];
static LisaDepthCommand commands[4];
static LisaDepthCommand *bucket_storage[6000+BUCKET_PREFIX+BUCKET_SUFFIX];

int main(void)
{
    const BillboardCase *test;
    LisaDepthCommand *expected;
    uint32_t *poly,value;
    unsigned trial,i,j;
    int32_t bucket_index;
    unsigned int saved_control=_controlfp(0,0),control,status;
    for(trial=0;trial<sizeof(billboard_cases)/sizeof(billboard_cases[0]);++trial) {
        test=billboard_cases+trial;
        memset(&mesh,0xa5,sizeof(mesh));memset(commands,0xa5,sizeof(commands));
        memset(packets,0xa5,sizeof(packets));memset(bucket_storage,0,sizeof(bucket_storage));
        memset(&camera,0,sizeof(camera));memset(&object,0,sizeof(object));
        mesh.vertex_count=3;mesh.polygon_count=(int32_t)test->count;
        for(i=0;i<3;++i) {
            projected[i].x=test->x;projected[i].y=test->y;projected[i].z=i==1?200:test->z;
        }
        for(i=0;i<test->count;++i) {
            poly=mesh.polygons+i*9;poly[0]=0xa5a50000u|BILLBOARD_SLOT;poly[1]=i;
            poly[2]=(uint32_t)test->u0+i;poly[3]=(uint32_t)test->v0-i;
            poly[4]=(uint32_t)test->u1+i;poly[5]=(uint32_t)test->v1-i;
            poly[6]=0x1010u+i*0x101u;poly[7]=(uint32_t)test->width;poly[8]=(uint32_t)test->height;
        }
        object.option_a=(uint16_t)test->material;objects[0]=&object;
        submeshes[0]=&mesh;submeshes[1]=projected;texture_stub[0]=0x12340000u;
        sheets[0]=(uint8_t *)(texture_stub+5);camera.visible_object_count=1;
        camera.projection_scale_y=test->projection_y;g_lisaCamera=&camera;
        g_lisaVisibleObjects=objects;g_lisaVisibleSubmeshes=submeshes;g_lisaTextureSheets=sheets;
        g_lisaDepthCommands=commands;g_lisaRasterPacketStorage=(uint8_t *)packets;
        g_lisaDepthBuckets=bucket_storage+BUCKET_PREFIX;
        g_lisaActiveShadeTable=(void *)(uintptr_t)0x776000u;
        g_pLisaShadeTable63C5F4=(uint8_t *)(uintptr_t)0x777000u;
        g_lisaTextureExpansionMode=g_lisaSceneResetState=0;
        if(g_lisaScenePolygonDispatch[BILLBOARD_SLOT]!=BILLBOARD_HANDLER)return 180;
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
            value=test->pointers[i]<0?test->packet_words[i]:(uint32_t)(uintptr_t)packets+test->pointers[i];
            if(packets[i]!=value) {
                printf("word trial=%u index=%u actual=%08x expected=%08x\n",trial,i,packets[i],value);return 181;
            }
        }
        if(camera.depth_command_count!=(int32_t)test->emitted || camera.secondary_command_count || g_lisaScenePolygonsRemaining)return 183;
        if((void *)g_lisaScenePolygon!=(void *)(mesh.polygons+test->count*9) ||
           g_lisaSceneVertices!=projected || g_lisaSceneActiveObject!=&object ||
           g_lisaSceneCommandCursor!=(uint32_t *)(commands+test->emitted))return 184;
        for(i=0;i<4;++i) {
            if(i<test->emitted) {
                if(commands[i].packet!=packets+test->offsets[i])return 185;
                expected=test->next[i]<0?0:commands+test->next[i];if(commands[i].next!=expected)return 186;
            } else {
                if(commands[i].packet!=(i==test->emitted?0:(void *)(uintptr_t)0xa5a5a5a5u) ||
                   commands[i].next!=(void *)(uintptr_t)0xa5a5a5a5u)return 187;
            }
        }
        for(i=0;i<6000+BUCKET_PREFIX+BUCKET_SUFFIX;++i) {
            bucket_index=(int32_t)i-BUCKET_PREFIX;expected=0;
            for(j=0;j<test->used_buckets;++j)if(bucket_index==test->bucket_index[j])expected=commands+test->bucket_head[j];
            if(bucket_storage[i]!=expected)return 188;
        }
        if(g_lisaScenePolygonDispatch[BILLBOARD_SLOT]!=BILLBOARD_HANDLER)return 189;
    }
    _controlfp(saved_control,_MCW_PC|_MCW_RC);return 0;
}
