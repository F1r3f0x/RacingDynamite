/* Actual Frame CALL and return discard;complete original/C settings and mutation. */
#include "menu.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind,original;} ReferenceOperand;
#include "reference.h"
typedef struct ApplyResult {
 unsigned char settings[sizeof(MenuPersistentSettings)],pages[25][24],items[100],cars[64];
 uint16_t cw,sw,tag;unsigned char physical_fp[80];uint32_t df,result;
} ApplyResult;
static uint32_t pages[25][6];
static unsigned char before_fp[108],after_fp[108];
static ApplyResult observed,expected;
static uint32_t active_case,phase,actual_esp,actual_abi,actual_result,desired_df,observed_df,incoming_depth,guards[8];
static uint16_t control_word;
static uint32_t parent_operand,saved_operand,parent_bytes;
static unsigned char *parent,*reference;
static void *invoke_entry;
static uint32_t span_entry,cut;static unsigned char saved_cut;
static void fail(uint32_t field)
{
 printf("apply-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);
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
  push offset returned_from_span
  mov ebx,11223344h
  mov esi,55667788h
  mov edi,99aabbcch
  mov ebp,0ddeeff00h
  cmp desired_df,0
  je forward_call
  std
  jmp enter_parent
 forward_call:
  cld
 enter_parent:
  jmp invoke_entry
 returned_from_span:
  mov actual_result,eax
  pushfd
  pop observed_df
  cld
  mov actual_abi,0
  mov eax,actual_esp
  sub eax,32
  cmp esp,eax
  jne invalid
  cmp ebx,11223344h
  jne invalid
  cmp esi,55667788h
  jne invalid
  cmp edi,99aabbcch
  jne invalid
  cmp ebp,0ddeeff00h
  jne invalid
  xor ecx,ecx
 check_guard:
  mov eax,[esp+ecx*4]
  cmp eax,dword ptr guards[ecx*4]
  jne invalid
  inc ecx
  cmp ecx,8
  jb check_guard
  mov actual_abi,1
 invalid:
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
 __asm {fldcw control_word}
 if(incoming_depth){__asm {fld1} __asm {fldz}}
 __asm {fnsave before_fp}
 __asm {frstor before_fp}
}
static void setup(const ApplyInput *in)
{
 uint32_t i;unsigned char *p=(unsigned char *)&g_menuPersistentSettings;
 for(i=0;i<sizeof(MenuPersistentSettings);i++)p[i]=(unsigned char)(in->seed+13*i);
 memset(pages,0,sizeof(pages));
 for(i=0;i<25;i++){
  int32_t value=(int32_t)i;
  if(i==0)value=in->mode;else if(i==2)value=in->split;else if(i==3)value=in->difficulty;else if(i==6)value=in->option;
  pages[i][5]=(uint32_t)value;g_menuItemPointers[i]=(MenuItem *)pages[i];
 }
 g_gameSplitscreen=0;g_gameDifficulty=in->old_difficulty;
 g_playerSelectedCar[0]=in->car_a;g_playerSelectedCar[1]=in->car_b;
 g_menuLapCount=in->laps;g_player2Option=in->second_active;
 for(i=0;i<16;i++)g_menuCarNetworkState.car_indices[i]=(int32_t)((i*3u+(uint32_t)in->seed)%8u);
 for(i=0;i<(uint32_t)in->custom_length;i++)g_player2CustomName[i]='Z';
 g_player2CustomName[in->custom_length]=0;
 for(i=0;i<8;i++)guards[i]=0x81352749u^(i*0x10203245u);
 fp_start();
}
static void snapshot(ApplyResult *out)
{
 __asm {fnsave after_fp}
 if(actual_abi!=1||((observed_df>>10)&1)!=desired_df)fail(100);
 memcpy(out->settings,(const void *)&g_menuPersistentSettings,sizeof(out->settings));
 memcpy(out->pages,pages,sizeof(pages));memcpy(out->items,(const void *)g_menuItemPointers,100);memcpy(out->cars,(const void *)&g_menuCarNetworkState,64);
 memcpy(&out->cw,after_fp,2);memcpy(&out->sw,after_fp+4,2);memcpy(&out->tag,after_fp+8,2);memcpy(out->physical_fp,after_fp+28,80);out->df=desired_df;out->result=actual_result;if(actual_result)fail(102);
 if(memcmp(before_fp,after_fp,2)||memcmp(before_fp+4,after_fp+4,2)||memcmp(before_fp+8,after_fp+8,2)||memcmp(before_fp+28,after_fp+28,80))fail(101);
}
static void compare(void)
{
 if(memcmp(observed.settings,expected.settings,sizeof(expected.settings)))fail(1);
 if(memcmp(observed.pages,expected.pages,sizeof(expected.pages))||memcmp(observed.items,expected.items,100))fail(2);
 if(memcmp(observed.cars,expected.cars,64))fail(3);
 if(observed.cw!=expected.cw||observed.sw!=expected.sw||observed.tag!=expected.tag||memcmp(observed.physical_fp,expected.physical_fp,80)||observed.df!=expected.df||observed.result!=expected.result)fail(4);
}
static void patch(int original)
{
 uint32_t value=original?(uint32_t)(reference-(parent+parent_operand+4)):saved_operand;
 memcpy(parent+parent_operand,&value,4);FlushInstructionCache(GetCurrentProcess(),parent,parent_bytes);
}
int main(void)
{
 uint32_t i,j,pc,rc,depth,df,number=0;DWORD protection,old;const char *v;
 parent=(unsigned char *)Menu_DrawPageFrame;
 v=getenv("RACING_APPLY_PARENT_OPERAND");if(!v)return 190;parent_operand=(uint32_t)strtoul(v,0,10);
 v=getenv("RACING_APPLY_PARENT_BYTES");if(!v)return 191;parent_bytes=(uint32_t)strtoul(v,0,10);
 if(parent_operand==0||parent_operand+4>parent_bytes||parent[parent_operand-1]!=0xe8)return 192;
 v=getenv("RACING_APPLY_SPAN_ENTRY");if(!v)return 198;span_entry=(uint32_t)strtoul(v,0,10);
 v=getenv("RACING_APPLY_CUT");if(!v)return 199;cut=(uint32_t)strtoul(v,0,10);
 if(span_entry+1!=parent_operand||cut<=parent_operand+4||cut>=parent_bytes)return 200;
 invoke_entry=parent+span_entry;saved_cut=parent[cut];
 memcpy(&saved_operand,parent+parent_operand,4);
 if(parent+parent_operand+4+(int32_t)saved_operand!=(unsigned char *)Menu_ApplySettings)return 193;
 reference=(unsigned char *)VirtualAlloc(0,sizeof(reference_bytes),MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!reference)return 194;
 memcpy(reference,reference_bytes,sizeof(reference_bytes));
 for(i=0;i<sizeof(reference_operands)/sizeof(reference_operands[0]);i++){
  const ReferenceOperand *r=&reference_operands[i];uint32_t value,initial;memcpy(&initial,reference+r->offset,4);
  if(r->kind!=6||initial!=r->original)return 195;
  value=(uint32_t)r->address+r->addend;memcpy(reference+r->offset,&value,4);
 }
 if(!VirtualProtect(parent,parent_bytes,PAGE_EXECUTE_READWRITE,&protection))return 196;
 parent[cut]=0xc3;
 for(pc=0;pc<3;pc++)for(rc=0;rc<4;rc++)for(depth=0;depth<2;depth++)for(df=0;df<2;df++)for(i=0;i<sizeof(inputs)/sizeof(inputs[0]);i++){
  control_word=(uint16_t)(0x7f|(pc==0?0:pc==1?0x200:0x300)|(rc<<10));incoming_depth=depth?2:0;desired_df=df;active_case=number++;
  patch(1);phase=1;setup(inputs+i);invoke();snapshot(&expected);
  phase=2;setup(inputs+i);invoke();snapshot(&observed);compare();
 }
 /* Both complete original phases finish before any candidate/mutant call. */
 number=0;
 for(pc=0;pc<3;pc++)for(rc=0;rc<4;rc++)for(depth=0;depth<2;depth++)for(df=0;df<2;df++)for(i=0;i<sizeof(inputs)/sizeof(inputs[0]);i++){
  control_word=(uint16_t)(0x7f|(pc==0?0:pc==1?0x200:0x300)|(rc<<10));incoming_depth=depth?2:0;desired_df=df;active_case=number++;
  patch(1);phase=1;setup(inputs+i);invoke();snapshot(&expected);
  patch(0);phase=3;setup(inputs+i);invoke();snapshot(&observed);compare();
 }
 patch(0);parent[cut]=saved_cut;FlushInstructionCache(GetCurrentProcess(),parent,parent_bytes);if(!VirtualProtect(parent,parent_bytes,protection,&old))return 197;VirtualFree(reference,0,MEM_RELEASE);
 printf("apply-controls %lu original %lu\n",(unsigned long)number,(unsigned long)number);return 0;
}
