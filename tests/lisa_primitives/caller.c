/* Included after the selected slot's authenticated original expected header. */
#include "lisa3d.h"
#include <string.h>

extern void *volatile g_lisaActiveShadeTable;
extern void *volatile g_lisaScenePolygon;
extern LisaObjectVertex *volatile g_lisaSceneVertices;
extern LisaSpatialObject *volatile g_lisaSceneActiveObject;
extern uint32_t *volatile g_lisaSceneCommandCursor;
extern int32_t volatile g_lisaScenePolygonsRemaining;
extern void (*g_lisaScenePolygonDispatch[24])(void);

struct MeshFixture {
    int32_t vertex_count, polygon_count;
    LisaObjectVertex object_vertices[2];
    uint32_t polygons[18];
};
typedef char PrimitiveMeshOffset[(offsetof(struct MeshFixture,polygons)==32)?1:-1];
static struct MeshFixture mesh;
static LisaObjectVertex projected[2];
static LisaSpatialObject object;
static LisaCamera camera;
static void *objects[1], *submeshes[2];
static uint8_t texture_stub[4], *sheets[1];
static uint32_t packets[44];
static LisaDepthCommand commands[4];
static LisaDepthCommand *buckets[6000];

int main(void)
{
    const PrimitiveCase *test;
    LisaDepthCommand *expected;
    uint32_t *poly;
    unsigned trial,i,j;
    for(trial=0;trial<sizeof(primitive_cases)/sizeof(primitive_cases[0]);++trial) {
        test=primitive_cases+trial;
        memset(&mesh,0xa5,sizeof(mesh));
        memset(commands,0xa5,sizeof(commands));
        memset(packets,0xa5,sizeof(packets));
        memset(buckets,0,sizeof(buckets));
        memset(&camera,0,sizeof(camera));
        memset(&object,0,sizeof(object));
        mesh.vertex_count=2;
        mesh.polygon_count=(int32_t)test->count;
        projected[0].x=256;projected[0].y=512;projected[0].z=test->z0;
        projected[1].x=1280;projected[1].y=1536;projected[1].z=test->z1;
        for(i=0;i<test->count;++i) {
            poly=mesh.polygons+i*(PRIMITIVE_ADVANCE/4);
            poly[0]=0xa5a50000u|PRIMITIVE_SLOT;
            poly[1]=i%2;
#if PRIMITIVE_SLOT == 1 || PRIMITIVE_SLOT == 2
            poly[2]=0x34567890u+i;
#else
            poly[2]=(i+1)%2;
#if PRIMITIVE_SLOT == 13
            poly[3]=0x11223344u+i;
            poly[4]=0x55667788u+i;
            poly[5]=0x34567890u+i;
#else
            poly[3]=0x34567890u+i;
#endif
#endif
        }
        object.option_a=(uint16_t)test->material;
        objects[0]=&object;
        submeshes[0]=&mesh;submeshes[1]=projected;
        sheets[0]=texture_stub;
        camera.visible_object_count=1;
        g_lisaCamera=&camera;
        g_lisaVisibleObjects=objects;g_lisaVisibleSubmeshes=submeshes;
        g_lisaTextureSheets=sheets;
        g_lisaDepthCommands=commands;g_lisaRasterPacketStorage=(uint8_t *)packets;
        g_lisaDepthBuckets=buckets;
        g_lisaActiveShadeTable=(void *)(uintptr_t)0x766000u;
        g_lisaTextureExpansionMode=g_lisaSceneResetState=0;
        if(g_lisaScenePolygonDispatch[PRIMITIVE_SLOT]!=PRIMITIVE_HANDLER)return 180;
        if(Lisa_RenderVisibleSubmeshes()!=0)return 182;
        for(i=0;i<44;++i)if(packets[i]!=test->packet_words[i])return 181;
        if(camera.depth_command_count!=(int32_t)test->emitted ||
           camera.secondary_command_count || g_lisaScenePolygonsRemaining)return 183;
        if(g_lisaScenePolygon!=(void *)(mesh.polygons+test->count*(PRIMITIVE_ADVANCE/4)) ||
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
        if(g_lisaScenePolygonDispatch[PRIMITIVE_SLOT]!=PRIMITIVE_HANDLER)return 189;
    }
    return 0;
}
