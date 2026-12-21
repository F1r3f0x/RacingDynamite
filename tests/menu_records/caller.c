/* Private original/C control through the actual menu frame CALL. */
#include "menu.h"
#include "platform.h"
#include "menu_key_option_labels.h"
#include "renderer.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern struct MenuBackgroundStorage g_menuBackgroundStorage;
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
typedef struct Boundary {uint32_t entry,operand,continuation,caller_bytes;} Boundary;
#include "reference.h"
typedef struct RecordsResult {
 unsigned char settings[sizeof(MenuPersistentSettings)],fonts[sizeof(g_fonts)],scratch[64000],main_pixels[64000];
 unsigned char formatted[32];uint32_t node_fields[15][5],state[10];
 uint16_t cw,sw,tag;unsigned char live_fp[20];
} RecordsResult;
static unsigned char scratch[64000],main_pixels[64000],lookup[65536],menu_lookup[65536],tiles[0x9358];
static unsigned char settings_case[sizeof(MenuPersistentSettings)];
static MenuStartupTables startup_initial;
static GfxSpriteHandle glyph;
static unsigned char *texture;
static Boundary boundary,boundaries[2];
static uint32_t actual_esp,actual_abi,incoming_depth,active_case,phase,guard[8];
static uint16_t cw;
static unsigned char before_fp[108],after_fp[108],saved_calls[2][4],saved_continuations[2];
static void *invoke_entry,*reference_function;static unsigned char *caller;
static void fail(uint32_t field)
{
 printf("records-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);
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
static void setup(const FrameInput *in)
{
 uint32_t i,j,t,k;
 boundary=boundaries[in->span];
 Gfx_InitSpriteWorkspacePrimary();Gfx_InitSpriteWorkspaceSecondary();
 memcpy(&g_menuStartupTables,&startup_initial,sizeof(startup_initial));
 memset((void *)&g_menuPersistentSettings,0x9b,sizeof(g_menuPersistentSettings));
 for(t=0;t<7;t++)for(k=0;k<2;k++)for(i=0;i<5;i++){
  volatile MenuTrackRecord *record=&g_menuPersistentSettings.track_records[t][k];
  record->names[i][0]='N';record->names[i][1]=(char)('0'+t);record->names[i][2]=(char)('0'+i);record->names[i][3]=0;
  record->times[i].seconds=(double)(t*60+k*10+i)+0.25;
 }
 g_menuBestTimesTrack=(int32_t)in->track;g_menuBestTimesMode=(int32_t)in->mode;
 memcpy(settings_case,(const void *)&g_menuPersistentSettings,sizeof(settings_case));
 memset(g_fonts,0,sizeof(g_fonts));
 for(i=0;i<30;i++){
  g_fonts[i].in_use=1;g_fonts[i].is_proportional=1;g_fonts[i].height=8;
  for(j=0;j<FONT_GLYPH_COUNT;j++){g_fonts[i].glyph_present[j]=1;g_fonts[i].glyph_handles[j]=&glyph;g_fonts[i].widths[j]=(uint16_t)(4+j%4);}
 }
 g_SystemFonts[2]=(int32_t)in->font;
 g_menuResolutionMode=0;g_menuPageBackgroundBuffer=scratch;g_menuFrameBuffer=main_pixels;
 g_pGameColorLookup=lookup;g_menuShadeTablePtr=menu_lookup;
 memset(scratch,0x5a,sizeof(scratch));memset(main_pixels,0x3b,sizeof(main_pixels));
 for(i=0;i<65536;i++){lookup[i]=(unsigned char)((i>>8)+(i&255));menu_lookup[i]=(unsigned char)(i^0x5a);}
 for(i=0;i<sizeof(tiles);i++)tiles[i]=(unsigned char)(1+i%251);
 g_menuBackgroundBuffer=tiles;for(i=0;i<256;i++)g_menuCharRemapTable[i]=(uint8_t)i;
 for(i=0;i<8;i++)guard[i]=0x1badcafeu^(i*0x1234567u);
 invoke_entry=caller+boundary.entry;
}
static void observe(RecordsResult *out,const FrameInput *in)
{
 uint32_t i=0,j,changed=0;MenuBackgroundNode *node;
 __asm {fnsave after_fp}
 if(!actual_abi)fail(1);
 if(memcmp(before_fp,after_fp,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800)||memcmp(before_fp+8,after_fp+8,2))fail(2);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 if(memcmp(settings_case,(const void *)&g_menuPersistentSettings,sizeof(settings_case)))fail(4);
 memset(out,0,sizeof(*out));
 for(node=g_menuBackgroundStorage.head;node;node=node->next){
  if(i>=15)fail(5);
  out->node_fields[i][0]=node->x;out->node_fields[i][1]=node->x_end;out->node_fields[i][2]=node->y;out->node_fields[i][3]=node->field_c;out->node_fields[i][4]=node->flags;
  if(!node->next&&g_menuBackgroundNodeTail!=&node->next)fail(6);i++;
 }
 if(i!=15)fail(7);
 for(i=0;i<5;i++)for(j=0;j<3;j++){
  uint32_t n=i*3+j;uint32_t y=77+19*i,x=j==0?39:j==1?81:153,width=j==0?15:j==1?45:102;
  if(out->node_fields[n][0]!=x||out->node_fields[n][1]!=x+width||out->node_fields[n][2]!=y/19||out->node_fields[n][3]!=y%19-12||out->node_fields[n][4]!=1)fail(8);
 }
 for(i=0;i<sizeof(scratch);i++){if(main_pixels[i]!=0x3b)fail(9);if(scratch[i]!=0x5a)changed++;}
 if(!changed||g_fonts[in->font].alignment||g_spriteRenderLookup!=menu_lookup)fail(10);
 memcpy(out->settings,(const void *)&g_menuPersistentSettings,sizeof(out->settings));memcpy(out->fonts,g_fonts,sizeof(out->fonts));
 memcpy(out->scratch,scratch,sizeof(scratch));memcpy(out->main_pixels,main_pixels,sizeof(main_pixels));memcpy(out->formatted,(const void *)g_menuFormattedTime,32);
 out->state[0]=(uint32_t)g_spriteRenderLookup;out->state[1]=(uint32_t)g_menuDrawSurface;out->state[2]=g_menuDrawPitch;out->state[3]=g_menuSpanRemapMode;out->state[4]=g_menuGlyphRemapUpper;out->state[5]=g_menuGlyphRemapLower;
 out->cw=*(uint16_t *)after_fp;out->sw=*(uint16_t *)(after_fp+4);out->tag=*(uint16_t *)(after_fp+8);if(incoming_depth)memcpy(out->live_fp,after_fp+28,20);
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
 RecordsResult *expected,current;uint32_t i,p,r,d,ordinal,reference_cases=0,value,span;unsigned char ret=0xc3;
 caller=(unsigned char *)Menu_DrawPageFrame;
 for(span=0;span<2;span++){
  char key[80];sprintf(key,"RACING_RECORDS_SPAN_ENTRY_%lu",(unsigned long)span);boundaries[span].entry=environment_word(key);
  sprintf(key,"RACING_RECORDS_CALL_OPERAND_%lu",(unsigned long)span);boundaries[span].operand=environment_word(key);
  sprintf(key,"RACING_RECORDS_CONTINUATION_%lu",(unsigned long)span);boundaries[span].continuation=environment_word(key);
  boundaries[span].caller_bytes=environment_word("RACING_RECORDS_CALLER_BYTES");boundary=boundaries[span];
  if(boundary.entry+1!=boundary.operand||boundary.continuation!=boundary.operand+4||boundary.continuation>=boundary.caller_bytes||caller[boundary.entry]!=0xe8)fail(18);
  if((uint32_t)(caller+boundary.operand+4)+*(uint32_t *)(caller+boundary.operand)!=(uint32_t)Menu_DrawTrackRecords)fail(19);
 }
 memcpy(&startup_initial,&g_menuStartupTables,sizeof(startup_initial));
 texture=VirtualAlloc(0,65536,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!texture)fail(20);memset(texture,42,65536);
 memset((void *)&g_nativeSpriteDefault,0,sizeof(g_nativeSpriteDefault));g_nativeSpriteDefault.words[1]=4;g_nativeSpriteDefault.words[2]=3;g_nativeSpriteDefault.words[4]=(uint32_t)texture;
 if(Gfx_InstallSpriteDispatch()!=1)fail(21);
 expected=malloc(FRAME_TOTAL_CASES*sizeof(RecordsResult));if(!expected)fail(13);
 reference_function=reference();
 for(span=0;span<2;span++){
  boundary=boundaries[span];memcpy(saved_calls[span],caller+boundary.operand,4);saved_continuations[span]=caller[boundary.continuation];protect_write(caller+boundary.continuation,&ret,1);
 }
 for(phase=1;phase<=3;phase++){
  for(span=0;span<2;span++){
   boundary=boundaries[span];
   if(phase<=2){value=(uint32_t)reference_function-(uint32_t)(caller+boundary.operand+4);protect_write(caller+boundary.operand,&value,4);}else protect_write(caller+boundary.operand,saved_calls[span],4);
  }
  ordinal=0;
  for(i=0;i<FRAME_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++){
   active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;setup(&inputs[i]);fp_start();invoke();observe(&current,&inputs[i]);
   if(phase==1){expected[ordinal]=current;reference_cases++;}else if(memcmp(&expected[ordinal],&current,sizeof(current)))fail(12);
   ordinal++;
  }
  if(ordinal!=FRAME_TOTAL_CASES)fail(14);
 }
 if(reference_cases!=FRAME_TOTAL_CASES)fail(15);
 for(span=0;span<2;span++){boundary=boundaries[span];protect_write(caller+boundary.continuation,&saved_continuations[span],1);if(memcmp(saved_calls[span],caller+boundary.operand,4))fail(16);}
 Menu_ClearBackgroundNodes();VirtualFree(reference_function,0,MEM_RELEASE);VirtualFree(texture,0,MEM_RELEASE);free(expected);
 printf("records-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);return 0;
}
