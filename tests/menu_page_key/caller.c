/* Native complete controls consumer with a real original/C key callback. */
#include "menu.h"
#include "platform.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct MenuPageKeyTimers {double credit_time,preview_time;} MenuPageKeyTimers;
extern const volatile MenuPageKeyTimers g_menuPageKeyTimers;
extern const volatile double g_menuPageKeyDelayLimit;
typedef union NativeCharacterRing {unsigned char bytes[64];uint32_t words[16];} NativeCharacterRing;
extern volatile NativeCharacterRing g_nativeCharacterQueue;
extern volatile unsigned char g_nativeCharacterQueueEnd;
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
#include "reference.h"
typedef int32_t (*KeyCallback)(uint8_t,uint8_t);
#pragma pack(push,1)
typedef struct FixtureEditor {uint32_t visual;unsigned char *text;int16_t x,y,selected_font,unselected_font;uint8_t length,cursor;int16_t period,mode;} FixtureEditor;
typedef struct FixtureItem {uint32_t value;int32_t minimum,maximum;uint32_t visuals;int16_t callback;uint32_t argument;FixtureEditor *editor;int16_t enabled;} FixtureItem;
typedef struct FixturePage {void *frame;KeyCallback key;unsigned char *keys;int32_t count;FixtureItem *items;int32_t selected;} FixturePage;
#pragma pack(pop)
typedef char CheckPage24[sizeof(FixturePage)==24?1:-1];
typedef char CheckItem28[sizeof(FixtureItem)==28?1:-1];
typedef char CheckEditor22[sizeof(FixtureEditor)==22?1:-1];
typedef struct KeyResult {
 unsigned char state[sizeof(MenuPageRuntime)],history[sizeof(MenuSelectionHistory)],settings[sizeof(MenuPersistentSettings)],network[64],flags[256];
 uint32_t pointers[25],page_fields[25][2],extra[16],cheats[10],credit[2],preview[2];
 int16_t enabled[25][3];unsigned char bindings[2][3];
 uint16_t cw,sw,tag;unsigned char live_fp[20];
} KeyResult;
static FixturePage pages[25];static FixtureItem items[25][3];static FixtureEditor editors[2][3];
static unsigned char binding_keys[2][3],flags[256],actions[256];
static uint32_t actual_esp,actual_abi,actual_result,incoming_depth,active_case,phase,guard[8];
static uint16_t cw;static unsigned char before_fp[108],after_fp[108];
static void *invoke_entry,*reference_function;
static void fail(uint32_t field)
{
 printf("key-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);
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
static void fp_start(void)
{
 __asm {fninit}
 __asm {fldcw cw}
 if(incoming_depth){__asm {fld1} __asm {fldz}}
 __asm {fnsave before_fp}
 __asm {frstor before_fp}
}
static void setup(const PageInput *in)
{
 uint32_t p,i,own=in->own;
 memset((void *)&g_menuPageRuntime,0,sizeof(g_menuPageRuntime));memset((void *)&g_menuSelectionHistory,0,sizeof(g_menuSelectionHistory));
 memset((void *)&g_menuPersistentSettings,0,sizeof(g_menuPersistentSettings));memset((void *)&g_menuCarNetworkState,0,sizeof(g_menuCarNetworkState));
 memset(pages,0,sizeof(pages));memset(items,0,sizeof(items));memset(editors,0,sizeof(editors));memset(flags,0,sizeof(flags));memset(actions,0,sizeof(actions));
 for(p=0;p<25;p++){pages[p].count=3;pages[p].items=items[p];g_menuItemPointers[p]=(MenuItem *)&pages[p];for(i=0;i<3;i++){items[p][i].enabled=1;items[p][i].callback=-1;}}
 for(p=0;p<2;p++)for(i=0;i<3;i++){binding_keys[p][i]=(unsigned char)(39+p*3+i);editors[p][i].text=&binding_keys[p][i];items[13+p][i].editor=&editors[p][i];}
 if(in->kind==3)pages[27-own].count=(int32_t)in->other_count;
 pages[own].key=(KeyCallback)(phase<=2?reference_function:(void *)Menu_ProcessPageKey);
 g_menuPageRuntime.current_page=(uint32_t)&pages[own];g_menuPageRuntime.selected_item=0;g_menuPageRuntime.depth=1;
 g_menuPageRuntime.settings_control=flags;g_menuActiveKeys=(uint32_t)actions;
 g_menuVehiclePrevIndex=0x13572468;g_menuVehiclePrevSelection=0;g_menuVehiclePreviewMode=(uint16_t)(in->kind==3?3:0);
 for(i=0;i<16;i++){g_menuPageRuntime.page_history[i]=0x12340000+i;g_menuSelectionHistory.items[i]=100+i;}
 g_menuTimer598.words.low=in->credit_low;g_menuTimer598.words.high=in->credit_high;g_menuTimer850.words.low=0;g_menuTimer850.words.high=0;
 g_menuCarNetworkState.car_indices[12]=(int32_t)in->network_mode;g_networkPlayerCount=(int32_t)in->network_count;
 g_menuPageRedrawRequired=0;g_menuKeyConflictTimer=0;g_menuTrackPreviewAnimTimer=0;g_menuTrackPreviewDirty=0;g_menuCarSelectAnimTimer=0;g_menuCarSlideDirection=0;g_menuLanguageFlagsDirty=0;
 g_menuAudioEnabled=0;g_viewDistance=19;
 for(i=0;i<10;i++)g_gameStateArray[i]=0;
 for(i=0;i<64;i++)g_nativeCharacterQueue.bytes[i]=0xff;g_nativeCharacterQueueEnd=0;
 flags[in->scan]=1;actions[in->scan]=(unsigned char)in->action;
 for(i=0;i<8;i++)guard[i]=0x1badcafeu^(i*0x1234567u);
 invoke_entry=(void *)Menu_ProcessControls;
}
static void observe(KeyResult *out,const PageInput *in)
{
 uint32_t p,i;
 __asm {fnsave after_fp}
 if(!actual_abi)fail(1);
 if(memcmp(before_fp,after_fp,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800)||memcmp(before_fp+8,after_fp+8,2))fail(2);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 for(i=0;i<256;i++)if(flags[i])fail(4);
 for(i=0;i<10;i++)if(g_gameStateArray[i])fail(5);
 if(in->kind==0&&g_menuPageRedrawRequired!=1)fail(6);
 if(in->kind==1&&(g_menuPageRedrawRequired||g_viewDistance!=19||g_menuKeyConflictTimer))fail(7);
 if(in->kind==2&&(g_menuPageRedrawRequired||g_viewDistance!=19||g_menuKeyConflictTimer))fail(8);
 if(in->kind==3&&(g_menuPageRedrawRequired!=1||g_menuKeyConflictTimer!=1||g_viewDistance!=1100))fail(9);
 memset(out,0,sizeof(*out));
 memcpy(out->state,(const void *)&g_menuPageRuntime,sizeof(out->state));memcpy(out->history,(const void *)&g_menuSelectionHistory,sizeof(out->history));
 memcpy(out->settings,(const void *)&g_menuPersistentSettings,sizeof(out->settings));memcpy(out->network,(const void *)&g_menuCarNetworkState,64);memcpy(out->flags,flags,256);
 for(p=0;p<25;p++){out->pointers[p]=(uint32_t)g_menuItemPointers[p];out->page_fields[p][0]=pages[p].count;out->page_fields[p][1]=pages[p].selected;for(i=0;i<3;i++)out->enabled[p][i]=items[p][i].enabled;}
 memcpy(out->bindings,binding_keys,sizeof(binding_keys));memcpy(out->cheats,(const void *)g_gameStateArray,sizeof(out->cheats));
 memcpy(out->credit,(const void *)&g_menuTimer598,8);memcpy(out->preview,(const void *)&g_menuTimer850,8);
 out->extra[0]=g_menuPageRedrawRequired;out->extra[1]=g_menuKeyConflictTimer;out->extra[2]=g_viewDistance;out->extra[3]=g_menuTrackPreviewAnimTimer;
 out->extra[4]=g_menuTrackPreviewDirty;out->extra[5]=g_menuCarSelectAnimTimer;out->extra[6]=g_menuCarSlideDirection;out->extra[7]=g_menuLanguageFlagsDirty;
 out->extra[8]=g_menuVehiclePrevIndex;out->extra[9]=g_menuVehiclePrevSelection;out->extra[10]=g_menuVehiclePreviewMode;
 out->cw=*(uint16_t *)after_fp;out->sw=*(uint16_t *)(after_fp+4);out->tag=*(uint16_t *)(after_fp+8);if(incoming_depth)memcpy(out->live_fp,after_fp+28,20);
}
static void *reference(void)
{
 unsigned char *out=VirtualAlloc(0,sizeof(original_function),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);uint32_t i,value;DWORD old;
 if(!out)fail(10);memcpy(out,original_function,sizeof(original_function));
 for(i=0;i<sizeof(operands)/sizeof(operands[0]);i++){
  value=(uint32_t)operands[i].address+operands[i].addend;
  if(operands[i].kind==7)value=(uint32_t)out+operands[i].addend;
  else if(operands[i].kind==20)value-=(uint32_t)(out+operands[i].offset+4);else if(operands[i].kind!=6)fail(11);
  *(uint32_t *)(out+operands[i].offset)=value;
 }
 if(!VirtualProtect(out,sizeof(original_function),PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),out,sizeof(original_function)))fail(12);
 return out;
}
int main(void)
{
 static const uint16_t pcs[]={0,0x200,0x300};
 KeyResult *expected,current;uint32_t i,p,r,d,ordinal,reference_cases=0;
 expected=malloc(KEY_TOTAL_CASES*sizeof(KeyResult));if(!expected)fail(10);reference_function=reference();
 for(phase=1;phase<=3;phase++){
  ordinal=0;
  for(i=0;i<KEY_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++){
   active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;setup(&inputs[i]);fp_start();invoke();observe(&current,&inputs[i]);
   if(phase==1){expected[ordinal]=current;reference_cases++;}else if(memcmp(&expected[ordinal],&current,sizeof(current)))fail(20);
   ordinal++;
  }
  if(ordinal!=KEY_TOTAL_CASES)fail(14);
 }
 if(reference_cases!=KEY_TOTAL_CASES)fail(15);VirtualFree(reference_function,0,MEM_RELEASE);free(expected);
 printf("key-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);return 0;
}
