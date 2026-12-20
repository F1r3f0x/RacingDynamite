/* Execute one full native gateway and real RNG/publisher. */
#include "race_elimination_effect.h"
#include "race_vehicle_wreck.h"
#include "race_particle_gateway.h"
#include "race_state_reset.h"
#include "input_race_hotkeys.h"
#include "random.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern int32_t g_raceParticlePriorities[12];
extern int32_t g_raceRandomParticleFrames[][4],g_raceEffectFrames498118[][4];
extern volatile float g_racePathTimer563D64;
extern volatile int32_t g_raceCheckpointCount54F954,g_raceDopplerCount563CF0,g_raceEnvironmentalCount563D78,g_raceWeatherParticleCount552F78;
extern const volatile double g_raceEliminationFixed,g_raceEliminationVelocity,g_raceEliminationFrameJitter,g_raceEliminationSpinRange,g_raceEliminationSpinBias,g_raceEliminationAngleScale,g_raceEliminationChance,g_raceEliminationExtraSpinRange,g_raceEliminationExtraSpinBias;
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
#include "reference.h"
typedef struct EliminationResult {
 unsigned char particles[sizeof(g_SceneryParticles)],scratch[100],racers[3*18508],notices[RACE_MAX_NOTIFICATIONS*sizeof(RaceNotification)];
 uint32_t next_random,seed_before_next,seed_after_next,roots[2],config[15],priorities[12];uint16_t cw,sw,tag;unsigned char live_fp[20];
} EliminationResult;
static unsigned char racers[3*18508];static RaceNotification notices[RACE_MAX_NOTIFICATIONS];
static EliminationResult expected,current;
static uint32_t actual_esp,actual_abi,incoming_depth,active_case,phase,guard[8];
static uint16_t cw;static unsigned char before_fp[108],after_fp[108],saved_call[4];
static uint32_t active_index,pool_mode;static void *root_entry;
static unsigned char *caller;static uint32_t call_operand;static volatile uint32_t *crt_seed;static void *reference_function;
static void fail(uint32_t field){printf("elimination-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);}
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
__declspec(naked) static void invoke_root(void)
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
  push active_index
  push offset returned_from_root
  mov ebx,11223344h
  mov esi,55667788h
  mov edi,99aabbcch
  mov ebp,0ddeeff00h
  jmp root_entry
 returned_from_root:
  add esp,4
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

static void setup(const EliminationInput *in)
{
 static const uint32_t offsets[]={0,8,16,0x18,0x28,0x108,0xf8,0x110};
 uint32_t i;
 if(in->index>=3||in->packets<2||in->packets>3)fail(20);
 memset(g_SceneryParticles,0,sizeof(g_SceneryParticles));memset((void *)&g_raceParticleScratch,0x6b,100);
 memset(racers,0,sizeof(racers));memset(notices,0,sizeof(notices));
 for(i=0;i<3;i++)*(uint32_t *)(racers+i*18508+0x39c)=1;
 for(i=0;i<8;i++)memcpy(racers+in->index*18508+offsets[i],in->words+2*i,8);
 *(uint32_t *)(racers+in->index*18508+0x5b8)=in->frame;
 *(uint32_t *)(racers+in->index*18508+0x39c)=0;
 if(pool_mode)for(i=0;i<200;i++)g_SceneryParticles[i].type=pool_mode==1?9:2;
 active_index=in->index;
 g_pGameRacerStates=racers;g_NumRacers=3;g_resetEliminationCount527F24=0;
 g_leaderVehicle4949A4=0;g_IsSplitScreen=0;g_pRaceNotifications=notices;g_CurrentTrackIndex=0;g_gameMode527F6C=3;
 g_racePathTimer563D64=-1000.0f;g_raceCheckpointCount54F954=0;g_raceDopplerCount563CF0=0;g_raceEnvironmentalCount563D78=0;g_raceWeatherParticleCount552F78=0;
 g_RaceTimer=0.0;g_RaceTimer_P2=-1.0;
 srand(in->seed);
 for(i=0;i<8;i++)guard[i]=0x1badcafeu^(i*0x1234567u);
}
static void observe(EliminationResult *out,const EliminationInput *in)
{
 uint32_t i,next,seed_before,seed_after;SceneryParticle *q;
 __asm {fnsave after_fp}
 if(!actual_abi)fail(1);
 if(memcmp(before_fp,after_fp,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800)||memcmp(before_fp+8,after_fp+8,2))fail(2);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 seed_before=*crt_seed;if(seed_before!=in->seed_state)fail(26);
 if(memcmp(g_raceParticlePriorities,original_priorities,48))fail(27);
 next=(uint32_t)rand();seed_after=*crt_seed;if(next!=in->next_random||seed_after!=seed_before*214013u+2531011u)fail(21);
 for(i=0;i<200;i++){
  q=&g_SceneryParticles[i];if(q->type!=(pool_mode==1?9:(i<in->packets?1:(pool_mode==2?2:0))))fail(22);
  if(pool_mode==1||i>=in->packets)continue;
  if(q->vel_y!=1024||q->drag!=1024||q->gravity||q->field_28||q->field_40||q->field_54||q->field_5c!=0x6b6b6b6b||q->field_60!=0x6b6b6b6b)fail(23);
  if(i<2){if(q->field_24!=7||q->field_2c!=512||q->rot_x!=0x3e800||q->rot_y!=-6144||q->rot_z!=(int32_t)(uintptr_t)g_raceRandomParticleFrames||q->field_58!=14)fail(24);}
  else if(q->field_24!=5||q->field_2c!=0x133||q->rot_x!=0x25800||q->rot_y!=0x1000||q->rot_z!=(int32_t)(uintptr_t)g_raceEffectFrames498118||q->field_58!=25)fail(25);
 }
 memset(out,0,sizeof(*out));memcpy(out->particles,g_SceneryParticles,sizeof(g_SceneryParticles));memcpy(out->scratch,(const void *)&g_raceParticleScratch,100);memcpy(out->racers,racers,sizeof(racers));memcpy(out->notices,notices,sizeof(notices));memcpy(out->priorities,g_raceParticlePriorities,48);out->next_random=next;out->seed_before_next=seed_before;out->seed_after_next=seed_after;
 out->roots[0]=(uint32_t)(uintptr_t)g_pGameRacerStates;out->roots[1]=(uint32_t)(uintptr_t)g_pRaceNotifications;
 out->config[0]=g_NumRacers;out->config[1]=g_resetEliminationCount527F24;out->config[2]=g_leaderVehicle4949A4;out->config[3]=g_IsSplitScreen;out->config[4]=g_CurrentTrackIndex;out->config[5]=g_gameMode527F6C;memcpy(out->config+6,(const void *)&g_racePathTimer563D64,4);memcpy(out->config+7,(const void *)&g_RaceTimer,8);memcpy(out->config+9,(const void *)&g_RaceTimer_P2,8);out->config[11]=g_raceCheckpointCount54F954;out->config[12]=g_raceDopplerCount563CF0;out->config[13]=g_raceEnvironmentalCount563D78;out->config[14]=g_raceWeatherParticleCount552F78;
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
 static const uint16_t pcs[]={0,0x200,0x300};uint32_t i,p,r,d,ordinal=0,reference_cases=0,value,caller_bytes;
 crt_seed=(volatile uint32_t *)(uintptr_t)environment_word("RACING_ELIMINATION_RNG_SEED_HOME");
 caller=(unsigned char *)Race_UpdateSceneryParticles;call_operand=environment_word("RACING_ELIMINATION_CALL_OPERAND");caller_bytes=environment_word("RACING_ELIMINATION_CALLER_BYTES");
 if(!call_operand||call_operand+4>=caller_bytes||caller[call_operand-1]!=0xe8)fail(18);
 if((uint32_t)(caller+call_operand+4)+*(uint32_t *)(caller+call_operand)!=(uint32_t)Race_SpawnEliminationParticles)fail(19);
 reference_function=reference();memcpy(saved_call,caller+call_operand,4);
 for(pool_mode=0;pool_mode<3;pool_mode++)for(i=0;i<ELIMINATION_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++){
  active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;
  for(phase=1;phase<=2;phase++){
   if(phase==1){value=(uint32_t)reference_function-(uint32_t)(caller+call_operand+4);protect_write(caller+call_operand,&value,4);}else protect_write(caller+call_operand,saved_call,4);
   root_entry=phase==1?reference_function:(void *)Race_SpawnEliminationParticles;setup(&inputs[i]);fp_start();if(pool_mode)invoke_root();else invoke();observe(&current,&inputs[i]);if(phase==1){expected=current;reference_cases++;}else if(memcmp(&expected,&current,sizeof(current)))fail(12);
  }
  ordinal++;
 }
 if(ordinal!=ELIMINATION_TOTAL_CASES||reference_cases!=ELIMINATION_TOTAL_CASES||memcmp(saved_call,caller+call_operand,4))fail(14);
 printf("elimination-paths gateway %lu direct %lu\n",(unsigned long)ELIMINATION_GATEWAY_CASES,(unsigned long)ELIMINATION_DIRECT_CASES);
 VirtualFree(reference_function,0,MEM_RELEASE);printf("elimination-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);return 0;
}
