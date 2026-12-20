/* Private original/C control through the actual menu frame CALL. */
#include "menu.h"
#include "platform.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
typedef struct Boundary {uint32_t entry,operand,continuation,caller_bytes;} Boundary;
#include "reference.h"
typedef struct FrameResult {
 int32_t sequence,offset;unsigned char context[sizeof(MenuRasterContext)];
 uint32_t commands[4],packets[32],points[32],raster_state[21];
 uint16_t cw,sw,tag;unsigned char live_fp[20];
} FrameResult;
static int32_t sequences[17][3],initial_sequences[17][3];
static MenuScriptFrame frames[16],initial_frames[16];
static int16_t coordinates[16][2],initial_coordinates[16][2];
static unsigned char scripts[16],initial_scripts[16],framebuffer[64000],initial_framebuffer[64000],lookup[256];
static uint32_t commands[4],packets[32],points[32];
static MenuStartupTables startup_initial,startup_case;
static Boundary boundary;
static uint32_t actual_esp,actual_abi,incoming_depth,active_case,phase,guard[8];
static uint16_t cw;
static unsigned char before_fp[108],after_fp[108],saved_call[4],saved_continuation;
static void *invoke_entry,*reference_function;static unsigned char *caller;
static void fail(uint32_t field)
{
 printf("frame-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);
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
 uint32_t i;
 memcpy(&g_menuStartupTables,&startup_initial,sizeof(startup_initial));
 g_menuStartupTables.resolution_slots[in->mode].width=(int32_t)in->width;g_menuStartupTables.resolution_slots[in->mode].height=(int32_t)in->height;
 memcpy(&startup_case,&g_menuStartupTables,sizeof(startup_case));
 for(i=0;i<17;i++){sequences[i][0]=(int32_t)in->start;sequences[i][1]=(int32_t)in->length;sequences[i][2]=0x12345678;}
 for(i=0;i<16;i++){
  scripts[i]=0xff;coordinates[i][0]=(int16_t)(i*13-77);coordinates[i][1]=(int16_t)(i*19-35);
  frames[i].commands=&scripts[i];frames[i].coordinates=coordinates[i];frames[i].coordinate_pairs=1;
 }
 memcpy(initial_sequences,sequences,sizeof(sequences));memcpy(initial_frames,frames,sizeof(frames));memcpy(initial_coordinates,coordinates,sizeof(coordinates));memcpy(initial_scripts,scripts,sizeof(scripts));
 memset(commands,0xa5,sizeof(commands));memset(packets,0x66,sizeof(packets));memset(points,0x77,sizeof(points));
 memset(framebuffer,0x5a,sizeof(framebuffer));memset(lookup,0x88,sizeof(lookup));
 for(i=0;i<8;i++)guard[i]=0x1badcafeu^(i*0x1234567u);
 g_menuLoadedFileBuffer=(uint8_t *)&sequences[8];g_menuScriptSeqIndex=(int32_t)in->seq;g_menuScriptFrameOffset=(int32_t)in->offset;g_menuScriptTableByteSize=(int32_t)in->bytes;
 g_menuModelChunkTable=frames;g_menuModelBufferPrimary=commands;g_menuModelBufferAuxiliary=packets;g_menuModelBufferSecondary=points;
 g_menuAudioEnabled=0;g_menuResolutionMode=(int32_t)in->mode;g_menuBackdropPixelBuffer=framebuffer;g_menuShadeTablePtr=lookup;
 memset((void *)&g_menuRasterContext,0xcc,sizeof(g_menuRasterContext));
 g_lisaRasterActiveContext=0;g_lisaRasterInitialList=0;g_lisaRasterActiveCommand=0;g_lisaRasterCommandFrame=0;g_lisaRasterCommandLookup=0;
 memset((void *)&g_lisaRasterCommandClip,0xa5,sizeof(g_lisaRasterCommandClip));memset((void *)&g_lisaRasterPointClip,0xa5,sizeof(g_lisaRasterPointClip));
 g_lisaRasterClipLeftBound=g_lisaRasterClipTopRow=g_lisaRasterClipRightEnd=g_lisaRasterClipBottomRow=0x12345678;
 g_lisaRasterClipLeftFixed=g_lisaRasterClipTopBound=g_lisaRasterClipRightBound=g_lisaRasterClipBottomBound=0x12345678;
 invoke_entry=caller+boundary.entry;
}
static void observe(FrameResult *out,const FrameInput *in)
{
 uint32_t i;
 __asm {fnsave after_fp}
 if(!actual_abi)fail(1);
 if(memcmp(before_fp,after_fp,2)||memcmp(before_fp+4,after_fp+4,2)||memcmp(before_fp+8,after_fp+8,2))fail(2);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 if(memcmp(sequences,initial_sequences,sizeof(sequences))||memcmp(frames,initial_frames,sizeof(frames))||memcmp(coordinates,initial_coordinates,sizeof(coordinates))||memcmp(scripts,initial_scripts,sizeof(scripts))||memcmp(&g_menuStartupTables,&startup_case,sizeof(startup_case))||memcmp(framebuffer,initial_framebuffer,sizeof(framebuffer)))fail(4);
 if(g_menuLoadedFileBuffer!=(uint8_t *)&sequences[8]||g_menuScriptTableByteSize!=(int32_t)in->bytes||g_menuModelChunkTable!=frames||g_menuModelBufferPrimary!=commands||g_menuModelBufferAuxiliary!=packets||g_menuModelBufferSecondary!=points||g_menuAudioEnabled||g_menuResolutionMode!=(int32_t)in->mode||g_menuBackdropPixelBuffer!=framebuffer||g_menuShadeTablePtr!=lookup)fail(5);
 for(i=0;i<sizeof(lookup);i++)if(lookup[i]!=0x88)fail(6);
 memset(out,0,sizeof(*out));out->sequence=g_menuScriptSeqIndex;out->offset=g_menuScriptFrameOffset;
 memcpy(out->context,(const void *)&g_menuRasterContext,sizeof(g_menuRasterContext));memcpy(out->commands,commands,sizeof(commands));memcpy(out->packets,packets,sizeof(packets));memcpy(out->points,points,sizeof(points));out->raster_state[0]=(uint32_t)(uintptr_t)g_lisaRasterActiveContext;out->raster_state[1]=(uint32_t)(uintptr_t)g_lisaRasterInitialList;out->raster_state[2]=(uint32_t)(uintptr_t)g_lisaRasterActiveCommand;
 out->raster_state[3]=(uint32_t)(uintptr_t)g_lisaRasterCommandFrame;out->raster_state[4]=(uint32_t)(uintptr_t)g_lisaRasterCommandLookup;
 memcpy(out->raster_state+5,(const void *)&g_lisaRasterCommandClip,16);
 out->raster_state[9]=g_lisaRasterClipLeftBound;out->raster_state[10]=g_lisaRasterClipTopRow;out->raster_state[11]=g_lisaRasterClipRightEnd;out->raster_state[12]=g_lisaRasterClipBottomRow;
 memcpy(out->raster_state+13,(const void *)&g_lisaRasterPointClip,16);
 out->raster_state[17]=g_lisaRasterClipLeftFixed;out->raster_state[18]=g_lisaRasterClipTopBound;out->raster_state[19]=g_lisaRasterClipRightBound;out->raster_state[20]=g_lisaRasterClipBottomBound;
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
 FrameResult *expected,current;uint32_t i,p,r,d,ordinal,reference_cases=0,value;unsigned char ret=0xc3;
 caller=(unsigned char *)Menu_DrawPageFrame;
 boundary.entry=environment_word("RACING_FRAME_SPAN_ENTRY");boundary.operand=environment_word("RACING_FRAME_CALL_OPERAND");boundary.continuation=environment_word("RACING_FRAME_CONTINUATION");boundary.caller_bytes=environment_word("RACING_FRAME_CALLER_BYTES");
 if(boundary.entry+1!=boundary.operand||boundary.continuation!=boundary.operand+4||boundary.continuation>=boundary.caller_bytes||caller[boundary.entry]!=0xe8)fail(18);
 if((uint32_t)(caller+boundary.operand+4)+*(uint32_t *)(caller+boundary.operand)!=(uint32_t)Menu_RenderScriptPlayerFrame)fail(19);
 memcpy(&startup_initial,&g_menuStartupTables,sizeof(startup_initial));memset(initial_framebuffer,0x5a,sizeof(initial_framebuffer));
 expected=malloc(FRAME_TOTAL_CASES*sizeof(FrameResult));if(!expected)fail(13);
 reference_function=reference();memcpy(saved_call,caller+boundary.operand,4);saved_continuation=caller[boundary.continuation];protect_write(caller+boundary.continuation,&ret,1);
 for(phase=1;phase<=2;phase++){
  if(phase==1){value=(uint32_t)reference_function-(uint32_t)(caller+boundary.operand+4);protect_write(caller+boundary.operand,&value,4);}else protect_write(caller+boundary.operand,saved_call,4);
  ordinal=0;
  for(i=0;i<FRAME_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++){
   active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;setup(&inputs[i]);fp_start();invoke();observe(&current,&inputs[i]);
   if(phase==1){expected[ordinal]=current;reference_cases++;}else if(memcmp(&expected[ordinal],&current,sizeof(current)))fail(12);
   ordinal++;
  }
  if(ordinal!=FRAME_TOTAL_CASES)fail(14);
 }
 if(reference_cases!=FRAME_TOTAL_CASES)fail(15);
 protect_write(caller+boundary.continuation,&saved_continuation,1);if(memcmp(saved_call,caller+boundary.operand,4))fail(16);
 VirtualFree(reference_function,0,MEM_RELEASE);free(expected);
 printf("frame-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);return 0;
}
