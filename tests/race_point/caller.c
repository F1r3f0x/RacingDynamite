/* Native original/C comparison, including the real F050 unit-scale call span.
 * Instrumentation and reference instructions belong only to this test image. */
#include "race.h"
#include "race_dynamics_leaves.h"
#include "race_collision_math.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct Bits64 {uint32_t lo,hi;} Bits64;
typedef struct PointInput {Bits64 angle,x,z,scale,local_x[4],local_z[4];} PointInput;
#include "reference.h"
typedef struct PointResult {
 unsigned char points[128];uint16_t cw,sw,tag;unsigned char live_fp[20];
} PointResult;
static RaceDynamicsCameraView cameras[3],initial[3];
static unsigned char before_fp[108],after_fp[108];
static uint16_t cw;
static uint32_t incoming_depth,actual_esp,actual_abi,active_case,phase,route;
static uint32_t scale_lo,scale_hi;
static void *invoke_entry,*reference_point;
static void fail(uint32_t field)
{
 printf("point-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);
}
__declspec(naked) static void invoke(void)
{
 __asm {
  push ebx
  push esi
  push edi
  push ebp
  mov actual_esp,esp
  mov ebx,11223344h
  mov esi,55667788h
  mov edi,99aabbcch
  mov ebp,0ddeeff00h
  lea ecx,cameras+1d0h
  push scale_hi
  push scale_lo
  push ecx
  call invoke_entry
  add esp,12
 checked:
  mov actual_abi,0
  cmp esp,actual_esp
  jne failed
  cmp ebx,11223344h
  jne failed
  cmp esi,55667788h
  jne failed
  cmp edi,99aabbcch
  jne failed
  cmp ebp,0ddeeff00h
  jne failed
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
static void setup(const PointInput *in)
{
 uint32_t i;memset(cameras,0xa5,sizeof(cameras));
 memcpy(&cameras[1].angle,&in->angle,8);memcpy(&cameras[1].x,&in->x,8);memcpy(&cameras[1].z,&in->z,8);
 for(i=0;i<4;i++){memcpy(&cameras[1].local_x[i],&in->local_x[i],8);memcpy(&cameras[1].local_z[i],&in->local_z[i],8);}
 memcpy(initial,cameras,sizeof(initial));scale_lo=in->scale.lo;scale_hi=in->scale.hi;
}
static void observe(PointResult *out)
{
 uint32_t start=sizeof(RaceDynamicsCameraView)+0x138u,end=start+128u;
 __asm {fnsave after_fp}
 if(!actual_abi)fail(1);
 if(memcmp(before_fp,after_fp,2)||memcmp(before_fp+8,after_fp+8,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800))fail(2);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 if(memcmp(cameras,initial,start)||memcmp((unsigned char *)cameras+end,(unsigned char *)initial+end,sizeof(cameras)-end))fail(4);
 memset(out,0,sizeof(*out));memcpy(out->points,&cameras[1].unscaled[0],128);
 out->cw=*(uint16_t *)after_fp;out->sw=*(uint16_t *)(after_fp+4)&0x383fu;out->tag=*(uint16_t *)(after_fp+8);
 if(incoming_depth)memcpy(out->live_fp,after_fp+28,20);
}
int main(void)
{
 static const uint16_t pcs[]={0,0x200,0x300};
 PointResult *expected,current;uint32_t i,p,r,d,ordinal,reference_cases=0,boundary_checks=0;DWORD old;
 RaceCollisionMathState pair_a,pair_b;
 expected=(PointResult *)malloc(POINT_TOTAL_CASES*sizeof(PointResult));if(!expected)fail(7);
 reference_point=VirtualAlloc(0,sizeof(original_point),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!reference_point)fail(8);
 memcpy(reference_point,original_point,sizeof(original_point));if(!VirtualProtect(reference_point,sizeof(original_point),PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),reference_point,sizeof(original_point)))fail(9);
 for(phase=1;phase<=2;phase++) {
  ordinal=0;
  for(i=0;i<POINT_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++)for(route=0;route<2;route++) {
   active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;
   invoke_entry=phase==1?reference_point:(void *)Race_TransformFourPoints;
   setup(&point_inputs[i]);fp_start();invoke();observe(&current);
   if(i==POINT_BOUNDARY_CASE&&p==2&&r==0&&d==0) {
    Bits64 *value=(Bits64 *)current.points;
    if(value->lo!=0||value->hi!=0xbcc00000u)fail(14);
    boundary_checks++;
   }
   if(phase==1){expected[ordinal]=current;reference_cases++;}
   else if(memcmp(&expected[ordinal],&current,sizeof(current))) {
    uint32_t j;printf("point-status %lu %lu %lu %lu\n",(unsigned long)expected[ordinal].sw,(unsigned long)current.sw,(unsigned long)expected[ordinal].tag,(unsigned long)current.tag);
    for(j=0;j<128;j++)if(expected[ordinal].points[j]!=current.points[j]){printf("point-byte %lu %u %u\n",(unsigned long)j,expected[ordinal].points[j],current.points[j]);break;}
    fail(10);
   }
   ordinal++;
  }
  if(ordinal!=POINT_TOTAL_CASES)fail(11);
 }
 if(reference_cases!=POINT_TOTAL_CASES)fail(12);
 /* Exercise the real pure-C caller Race_FindVehiclePairContacts -> Race_TransformFourPoints(a/b, 1.0). */
 memset(&pair_a,0,sizeof(pair_a));memset(&pair_b,0,sizeof(pair_b));
 pair_a.mass=100.0;pair_a.inertia=50.0;pair_a.restitution=0.5;pair_a.radius=5.0;pair_a.vx=10.0;
 pair_a.unscaled[0].x=-2.0;pair_a.unscaled[0].z=-1.5;pair_a.unscaled[1].x=2.0;pair_a.unscaled[1].z=-1.5;
 pair_a.unscaled[2].x=2.0;pair_a.unscaled[2].z=1.5;pair_a.unscaled[3].x=-2.0;pair_a.unscaled[3].z=1.5;
 pair_b.mass=100.0;pair_b.inertia=50.0;pair_b.restitution=0.5;pair_b.radius=5.0;pair_b.x=3.0;pair_b.z=0.5;pair_b.vx=-10.0;
 pair_b.unscaled[0].x=1.0;pair_b.unscaled[0].z=-1.0;pair_b.unscaled[1].x=5.0;pair_b.unscaled[1].z=-1.0;
 pair_b.unscaled[2].x=5.0;pair_b.unscaled[2].z=2.0;pair_b.unscaled[3].x=1.0;pair_b.unscaled[3].z=2.0;
 if(Race_FindVehiclePairContacts(&pair_a,&pair_b)!=1)fail(13);
 VirtualFree(reference_point,0,MEM_RELEASE);free(expected);
 if(boundary_checks!=4)fail(15);printf("point-boundary %lu\n",(unsigned long)boundary_checks);
 printf("point-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);return 0;
}
