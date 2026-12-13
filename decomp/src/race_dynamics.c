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

/* Borrowed native stack view, not persistent storage or an allocation bound. */
typedef struct RaceChangedMeshFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t truncated_position;
    uint32_t return_address;
    int32_t racer_index;
} RaceChangedMeshFrame;
typedef char RaceChangedMeshNativeViews[(sizeof(RaceChangedMeshFrame)==28 &&
    offsetof(RaceChangedMeshFrame,truncated_position)==16 &&
    offsetof(RaceChangedMeshFrame,racer_index)==24 && sizeof(int32_t)==4 &&
    sizeof(g_raceChangedMeshScaleX)==8 && sizeof(g_raceChangedMeshScaleY)==8 &&
    sizeof(g_raceChangedMeshScaleZ)==8) ? 1 : -1];

/* @original sub_004269A0 (IGN_WIN.EXE @ 0x004269A0, original source unknown)
 * Native live-count copy, x87 conversion and partial-word/publication schedule.
 * Complete C controls remain431 versus403 bytes. The NOP is the authenticated
 * original prologue instruction at4269B7. No inserted alignment or opcode data.
 * See docs/ghidra/windows_race_mesh_reset_matching.md.
 */
__declspec(naked)
void sub_004269A0(int32_t racer_index)
{
    __asm {
        mov ecx, [esp+4]
        sub esp, 4
        push ebx
        lea eax, [ecx+ecx*8]
        push esi
        mov ebx, g_pGamePlayers
        push edi
        lea edx, [ecx+eax*2]
        push ebp
        nop
        mov eax, [ebx+edx*4]
        xor edx, edx
        mov esi, g_ghostCarModels5DB000[eax*4]
        mov eax, [esi]
        mov ecx, [esi+4]
        lea eax, [eax+eax*2]
        lea ebx, [ecx+ecx*4]
        lea ecx, [ecx+ebx*2]
        add eax, ecx
        add eax, 2
        test eax, eax
        jle mesh_scale_start
        mov edi, esi
        mov ecx, [esp+24]
        lea eax, [ecx+ecx*4]
        lea ebx, [eax+eax*4]
        lea eax, [ebx+ebx*4]
        shl eax, 6
        lea ebx, g_raceChangedCarMeshScratch[eax]
mesh_copy:
        mov eax, [edi]
        add edi, 4
        mov [ebx], eax
        add ebx, 4
        inc edx
        mov ebp, [esi]
        mov eax, [esi+4]
        mov ecx, eax
        lea ebp, [ebp+ebp*2]
        lea eax, [eax+eax*4]
        lea ecx, [ecx+eax*2]
        add ebp, ecx
        add ebp, 2
        cmp ebp, edx
        jg mesh_copy
mesh_scale_start:
        xor ebx, ebx
        mov eax, [esi]
        cmp eax, ebx
        jle mesh_publish
        lea edi, [esi+8]
        mov ecx, [esp+24]
        lea eax, [ecx+ecx*4]
        lea edx, [eax+eax*4]
        lea eax, [edx+edx*4]
        shl eax, 6
        lea ebp, g_raceChangedCarMeshScratch[eax+8]
mesh_scale:
        fild dword ptr [edi]
        add edi, 12
        add ebp, 12
        inc ebx
        fmul g_raceChangedMeshScaleX
        call _ftol
        mov [ebp-12], eax
        fild dword ptr [edi-8]
        fmul g_raceChangedMeshScaleY
        call _ftol
        mov [ebp-8], eax
        fild dword ptr [edi-4]
        fmul g_raceChangedMeshScaleZ
        call _ftol
        mov [ebp-4], eax
        cmp [esi], ebx
        jg mesh_scale
mesh_publish:
        mov eax, [esp+24]
        push 0
        add ax, 100
        push -1
        mov ecx, [esp+32]
        push 0
        lea edx, [ecx+ecx*4]
        push eax
        push 1
        lea eax, [edx+edx*4]
        mov ebx, g_pRaceCarDescriptors5DB02C
        lea eax, [eax+eax*4]
        shl eax, 6
        add eax, offset g_raceChangedCarMeshScratch
        push eax
        mov eax, [esp+48]
        shl eax, 5
        add eax, ebx
        push eax
        call Lisa_SetDynamicObjectMesh
        add esp, 28
        test eax, eax
        je mesh_sound
        push offset g_raceRoadResetMeshError
        call Log_Printf
        add esp, 4
mesh_sound:
        mov esi, [esp+24]
        mov eax, [esp+24]
        shl esi, 8
        mov ecx, g_pGameRacerStates
        add esi, eax
        lea edx, [esi+esi*8]
        lea esi, [eax+edx*2]
        fld qword ptr [ecx+esi*4+16]
        lea esi, [ecx+esi*4]
        call _ftol
        mov [esp+16], eax
        sub esp, 4
        fld qword ptr [esi]
        fild dword ptr [esp+20]
        fstp dword ptr [esp]
        call _ftol
        mov [esp+20], eax
        sub esp, 4
        fild dword ptr [esp+24]
        push 0
        push 22000
        push 65536
        push 0
        push 6
        push 2
        fstp dword ptr [esp+24]
        push 0
        call Race_PlaySpatialSound
        add esp, 36
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
    }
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
