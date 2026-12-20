/* Original/C through actual gear CALL and its nine-word caller cleanup. */
#include "race.h"
#include "platform.h"
#include "audio.h"
#include "race_gear_selection.h"
#include "input_race_hotkeys.h"
#include "crt_float_to_integer.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef char SpatialRequest32[(sizeof(SoundRequest)==32)?1:-1];
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
typedef struct Boundary {uint32_t entry,operand,continuation,caller_bytes;} Boundary;
#include "reference.h"
typedef struct SpatialResult {uint32_t result;unsigned char request[32],racers[3*18508],camera[420];uint32_t root,config[7];uint16_t cw,sw,tag;unsigned char live_fp[20];} SpatialResult;
static unsigned char racers[3*18508];static Boundary boundary;static SpatialResult expected,current;
static uint32_t numbers[5],actual_esp,actual_abi,actual_result,incoming_depth,active_case,phase,invoke_words[9],guard[8];
static uint16_t cw;static unsigned char before_fp[108],after_fp[108],saved_call[4],saved_continuation;
static void *invoke_entry,*reference_function;static unsigned char *caller;
static void fail(uint32_t field){printf("spatial-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);}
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
  push dword ptr invoke_words+32
  push dword ptr invoke_words+28
  push dword ptr invoke_words+24
  push dword ptr invoke_words+20
  push dword ptr invoke_words+16
  push dword ptr invoke_words+12
  push dword ptr invoke_words+8
  push dword ptr invoke_words+4
  push dword ptr invoke_words
  mov ebx,11223344h
  mov esi,55667788h
  mov edi,99aabbcch
  mov ebp,0ddeeff00h
  jmp invoke_entry
 returned_from_span:
  mov actual_result,eax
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
static void setup(const SpatialInput *in)
{
 uint32_t i;
 memset(racers,0xa5,sizeof(racers));
 for(i=0;i<3;i++){
  memcpy(racers+i*18508,in->words+16+2*i,8);memcpy(racers+i*18508+16,in->words+22+2*i,8);*(uint32_t *)(racers+i*18508+0x528)=in->words[28+i];
 }
 memcpy((void *)&g_RaceTimer,in->words+9,8);g_IsSplitScreen=(int32_t)in->words[11];g_SplitScreenMode=(int32_t)in->words[12];g_leaderVehicle4949A4=(int32_t)in->words[13];g_CurrentTrackIndex=(int32_t)in->words[14];g_CinematicCameraAngleState=(int32_t)in->words[15];g_pGameRacerStates=racers;
 memcpy(g_TrackFlybyCameras,original_camera,420);
 for(i=0;i<32;i++)((volatile unsigned char *)&g_raceSpatialSoundRequest)[i]=(unsigned char)(0x70+i);
 g_raceSpatialSoundRequest.retention_mode=(int32_t)in->words[31];g_soundDisabled=1;g_soundInitialized=1;
 for(i=0;i<8;i++)guard[i]=0x1badcafeu^(i*0x1234567u);
 memcpy(invoke_words,in->words,36);invoke_entry=caller+boundary.entry;
}
static void observe(SpatialResult *out,const SpatialInput *in)
{
 uint32_t i;
 __asm {fnsave after_fp}
 if(!actual_abi)fail(1);
 if(memcmp(before_fp,after_fp,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800)||memcmp(before_fp+8,after_fp+8,2))fail(2);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 if(g_pGameRacerStates!=racers||memcmp((const void *)&g_RaceTimer,in->words+9,8)||g_IsSplitScreen!=(int32_t)in->words[11]||g_SplitScreenMode!=(int32_t)in->words[12]||g_leaderVehicle4949A4!=(int32_t)in->words[13]||g_CurrentTrackIndex!=(int32_t)in->words[14]||g_CinematicCameraAngleState!=(int32_t)in->words[15]||g_soundDisabled!=1||g_soundInitialized!=1)fail(5);
 for(i=0;i<5;i++)if(memcmp((const void *)numbers[i],original_coefficients+8*i,8))fail(6);
 memset(out,0,sizeof(*out));out->result=actual_result;memcpy(out->request,(const void *)&g_raceSpatialSoundRequest,32);memcpy(out->racers,racers,sizeof(racers));memcpy(out->camera,g_TrackFlybyCameras,420);out->root=(uint32_t)(uintptr_t)g_pGameRacerStates;memcpy(out->config,(const void *)&g_RaceTimer,8);out->config[2]=g_IsSplitScreen;out->config[3]=g_SplitScreenMode;out->config[4]=g_leaderVehicle4949A4;out->config[5]=g_CurrentTrackIndex;out->config[6]=g_CinematicCameraAngleState;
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
  if(operands[i].kind==20)value-=(uint32_t)(out+operands[i].offset+4);else if(operands[i].kind==7){if(operands[i].addend>=5)fail(10);value=numbers[operands[i].addend];}else if(operands[i].kind!=6)fail(10);
  *(uint32_t *)(out+operands[i].offset)=value;
 }
 if(!VirtualProtect(out,sizeof(original_function),PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),out,sizeof(original_function)))fail(11);
 return out;
}
int main(void)
{
 static const uint16_t pcs[]={0,0x200,0x300};static const char *number_names[]={"RACING_SPATIAL_NUMBER_0","RACING_SPATIAL_NUMBER_1","RACING_SPATIAL_NUMBER_2","RACING_SPATIAL_NUMBER_3","RACING_SPATIAL_NUMBER_4"};
 uint32_t i,p,r,d,ordinal=0,reference_cases=0,value;unsigned char ret=0xc3;
 caller=(unsigned char *)Race_SelectAutomaticGear;
 boundary.entry=environment_word("RACING_SPATIAL_SPAN_ENTRY");boundary.operand=environment_word("RACING_SPATIAL_CALL_OPERAND");boundary.continuation=environment_word("RACING_SPATIAL_CONTINUATION");boundary.caller_bytes=environment_word("RACING_SPATIAL_CALLER_BYTES");
 if(boundary.entry+1!=boundary.operand||boundary.continuation!=boundary.operand+7||boundary.continuation>=boundary.caller_bytes||caller[boundary.entry]!=0xe8||caller[boundary.operand+4]!=0x83||caller[boundary.operand+5]!=0xc4||caller[boundary.operand+6]!=36)fail(18);
 if((uint32_t)(caller+boundary.operand+4)+*(uint32_t *)(caller+boundary.operand)!=(uint32_t)Race_PlaySpatialSound)fail(19);
 for(i=0;i<5;i++)numbers[i]=environment_word(number_names[i]);
 reference_function=reference();memcpy(saved_call,caller+boundary.operand,4);saved_continuation=caller[boundary.continuation];protect_write(caller+boundary.continuation,&ret,1);
 for(i=0;i<SPATIAL_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++){
  active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;
  for(phase=1;phase<=2;phase++){
   if(phase==1){value=(uint32_t)reference_function-(uint32_t)(caller+boundary.operand+4);protect_write(caller+boundary.operand,&value,4);}else protect_write(caller+boundary.operand,saved_call,4);
   setup(&inputs[i]);fp_start();invoke();observe(&current,&inputs[i]);
   if(phase==1){expected=current;reference_cases++;}else if(memcmp(&expected,&current,sizeof(current)))fail(12);
  }
  ordinal++;
 }
 if(ordinal!=SPATIAL_TOTAL_CASES||reference_cases!=SPATIAL_TOTAL_CASES)fail(14);
 protect_write(caller+boundary.continuation,&saved_continuation,1);if(memcmp(saved_call,caller+boundary.operand,4))fail(16);
 VirtualFree(reference_function,0,MEM_RELEASE);printf("spatial-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);return 0;
}
