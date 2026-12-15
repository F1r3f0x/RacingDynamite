/* Native original/C comparison at the coordinator's real two-call boundary.
 * Only this owned test image's caller is instrumented. Production callees
 * remain the exact measured /TC bodies throughout the candidate phase. */
#include "race.h"
#include "race_dynamics_leaves.h"
#include "race_collision_coordinator.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Bits64 {uint32_t lo,hi;} Bits64;
typedef struct DynamicsInput {
 Bits64 ground,y,x,z,vx,vz;
 uint32_t airborne,impact,gate;
} DynamicsInput;
typedef struct ReferenceOperand {uint32_t offset;const void *address;} ReferenceOperand;
#include "reference.h"
typedef struct NativeResult {
 uint32_t airborne,impact;
 Bits64 x,z;
 uint16_t cw,sw,tag;
 unsigned char live_fp[20];
} NativeResult;
static RaceDynamicsRacerView racers[3],initial_racers[3];
static RaceDynamicsCameraView cameras[3],initial_cameras[3];
static unsigned char before_fp[108],after_fp[108];
static uint16_t cw;
static uint32_t incoming_depth,invoke_index,actual_esp,actual_abi;
static void *invoke_entry;
static uint32_t active_case,phase;
static int32_t slot;
static unsigned char *coordinator;
static void *reference_landing,*reference_tracking;
static unsigned char saved_calls[2][4],saved_continuation;
static const uint32_t call_operands[2]={586,595};

