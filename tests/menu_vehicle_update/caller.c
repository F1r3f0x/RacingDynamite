/* Original/C control through both Tick CALLs and the first return consumer. */
#include "menu.h"
#include "platform.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern long _ftol(void);
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
typedef struct Boundary {uint32_t entry,operand,continuation,caller_bytes;} Boundary;
#include "reference.h"
typedef struct FixturePage {void (*frame)(void);void *key,*keys;int32_t count;void *items;int32_t selected;} FixturePage;
typedef struct PreviewResult {
 unsigned char state[sizeof(MenuPageRuntime)],history[sizeof(MenuSelectionHistory)],fraction[8],keys[256];
 uint32_t callbacks[16],first,result,transition[2];int32_t distance;
 uint16_t cw,sw,tag;unsigned char live_fp[20];
} PreviewResult;
static FixturePage pages[2];
static unsigned char control_flags[256],actions[256];
static uint32_t callback_values[16],callback_mode,actual_result;
static Boundary boundary,boundaries[2];
static uint32_t actual_esp,actual_abi,incoming_depth,active_case,phase,guard[8];
static uint16_t cw;
static unsigned char before_fp[108],after_fp[108],saved_calls[2][4],saved_cuts[3];
static uint32_t cuts[3];
static void *invoke_entry,*reference_function;static unsigned char *caller;
static void fail(uint32_t field)
{
 printf("preview-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);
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
static void frame_callback(void)
{
 callback_values[0]++;
 callback_values[1]=g_menuPageRuntime.selected_item;
 callback_values[2]=g_menuPageRuntime.saved_selection;
 callback_values[3]=g_menuPageRuntime.step_index;
 callback_values[4]=g_menuPageRuntime.page_changed;
 callback_values[5]=(uint32_t)g_viewDistance;
 memcpy(callback_values+6,(const void *)&g_menuVehiclePreviewStepFraction,8);
 callback_values[8]=g_menuVehiclePreviewFirstFrame;
 callback_values[9]=g_menuPageRuntime.saved_current_page;
 if(callback_mode==2){
  g_menuPageRuntime.current_page=(uint32_t)&pages[1];
  g_menuPageRuntime.selected_item=9;
  g_menuPageRuntime.page_changed=123;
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
static void setup(const PreviewInput *in)
{
 uint32_t i;
 boundary=boundaries[in->span];
 memset((void *)&g_menuPageRuntime,0,sizeof(g_menuPageRuntime));
 memset((void *)&g_menuSelectionHistory,0,sizeof(g_menuSelectionHistory));
 memset(control_flags,0,sizeof(control_flags));memset(actions,0,sizeof(actions));
 memset(callback_values,0,sizeof(callback_values));memset(pages,0,sizeof(pages));
 pages[0].frame=in->callback?frame_callback:0;pages[0].selected=7;pages[1].selected=9;
 callback_mode=in->callback;
 g_menuPageRuntime.current_page=(uint32_t)&pages[0];
 g_menuPageRuntime.settings_control=control_flags;g_menuActiveKeys=(uint32_t)actions;
 g_menuPageRuntime.page_changed=17;g_menuPageRuntime.preview_time=10.0-in->dt;
 g_menuPageRuntime.exit_flag=in->exit;
 for(i=0;i<16;i++){g_menuPageRuntime.page_history[i]=0x12340000u+i;g_menuSelectionHistory.items[i]=100+i;}
 g_menuVehiclePrevIndex=0x12345678;g_menuVehiclePrevSelection=0x9abcdef0;g_menuVehiclePreviewMode=3;
 g_menuPageRuntime.depth=2;g_menuVehiclePreviewFirstFrame=in->first;
 memset((void *)&g_menuVehiclePreviewStepFraction,0x77,8);
 g_viewDistance=in->distance;g_nativeLastFrameTime=250;g_menuTransitionTimerA=0.0;
 for(i=0;i<8;i++)guard[i]=0x1badcafeu^(i*0x1234567u);
 invoke_entry=caller+boundary.entry;
}
static void observe(PreviewResult *out,const PreviewInput *in)
{
 __asm {fnsave after_fp}
 if(!actual_abi)fail(1);
 if(memcmp(before_fp,after_fp,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800)||memcmp(before_fp+8,after_fp+8,2))fail(2);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 if((in->span||!in->exit)&&actual_result!=(in->exit?0xffffffffu:1u))fail(4);
 if(g_menuPageRuntime.exit_flag)fail(4);
 if(callback_values[0]!=(in->callback&&!in->exit?1u:0u))fail(5);
 if(g_menuVehiclePreviewFirstFrame!=(in->exit?in->first:0))fail(6);
 if(g_menuPageRuntime.audio_active||g_nativeLastFrameTime!=250)fail(7);
 memset(out,0,sizeof(*out));
 memcpy(out->state,(const void *)&g_menuPageRuntime,sizeof(out->state));
 memcpy(out->history,(const void *)&g_menuSelectionHistory,sizeof(out->history));
 memcpy(out->fraction,(const void *)&g_menuVehiclePreviewStepFraction,8);memcpy(out->keys,control_flags,256);
 memcpy(out->callbacks,callback_values,sizeof(callback_values));
 memcpy(out->transition,(const void *)&g_menuTransitionTimerA,8);
 if(in->span==0&&in->exit){if(g_viewDistance!=800||out->transition[0]!=0x47ae147bu||out->transition[1]!=0x3f847ae1u)fail(21);}
 else if(out->transition[0]||out->transition[1])fail(22);
 out->first=g_menuVehiclePreviewFirstFrame;out->result=actual_result;out->distance=g_viewDistance;
 out->cw=*(uint16_t *)after_fp;out->sw=*(uint16_t *)(after_fp+4);out->tag=*(uint16_t *)(after_fp+8);
 if(incoming_depth)memcpy(out->live_fp,after_fp+28,20);
}
static uint32_t environment_word(const char *name)
{
 char text[64];DWORD n=GetEnvironmentVariableA(name,text,sizeof(text));if(!n||n>=sizeof(text))fail(17);return (uint32_t)strtoul(text,NULL,10);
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
  if(operands[i].kind==20)value-=(uint32_t)(out+operands[i].offset+4);else if(operands[i].kind!=6)fail(11);
  *(uint32_t *)(out+operands[i].offset)=value;
 }
 if(!VirtualProtect(out,sizeof(original_function),PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),out,sizeof(original_function)))fail(12);
 return out;
}
int main(void)
{
 static const uint16_t pcs[]={0,0x200,0x300};
 PreviewResult *expected,current;uint32_t i,p,r,d,ordinal,reference_cases=0,value,span;unsigned char ret=0xc3;
 caller=(unsigned char *)Menu_Tick;
 for(span=0;span<2;span++){
  char key[80];sprintf(key,"RACING_PREVIEW_SPAN_ENTRY_%lu",(unsigned long)span);boundaries[span].entry=environment_word(key);
  sprintf(key,"RACING_PREVIEW_CALL_OPERAND_%lu",(unsigned long)span);boundaries[span].operand=environment_word(key);
  sprintf(key,"RACING_PREVIEW_CONTINUATION_%lu",(unsigned long)span);boundaries[span].continuation=environment_word(key);
  boundaries[span].caller_bytes=environment_word("RACING_PREVIEW_CALLER_BYTES");boundary=boundaries[span];
  if(boundary.entry+1!=boundary.operand||boundary.continuation!=boundary.operand+4||boundary.continuation>=boundary.caller_bytes||caller[boundary.entry]!=0xe8)fail(18);
  if((uint32_t)(caller+boundary.operand+4)+*(uint32_t *)(caller+boundary.operand)!=(uint32_t)Menu_UpdateVehiclePreview)fail(19);
 }
 expected=malloc(PREVIEW_TOTAL_CASES*sizeof(PreviewResult));if(!expected)fail(13);
 reference_function=reference();
 for(span=0;span<2;span++){
  boundary=boundaries[span];memcpy(saved_calls[span],caller+boundary.operand,4);
 }
 for(i=0;i<3;i++){char key[80];sprintf(key,"RACING_PREVIEW_CUT_%lu",(unsigned long)i);cuts[i]=environment_word(key);if(cuts[i]>=boundary.caller_bytes)fail(23);saved_cuts[i]=caller[cuts[i]];protect_write(caller+cuts[i],&ret,1);}
 if(cuts[0]<=boundaries[0].continuation||cuts[1]<=cuts[0]||cuts[2]!=boundaries[1].continuation)fail(24);
 for(phase=1;phase<=3;phase++){
  for(span=0;span<2;span++){
   boundary=boundaries[span];
   if(phase<=2){value=(uint32_t)reference_function-(uint32_t)(caller+boundary.operand+4);protect_write(caller+boundary.operand,&value,4);}else protect_write(caller+boundary.operand,saved_calls[span],4);
  }
  ordinal=0;
  for(i=0;i<PREVIEW_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++){
   active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;setup(&inputs[i]);fp_start();invoke();observe(&current,&inputs[i]);
   if(phase==1){expected[ordinal]=current;reference_cases++;}else if(memcmp(&expected[ordinal],&current,sizeof(current)))fail(20);
   ordinal++;
  }
  if(ordinal!=PREVIEW_TOTAL_CASES)fail(14);
 }
 if(reference_cases!=PREVIEW_TOTAL_CASES)fail(15);
 for(i=0;i<3;i++)protect_write(caller+cuts[i],&saved_cuts[i],1);
 for(span=0;span<2;span++){boundary=boundaries[span];if(memcmp(saved_calls[span],caller+boundary.operand,4))fail(16);}
 VirtualFree(reference_function,0,MEM_RELEASE);free(expected);
 printf("preview-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);return 0;
}
