/* Bounded original/C through the real display-mode callback call span. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "menu.h"
#include "network.h"
#include "platform.h"
extern volatile uint32_t g_networkFlagPrimary,g_networkFlagSecondary;
BOOL CALLBACK Network_DialogProcedure(HWND,UINT,WPARAM,LPARAM);
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,initial,is_iat;} ReferenceOperand;
#include "reference.h"
#define REGION_BYTES 0x1500
static unsigned char original_area[REGION_BYTES],candidate_area[REGION_BYTES],original_at_call[REGION_BYTES],candidate_at_call[REGION_BYTES];
static volatile unsigned char callback_area[REGION_BYTES];
static uint32_t callback_scalar[3],original_scalar_at_call[3],candidate_scalar_at_call[3];
static uint32_t original_scalar[3],candidate_scalar[3],expected_args[5],actual_args[5],desired_df,actual_df,actual_abi,actual_esp,actual_result,guards[8],api_return,api_changes,api_calls,phase,active_case;
static unsigned char fp_before[108],fp_after[108];
static uint16_t control_word;
static uint32_t live_depth;
static unsigned char *call_site,*reference;
static uint32_t saved_operand;
static unsigned char saved_after;
static void **iat_cell;static void *original_iat;
static void fail(uint32_t code){printf("network-setup-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)code);fflush(stdout);ExitProcess(181);}
static int WINAPI dialog_stub(HINSTANCE instance,LPCSTR name,HWND parent,DLGPROC proc,LPARAM value)
{
 uint32_t i;volatile unsigned char *state=(volatile unsigned char *)&g_networkPlayerCount-0xa8;
 for(i=0;i<REGION_BYTES;i++)callback_area[i]=state[i];
 callback_scalar[0]=g_networkFlagPrimary;callback_scalar[1]=g_networkFlagSecondary;callback_scalar[2]=g_networkSessionActive;
 actual_args[0]=(uint32_t)instance;actual_args[1]=(uint32_t)name;actual_args[2]=(uint32_t)parent;actual_args[3]=(uint32_t)proc;actual_args[4]=(uint32_t)value;++api_calls;
 if(api_changes){*(volatile int32_t *)&g_multiplayerMode=3;g_networkPlayerCount=7;}
 return (int)api_return;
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
  mov esi,offset guards
  mov ecx,8
  cld
  rep movsd
  mov ebx,11223344h
  mov esi,55667788h
  mov edi,99aabbcch
  mov ebp,0ddeeff00h
  cmp desired_df,0
  je forward_call
  std
  jmp enter_call
 forward_call:
  cld
 enter_call:
  call call_site
  mov actual_result,eax
  pushfd
  pop actual_df
  cld
  mov actual_abi,0
  mov eax,actual_esp
  sub eax,32
  cmp esp,eax
  jne bad
  cmp ebx,11223344h
  jne bad
  cmp esi,55667788h
  jne bad
  cmp edi,99aabbcch
  jne bad
  cmp ebp,0ddeeff00h
  jne bad
  xor ecx,ecx
 guard_loop:
  mov eax,[esp+ecx*4]
  cmp eax,dword ptr guards[ecx*4]
  jne bad
  inc ecx
  cmp ecx,8
  jb guard_loop
  mov actual_abi,1
 bad:
  mov esp,actual_esp
  pop ebp
  pop edi
  pop esi
  pop ebx
  ret
 }
}
static unsigned char *region(void){return (unsigned char *)&g_networkPlayerCount-0xa8;}
static void setup(uint32_t seed)
{
 uint32_t i;memset(region(),(int)seed,REGION_BYTES);g_networkFlagPrimary=seed*0x01010101u;g_networkFlagSecondary=seed*0x01010101u;g_networkSessionActive=seed*0x01010101u;
 g_nativeWindowInstance=(HINSTANCE)0x31415926u;api_calls=0;memset(actual_args,0,sizeof(actual_args));
 for(i=0;i<8;i++)guards[i]=0x81352749u^(i*0x10203245u);
 __asm {fninit} __asm {fldcw control_word}
 if(live_depth){__asm {fld1} __asm {fldz}}
 __asm {fnsave fp_before} __asm {frstor fp_before}
}
static void snapshot(unsigned char *area,unsigned char *at_call,uint32_t *scalar,uint32_t *scalar_at_call)
{
 __asm {fnsave fp_after}
 if(actual_result!=1||actual_abi!=1||((actual_df>>10)&1)!=desired_df)fail(100);
 if(memcmp(fp_before,fp_after,2)||memcmp(fp_before+4,fp_after+4,2)||memcmp(fp_before+8,fp_after+8,2)||memcmp(fp_before+28,fp_after+28,80))fail(101);
 expected_args[0]=0x31415926u;expected_args[1]=0x66;expected_args[2]=0;expected_args[3]=(uint32_t)Network_DialogProcedure;expected_args[4]=0x31415926u;
 if(api_calls!=1||memcmp(expected_args,actual_args,sizeof(actual_args)))fail(102);
 memcpy(area,region(),REGION_BYTES);memcpy(at_call,(const void *)callback_area,REGION_BYTES);memcpy(scalar_at_call,callback_scalar,sizeof(callback_scalar));scalar[0]=g_networkFlagPrimary;scalar[1]=g_networkFlagSecondary;scalar[2]=g_networkSessionActive;
}
static void patch(int original)
{
 uint32_t v=original?(uint32_t)(reference-(call_site+5)):saved_operand;memcpy(call_site+1,&v,4);FlushInstructionCache(GetCurrentProcess(),call_site,6);
}
int main(void)
{
 uint32_t i,pc,rc,depth,df,seed,ret,changed,round,number=0,iat_rva;DWORD protection,old,iat_protection;const char *env;unsigned char *base=(unsigned char *)GetModuleHandle(NULL);
 env=getenv("RACING_NET_CALL_RVA");if(!env)return 190;call_site=base+strtoul(env,0,10);if(*call_site!=0xe8)return 191;
 env=getenv("RACING_NET_IAT_RVA");if(!env)return 192;iat_rva=(uint32_t)strtoul(env,0,10);iat_cell=(void **)(base+iat_rva);
 memcpy(&saved_operand,call_site+1,4);if(call_site+5+(int32_t)saved_operand!=(unsigned char *)Network_ResetSetupDialogState)return 193;
 reference=(unsigned char *)VirtualAlloc(0,sizeof(reference_bytes),MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!reference)return 194;memcpy(reference,reference_bytes,sizeof(reference_bytes));
 for(i=0;i<sizeof(reference_operands)/sizeof(reference_operands[0]);i++){
  const ReferenceOperand *r=&reference_operands[i];uint32_t v,initial;memcpy(&initial,reference+r->offset,4);if(initial!=r->initial)return 195;
  v=r->is_iat?(uint32_t)iat_cell:(uint32_t)r->address+r->addend;memcpy(reference+r->offset,&v,4);
 }
 if(!VirtualProtect(call_site,6,PAGE_EXECUTE_READWRITE,&protection)||!VirtualProtect(iat_cell,4,PAGE_READWRITE,&iat_protection))return 196;
 saved_after=call_site[5];call_site[5]=0xc3;original_iat=*iat_cell;*iat_cell=(void *)dialog_stub;
 for(round=0;round<2;round++){
  number=0;
  for(pc=0;pc<3;pc++)for(rc=0;rc<4;rc++)for(depth=0;depth<2;depth++)for(df=0;df<2;df++)for(seed=0;seed<2;seed++)for(ret=0;ret<2;ret++)for(changed=0;changed<2;changed++){
   control_word=(uint16_t)(0x7f|(pc==0?0:pc==1?0x200:0x300)|(rc<<10));live_depth=depth?2:0;desired_df=df;active_case=number++;api_return=ret?0xffffffffu:0;api_changes=changed;
   patch(1);phase=1;setup(seed?0xa7:0x25);invoke();snapshot(original_area,original_at_call,original_scalar,original_scalar_at_call);
   patch(round?0:1);phase=round?3:2;setup(seed?0xa7:0x25);invoke();snapshot(candidate_area,candidate_at_call,candidate_scalar,candidate_scalar_at_call);
   if(memcmp(original_area,candidate_area,REGION_BYTES))fail(1);if(memcmp(original_at_call,candidate_at_call,REGION_BYTES))fail(3);if(memcmp(original_scalar,candidate_scalar,sizeof(original_scalar)))fail(2);if(memcmp(original_scalar_at_call,candidate_scalar_at_call,sizeof(original_scalar_at_call)))fail(4);
  }
 }
 patch(0);call_site[5]=saved_after;FlushInstructionCache(GetCurrentProcess(),call_site,6);*iat_cell=original_iat;
 if(!VirtualProtect(call_site,6,protection,&old)||!VirtualProtect(iat_cell,4,iat_protection,&old))return 197;
 VirtualFree(reference,0,MEM_RELEASE);printf("network-setup-controls %lu original %lu\n",(unsigned long)number,(unsigned long)number);return 0;
}
