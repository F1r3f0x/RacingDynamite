/* Private original/C comparison through both actual dispatcher CALL sites. */
#include "race.h"
#include "menu.h"
#include "platform.h"
#include "renderer.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern char g_logStringFormat[],g_hudPositionFormat[3];
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
typedef struct Boundary {uint32_t entry,operand,continuation,caller_bytes;} Boundary;
#include "reference.h"
typedef struct PauseResult {
 unsigned char scratch[32000],frame[64000],fonts[sizeof(g_fonts)];
 uint32_t draw_count,credit_count,draws[256][3],configure_count,configures[2][5],lookup;
 uint16_t cw,sw,tag;unsigned char live_fp[20];
} PauseResult;
static unsigned char pixels[0x25800+320*480],tiles[0x9358],lookup[65536],shade[65536];
static GfxSpriteHandle glyph,credit;
static PauseResult expected,observed;
static uint32_t draw_count,credit_count,draws[256][3],configure_count,configures[2][5];
static uint32_t active_case,phase,actual_esp,actual_abi,incoming_depth,guards[8];
static uint16_t cw;
static unsigned char before_fp[108],after_fp[108],saved_calls[2][4],saved_cuts[2];
static Boundary boundaries[2],boundary;
static void *invoke_entry,*reference_function;static unsigned char *caller;
static void fail(uint32_t field){printf("pause-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);}
static int configure(unsigned char *buffer,int stride,int width,int height,unsigned option)
{
 uint32_t i=configure_count++;if(i>=2)fail(20);configures[i][0]=(buffer==pixels+0x25800)?1:(buffer==g_gameSurfaceBuffer563DB0)?2:0;configures[i][1]=stride;configures[i][2]=width;configures[i][3]=height;configures[i][4]=option;return 1;
}
static int draw(GfxSpriteHandle *handle,Point2D *position,const GfxSpriteTransform *transform)
{
 uint32_t i=draw_count++;if(i>=256||!position)fail(21);draws[i][0]=handle==&credit?1:handle==&glyph?2:0;draws[i][1]=position->x;draws[i][2]=position->y;if(handle==&credit)credit_count++;return 1;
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
  cmp eax,dword ptr guards[ecx*4]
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
static void fp_start(void){__asm {fninit} __asm {fldcw cw} if(incoming_depth){__asm {fld1} __asm {fldz}} __asm {fnsave before_fp} __asm {frstor before_fp}}
static void setup(uint32_t lang,uint32_t selection,int32_t cd,uint32_t span)
{
 uint32_t i,j;Menu_ClearBackgroundNodes();boundary=boundaries[span];memset(pixels,0x5a,sizeof(pixels));memset(g_gameSurfaceBuffer563DB0,0x3b,64000);memset((void *)&g_gameSavedSettings,0,sizeof(g_gameSavedSettings));memset(g_fonts,0,sizeof(g_fonts));
 for(i=0;i<30;i++){
  g_fonts[i].in_use=1;g_fonts[i].is_proportional=1;g_fonts[i].height=8;
  for(j=0;j<FONT_GLYPH_COUNT;j++){g_fonts[i].glyph_present[j]=1;g_fonts[i].glyph_handles[j]=&glyph;g_fonts[i].widths[j]=(uint16_t)(4+j%4);}
 }
 for(i=0;i<8;i++)g_SystemFonts[i]=(int32_t)i;
 for(i=0;i<65536;i++){lookup[i]=(uint8_t)(i&255);shade[i]=(uint8_t)(i>>8);}
 for(i=0;i<sizeof(tiles);i++)tiles[i]=(uint8_t)(1+i%251);
 for(i=0;i<256;i++)g_menuCharRemapTable[i]=(uint8_t)i;
 g_spriteConfigure=configure;g_spriteDraw=draw;g_pGameSurfaceBuffer563D40=pixels;g_pGameColorLookup=lookup;g_pShadeTable5DFE64=shade;g_menuBackgroundBuffer=tiles;
 g_gameWidth553000=320;g_gameHeight563C10=200;g_gameMode527F6C=0;g_gameLanguageId=lang;g_pauseMenuSelection=selection;g_AudioCdTrackMode=cd;g_CurrentCdTrackNumber=7;g_MultiplayerMode=2;g_TimeTrialActive=0;g_IsAttractDemoMode=0;g_ChampionshipCredits=2;g_PlayerCarChoice=0;g_pCreditIconSprite=&credit;
 configure_count=draw_count=credit_count=0;memset(draws,0,sizeof(draws));memset(configures,0,sizeof(configures));for(i=0;i<8;i++)guards[i]=0x1badcafeu^(i*0x1234567u);invoke_entry=caller+boundary.entry;
}
static void snapshot(PauseResult *out)
{
 uint32_t i;__asm {fnsave after_fp}
 if(!actual_abi)fail(1);if(memcmp(before_fp,after_fp,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800)||memcmp(before_fp+8,after_fp+8,2))fail(2);if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 if(configure_count!=2||credit_count!=2||g_spriteRenderLookup!=shade)fail(4);
 memset(out,0,sizeof(*out));memcpy(out->scratch,pixels+0x25800,32000);memcpy(out->frame,g_gameSurfaceBuffer563DB0,64000);memcpy(out->fonts,g_fonts,sizeof(g_fonts));
 out->draw_count=draw_count;out->credit_count=credit_count;for(i=0;i<draw_count;i++)memcpy(out->draws[i],draws[i],sizeof(draws[i]));out->configure_count=configure_count;memcpy(out->configures,configures,sizeof(configures));out->lookup=(uint32_t)g_spriteRenderLookup;
 out->cw=*(uint16_t *)after_fp;out->sw=*(uint16_t *)(after_fp+4);out->tag=*(uint16_t *)(after_fp+8);if(incoming_depth)memcpy(out->live_fp,after_fp+28,20);
}
static uint32_t envword(const char *name){char b[64];DWORD n=GetEnvironmentVariableA(name,b,sizeof(b));if(!n||n>=sizeof(b))fail(5);return (uint32_t)strtoul(b,NULL,10);}
static void patch(unsigned char *at,const void *value,uint32_t size){DWORD old,ignored;if(!VirtualProtect(at,size,PAGE_EXECUTE_READWRITE,&old))fail(6);memcpy(at,value,size);if(!VirtualProtect(at,size,old,&ignored)||!FlushInstructionCache(GetCurrentProcess(),at,size))fail(7);}
static void redirect(uint32_t span,int original)
{
 uint32_t rel=original?(uint32_t)((unsigned char *)reference_function-(caller+boundaries[span].operand+4)):*(uint32_t *)saved_calls[span];patch(caller+boundaries[span].operand,&rel,4);
}
int main(void)
{
 uint32_t i,j,span,lang,selection,cd,pc,rc,depth,number=0,literal=envword("RACING_PAUSE_LITERAL");char name[64];unsigned char stop=0xc3;DWORD old;unsigned char *ref;
 caller=(unsigned char *)Game_StateDispatcher;
 for(i=0;i<2;i++){
  sprintf(name,"RACING_PAUSE_SPAN_ENTRY_%lu",(unsigned long)i);boundaries[i].entry=envword(name);sprintf(name,"RACING_PAUSE_CALL_OPERAND_%lu",(unsigned long)i);boundaries[i].operand=envword(name);sprintf(name,"RACING_PAUSE_CONTINUATION_%lu",(unsigned long)i);boundaries[i].continuation=envword(name);boundaries[i].caller_bytes=envword("RACING_PAUSE_CALLER_BYTES");
  if(boundaries[i].entry+1!=boundaries[i].operand||boundaries[i].continuation!=boundaries[i].operand+4||boundaries[i].continuation>=boundaries[i].caller_bytes||caller[boundaries[i].entry]!=0xe8)fail(8);
  memcpy(saved_calls[i],caller+boundaries[i].operand,4);if(caller+boundaries[i].operand+4+*(int32_t *)saved_calls[i]!=(unsigned char *)Race_DrawPauseMenu)fail(9);saved_cuts[i]=caller[boundaries[i].continuation];patch(caller+boundaries[i].continuation,&stop,1);
 }
 ref=VirtualAlloc(NULL,sizeof(reference_bytes),MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);if(!ref)fail(10);memcpy(ref,reference_bytes,sizeof(reference_bytes));reference_function=ref;
 for(i=0;i<sizeof(reference_operands)/sizeof(reference_operands[0]);i++){
  const ReferenceOperand *r=&reference_operands[i];uint32_t add,value;memcpy(&add,reference_bytes+r->offset,4);
  if(r->kind==6)value=(uint32_t)(r->address?r->address:(void *)literal)+r->addend;
  else if(r->kind==20)value=(uint32_t)r->address-(uint32_t)(ref+r->offset+4);
  else fail(11);memcpy(ref+r->offset,&value,4);
 }
 for(pc=0;pc<3;pc++)for(rc=0;rc<4;rc++)for(depth=0;depth<2;depth++)for(span=0;span<2;span++)for(lang=0;lang<6;lang++)for(selection=0;selection<4;selection++)for(cd=0;cd<3;cd++){
  cw=(uint16_t)(0x7f|(pc==0?0:pc==1?0x200:0x300)|(rc<<10));incoming_depth=depth?2:0;active_case=number++;redirect(span,1);phase=1;setup(lang,selection,cd==0?0:cd==1?-1:2,span);fp_start();invoke();snapshot(&expected);phase=2;setup(lang,selection,cd==0?0:cd==1?-1:2,span);fp_start();invoke();snapshot(&observed);if(memcmp(&expected,&observed,sizeof(expected)))fail(12);
 }
 number=0;
 for(pc=0;pc<3;pc++)for(rc=0;rc<4;rc++)for(depth=0;depth<2;depth++)for(span=0;span<2;span++)for(lang=0;lang<6;lang++)for(selection=0;selection<4;selection++)for(cd=0;cd<3;cd++){
  cw=(uint16_t)(0x7f|(pc==0?0:pc==1?0x200:0x300)|(rc<<10));incoming_depth=depth?2:0;active_case=number++;redirect(span,1);phase=1;setup(lang,selection,cd==0?0:cd==1?-1:2,span);fp_start();invoke();snapshot(&expected);redirect(span,0);phase=3;setup(lang,selection,cd==0?0:cd==1?-1:2,span);fp_start();invoke();snapshot(&observed);if(memcmp(&expected,&observed,sizeof(expected)))fail(12);
 }
 for(i=0;i<2;i++){redirect(i,0);patch(caller+boundaries[i].continuation,&saved_cuts[i],1);}VirtualFree(ref,0,MEM_RELEASE);printf("pause-controls %lu original %lu\n",(unsigned long)number,(unsigned long)number);return 0;
}
