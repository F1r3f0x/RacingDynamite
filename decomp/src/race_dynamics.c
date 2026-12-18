/* Complete collision-coordinator dependencies; original filename unknown. */
#include "race_dynamics.h"
#include "race.h"
#include "platform.h"
#include "race_ghost_motion.h"
#include "race_object_state.h"
#include "race_road_reset.h"
#include "lisa_dynamic_object.h"
#include "log.h"
#include "crt_float_to_integer.h"
extern int32_t g_CurrentTrackIndex;
const double g_raceChangedMeshScaleX=1.2; /* VA00479D60 */
const double g_raceChangedMeshScaleY=0.2; /* VA00479D68 */
const double g_raceChangedMeshScaleZ=1.6; /* VA00479D70 */
#define ABS32(v) ((int32_t)(((uint32_t)(v)^(uint32_t)((int32_t)(v)>>31))-(uint32_t)((int32_t)(v)>>31)))
#define TRACK_INDEX (*(volatile int32_t *)&g_CurrentTrackIndex)

/* @original sub_004269A0 (IGN_WIN.EXE @ 0x004269A0, original source unknown) */
void sub_004269A0(int32_t racer_index)
{
    uint32_t index = (uint32_t)racer_index;
    uint32_t model = *(const volatile uint32_t *)((uintptr_t)g_pGamePlayers + index * 76u);
    const volatile int32_t *source = (const volatile int32_t *)g_ghostCarModels5DB000[model];
    volatile int32_t *mesh = (volatile int32_t *)((uintptr_t)g_raceChangedCarMeshScratch + index * 8000u);
    uint32_t vertices, polygons, option;
    int32_t i, x, z;
    const volatile uint8_t *racer;

    /* Recheck both counts after each word, even when the buffers overlap. */
    for (i = 0; ; ++i) {
        vertices = source[0];
        polygons = source[1];
        if (i >= (int32_t)(2u + 3u * vertices + 11u * polygons))
            break;
        mesh[i] = source[i];
    }

    for (i = 0; i < source[0]; ++i) {
        uint32_t offset = 2u + 3u * i;
        mesh[offset] = (int32_t)(source[offset] * g_raceChangedMeshScaleX);
        mesh[offset + 1] = (int32_t)(source[offset + 1] * g_raceChangedMeshScaleY);
        mesh[offset + 2] = (int32_t)(source[offset + 2] * g_raceChangedMeshScaleZ);
    }

    /* ADD AX leaves the upper half of the argument intact. */
    option = (index & 0xffff0000u) | (uint16_t)(index + 100u);
    if (Lisa_SetDynamicObjectMesh(g_pRaceCarDescriptors5DB02C + index,
            (const volatile LisaObjectMesh *)mesh, (void *)1, option, 0, 0xffffffffu, 0))
        Log_Printf(g_raceRoadResetMeshError);

    racer = (const volatile uint8_t *)((uintptr_t)g_pGameRacerStates + index * 0x484cu);
    z = (int32_t)*(const volatile double *)(racer + 16);
    x = (int32_t)*(const volatile double *)racer;
    Race_PlaySpatialSound(0, 2, 6, 0, 65536, 22000, 0, (float)x, (float)z);
}

/* _ftol consumes an unrounded ST(0) difference; C double spills would round it. */
#define EDGE_DIFFERENCE(a,b) \
    __asm {mov eax,first} \
    __asm {mov ecx,second} \
    __asm {fld qword ptr [eax+a]} \
    __asm {fsub qword ptr [ecx+b]}

