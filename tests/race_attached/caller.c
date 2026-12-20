/* Full production gateway, original/C type11 and real renderer/FTOL. */
#include "race_particle_fading_quad.h"
#include "race_particle_gateway.h"
#include "race_scene_init.h"
#include "input_race_hotkeys.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern volatile float g_racePathTimer563D64;
extern volatile int32_t g_raceCheckpointCount54F954,g_raceDopplerCount563CF0;
extern volatile int32_t g_raceEnvironmentalCount563D78,g_raceWeatherParticleCount552F78;
extern unsigned char g_raceParticleErrors[248];
extern volatile int32_t g_raceProjectionWidth552D80,g_raceProjectionHeight552F5C;
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
#include "reference.h"
typedef struct AttachedResult {
 unsigned char particles[sizeof(g_SceneryParticles)],geometry[sizeof(g_sceneryGeometryRecords)];
 unsigned char descriptors[200*sizeof(LisaObjectDescriptor)],objects[2*sizeof(LisaSpatialObject)];
 unsigned char notices[RACE_MAX_NOTIFICATIONS*sizeof(RaceNotification)];
 unsigned char racers[3*18508];uint32_t cells[2],roots[4],config[14];
 uint16_t cw,sw,tag;unsigned char live_fp[20];
} AttachedResult;
static LisaObjectDescriptor descriptors[200];
static LisaSpatialObject point,other;static LisaSpatialObject *cells[2];
static RaceNotification notices[RACE_MAX_NOTIFICATIONS];static unsigned char racers[3*18508];
static AttachedResult expected[28],current;
static uint32_t actual_esp,actual_abi,incoming_depth,active_case,phase,guard[8];
static uint16_t cw;static unsigned char before_fp[108],after_fp[108],saved_call[4];
static unsigned char *caller;static uint32_t call_operand;static void *reference_function;
static void fail(uint32_t field){printf("attached-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);}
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
static void setup(const AttachedInput *in)
{
 uint32_t i;SceneryParticle *p;
 if(in->slot>=200||!in->ticks||in->ticks>28)fail(20);
 memset(g_SceneryParticles,0,sizeof(g_SceneryParticles));memset(g_sceneryGeometryRecords,0xa5,sizeof(g_sceneryGeometryRecords));
 memset(descriptors,0,sizeof(descriptors));memset(&point,0,sizeof(point));memset(&other,0,sizeof(other));memset(cells,0,sizeof(cells));memset(notices,0,sizeof(notices));
 memset(racers,0,sizeof(racers));for(i=0;i<3;i++)memcpy(racers+i*18508,in->coordinates+i*6,24);
 p=&g_SceneryParticles[in->slot];memcpy(p,in->words,100);
 g_pGameRacerStates=racers;g_NumRacers=3;g_IsSplitScreen=0;g_raceProjectionWidth552D80=(int32_t)in->width;g_raceProjectionHeight552F5C=(int32_t)in->height;
 point.self=&point;other.self=&other;other.position_x=301;other.position_z=1;cells[1]=&other;
 descriptors[in->slot].object=&point;g_pSceneryObjectDescriptors=descriptors;
 g_lisaWorldWidth=511;g_lisaWorldHeight=255;g_lisaGridColumns=2;g_lisaGridCells=cells;
 g_pRaceNotifications=notices;g_CurrentTrackIndex=0;g_gameMode527F6C=0;
 g_racePathTimer563D64=-1000.0f;g_raceCheckpointCount54F954=0;g_raceDopplerCount563CF0=0;g_raceEnvironmentalCount563D78=0;g_raceWeatherParticleCount552F78=0;
 g_RaceTimer=0.0;g_RaceTimer_P2=0.0;
 for(i=0;i<8;i++)guard[i]=0x1badcafeu^(i*0x1234567u);
}
static void observe(AttachedResult *out)
{
 __asm {fnsave after_fp}
 if(!actual_abi)fail(1);
 if(memcmp(before_fp,after_fp,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800)||memcmp(before_fp+8,after_fp+8,2))fail(2);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 if(memcmp(g_raceParticleErrors,original_errors,248))fail(6);
 memset(out,0,sizeof(*out));memcpy(out->particles,g_SceneryParticles,sizeof(g_SceneryParticles));memcpy(out->geometry,g_sceneryGeometryRecords,sizeof(g_sceneryGeometryRecords));
 memcpy(out->descriptors,descriptors,sizeof(descriptors));memcpy(out->objects,&point,sizeof(point));memcpy(out->objects+sizeof(point),&other,sizeof(other));memcpy(out->notices,notices,sizeof(notices));
 memcpy(out->cells,cells,sizeof(cells));memcpy(out->racers,racers,sizeof(racers));
 out->roots[0]=(uint32_t)(uintptr_t)g_pSceneryObjectDescriptors;out->roots[1]=(uint32_t)(uintptr_t)g_lisaGridCells;out->roots[2]=(uint32_t)(uintptr_t)g_pRaceNotifications;out->roots[3]=(uint32_t)(uintptr_t)g_pGameRacerStates;
 out->config[0]=g_lisaWorldWidth;out->config[1]=g_lisaWorldHeight;out->config[2]=g_lisaGridColumns;out->config[3]=g_CurrentTrackIndex;out->config[4]=g_gameMode527F6C;
 memcpy(out->config+5,(const void *)&g_racePathTimer563D64,4);out->config[6]=g_raceCheckpointCount54F954;out->config[7]=g_raceDopplerCount563CF0;out->config[8]=g_raceEnvironmentalCount563D78;out->config[9]=g_raceWeatherParticleCount552F78;out->config[10]=g_raceProjectionWidth552D80;out->config[11]=g_raceProjectionHeight552F5C;out->config[12]=g_NumRacers;out->config[13]=g_IsSplitScreen;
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
 uint32_t i,p,r,d,tick,ordinal=0,reference_cases=0,value,caller_bytes;
 caller=(unsigned char *)Race_UpdateSceneryParticles;call_operand=environment_word("RACING_ATTACHED_CALL_OPERAND");caller_bytes=environment_word("RACING_ATTACHED_CALLER_BYTES");
 if(!call_operand||call_operand+4>=caller_bytes||caller[call_operand-1]!=0xe8)fail(18);
 if((uint32_t)(caller+call_operand+4)+*(uint32_t *)(caller+call_operand)!=(uint32_t)Race_UpdateAttachedSpriteParticleType11)fail(19);
 reference_function=reference();memcpy(saved_call,caller+call_operand,4);
 for(i=0;i<ATTACHED_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++){
  active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;
  for(phase=1;phase<=2;phase++){
   if(phase==1){value=(uint32_t)reference_function-(uint32_t)(caller+call_operand+4);protect_write(caller+call_operand,&value,4);}else protect_write(caller+call_operand,saved_call,4);
   setup(&inputs[i]);
   for(tick=0;tick<inputs[i].ticks;tick++){
    fp_start();invoke();observe(&current);
    if(phase==1)expected[tick]=current;else if(memcmp(&expected[tick],&current,sizeof(current)))fail(12);
   }
   if(phase==1)reference_cases++;
  }
  ordinal++;
 }
 if(ordinal!=ATTACHED_TOTAL_CASES||reference_cases!=ATTACHED_TOTAL_CASES||memcmp(saved_call,caller+call_operand,4))fail(14);
 VirtualFree(reference_function,0,MEM_RELEASE);printf("attached-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);return 0;
}
