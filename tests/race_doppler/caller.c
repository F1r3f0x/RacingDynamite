/* Original/C through the actual no-argument particle gateway CALL. */
#include "race.h"
#include "audio.h"
#include "race_doppler_update.h"
#include "race_particle_gateway.h"
#include "input_race_hotkeys.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern volatile int32_t g_raceDopplerCount563CF0,g_raceSetting553084;
extern uint8_t * volatile g_raceTrackPositions553064;
/* Byte inspection view of the private production aggregate; no new backing. */
extern const volatile unsigned char g_raceDopplerNumbers[56];
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
typedef struct Boundary {uint32_t entry,operand,continuation,caller_bytes;} Boundary;
#include "reference.h"
typedef struct DopplerResult {unsigned char pool[10252],generations[512],sources[32],descriptors[128],positions[16],racers[3*18508],camera[420];uint32_t roots[4],config[10];uint16_t cw,sw,tag;unsigned char live_fp[20];} DopplerResult;
static unsigned char racers[3*18508],descriptors[128];static int32_t positions[4];static RaceDopplerSource sources[4];
static Boundary boundary;static DopplerResult expected,current;
static uint32_t actual_esp,actual_abi,incoming_depth,active_case,phase,guard[8];
static uint16_t cw;static unsigned char before_fp[108],after_fp[108],saved_call[4],saved_continuation;
static void *invoke_entry,*reference_function;static unsigned char *caller;
static void fail(uint32_t field){printf("doppler-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);}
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
static void config(uint32_t *out)
{
 out[0]=g_raceDopplerCount563CF0;out[1]=g_raceSetting553084;out[2]=g_soundDisabled;out[3]=g_soundInitialized;
 out[4]=g_IsSplitScreen;out[5]=g_leaderVehicle4949A4;out[6]=g_CurrentTrackIndex;out[7]=g_CinematicCameraAngleState;memcpy(out+8,(const void *)&g_RaceTimer,8);
}
static void setup(const DopplerInput *in)
{
 uint32_t i;const uint32_t *row;
 memset(racers,0xa5,sizeof(racers));memset(descriptors,0xa5,sizeof(descriptors));memset(&g_voicePool,0x6b,sizeof(g_voicePool));memset(g_voiceGenerationIds,0,sizeof(g_voiceGenerationIds));
 for(i=0;i<4;i++){
  row=in->words+10+6*i;sources[i].descriptor=(int32_t)row[0];sources[i].voice=(int32_t)row[1];g_voiceGenerationIds[i]=(int16_t)row[2];positions[i]=(int32_t)row[3];memcpy(descriptors+32*i+4,row+4,4);memcpy(descriptors+32*i+12,row+5,4);
 }
 for(i=0;i<3;i++){
  row=in->words+34+5*i;memcpy(racers+i*18508,row,8);memcpy(racers+i*18508+16,row+2,8);memcpy(racers+i*18508+0x528,row+4,4);
 }
 g_raceDopplerCount563CF0=(int32_t)in->words[0];g_raceSetting553084=(int32_t)in->words[1];g_soundDisabled=(int32_t)in->words[2];g_soundInitialized=(int32_t)in->words[3];g_IsSplitScreen=(int32_t)in->words[4];g_leaderVehicle4949A4=(int32_t)in->words[5];g_CurrentTrackIndex=(int32_t)in->words[6];g_CinematicCameraAngleState=(int32_t)in->words[7];memcpy((void *)&g_RaceTimer,in->words+8,8);
 g_pGameRacerStates=racers;g_posAnimatedDescriptors=(LisaObjectDescriptor *)descriptors;g_raceDopplerSources553078=sources;g_raceTrackPositions553064=(uint8_t *)positions;memcpy(g_TrackFlybyCameras,original_camera,420);
 for(i=0;i<8;i++)guard[i]=0x1badcafeu^(i*0x1234567u);invoke_entry=caller+boundary.entry;
}
static void observe(DopplerResult *out,const DopplerInput *in)
{
 uint32_t values[10];
 __asm {fnsave after_fp}
 if(!actual_abi)fail(1);
 if(memcmp(before_fp,after_fp,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800)||memcmp(before_fp+8,after_fp+8,2))fail(2);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 config(values);
 if(memcmp(values,in->words,40)||g_pGameRacerStates!=racers||g_posAnimatedDescriptors!=(LisaObjectDescriptor *)descriptors||g_raceDopplerSources553078!=sources||g_raceTrackPositions553064!=(uint8_t *)positions)fail(5);
 if(memcmp((const void *)g_raceDopplerNumbers,original_numbers,56))fail(6);
 memset(out,0,sizeof(*out));memcpy(out->pool,&g_voicePool,sizeof(g_voicePool));memcpy(out->generations,g_voiceGenerationIds,sizeof(g_voiceGenerationIds));memcpy(out->sources,sources,sizeof(sources));memcpy(out->descriptors,descriptors,sizeof(descriptors));memcpy(out->positions,positions,sizeof(positions));memcpy(out->racers,racers,sizeof(racers));memcpy(out->camera,g_TrackFlybyCameras,420);
 out->roots[0]=(uint32_t)(uintptr_t)g_pGameRacerStates;out->roots[1]=(uint32_t)(uintptr_t)g_posAnimatedDescriptors;out->roots[2]=(uint32_t)(uintptr_t)g_raceDopplerSources553078;out->roots[3]=(uint32_t)(uintptr_t)g_raceTrackPositions553064;memcpy(out->config,values,40);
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
 caller=(unsigned char *)Race_UpdateSceneryParticles;
 boundary.entry=environment_word("RACING_DOPPLER_SPAN_ENTRY");boundary.operand=environment_word("RACING_DOPPLER_CALL_OPERAND");boundary.continuation=environment_word("RACING_DOPPLER_CONTINUATION");boundary.caller_bytes=environment_word("RACING_DOPPLER_CALLER_BYTES");
 if(boundary.entry+1!=boundary.operand||boundary.continuation!=boundary.operand+4||boundary.continuation>=boundary.caller_bytes||caller[boundary.entry]!=0xe8)fail(18);
 if((uint32_t)(caller+boundary.operand+4)+*(uint32_t *)(caller+boundary.operand)!=(uint32_t)Race_UpdateDynamicSourceVolumes)fail(19);
 reference_function=reference();memcpy(saved_call,caller+boundary.operand,4);saved_continuation=caller[boundary.continuation];protect_write(caller+boundary.continuation,&ret,1);
 for(i=0;i<DOPPLER_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++){
  active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;
  for(phase=1;phase<=2;phase++){
   if(phase==1){value=(uint32_t)reference_function-(uint32_t)(caller+boundary.operand+4);protect_write(caller+boundary.operand,&value,4);}else protect_write(caller+boundary.operand,saved_call,4);
   setup(&inputs[i]);fp_start();invoke();observe(&current,&inputs[i]);
   if(phase==1){expected=current;reference_cases++;}else if(memcmp(&expected,&current,sizeof(current)))fail(12);
  }
  ordinal++;
 }
 if(ordinal!=DOPPLER_TOTAL_CASES||reference_cases!=DOPPLER_TOTAL_CASES)fail(14);
 protect_write(caller+boundary.continuation,&saved_continuation,1);if(memcmp(saved_call,caller+boundary.operand,4))fail(16);
 VirtualFree(reference_function,0,MEM_RELEASE);printf("doppler-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);return 0;
}