static void fail(uint32_t field)
{
 printf("dynamics-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);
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
  mov ebx,11223344h
  mov esi,55667788h
  mov edi,invoke_index
  mov ebp,0ddeeff00h
  call invoke_entry
  mov actual_abi,0
  cmp esp,actual_esp
  jne failed
  cmp ebx,11223344h
  jne failed
  cmp esi,55667788h
  jne failed
  cmp edi,invoke_index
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
 if(incoming_depth) {
  __asm {fld1}
  __asm {fldz}
 }
 __asm {fnsave before_fp}
 __asm {frstor before_fp}
}
static void copy_bits(void *out,const Bits64 *in){memcpy(out,in,8);}
static void setup(const DynamicsInput *in,uint32_t index)
{
 uint32_t ro=index*0x484cu,co=index*0x1d0u;
 volatile RaceDynamicsRacerView *r;
 volatile RaceDynamicsCameraView *c;
 slot=index==0xffffffffu?0:index==1?2:1;
 g_pGameRacerStates=(uint8_t *)&racers[1];g_pVehicleCameraStates=(uint8_t *)&cameras[1];
 r=(volatile RaceDynamicsRacerView *)((uint32_t)g_pGameRacerStates+ro);
 c=(volatile RaceDynamicsCameraView *)((uint32_t)g_pVehicleCameraStates+co);
 if(r!=&racers[slot]||c!=&cameras[slot])fail(1);
 memset(racers,0xa5,sizeof(racers));memset(cameras,0xa5,sizeof(cameras));
 copy_bits((void *)&r->ground_y,&in->ground);copy_bits((void *)&r->y,&in->y);
 r->airborne=in->airborne;r->landing_impact=in->impact;r->tracking_gate=in->gate;
 copy_bits((void *)&c->x,&in->x);copy_bits((void *)&c->z,&in->z);
 copy_bits((void *)&c->velocity_x,&in->vx);copy_bits((void *)&c->velocity_z,&in->vz);
 memcpy(initial_racers,racers,sizeof(racers));memcpy(initial_cameras,cameras,sizeof(cameras));
 invoke_index=index;
}
static void observe(NativeResult *out)
{
 uint32_t start,end;
 unsigned char *r=(unsigned char *)racers,*old_r=(unsigned char *)initial_racers;
 unsigned char *c=(unsigned char *)cameras,*old_c=(unsigned char *)initial_cameras;
 __asm {fnsave after_fp}
 if(!actual_abi||g_pGameRacerStates!=(uint8_t *)&racers[1]||g_pVehicleCameraStates!=(uint8_t *)&cameras[1])fail(2);
 if(memcmp(before_fp,after_fp,2)||memcmp(before_fp+8,after_fp+8,2)||
    ((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800))fail(3);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(4);
 /* Every byte other than the four original publication fields must retain
  * its exact initialized value, including both unselected records. */
 start=(uint32_t)slot*sizeof(RaceDynamicsRacerView)+0x270u;
 end=(uint32_t)slot*sizeof(RaceDynamicsRacerView)+0x27cu;
 if(memcmp(r,old_r,start)||memcmp(r+start+4,old_r+start+4,4)||
    memcmp(r+end,old_r+end,sizeof(racers)-end))fail(5);
 start=(uint32_t)slot*sizeof(RaceDynamicsCameraView)+0x68u;end=start+16;
 if(memcmp(c,old_c,start)||memcmp(c+end,old_c+end,sizeof(cameras)-end))fail(6);
 memset(out,0,sizeof(*out));out->airborne=racers[slot].airborne;out->impact=racers[slot].landing_impact;
 memcpy(&out->x,&cameras[slot].x,8);memcpy(&out->z,&cameras[slot].z,8);
 out->cw=*(uint16_t *)after_fp;out->sw=*(uint16_t *)(after_fp+4)&0x383fu;out->tag=*(uint16_t *)(after_fp+8);
 if(incoming_depth)memcpy(out->live_fp,after_fp+28,20);
}
static void *reference(const unsigned char *code,uint32_t bytes,const ReferenceOperand *refs,uint32_t n)
{
 unsigned char *result=VirtualAlloc(0,bytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);DWORD old;uint32_t i;
 if(!result)fail(7);memcpy(result,code,bytes);
 for(i=0;i<n;i++)*(uint32_t *)(result+refs[i].offset)=(uint32_t)refs[i].address;
 if(!VirtualProtect(result,bytes,PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),result,bytes))fail(8);
 return result;
}
static void publish_calls(int original)
{
 uint32_t i;DWORD old,ignored;unsigned char *at;
 for(i=0;i<2;i++) {
  at=coordinator+call_operands[i];
  if(!VirtualProtect(at,4,PAGE_EXECUTE_READWRITE,&old))fail(9);
  if(original)*(uint32_t *)at=(uint32_t)(i?reference_landing:reference_tracking)-(uint32_t)(at+4);
  else memcpy(at,saved_calls[i],4);
  if(!VirtualProtect(at,4,old,&ignored)||!FlushInstructionCache(GetCurrentProcess(),at,4))fail(10);
 }
}
int main(void)
{
 static const uint16_t pcs[]={0,0x200,0x300};
 static const uint32_t indices[]={0xffffffffu,0,1,0x40000000u,0x80000000u};
 NativeResult *expected,current;uint32_t i,p,r,d,index,ordinal,reference_cases=0;DWORD old,ignored;
 coordinator=(unsigned char *)sub_00422680;invoke_entry=coordinator+584;
 expected=(NativeResult *)malloc(DYNAMICS_TOTAL_CASES*sizeof(NativeResult));if(!expected)fail(11);
 reference_landing=reference(original_landing,sizeof(original_landing),operands_landing,sizeof(operands_landing)/sizeof(operands_landing[0]));
 reference_tracking=reference(original_tracking,sizeof(original_tracking),operands_tracking,sizeof(operands_tracking)/sizeof(operands_tracking[0]));
 for(i=0;i<2;i++)memcpy(saved_calls[i],coordinator+call_operands[i],4);
 if(!VirtualProtect(coordinator+663,1,PAGE_EXECUTE_READWRITE,&old))fail(12);
 saved_continuation=coordinator[663];coordinator[663]=0xc3;
 if(!VirtualProtect(coordinator+663,1,old,&ignored)||!FlushInstructionCache(GetCurrentProcess(),coordinator+663,1))fail(13);
 for(phase=1;phase<=2;phase++) {
  publish_calls(phase==1);ordinal=0;
  for(i=0;i<DYNAMICS_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++)for(index=0;index<5;index++) {
   active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;
   setup(&dynamics_inputs[i],indices[index]);fp_start();invoke();observe(&current);
   if(phase==1){expected[ordinal]=current;reference_cases++;}
   else if(memcmp(&expected[ordinal],&current,sizeof(current))) {
    printf("dynamics-values %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu\n",
     (unsigned long)expected[ordinal].airborne,(unsigned long)current.airborne,
     (unsigned long)expected[ordinal].impact,(unsigned long)current.impact,
     (unsigned long)expected[ordinal].x.lo,(unsigned long)current.x.lo,
     (unsigned long)expected[ordinal].x.hi,(unsigned long)current.x.hi,
     (unsigned long)expected[ordinal].sw,(unsigned long)current.sw,
     (unsigned long)expected[ordinal].tag,(unsigned long)current.tag);
    fail(14);
   }
   ordinal++;
  }
  if(ordinal!=DYNAMICS_TOTAL_CASES)fail(15);
 }
 if(reference_cases!=DYNAMICS_TOTAL_CASES)fail(16);
 if(!VirtualProtect(coordinator+663,1,PAGE_EXECUTE_READWRITE,&old))fail(17);
 coordinator[663]=saved_continuation;
 if(!VirtualProtect(coordinator+663,1,old,&ignored)||!FlushInstructionCache(GetCurrentProcess(),coordinator+663,1))fail(18);
 for(i=0;i<2;i++)if(memcmp(saved_calls[i],coordinator+call_operands[i],4))fail(19);
 VirtualFree(reference_landing,0,MEM_RELEASE);VirtualFree(reference_tracking,0,MEM_RELEASE);free(expected);
 printf("dynamics-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);
 return 0;
}
