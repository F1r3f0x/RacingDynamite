/* Private native original/C control; test-only ABI instrumentation. */
#include "menu.h"
#include "race.h"
#include "race_ai_control.h"
#include "input_race_hotkeys.h"
#include "platform.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern void **g_pTrackSplinePointers,**g_pTrackSplinePointersB;
extern int16_t g_SplineResultSection,g_SplineResultRail,g_SplineResultNodeId;
typedef struct ReferenceOperand {uint32_t offset;const void *address;} ReferenceOperand;
typedef struct Boundary {uint32_t entry,operand,continuation;} Boundary;
#include "reference.h"
typedef struct NativeResult {
 uint32_t globals[6];unsigned char filtered[200],matched[200];uint16_t results[3],cw,sw,tag;
 unsigned char live_fp[20];
} NativeResult;
static unsigned char before_fp[108],after_fp[108],saved_call[4],saved_continuation;
static uint16_t cw;
static uint32_t actual_esp,actual_abi,incoming_depth,active_case,phase;
static uint32_t section_arg,rail_arg,guard[8];
static void *invoke_entry,*reference_function;
static unsigned char *caller;
#if SPLINE_CENTROID
static uint32_t model[2],triangles[825],vertices[540],world[3];
#else
static void *tables[369],*tables_b[369],*rows[369][8],*rows_b[369][8];
static unsigned char flags[369][8];
static uint32_t roads[369][6];
static unsigned char initial_tables[sizeof(tables)],initial_tables_b[sizeof(tables_b)],initial_rows[sizeof(rows)],initial_rows_b[sizeof(rows_b)],initial_flags[sizeof(flags)],initial_roads[sizeof(roads)];
#endif
static void fail(uint32_t field)
{
 printf("spline-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);
 fflush(stdout);ExitProcess(181);
}
__declspec(naked) static void invoke(void)
{
 __asm {
  push ebx
  push esi
  push edi
  push ebp
  mov actual_esp,esp
  sub esp,32
  mov edi,esp
  mov esi,offset guard
  mov ecx,8
  cld
  rep movsd
  mov ebx,11223344h
  mov esi,55667788h
  mov edi,99aabbcch
  mov ebp,0ddeeff00h
 }
#if !SPLINE_CENTROID
 __asm {mov ecx,section_arg}
 __asm {mov edi,rail_arg}
#endif
 __asm {
  call invoke_entry
  mov actual_abi,0
  mov eax,actual_esp
  sub eax,32
  cmp esp,eax
  jne failed
  xor ecx,ecx
  mov edx,offset guard
 verify_guard:
  mov eax,[esp+ecx*4]
  cmp eax,[edx+ecx*4]
  jne failed
  inc ecx
  cmp ecx,8
  jb verify_guard
  cmp esi,55667788h
  jne failed
 }
#if SPLINE_CENTROID
 __asm {
  cmp ebx,11223344h
  jne failed
  cmp edi,99aabbcch
  jne failed
  cmp ebp,0ddeeff00h
  jne failed
 }
#else
 __asm {
  cmp ebx,11223344h
  jne failed
  cmp edi,rail_arg
  jne failed
  cmp ebp,0ddeeff00h
  jne failed
 }
#endif
 __asm {
  pushfd
  pop eax
  test eax,400h
  jne failed
  mov actual_abi,1
 failed:
  mov esp,actual_esp
  pop ebp
  pop edi
  pop esi
  pop ebx
  ret
 }
}
static void fp_start(void)
{
 __asm {fninit}
 __asm {fldcw cw}
 if(incoming_depth){__asm {fld1} __asm {fldz}}
 __asm {fnsave before_fp}
 __asm {frstor before_fp}
}
static void (*volatile s_keep_ai_caller)(int8_t) = Race_UpdateAiController;
static void (*volatile s_lookup_target)(int16_t, int16_t, int16_t);
static void __cdecl call_lookup_wrapper(void)
{
 if(!s_keep_ai_caller)fail(15);
 s_lookup_target((int16_t)section_arg,(int16_t)rail_arg,1);
}
static void setup(const NativeInput *in)
{
 uint32_t i,j;
 for(i=0;i<8;i++)guard[i]=0x1badcafeu^(i*0x1234567u);
#if SPLINE_CENTROID
 model[0]=in->vertices;model[1]=in->triangle_count;
 memcpy(triangles,in->triangles,sizeof(triangles));memcpy(vertices,in->coords,sizeof(vertices));memcpy(world,in->world,sizeof(world));
 g_pTrackModelHeader=(int32_t *)model;g_pTrackTriangles=triangles;g_pTrackVertexCoords=(int32_t *)vertices;g_pTrackWorldCoords=(int32_t *)world;
 memset(g_FilteredTriangles,0xcc,200);memset(g_MatchedVertices,0xdd,200);
 g_NumFilteredTriangles=0x10203040;g_NumMatchedVertices=0x50607080;
 g_FilteredTrianglesCursor=(int32_t *)0x99887766;g_MatchedVerticesCursor=(int32_t *)0x33221100;
 g_AverageTrackPositionX=0x11111111;g_AverageTrackPositionZ=0x22222222;
#else
 memset(flags,0,sizeof(flags));
 for(i=0;i<369;i++){
  tables[i]=&rows[i][3];tables_b[i]=&rows_b[i][3];
  for(j=0;j<8;j++)rows[i][j]=rows_b[i][j]=&flags[i][j];
  roads[i][0]=0x12340000u+((i-128u)&65535);roads[i][1]=0x11112222;roads[i][2]=0x33334444;
  roads[i][3]=0xabcde000u+((i-128u)&65535);roads[i][4]=0x55556666;roads[i][5]=0x77778888;
 }
 for(i=0;i<in->nmissing;i++)rows[in->missing[i][0]+128][in->missing[i][1]+3]=NULL;
 for(i=0;i<in->nflags;i++)flags[in->flags[i][0]+128][in->flags[i][1]+3]=(unsigned char)in->flags[i][2];
 g_TrackSplineCount=in->count;g_CurrentTrackIndex=in->track;
 g_pTrackSplinePointers=&tables[128];g_pTrackSplinePointersB=&tables_b[128];g_pTrackRoadSequence=&roads[128];
 g_SplineResultSection=0x4241;g_SplineResultRail=0x4443;g_SplineResultNodeId=0x4645;
 section_arg=in->args[0];rail_arg=in->args[1];
 memcpy(initial_tables,tables,sizeof(tables));memcpy(initial_tables_b,tables_b,sizeof(tables_b));
 memcpy(initial_rows,rows,sizeof(rows));memcpy(initial_rows_b,rows_b,sizeof(rows_b));memcpy(initial_flags,flags,sizeof(flags));memcpy(initial_roads,roads,sizeof(roads));
#endif
#if SPLINE_CENTROID
 invoke_entry=caller+boundary.entry;
#else
 invoke_entry=(void *)call_lookup_wrapper;
#endif
}
static void observe(NativeResult *out,const NativeInput *in)
{
 __asm {fnsave after_fp}
 if(!actual_abi)fail(1);
 if(memcmp(before_fp,after_fp,2)||memcmp(before_fp+4,after_fp+4,2)||memcmp(before_fp+8,after_fp+8,2))fail(2);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 memset(out,0,sizeof(*out));out->cw=*(uint16_t *)after_fp;out->sw=*(uint16_t *)(after_fp+4);out->tag=*(uint16_t *)(after_fp+8);
 if(incoming_depth)memcpy(out->live_fp,after_fp+28,20);
#if SPLINE_CENTROID
 if(model[0]!=(uint32_t)in->vertices||model[1]!=(uint32_t)in->triangle_count||memcmp(triangles,in->triangles,sizeof(triangles))||memcmp(vertices,in->coords,sizeof(vertices))||memcmp(world,in->world,sizeof(world)))fail(4);
 if(g_pTrackModelHeader!=(int32_t *)model||g_pTrackTriangles!=triangles||g_pTrackVertexCoords!=(int32_t *)vertices||g_pTrackWorldCoords!=(int32_t *)world)fail(5);
 out->globals[0]=g_NumFilteredTriangles;out->globals[1]=g_NumMatchedVertices;out->globals[2]=g_AverageTrackPositionX;out->globals[3]=g_AverageTrackPositionZ;
 out->globals[4]=(uint32_t)g_FilteredTrianglesCursor;out->globals[5]=(uint32_t)g_MatchedVerticesCursor;
 memcpy(out->filtered,g_FilteredTriangles,200);memcpy(out->matched,g_MatchedVertices,200);
#else
 if((uint32_t)g_TrackSplineCount!=in->count||(uint32_t)g_CurrentTrackIndex!=in->track||g_pTrackSplinePointers!=&tables[128]||g_pTrackSplinePointersB!=&tables_b[128]||g_pTrackRoadSequence!=&roads[128])fail(6);
 if(memcmp(initial_tables,tables,sizeof(tables))||memcmp(initial_tables_b,tables_b,sizeof(tables_b))||memcmp(initial_rows,rows,sizeof(rows))||memcmp(initial_rows_b,rows_b,sizeof(rows_b))||memcmp(initial_flags,flags,sizeof(flags))||memcmp(initial_roads,roads,sizeof(roads)))fail(16);
 out->results[0]=g_SplineResultSection;out->results[1]=g_SplineResultRail;out->results[2]=g_SplineResultNodeId;
#endif
}
static void protect_write(unsigned char *at,const void *data,uint32_t size)
{
 DWORD old,ignored;if(!VirtualProtect(at,size,PAGE_EXECUTE_READWRITE,&old))fail(7);memcpy(at,data,size);
 if(!VirtualProtect(at,size,old,&ignored)||!FlushInstructionCache(GetCurrentProcess(),at,size))fail(8);
}
static void *reference(void)
{
 unsigned char *out=VirtualAlloc(0,sizeof(original_function),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);uint32_t i;DWORD old;
 if(!out)fail(9);memcpy(out,original_function,sizeof(original_function));
 for(i=0;i<sizeof(operands)/sizeof(operands[0]);i++)*(uint32_t *)(out+operands[i].offset)=(uint32_t)operands[i].address;
 if(!VirtualProtect(out,sizeof(original_function),PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),out,sizeof(original_function)))fail(10);
 return out;
}
int main(void)
{
 static const uint16_t pcs[]={0,0x200,0x300};
 NativeResult *expected,current;uint32_t i,p,r,d,ordinal,total=0,value;unsigned char ret=0xc3;
 caller=(unsigned char *)SPLINE_CALLER;expected=malloc(SPLINE_TOTAL_CASES*sizeof(NativeResult));if(!expected)fail(11);
 reference_function=reference();
#if SPLINE_CENTROID
 memcpy(saved_call,caller+boundary.operand,4);saved_continuation=caller[boundary.continuation];protect_write(caller+boundary.continuation,&ret,1);
 for(phase=1;phase<=2;phase++){
  if(phase==1){value=(uint32_t)reference_function-(uint32_t)(caller+boundary.operand+4);protect_write(caller+boundary.operand,&value,4);}
  else protect_write(caller+boundary.operand,saved_call,4);
#else
 for(phase=1;phase<=2;phase++){
  s_lookup_target=(void (__cdecl *)(int16_t,int16_t,int16_t))(phase==1?reference_function:(void *)Menu_FindTrackSplineNode);
#endif
  ordinal=0;
  for(i=0;i<SPLINE_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++){
   active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;setup(&inputs[i]);fp_start();invoke();observe(&current,&inputs[i]);
   if(phase==1){expected[ordinal]=current;total++;}
   else if(memcmp(&expected[ordinal],&current,sizeof(current)))fail(12);
   ordinal++;
  }
  if(ordinal!=SPLINE_TOTAL_CASES)fail(13);
 }
 if(total!=SPLINE_TOTAL_CASES)fail(14);
#if SPLINE_CENTROID
 protect_write(caller+boundary.continuation,&saved_continuation,1);if(memcmp(saved_call,caller+boundary.operand,4))fail(15);
#endif
 VirtualFree(reference_function,0,MEM_RELEASE);free(expected);
 printf("spline-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)total);return 0;
}