/* @original sub_00428B90 (IGN_WIN.EXE @ 0x00428B90, original source unknown) */
int32_t sub_00428B90(volatile double *output,int32_t x,int32_t y,int32_t z,int32_t mode)
{
    volatile int32_t vertical_limit;
    int32_t horizontal_limit,visible_index,polygon_index,edge_count,i,j,output_count;
    int32_t object_x,object_z,difference;
    uint32_t material,a,b,c,zero;
    volatile int32_t *visible_count,*mesh;
    void * volatile *visible;
    volatile LisaSpatialObject *object;
    volatile uint32_t *polygon,*destination;
    volatile RaceClearanceEdge *edge,*first,*second;
    if(mode==0) {
        horizontal_limit=600;
        if(TRACK_INDEX==5)vertical_limit=350;
        else if(TRACK_INDEX==0)vertical_limit=350;
        else if(TRACK_INDEX==1)vertical_limit=350;
        else if(TRACK_INDEX==2)vertical_limit=200;
        else if(TRACK_INDEX==4)vertical_limit=350;
        else if(TRACK_INDEX==6)vertical_limit=125;
        else if(TRACK_INDEX==3)vertical_limit=450;
        /* No original default assignment for other track IDs. */
    }else {horizontal_limit=700;vertical_limit=2500;}
    edge_count=0;visible_index=0;
    visible_count=&g_lisaCamera->visible_object_count;
    if(*visible_count>0) {
        visible=(void * volatile *)g_lisaVisibleObjects;
        do {
            object=(volatile LisaSpatialObject *)*visible;
            object_x=object->position_x;
            difference=(int32_t)((uint32_t)x-(uint32_t)object_x);
            if(ABS32(difference)<horizontal_limit) {
                difference=(int32_t)((uint32_t)object->position_y+(uint32_t)y);
                if(ABS32(difference)<vertical_limit) {
                    object_z=object->position_z;
                    difference=(int32_t)((uint32_t)z-(uint32_t)object_z);
                    if(ABS32(difference)<horizontal_limit && (int16_t)object->option_a<100) {
                        mesh=(volatile int32_t *)(void *)object->mesh;
                        polygon=(volatile uint32_t *)(mesh+(uint32_t)mesh[0]*3u+2u);
                        polygon_index=0;
                        if(mesh[1]>0)do {
                            material=polygon[0]>>16;
                            if(material<40 || material==100 || material==101 || (material>=110 && material<=131 && mode==1)) {
                                a=polygon[1];b=polygon[2];c=polygon[3];
                                edge=&g_raceClearanceEdges[edge_count];
                                edge->flag.words[0]=0;edge->flag.words[1]=0;
                                edge->x1=(double)(int32_t)((uint32_t)mesh[a*3u+2u]+(uint32_t)object_x);
                                edge->z1=(double)(int32_t)((uint32_t)mesh[a*3u+4u]+(uint32_t)object_z);
                                edge->x2=(double)(int32_t)((uint32_t)mesh[b*3u+2u]+(uint32_t)object_x);
                                edge->z2=(double)(int32_t)((uint32_t)mesh[b*3u+4u]+(uint32_t)object_z);
                                ++edge;
                                edge->flag.words[0]=0;edge->flag.words[1]=0;
                                edge->x1=(double)(int32_t)((uint32_t)mesh[b*3u+2u]+(uint32_t)object_x);
                                edge->z1=(double)(int32_t)((uint32_t)mesh[b*3u+4u]+(uint32_t)object_z);
                                edge->x2=(double)(int32_t)((uint32_t)mesh[c*3u+2u]+(uint32_t)object_x);
                                edge->z2=(double)(int32_t)((uint32_t)mesh[c*3u+4u]+(uint32_t)object_z);
                                ++edge;
                                edge->flag.words[0]=0;edge->flag.words[1]=0;
                                edge->x1=(double)(int32_t)((uint32_t)mesh[c*3u+2u]+(uint32_t)object_x);
                                edge->z1=(double)(int32_t)((uint32_t)mesh[c*3u+4u]+(uint32_t)object_z);
                                edge->x2=(double)(int32_t)((uint32_t)mesh[a*3u+2u]+(uint32_t)object_x);
                                edge->z2=(double)(int32_t)((uint32_t)mesh[a*3u+4u]+(uint32_t)object_z);
                                edge_count+=3;
                            }
                            polygon+=11;++polygon_index;
                        }while(polygon_index<mesh[1]);
                    }
                }
            }
            ++visible;++visible_index;
        }while(visible_index<*visible_count);
    }
    i=0;output_count=0;destination=(volatile uint32_t *)(void *)output;
    if(edge_count>0)do {
        first=&g_raceClearanceEdges[i];
        zero=first->flag.words[1]&0x7fffffffu;zero|=first->flag.words[0];
        if(zero==0) {
            j=i+1;
            if(j<=edge_count)do {
                second=&g_raceClearanceEdges[j];
                EDGE_DIFFERENCE(8,24);
                difference=(int32_t)_ftol();
                if(ABS32(difference)<16) {
                    EDGE_DIFFERENCE(16,32);
                    difference=(int32_t)_ftol();
                    if(ABS32(difference)<16) {
                        EDGE_DIFFERENCE(24,8);
                        difference=(int32_t)_ftol();
                        if(ABS32(difference)<16) {
                            EDGE_DIFFERENCE(32,16);
                            difference=(int32_t)_ftol();
                            if(ABS32(difference)<16) {
                                first->flag.words[0]=0;first->flag.words[1]=0x3ff00000u;
                                second->flag.words[0]=0;second->flag.words[1]=0x3ff00000u;
                                break;
                            }
                        }
                    }
                }
                ++j;
            }while(j<=edge_count);
            zero=first->flag.words[1]&0x7fffffffu;zero|=first->flag.words[0];
            if(zero==0) {
                polygon=(volatile uint32_t *)(void *)first;
                destination[1]=polygon[3];destination[0]=polygon[2];
                destination[3]=polygon[5];destination[2]=polygon[4];
                destination[5]=polygon[7];destination[4]=polygon[6];
                ++output_count;
                destination[7]=polygon[9];destination[6]=polygon[8];
                destination+=8;
            }
        }
        ++i;
    }while(i<edge_count);
    return output_count;
}
#undef EDGE_DIFFERENCE
#undef ABS32
#undef TRACK_INDEX
