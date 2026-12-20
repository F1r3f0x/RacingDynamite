/* Original/C controls through the real keyboard gear CALL and cleanup. */
#include "race.h"
#include "platform.h"
#include "audio.h"
#include "input_vehicle_controls.h"
#include "race_gear_selection.h"
#include "crt_float_to_integer.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern const volatile double g_raceGearSpeedScale,g_raceGearAngleLow,g_raceGearAngleMiddle,g_raceGearAngleHigh;
typedef char GearRequestSize[(sizeof(SoundRequest)==32)?1:-1];
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
typedef struct Boundary {uint32_t entry,operand,continuation,caller_bytes;} Boundary;
#include "reference.h"
typedef struct GearResult {
 unsigned char racers[3*18508],players[3*76],camera[3*464],curves[13200],request[32];
 uint32_t roots[3];uint16_t cw,sw,tag;unsigned char live_fp[20];
} GearResult;
static unsigned char racers[3*18508],players[3*76],camera[3*464];
static Boundary boundary;static GearResult expected,current;
static uint32_t actual_esp,actual_abi,incoming_depth,active_case,phase,invoke_word,guard[8];
static uint16_t cw;static unsigned char before_fp[108],after_fp[108],saved_call[4],saved_continuation;
static void *invoke_entry,*reference_function;static unsigned char *caller;
static void fail(uint32_t field)
{
 printf("gear-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);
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
  push offset returned_from_span
  push invoke_word
  mov ebx,11223344h
  mov esi,55667788h
  mov edi,99aabbcch
  mov ebp,0ddeeff00h
  jmp invoke_entry
 returned_from_span:
  mov actual_abi,0
  mov eax,actual_esp
  sub eax,32
  cmp esp,eax
  jne failed
  cmp ebx,11223344h
  jne failed
  cmp esi,55667788h
  jne failed
  cmp edi,99aabbcch
  jne failed
  cmp ebp,0ddeeff00h
  jne failed
  xor ecx,ecx
 verify_guard:
  mov eax,[esp+ecx*4]
  cmp eax,dword ptr guard[ecx*4]
  jne failed
  inc ecx
  cmp ecx,8
  jb verify_guard
  mov eax,[esp-8]
  cmp eax,invoke_word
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
static void setup(const GearInput *in)
{
 uint32_t i;
 memset(racers,0xa5,sizeof(racers));memset(players,0xa5,sizeof(players));memset(camera,0xa5,sizeof(camera));
 memset(g_raceTorqueCurves,0x66,sizeof(g_raceTorqueCurves));
 for(i=0;i<3;i++){
  memset(racers+i*18508,0,24);
  memcpy(camera+i*464+0x98,in->speed,8);memcpy(racers+i*18508+0x90,in->angle,8);
  memcpy(racers+i*18508+0x48,in->x,8);memcpy(racers+i*18508+0x50,in->z,8);
  *(uint32_t *)(players+i*76+4)=in->ai;*(uint32_t *)(players+i*76+0x10)=in->counter;*(uint32_t *)(players+i*76+0x14)=in->limit;
  *(uint32_t *)(racers+i*18508+0x27c)=in->old;
 }
 for(i=0;i<200;i++){g_raceGearCurveOne[i]=(int16_t)in->first;g_raceGearCurveTwo[i]=(int16_t)in->second;}
 for(i=0;i<8;i++)guard[i]=0x1badcafeu^(i*0x1234567u);
 g_pGameRacerStates=racers;g_pGamePlayers=players;g_pVehicleCameraStates=camera;
 g_RaceTimer=0.;g_IsSplitScreen=0;g_SplitScreenMode=0;g_leaderVehicle4949A4=0;g_soundDisabled=1;g_soundInitialized=1;
 memset((void *)&g_raceSpatialSoundRequest,0x7b,32);
 invoke_word=in->index;invoke_entry=caller+boundary.entry;
}
static void observe(GearResult *out)
{
 __asm {fnsave after_fp}
 if(!actual_abi)fail(1);
 if(memcmp(before_fp,after_fp,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800)||memcmp(before_fp+8,after_fp+8,2))fail(2);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 if(g_pGameRacerStates!=racers||g_pGamePlayers!=players||g_pVehicleCameraStates!=camera||g_RaceTimer!=0.||g_IsSplitScreen||g_SplitScreenMode||g_leaderVehicle4949A4||g_soundDisabled!=1||g_soundInitialized!=1)fail(5);
 if(memcmp((const void *)&g_raceGearSpeedScale,original_coefficients,8)||memcmp((const void *)&g_raceGearAngleLow,original_coefficients+8,8)||memcmp((const void *)&g_raceGearAngleMiddle,original_coefficients+16,8)||memcmp((const void *)&g_raceGearAngleHigh,original_coefficients+24,8))fail(6);
 memset(out,0,sizeof(*out));memcpy(out->racers,racers,sizeof(racers));memcpy(out->players,players,sizeof(players));memcpy(out->camera,camera,sizeof(camera));memcpy(out->curves,g_raceTorqueCurves,sizeof(g_raceTorqueCurves));memcpy(out->request,(const void *)&g_raceSpatialSoundRequest,32);
 out->roots[0]=(uint32_t)(uintptr_t)g_pGameRacerStates;out->roots[1]=(uint32_t)(uintptr_t)g_pGamePlayers;out->roots[2]=(uint32_t)(uintptr_t)g_pVehicleCameraStates;
 out->cw=*(uint16_t *)after_fp;out->sw=*(uint16_t *)(after_fp+4)&0x383f;out->tag=*(uint16_t *)(after_fp+8);if(incoming_depth)memcpy(out->live_fp,after_fp+28,20);
}
static uint32_t environment_word(const char *name)
{
 char text[64];DWORD n=GetEnvironmentVariableA(name,text,sizeof(text));if(!n||n>=sizeof(text))fail(17);return (uint32_t)strtoul(text,NULL,10);
}
static void protect_write(unsigned char *at,const void *data,uint32_t size)
{
 DWORD old,ignored;if(!VirtualProtect(at,size,PAGE_EXECUTE_READWRITE,&old))fail(7);memcpy(at,data,size);
 if(!VirtualProtect(at,size,old,&ignored)||!FlushInstructionCache(GetCurrentProcess(),at,size))fail(8);
}
static void *reference(void)
{
 unsigned char *out=VirtualAlloc(0,sizeof(original_function),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);uint32_t i,value;DWORD old;
 if(!out)fail(9);memcpy(out,original_function,sizeof(original_function));
 for(i=0;i<sizeof(operands)/sizeof(operands[0]);i++){
  value=(uint32_t)operands[i].address+operands[i].addend;
  if(operands[i].kind==20)value-=(uint32_t)(out+operands[i].offset+4);else if(operands[i].kind!=6)fail(10);
  *(uint32_t *)(out+operands[i].offset)=value;
 }
 if(!VirtualProtect(out,sizeof(original_function),PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),out,sizeof(original_function)))fail(11);
 return out;
}
int main(void)
{
 static const uint16_t pcs[]={0,0x200,0x300};
 uint32_t i,p,r,d,ordinal=0,reference_cases=0,value;unsigned char ret=0xc3;
 caller=(unsigned char *)Input_ApplyKeyboardVehicleControls;
 boundary.entry=environment_word("RACING_GEAR_SPAN_ENTRY");boundary.operand=environment_word("RACING_GEAR_CALL_OPERAND");boundary.continuation=environment_word("RACING_GEAR_CONTINUATION");boundary.caller_bytes=environment_word("RACING_GEAR_CALLER_BYTES");
 if(boundary.entry+1!=boundary.operand||boundary.continuation!=boundary.operand+7||boundary.continuation>=boundary.caller_bytes||caller[boundary.entry]!=0xe8||caller[boundary.operand+4]!=0x83||caller[boundary.operand+5]!=0xc4||caller[boundary.operand+6]!=4)fail(18);
 if((uint32_t)(caller+boundary.operand+4)+*(uint32_t *)(caller+boundary.operand)!=(uint32_t)Race_SelectAutomaticGear)fail(19);
 reference_function=reference();memcpy(saved_call,caller+boundary.operand,4);saved_continuation=caller[boundary.continuation];protect_write(caller+boundary.continuation,&ret,1);
 for(i=0;i<GEAR_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++){
  active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;
  for(phase=1;phase<=2;phase++){
   if(phase==1){value=(uint32_t)reference_function-(uint32_t)(caller+boundary.operand+4);protect_write(caller+boundary.operand,&value,4);}else protect_write(caller+boundary.operand,saved_call,4);
   setup(&inputs[i]);fp_start();invoke();observe(&current);
   if(phase==1){expected=current;reference_cases++;}else if(memcmp(&expected,&current,sizeof(current)))fail(12);
  }
  ordinal++;
 }
 if(ordinal!=GEAR_TOTAL_CASES||reference_cases!=GEAR_TOTAL_CASES)fail(14);
 protect_write(caller+boundary.continuation,&saved_continuation,1);if(memcmp(saved_call,caller+boundary.operand,4))fail(16);
 VirtualFree(reference_function,0,MEM_RELEASE);
 printf("gear-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);return 0;
}
