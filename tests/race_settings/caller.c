/* Full ghost/championship caller and real persistence. */
#include "race_teardown.h"
#include "race_ghost_save.h"
#include "race_state_reset.h"
#include "race.h"
#include "input_race_hotkeys.h"
#include "platform.h"
#include "menu_settings_text.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern volatile int32_t g_raceScreenSizeShadow563C6C,g_raceNetworkState[3];
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
#include "reference.h"
typedef struct SettingsResult {
 unsigned char settings[0x597],file[0x597],filename[12],racers[11*18508];
 uint32_t scores[8],config[12],seed_before,next_random,seed_after,file_mode;
 uint16_t cw,sw,tag;unsigned char live_fp[20];
} SettingsResult;
static SettingsResult expected,current;
static unsigned char racers[11*18508];
static uint32_t actual_esp,actual_abi,incoming_depth,active_case,phase,guard[8];
static uint16_t cw;static unsigned char before_fp[108],after_fp[108],saved_call[4];
static unsigned char *caller;static uint32_t call_operand;static void *reference_function;
static volatile uint32_t *crt_seed;
static void fail(uint32_t field){printf("settings-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);}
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
  push offset returned_from_gateway
  mov ebx,11223344h
  mov esi,55667788h
  mov edi,99aabbcch
  mov ebp,0ddeeff00h
  jmp caller
 returned_from_gateway:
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
 check_guard:
  mov eax,[esp+ecx*4]
  cmp eax,dword ptr guard[ecx*4]
  jne failed
  inc ecx
  cmp ecx,8
  jb check_guard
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
static void setup(const SettingsInput *in)
{
 uint32_t i,value;char directory[32];
 if((int32_t)in->count>11)fail(20);
 sprintf(directory,"io%04lu-%lu",(unsigned long)active_case,(unsigned long)phase);
 if(!CreateDirectoryA(directory,0)||!SetCurrentDirectoryA(directory))fail(21);
 if(in->file_mode&&!CreateDirectoryA((char *)original_filename,0))fail(22);
 for(i=0;i<sizeof(g_gameSavedSettings);i++)((unsigned char *)&g_gameSavedSettings)[i]=(unsigned char)(i*37+11);
 for(i=0;i<11;i++){value=0x13570000u+i;memcpy((unsigned char *)&g_gameSavedSettings+0x133+i*4,&value,4);}
 memset(racers,0,sizeof(racers));
 for(i=0;i<11;i++){value=i%6+1;memcpy(racers+i*18508+0x3a0,&value,4);}
 for(i=0;i<8;i++)g_resetSavedPositions563D00[i]=100+i;
 g_pGameRacerStates=racers;g_gameMode527F6C=(int32_t)in->mode;g_NumRacers=(int32_t)in->count;
 g_raceNetworkState[0]=(int32_t)in->network;g_raceNetworkState[1]=0x12345678;g_raceNetworkState[2]=0x23456789;
 g_raceScreenSizeShadow563C6C=(int32_t)in->screen;g_gameResolutionMode=(int32_t)in->resolution;
 g_CurrentTrackIndex=0;g_resetTrack619310=1;g_variable5530B8=1;
 srand(in->seed);
 for(i=0;i<8;i++)guard[i]=0x1badcafeu^(i*0x1234567u);
}
static void observe(SettingsResult *out,const SettingsInput *in)
{
 uint32_t i;DWORD attrs,high,size,read;HANDLE file;
 __asm {fnsave after_fp}
 if(!actual_abi)fail(1);
 if(memcmp(before_fp,after_fp,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800)||memcmp(before_fp+8,after_fp+8,2))fail(2);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 if(memcmp(g_menuSettingsText.filename,original_filename,12))fail(4);
 memset(out,0,sizeof(*out));memcpy(out->settings,(const void *)&g_gameSavedSettings,sizeof(g_gameSavedSettings));memcpy(out->filename,g_menuSettingsText.filename,12);
 attrs=GetFileAttributesA((char *)original_filename);if(attrs==(DWORD)-1)fail(23);
 out->file_mode=in->file_mode;
 if(in->file_mode){if(!(attrs&FILE_ATTRIBUTE_DIRECTORY))fail(24);}
 else{
  if(attrs&FILE_ATTRIBUTE_DIRECTORY)fail(25);
  file=CreateFileA((char *)original_filename,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(file==INVALID_HANDLE_VALUE)fail(26);
  high=0;size=GetFileSize(file,&high);if(high||size!=sizeof(g_gameSavedSettings))fail(27);
  if(!ReadFile(file,out->file,sizeof(out->file),&read,0)||read!=sizeof(out->file)||!CloseHandle(file))fail(28);
  if(memcmp(out->file,out->settings,sizeof(out->file)))fail(29);
 }
 if(!SetCurrentDirectoryA(".."))fail(30);
 out->seed_before=*crt_seed;if(out->seed_before!=in->seed_state)fail(31);
 out->next_random=(uint32_t)rand();out->seed_after=*crt_seed;
 if(out->next_random!=in->next_random||out->seed_after!=in->next_state)fail(32);
 memcpy(out->racers,racers,sizeof(racers));for(i=0;i<8;i++)out->scores[i]=g_resetSavedPositions563D00[i];
 out->config[0]=g_gameMode527F6C;out->config[1]=g_NumRacers;out->config[2]=g_raceNetworkState[0];out->config[3]=g_raceNetworkState[1];out->config[4]=g_raceNetworkState[2];
 out->config[5]=g_raceScreenSizeShadow563C6C;out->config[6]=g_gameResolutionMode;out->config[7]=g_CurrentTrackIndex;out->config[8]=g_resetTrack619310;out->config[9]=g_variable5530B8;out->config[10]=(uint32_t)(uintptr_t)g_pGameRacerStates;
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
 if(!VirtualProtect(out,sizeof(original_function),PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),out,sizeof(original_function)))fail(11);return out;
}
int main(void)
{
 static const uint16_t pcs[]={0,0x200,0x300};
 uint32_t i,p,r,d,ordinal=0,reference_cases=0,value,caller_bytes;
 crt_seed=(volatile uint32_t *)(uintptr_t)environment_word("RACING_SETTINGS_RNG_SEED_HOME");
 caller=(unsigned char *)Race_SaveGhostAndStandings;call_operand=environment_word("RACING_SETTINGS_CALL_OPERAND");caller_bytes=environment_word("RACING_SETTINGS_CALLER_BYTES");
 if(!call_operand||call_operand+4>=caller_bytes||caller[call_operand-1]!=0xe8)fail(18);
 if((uint32_t)(caller+call_operand+4)+*(uint32_t *)(caller+call_operand)!=(uint32_t)Race_SaveSettings)fail(19);
 reference_function=reference();memcpy(saved_call,caller+call_operand,4);
 for(i=0;i<SETTINGS_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++){
  active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;
  for(phase=1;phase<=2;phase++){
   if(phase==1){value=(uint32_t)reference_function-(uint32_t)(caller+call_operand+4);protect_write(caller+call_operand,&value,4);}else protect_write(caller+call_operand,saved_call,4);
   setup(&inputs[i]);fp_start();invoke();observe(&current,&inputs[i]);
   if(phase==1){expected=current;reference_cases++;}else if(memcmp(&expected,&current,sizeof(current)))fail(12);
  }
  ordinal++;
 }
 if(ordinal!=SETTINGS_TOTAL_CASES||reference_cases!=SETTINGS_TOTAL_CASES||memcmp(saved_call,caller+call_operand,4))fail(14);
 VirtualFree(reference_function,0,MEM_RELEASE);printf("settings-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);return 0;
}
