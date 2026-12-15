/* Private native original/C control through the actual dispatcher call span. */
#include "race.h"
#include "platform.h"
#include "crt_float_to_integer.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern const double g_raceWrongWayAngles[4];
typedef struct Bits64 {uint32_t lo,hi;} Bits64;
typedef struct WrongWayInput {Bits64 track,reverse,heading,delta;uint32_t timer,segment;} WrongWayInput;
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
typedef struct Boundary {uint32_t entry,operand,continuation;} Boundary;
#include "reference.h"
typedef struct WrongWayResult {uint32_t timer;uint16_t cw,sw,tag;unsigned char live_fp[20];} WrongWayResult;
static unsigned char racers[3][18508],roads[3][24],initial_racers[sizeof(racers)],initial_roads[sizeof(roads)];
static unsigned char before_fp[108],after_fp[108],saved_call[4],saved_continuation;
static uint16_t cw;
static uint32_t actual_esp,actual_abi,incoming_depth,active_case,phase,slot,invoke_index;
static Bits64 invoke_delta;
static uint32_t invoke_words[WRONGWAY_FRAME_WORDS];
static void *invoke_entry,*reference_function;
static unsigned char *caller;
static void fail(uint32_t field){printf("wrongway-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);}
__declspec(naked) static void invoke(void)
{
 __asm {
  push ebx
  push esi
  push edi
  push ebp
  mov actual_esp,esp
  sub esp,WRONGWAY_FRAME_BYTES
  mov edi,esp
  mov esi,offset invoke_words
  mov ecx,WRONGWAY_FRAME_WORDS
  cld
  rep movsd
  mov ebx,11223344h
  mov esi,55667788h
  mov edi,99aabbcch
  mov ebp,0ddeeff00h
  call invoke_entry
  mov actual_abi,0
  mov eax,actual_esp
  sub eax,WRONGWAY_FRAME_BYTES
  cmp esp,eax
  jne failed
  xor ecx,ecx
  mov edx,offset invoke_words
 verify_words:
  mov eax,[esp+ecx*4]
  cmp eax,[edx+ecx*4]
  jne failed
  inc ecx
  cmp ecx,WRONGWAY_FRAME_WORDS
  jb verify_words
  mov eax,[esp-16]
  cmp eax,invoke_index
  jne failed
  mov eax,[esp-12]
  cmp eax,dword ptr invoke_delta
  jne failed
  mov eax,[esp-8]
  cmp eax,dword ptr invoke_delta+4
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
static void put32(unsigned char *p,uint32_t value){memcpy(p,&value,4);}
static void setup(const WrongWayInput *in,uint32_t index)
{
 uint32_t i;
 memset(racers,0xa5,sizeof(racers));memset(roads,0xa5,sizeof(roads));
 for(i=0;i<3;i++){
  memcpy(racers[i]+0xf8,&in->heading,8);put32(racers[i]+0x364,in->segment);put32(racers[i]+0x580,in->timer);
  memcpy(roads[i]+4,&in->track,8);memcpy(roads[i]+16,&in->reverse,8);
 }
 g_pGameRacerStates=racers[1];g_pTrackRoadSequence=roads[0];g_ActiveVehicleIndex=(int32_t)index;
 memcpy(initial_racers,racers,sizeof(racers));memcpy(initial_roads,roads,sizeof(roads));
 slot=index==0xffffffffu?0:index==1?2:1;
 if((uint32_t)g_pGameRacerStates+index*18508u!=(uint32_t)racers[slot])fail(1);
 invoke_index=index;invoke_delta=in->delta;invoke_entry=caller+boundary.entry;
 for(i=0;i<WRONGWAY_FRAME_WORDS;i++)invoke_words[i]=0x1badcafeu^(i*0x1234567u);
 invoke_words[WRONGWAY_DELTA_LOW_WORD]=in->delta.lo;invoke_words[WRONGWAY_DELTA_HIGH_WORD]=in->delta.hi;
}
static void observe(WrongWayResult *out)
{
 uint32_t start=slot*18508u+0x580u,end=start+4;unsigned char *all=(unsigned char *)racers;
 __asm {fnsave after_fp}
 if(!actual_abi)fail(2);
 if(memcmp(before_fp,after_fp,2)||memcmp(before_fp+8,after_fp+8,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800))fail(3);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(4);
 if(memcmp(all,initial_racers,start)||memcmp(all+end,initial_racers+end,sizeof(racers)-end)||memcmp(roads,initial_roads,sizeof(roads)))fail(5);
 if(g_pGameRacerStates!=racers[1]||g_pTrackRoadSequence!=roads[0]||(uint32_t)g_ActiveVehicleIndex!=invoke_index)fail(6);
 if(memcmp(g_raceWrongWayAngles,original_angles,32))fail(7);
 memset(out,0,sizeof(*out));memcpy(&out->timer,racers[slot]+0x580,4);
 out->cw=*(uint16_t *)after_fp;out->sw=*(uint16_t *)(after_fp+4)&0x383fu;out->tag=*(uint16_t *)(after_fp+8);
 if(incoming_depth)memcpy(out->live_fp,after_fp+28,20);
}
static void protect_write(unsigned char *at,const void *data,uint32_t size)
{
 DWORD old,ignored;if(!VirtualProtect(at,size,PAGE_EXECUTE_READWRITE,&old))fail(8);memcpy(at,data,size);
 if(!VirtualProtect(at,size,old,&ignored)||!FlushInstructionCache(GetCurrentProcess(),at,size))fail(9);
}
static void *reference(void)
{
 unsigned char *out=VirtualAlloc(0,sizeof(original_function),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);uint32_t i,value;DWORD old;
 if(!out)fail(10);memcpy(out,original_function,sizeof(original_function));
 for(i=0;i<sizeof(operands)/sizeof(operands[0]);i++){
  value=(uint32_t)operands[i].address+operands[i].addend;
  if(operands[i].kind==20)value-=(uint32_t)(out+operands[i].offset+4);
  else if(operands[i].kind!=6)fail(11);
  *(uint32_t *)(out+operands[i].offset)=value;
 }
 if(!VirtualProtect(out,sizeof(original_function),PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),out,sizeof(original_function)))fail(12);
 return out;
}
int main(void)
{
 static const uint16_t pcs[]={0,0x200,0x300};static const uint32_t indices[]={0xffffffffu,0,1,0x40000000u,0x80000000u};
 WrongWayResult *expected,current;uint32_t i,p,r,d,k,ordinal,reference_cases=0,value;unsigned char ret=0xc3;
 caller=(unsigned char *)Game_StateDispatcher;expected=malloc(WRONGWAY_TOTAL_CASES*sizeof(WrongWayResult));if(!expected)fail(13);
 reference_function=reference();memcpy(saved_call,caller+boundary.operand,4);saved_continuation=caller[boundary.continuation];protect_write(caller+boundary.continuation,&ret,1);
 for(phase=1;phase<=2;phase++){
  if(phase==1){value=(uint32_t)reference_function-(uint32_t)(caller+boundary.operand+4);protect_write(caller+boundary.operand,&value,4);}
  else protect_write(caller+boundary.operand,saved_call,4);
  ordinal=0;
  for(i=0;i<WRONGWAY_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++)for(k=0;k<5;k++){
   active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;setup(&wrongway_inputs[i],indices[k]);fp_start();invoke();observe(&current);
   if(i==WRONGWAY_OVERSHOOT_BASE&&p==1&&r==0&&d==0&&k==1)
    printf("wrongway-overshoot %lu %lu %lu\n",(unsigned long)phase,(unsigned long)current.timer,(unsigned long)current.sw);
   if(phase==1){expected[ordinal]=current;reference_cases++;}
   else if(memcmp(&expected[ordinal],&current,sizeof(current))){
    printf("wrongway-status %lu %lu\n",(unsigned long)expected[ordinal].sw,(unsigned long)current.sw);
    printf("wrongway-timer %lu %lu\n",(unsigned long)expected[ordinal].timer,(unsigned long)current.timer);fail(14);
   }
   ordinal++;
  }
  if(ordinal!=WRONGWAY_TOTAL_CASES)fail(15);
 }
 if(reference_cases!=WRONGWAY_TOTAL_CASES)fail(16);
 protect_write(caller+boundary.continuation,&saved_continuation,1);if(memcmp(saved_call,caller+boundary.operand,4))fail(17);
 VirtualFree(reference_function,0,MEM_RELEASE);free(expected);
 printf("wrongway-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);return 0;
}
