/* Private original/C control through a real menu frame CALL and cleanup. */
#include "menu.h"
#include "platform.h"
#include "crt_float_to_integer.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern const double g_menuCarCameraCoefficients[3];
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
typedef struct Boundary {uint32_t entry,operand,continuation,caller_bytes;} Boundary;
#include "reference.h"
typedef struct CarResult {
 uint32_t result;
 unsigned char models[352],objects[11*sizeof(LisaSpatialObject)],camera[sizeof(LisaCamera)],context[sizeof(MenuRasterContext)];
 void *visible[8];uint32_t commands[4];int32_t clips[4];uint16_t cw,sw,tag;unsigned char live_fp[20];
} CarResult;
static uint32_t placements[11][5],initial_placements[11][5];
static LisaObjectDescriptor models[11];static LisaSpatialObject objects[11];static LisaCamera camera;
static void *visible[8];static uint32_t commands[4];
static unsigned char frame[64000],initial_frame[64000];
static MenuStartupTables startup_initial,startup_case;
static Boundary boundary;
static uint32_t actual_esp,actual_abi,actual_result,incoming_depth,active_case,phase,invoke_words[6],guard[8];
static uint16_t cw;
static unsigned char before_fp[108],after_fp[108],saved_call[4],saved_continuation;
static void *invoke_entry,*reference_function;static unsigned char *caller;
static void fail(uint32_t field)
{
 printf("car-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);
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
  push dword ptr invoke_words+20
  push dword ptr invoke_words+16
  push dword ptr invoke_words+12
  push dword ptr invoke_words+8
  push dword ptr invoke_words+4
  push dword ptr invoke_words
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
  xor ecx,ecx
 verify_arguments:
  mov eax,[esp+ecx*4-28]
  cmp eax,dword ptr invoke_words[ecx*4]
  jne failed
  inc ecx
  cmp ecx,6
  jb verify_arguments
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
static void setup(const CarInput *in)
{
 static const uint32_t pose[]={0,0x405ed000,0,0x40c38780,0,0x40c15c00};
 uint32_t i;
 memcpy(&g_menuStartupTables,&startup_initial,sizeof(startup_initial));
 g_menuStartupTables.resolution_slots[in->mode].width=(int32_t)in->width;g_menuStartupTables.resolution_slots[in->mode].height=(int32_t)in->height;
 memcpy(&startup_case,&g_menuStartupTables,sizeof(startup_case));
 memset(models,0,sizeof(models));memset(objects,0,sizeof(objects));memset(&camera,0,sizeof(camera));memcpy(camera.position,pose,24);
 for(i=0;i<11;i++){
  placements[i][0]=0x11223344;placements[i][1]=0x55667788;placements[i][2]=in->ids[i];placements[i][3]=0x8899aabb;placements[i][4]=0xccddeeff;
  models[i].object=&objects[i];models[i].position_x=10+i;models[i].position_y=5;models[i].position_z=20+i;
  models[i].parameter_x=33;models[i].parameter_y=(int32_t)in->angle;models[i].parameter_z=44;models[i].runtime_state=0;
  objects[i].self=&objects[i];objects[i].position_x=0;objects[i].position_y=0;objects[i].position_z=0;
 }
 memcpy(initial_placements,placements,sizeof(placements));
 for(i=0;i<8;i++){visible[i]=(void *)(0x11110000u+i);guard[i]=0x1badcafeu^(i*0x1234567u);}
 commands[0]=0;commands[1]=0x22222222;commands[2]=0x33333333;commands[3]=0x44444444;
 memset(frame,0x5a,sizeof(frame));
 g_menuCarPlacementsBuffer=(uint8_t *)placements;g_menuModelObjects=models;g_menuCameraObject=&camera;g_lisaCamera=&camera;
 g_lisaVisibleObjects=visible;g_lisaDrawCommands=commands;g_menuResolutionMode=(int32_t)in->mode;g_menuFrameBuffer=frame;g_menuShadeTablePtr=frame;
 g_lisaWorldWidth=511;g_lisaWorldHeight=255;g_lisaMemoryTouchIteration=0;g_lisaMemoryTouchWordCount=0;
 memset((void *)&g_menuRasterContext,0xcc,sizeof(g_menuRasterContext));
 g_lisaRasterClipLeftFixed=0x11111111;g_lisaRasterClipTopBound=0x22222222;g_lisaRasterClipRightBound=0x33333333;g_lisaRasterClipBottomBound=0x44444444;
 invoke_words[0]=in->car;invoke_words[1]=in->delta;invoke_words[2]=in->distance_lo;invoke_words[3]=in->distance_hi;invoke_words[4]=in->cx;invoke_words[5]=in->cy;
 invoke_entry=caller+boundary.entry;
}
static void observe(CarResult *out,const CarInput *in)
{
 __asm {fnsave after_fp}
 if(!actual_abi)fail(1);
 if(memcmp(before_fp,after_fp,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800)||memcmp(before_fp+8,after_fp+8,2))fail(2);
 if(incoming_depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 if(memcmp(placements,initial_placements,sizeof(placements))||memcmp(&g_menuStartupTables,&startup_case,sizeof(startup_case))||memcmp(frame,initial_frame,sizeof(frame)))fail(4);
 if(g_menuCarPlacementsBuffer!=(uint8_t *)placements||g_menuModelObjects!=models||g_menuCameraObject!=&camera||g_lisaCamera!=&camera||g_lisaVisibleObjects!=visible||g_lisaDrawCommands!=commands||g_menuResolutionMode!=(int32_t)in->mode||g_menuFrameBuffer!=frame||g_menuShadeTablePtr!=frame)fail(5);
 if(g_lisaWorldWidth!=511||g_lisaWorldHeight!=255||g_lisaMemoryTouchIteration||g_lisaMemoryTouchWordCount||memcmp(g_menuCarCameraCoefficients,original_coefficients,24))fail(6);
 memset(out,0,sizeof(*out));out->result=actual_result;
 memcpy(out->models,models,sizeof(models));memcpy(out->objects,objects,sizeof(objects));memcpy(out->camera,&camera,sizeof(camera));memcpy(out->context,(const void *)&g_menuRasterContext,sizeof(g_menuRasterContext));
 memcpy(out->visible,visible,sizeof(visible));memcpy(out->commands,commands,sizeof(commands));
 out->clips[0]=g_lisaRasterClipLeftFixed;out->clips[1]=g_lisaRasterClipTopBound;out->clips[2]=g_lisaRasterClipRightBound;out->clips[3]=g_lisaRasterClipBottomBound;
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
 if(!VirtualProtect(out,sizeof(original_function),PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),out,sizeof(original_function)))fail(11);
 return out;
}
int main(void)
{
 static const uint16_t pcs[]={0,0x200,0x300};
 CarResult *expected,current;uint32_t i,p,r,d,ordinal,reference_cases=0,value;unsigned char ret=0xc3;
 caller=(unsigned char *)Menu_DrawPageFrame;
 boundary.entry=environment_word("RACING_CAR_SPAN_ENTRY");boundary.operand=environment_word("RACING_CAR_CALL_OPERAND");boundary.continuation=environment_word("RACING_CAR_CONTINUATION");boundary.caller_bytes=environment_word("RACING_CAR_CALLER_BYTES");
 if(boundary.entry+1!=boundary.operand||boundary.continuation!=boundary.operand+7||boundary.continuation>=boundary.caller_bytes||caller[boundary.entry]!=0xe8||(caller[boundary.operand+4]!=0x83||caller[boundary.operand+5]!=0xc4||caller[boundary.operand+6]!=0x18))fail(18);
 if((uint32_t)(caller+boundary.operand+4)+*(uint32_t *)(caller+boundary.operand)!=(uint32_t)Menu_DrawCarModel)fail(19);
 memcpy(&startup_initial,&g_menuStartupTables,sizeof(startup_initial));memset(initial_frame,0x5a,sizeof(initial_frame));
 expected=malloc(CAR_TOTAL_CASES*sizeof(CarResult));if(!expected)fail(13);
 reference_function=reference();memcpy(saved_call,caller+boundary.operand,4);saved_continuation=caller[boundary.continuation];protect_write(caller+boundary.continuation,&ret,1);
 for(phase=1;phase<=2;phase++){
  if(phase==1){value=(uint32_t)reference_function-(uint32_t)(caller+boundary.operand+4);protect_write(caller+boundary.operand,&value,4);}else protect_write(caller+boundary.operand,saved_call,4);
  ordinal=0;
  for(i=0;i<CAR_BASE_CASES;i++)for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++){
   active_case=ordinal;cw=0x7f|pcs[p]|(r<<10);incoming_depth=d;setup(&inputs[i]);fp_start();invoke();observe(&current,&inputs[i]);
   if(phase==1){expected[ordinal]=current;reference_cases++;}else if(memcmp(&expected[ordinal],&current,sizeof(current)))fail(12);
   ordinal++;
  }
  if(ordinal!=CAR_TOTAL_CASES)fail(14);
 }
 if(reference_cases!=CAR_TOTAL_CASES)fail(15);
 protect_write(caller+boundary.continuation,&saved_continuation,1);if(memcmp(saved_call,caller+boundary.operand,4))fail(16);
 VirtualFree(reference_function,0,MEM_RELEASE);free(expected);
 printf("car-controls %lu original %lu\n",(unsigned long)ordinal,(unsigned long)reference_cases);return 0;
}
