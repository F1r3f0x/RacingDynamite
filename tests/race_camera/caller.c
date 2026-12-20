/* Native original/C comparison through actual production caller push/CALL/cleanup.
 * Only the owned test image's caller and generated private reference are instrumented. */
#include "race.h"
#include "race_vehicle_camera.h"
#include "race_vehicle_control_sink.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern uint8_t * volatile g_pGamePlayers;
typedef struct Bits64 {uint32_t lo,hi;} Bits64;
typedef struct CameraInput {
 Bits64 control,filtered,speed,range,finish_time,elapsed,timer,velocity,steering,threshold,scale;
 uint32_t arg,finished,finish_gate,count,rank,event,drift,model,kind,override,divisor,table_flags,helper;
} CameraInput;
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend;} ReferenceOperand;
typedef struct Boundary {uint32_t entry,operand,continuation;} Boundary;
#include "reference.h"
typedef struct CameraResult {Bits64 filtered,steering;uint32_t event,drift;uint16_t cw,sw,tag;unsigned char live_fp[20];} CameraResult;
static unsigned char racers[3][0x484c],cameras[3][464],players[3][76];
static unsigned char initial_racers[sizeof(racers)],initial_cameras[sizeof(cameras)],initial_players[sizeof(players)],initial_tables[240];
static unsigned char before_fp[108],after_fp[108];
static uint16_t cw;
static uint32_t actual_esp,actual_abi,invoke_arg,invoke_ebx,invoke_index,incoming_depth,active_case,phase,slot;
static void *invoke_entry,*reference_vehicle,*reference_smoothing;
static unsigned char *caller,saved_calls[2][4],saved_continuations[2];
static void fail(uint32_t field){printf("camera-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);}
__declspec(naked) static void invoke(void)
{
 __asm {
  push ebx
  push esi
  push edi
  push ebp
  mov actual_esp,esp
  mov ebx,invoke_ebx
  mov esi,55667788h
  mov edi,99aabbcch
  mov ebp,0ddeeff00h
  mov eax,invoke_arg
  mov ecx,invoke_arg
  call invoke_entry
  mov actual_abi,0
  cmp esp,actual_esp
  jne failed
  mov eax,[esp-8]
  cmp eax,invoke_arg
  jne failed
  cmp ebx,invoke_ebx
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
static void put32(unsigned char *p,uint32_t v){memcpy(p,&v,4);}
static void setup(const CameraInput *in,uint32_t index)
{
 uint32_t i,parameter=in->kind==1?11:in->model;unsigned char *r,*c,*p;
 memset(racers,0xa5,sizeof(racers));memset(cameras,0xa5,sizeof(cameras));memset(players,0xa5,sizeof(players));
 for(i=0;i<3;i++) {
  r=racers[i];c=cameras[i];p=players[i];
  memcpy(r+0xa8,&in->control,8);memcpy(r+0xb0,&in->filtered,8);memcpy(r+0x118,&in->speed,8);memcpy(r+0x148,&in->range,8);memcpy(r+0x3a4,&in->finish_time,8);
  put32(r+0x2f8,in->event);put32(r+0x3a0,in->rank);put32(r+0x528,in->finished);put32(r+0x604,in->finish_gate);
  memcpy(c+0x98,&in->velocity,8);memcpy(c+0xac,&in->steering,8);put32(c+0xd4,in->drift);
  put32(p,in->model);put32(p+4,in->kind);put32(p+8,in->override);
 }
 memcpy(g_carSpeedThresholds492418,original_tables,96);memcpy(g_carSpeedScales492478,original_tables+96,96);memcpy(g_carCameraDivisors4924D8,original_tables+192,48);
 if(in->table_flags&1)memcpy((unsigned char *)g_carSpeedThresholds492418+parameter*8,&in->threshold,8);
 if(in->table_flags&2)memcpy((unsigned char *)g_carSpeedScales492478+parameter*8,&in->scale,8);
 if(in->table_flags&4)memcpy((unsigned char *)g_carCameraDivisors4924D8+in->model*4,&in->divisor,4);
 memcpy(initial_tables,g_carSpeedThresholds492418,96);memcpy(initial_tables+96,g_carSpeedScales492478,96);memcpy(initial_tables+192,g_carCameraDivisors4924D8,48);
 g_ActiveVehicleIndex=(int32_t)index;g_NumRacers=(int32_t)in->count;g_pGameRacerStates=racers[1];g_pVehicleCameraStates=cameras[1];g_pGamePlayers=players[1];
 memcpy((void *)&g_raceTime553090,&in->elapsed,8);memcpy((void *)&g_RaceTimer_P2,&in->timer,8);
 memcpy(initial_racers,racers,sizeof(racers));memcpy(initial_cameras,cameras,sizeof(cameras));memcpy(initial_players,players,sizeof(players));
 slot=index==0xffffffffu?0:index==1?2:1;
 if((uint32_t)g_pGameRacerStates+index*0x484cu!=(uint32_t)racers[slot]||(uint32_t)g_pVehicleCameraStates+index*464u!=(uint32_t)cameras[slot]||(uint32_t)g_pGamePlayers+index*76u!=(uint32_t)players[slot])fail(1);
 invoke_index=index;invoke_arg=in->arg;invoke_ebx=in->helper?0x11223344u:in->arg;invoke_entry=caller+boundaries[in->helper].entry;
}
static void observe(CameraResult *out,const CameraInput *in)
{
 uint32_t start,end;unsigned char *r=(unsigned char *)racers,*c=(unsigned char *)cameras;
 __asm {fnsave after_fp}
 if(!actual_abi)fail(2);
 if(memcmp(before_fp,after_fp,2)||memcmp(before_fp+8,after_fp+8,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800))fail(3);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(4);
 start=slot*0x484cu+(in->helper?0xb0u:0x2f8u);end=start+(in->helper?8:4);
 if(memcmp(r,initial_racers,start)||memcmp(r+end,initial_racers+end,sizeof(racers)-end))fail(5);
 start=slot*464u+(in->helper?0xacu:0xd4u);end=start+(in->helper?8:4);
 if(memcmp(c,initial_cameras,start)||memcmp(c+end,initial_cameras+end,sizeof(cameras)-end)||memcmp(players,initial_players,sizeof(players)))fail(6);
 if((uint32_t)g_ActiveVehicleIndex!=invoke_index||(uint32_t)g_NumRacers!=in->count||g_pGameRacerStates!=racers[1]||g_pVehicleCameraStates!=cameras[1]||g_pGamePlayers!=players[1]||memcmp((void *)&g_raceTime553090,&in->elapsed,8)||memcmp((void *)&g_RaceTimer_P2,&in->timer,8))fail(7);
 if(memcmp(initial_tables,g_carSpeedThresholds492418,96)||memcmp(initial_tables+96,g_carSpeedScales492478,96)||memcmp(initial_tables+192,g_carCameraDivisors4924D8,48))fail(8);
 memset(out,0,sizeof(*out));memcpy(&out->filtered,racers[slot]+0xb0,8);memcpy(&out->steering,cameras[slot]+0xac,8);memcpy(&out->event,racers[slot]+0x2f8,4);memcpy(&out->drift,cameras[slot]+0xd4,4);
 out->cw=*(uint16_t *)after_fp;out->sw=*(uint16_t *)(after_fp+4)&0x383fu;out->tag=*(uint16_t *)(after_fp+8);if(incoming_depth)memcpy(out->live_fp,after_fp+28,20);
}
static void protect_write(unsigned char *at,const void *data,uint32_t bytes)
{
 DWORD old,ignored;if(!VirtualProtect(at,bytes,PAGE_EXECUTE_READWRITE,&old))fail(9);memcpy(at,data,bytes);if(!VirtualProtect(at,bytes,old,&ignored)||!FlushInstructionCache(GetCurrentProcess(),at,bytes))fail(10);
}
static void *reference(const unsigned char *code,uint32_t bytes,const ReferenceOperand *refs,uint32_t n)
{
 unsigned char *out=VirtualAlloc(0,bytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);uint32_t i;DWORD old;
 if(!out)fail(11);memcpy(out,code,bytes);for(i=0;i<n;i++)*(uint32_t *)(out+refs[i].offset)=(uint32_t)refs[i].address+refs[i].addend;
 if(!VirtualProtect(out,bytes,PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),out,bytes))fail(12);return out;
}
static void publish_calls(int original)
{
 uint32_t i,value;for(i=0;i<2;i++){if(original){value=(uint32_t)(i?reference_smoothing:reference_vehicle)-(uint32_t)(caller+boundaries[i].operand+4);protect_write(caller+boundaries[i].operand,&value,4);}else protect_write(caller+boundaries[i].operand,saved_calls[i],4);}
}
int main(void)
{
 static const uint16_t pcs[]={0,0x200,0x300};static const uint32_t indices[]={0xffffffffu,0,1,0x40000000u,0x80000000u};
 CameraResult *expected,current;uint32_t i,p,r,d,k,ordinal,reference_cases=0;unsigned char ret=0xc3;
 caller=(unsigned char *)Race_ApplyVehicleControlSink;expected=malloc(CAMERA_TOTAL_CASES*sizeof(CameraResult));if(!expected)fail(13);
 reference_vehicle=reference(original_vehicle,sizeof(original_vehicle),operands_vehicle,sizeof(operands_vehicle)/sizeof(operands_vehicle[0]));reference_smoothing=reference(original_smoothing,sizeof(original_smoothing),operands_smoothing,sizeof(operands_smoothing)/sizeof(operands_smoothing[0]));
 for(i=0;i<2;i++){memcpy(saved_calls[i],caller+boundaries[i].operand,4);saved_continuations[i]=caller[boundaries[i].continuation];protect_write(caller+boundaries[i].continuation,&ret,1);}
 for(phase=1;phase<=2;phase++) {
  publish_calls(phase==1);ordinal=0;
  for(i=0;i<CAMERA_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++)for(k=0;k<5;k++) {
   active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;setup(&camera_inputs[i],indices[k]);fp_start();invoke();observe(&current,&camera_inputs[i]);
   if(phase==1){expected[ordinal]=current;reference_cases++;}
   else if(memcmp(&expected[ordinal],&current,sizeof(current))) {
    printf("camera-status %lu %lu\n",(unsigned long)expected[ordinal].sw,(unsigned long)current.sw);
    printf("camera-values %lu %lu %lu %lu %lu %lu %lu %lu\n",(unsigned long)expected[ordinal].filtered.lo,(unsigned long)current.filtered.lo,(unsigned long)expected[ordinal].filtered.hi,(unsigned long)current.filtered.hi,(unsigned long)expected[ordinal].steering.lo,(unsigned long)current.steering.lo,(unsigned long)expected[ordinal].steering.hi,(unsigned long)current.steering.hi);fail(14);
   }
   ordinal++;
  }
  if(ordinal!=CAMERA_TOTAL_CASES)fail(15);
 }
 if(reference_cases!=CAMERA_TOTAL_CASES)fail(16);
 for(i=0;i<2;i++){protect_write(caller+boundaries[i].continuation,&saved_continuations[i],1);if(memcmp(saved_calls[i],caller+boundaries[i].operand,4))fail(17);}
 VirtualFree(reference_vehicle,0,MEM_RELEASE);VirtualFree(reference_smoothing,0,MEM_RELEASE);free(expected);
 printf("camera-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);return 0;
}
