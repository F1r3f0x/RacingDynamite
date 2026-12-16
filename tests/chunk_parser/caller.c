/* Native whole format dispatcher; original target reference and real children. */
#include "chunk_input.h"
#include "geputget.h"
#include "graphics_mesh_reader.h"
#include "platform.h"
#include "crt_float_to_integer.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void Gfx_CopyPrimitiveDescriptor(GfxPrimitiveDescriptorView *,int32_t);
void Gfx_FreePrimitiveOwnedFields(GfxPrimitiveDescriptorView *);
void Gfx_AppendResourceId(uint32_t **,int32_t *,uint32_t);
int32_t Gfx_PrimitiveResourceOpNative(const GfxPrimitiveDescriptorView *,int32_t);
int32_t Gfx_SecondaryResourceOpNative(const GfxSecondaryDescriptor *,int32_t);
GfxImageResourceListsView __cdecl Gfx_LoadMeshByFormat(int32_t,uint8_t *,const double *,const GfxSecondaryDescriptorTriple *,const char *);
void Gfx_CopySecondaryResourceDescriptor(GfxSecondaryDescriptor *,int32_t);
void Gfx_CopyNamedPrimitiveDescriptor(GfxNamedPrimitiveDescriptor *,int32_t);
int32_t Gfx_NamedPrimitiveOpNative(const GfxNamedPrimitiveDescriptor *,int32_t);
int32_t Gfx_LoadTgaImageResource(const char *,const char *,void *,void *);
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
#include "reference.h"
typedef struct Observation {uint32_t words[512];} Observation;
static Observation expected,current;
static ChunkTextureNode textures[3];static uint32_t lines[16],slots[8],guard[8];
static unsigned char input[384],before_fp[108],after_fp[108],saved_call[4];
static double position[3];static GfxSecondaryDescriptorTriple delta;
static uint32_t input_size,profile,option,active_case,phase,depth,actual_esp,actual_abi;
static uint16_t cw;static unsigned char *caller,*patch_caller;static uint32_t operand;static void *reference_function;
static GfxImageResourceListsView lists;
static const char native_prefix[]="chunk-native/";
static void fail(uint32_t field){printf("chunk-failure %lu %lu %lu\n",(unsigned long)active_case,(unsigned long)phase,(unsigned long)field);fflush(stdout);ExitProcess(181);}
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
  xor eax,eax
  test option,2
  jz no_offset
  mov eax,offset delta
 no_offset:
  push offset native_prefix
  push eax
  xor eax,eax
  test option,1
  jz no_position
  mov eax,offset position
 no_position:
  push eax
  push offset input
  push 5
  push offset lists
  push offset completed
  mov ebx,11223344h
  mov esi,55667788h
  mov edi,99aabbcch
  mov ebp,0ddeeff00h
  jmp caller
 completed:
  mov actual_abi,0
  cmp eax,offset lists
  jne failed
  add esp,24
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
  cmp eax,eax
  xor ecx,ecx
 guard_loop:
  mov eax,[esp+ecx*4]
  cmp eax,dword ptr guard[ecx*4]
  jne failed
  inc ecx
  cmp ecx,8
  jb guard_loop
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
static void chunk(uint32_t at,uint16_t tag,uint32_t length){memcpy(input+at,&tag,2);memcpy(input+at+2,&length,4);}
static void validate_chunks(uint32_t at,uint32_t end)
{
 uint16_t tag;uint32_t n;
 while(at<end){
  if(end-at<6)fail(25);memcpy(&tag,input+at,2);memcpy(&n,input+at+2,4);
  if(n<6||n>end-at)fail(26);
  if(tag==0x1000||tag==0x3000||tag==0x3100||tag==0x4000||tag==0x4100||tag==0x4200||tag==0x5000||tag==0x5100)validate_chunks(at+6,at+n);
  at+=n;
 }
 if(at!=end)fail(27);
}
static void setup(void)
{
 uint32_t i,at=6,n=profile==1?1:profile==2?2:0;
 memset(input,0,sizeof(input));memset(&lists,0xa5,sizeof(lists));
 for(i=0;i<3;i++){memset(textures+i,0,sizeof(textures[i]));textures[i].owned_name=i==0?"x":i==1?"y":"z";textures[i].identifier=77+i;textures[i].resource_id=403+i;textures[i].parameters[0]=1; textures[i].next=i<2?textures+i+1:0;}
 if(n){chunk(at,0x3000,6+24*n);at+=6;for(i=0;i<n;i++){chunk(at,0x3100,24);chunk(at+6,0x3110,10);*(uint32_t *)(input+at+12)=0x12345678u+i;chunk(at+16,0x8001,8);input[at+22]=(unsigned char)('x'+i);at+=24;}}
 if(profile==3||profile==4||profile==8||profile==9){n=profile==4?2:1;chunk(at,0x4000,6+6*n);at+=6;for(i=0;i<n;i++){chunk(at,0x4100,6);at+=6;}}
 if(profile==5){chunk(at,0x4000,12);chunk(at+6,0x4200,6);at+=12;}
 if(profile==6){
  chunk(at,0x4000,64);chunk(at+6,0x4200,58);at+=12;
  chunk(at,0x4210,10);*(uint32_t *)(input+at+6)=55;at+=10;
  chunk(at,0x4220,10);*(uint32_t *)(input+at+6)=0x3e800000;at+=10;
  chunk(at,0x4230,14);*(uint32_t *)(input+at+6)=0xbf800000;*(uint32_t *)(input+at+10)=0x40000000;at+=14;
  chunk(at,0x8002,18);*(uint32_t *)(input+at+6)=0x3f000000;*(uint32_t *)(input+at+10)=0;*(uint32_t *)(input+at+14)=0x3f800000;at+=18;
 }
 if(profile>=7&&profile<=9){
  n=profile==9?10:0;chunk(at,0x5000,58+n);chunk(at+6,0x5100,52+n);at+=12;
  chunk(at,0x5110,10);*(uint32_t *)(input+at+6)=8;at+=10;
  chunk(at,0x5120,18);*(uint32_t *)(input+at+6)=0x3fa00000;*(uint32_t *)(input+at+10)=0xc0200000;*(uint32_t *)(input+at+14)=0x40700000;at+=18;
  chunk(at,0x5130,18);*(uint32_t *)(input+at+6)=0x3fe00000;*(uint32_t *)(input+at+10)=0xc0300000;*(uint32_t *)(input+at+14)=0x40600000;at+=18;
  if(profile==9){chunk(at,0x5110,10);*(uint32_t *)(input+at+6)=99;at+=10;}
 }
 if(profile==10){
  chunk(at,0x3000,30);chunk(at+6,0x3100,24);chunk(at+12,0x3110,10);*(uint32_t *)(input+at+18)=0x12345678;chunk(at+22,0x8001,8);input[at+28]='x';at+=30;
  chunk(at,0x4000,180);chunk(at+6,0x4100,174);at+=12;
  chunk(at,0x4110,10);*(uint32_t *)(input+at+6)=8;at+=10;
  chunk(at,0x4120,22);*(uint32_t *)(input+at+6)=1;*(uint32_t *)(input+at+10)=0x3f800000;*(uint32_t *)(input+at+14)=0x40000000;*(uint32_t *)(input+at+18)=0x40400000;at+=22;
  chunk(at,0x4140,58);*(uint32_t *)(input+at+6)=3;for(i=0;i<3;i++){*(uint32_t *)(input+at+10+i*16)=i==0?0x12345678:i==1?0:99;}at+=58;
  chunk(at,0x4150,78);at+=78;
 }
 if(at>sizeof(input))fail(19);chunk(0,0x1000,at);input_size=at;validate_chunks(0,input_size);
 memset(slots,0,sizeof(slots));g_nativeSecondaryControl.records=slots;g_nativeSecondaryControl.capacity=8;g_nativeSecondaryControl.opaque_prefix[0]=2;for(i=0;i<11;i++)g_nativeSecondaryDefaultWords[i]=0;g_nativeSecondaryDefaultWords[10]=0xfeedbeef;
 memset(lines,0,sizeof(lines));g_nativeLineControl.records=lines;g_nativeLineControl.capacity=16;g_nativeLineControl.opaque_prefix[0]=8;
 g_chunkTextureHead=textures;g_chunkTextureAppendLink=&textures[2].next;
 g_chunkInputHead=0;g_chunkInputCursor=0x11223344;g_chunkResourcePrefix="old";g_chunkOmitSecondary=0x87654321;
 memset((void *)&g_chunkResourceLists,0xa5,20);memset((void *)&g_chunkResourceCounts,0xa5,20);memset((void *)&g_chunkPrimitiveScratch,0x5a,60);memset((void *)&g_chunkPointScratch,0x5a,60);
 g_chunkResourceLinks=(ChunkResourceLink *)0x12345678;g_chunkResourceAppendLink=(ChunkResourceLink **)0x23456789;
 for(i=0;i<8;i++)guard[i]=0x1badcafeu^(i*0x1234567u);
}
static void fp_start(void){__asm {fninit} __asm {fldcw cw} if(depth){__asm {fld1} __asm {fldz}} __asm {fnsave before_fp} __asm {frstor before_fp}}
static void observe(Observation *out)
{
 uint32_t i,j,k=0,*a;const uint32_t *d;GfxPrimitiveDescriptorView *p;
 __asm {fnsave after_fp}
 if(!actual_abi)fail(1);
 if(memcmp(before_fp,after_fp,2)||((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800)||memcmp(before_fp+8,after_fp+8,2))fail(2);
 if(depth&&memcmp(before_fp+28,after_fp+28,20))fail(3);
 memset(out,0,sizeof(*out));out->words[k++]=*(uint16_t *)after_fp;out->words[k++]=*(uint16_t *)(after_fp+4)&0x383f;out->words[k++]=*(uint16_t *)(after_fp+8);out->words[k++]=g_chunkOmitSecondary;
 out->words[k++]=g_chunkInputCursor-(uint32_t)input;out->words[k++]=g_chunkInputHead==0;out->words[k++]=g_chunkResourcePrefix==native_prefix;
 out->words[k++]=g_chunkTextureHead==textures;out->words[k++]=g_chunkTextureAppendLink==&textures[2].next;
 for(i=0;i<3;i++){out->words[k++]=textures[i].identifier;out->words[k++]=textures[i].resource_id;out->words[k++]=textures[i].next==(i<2?textures+i+1:0);}
 for(i=0;i<5;i++)out->words[k++]=((const volatile uint32_t *)&g_chunkResourceCounts)[i];
 out->words[k++]=lists.opaque0;
 for(i=1;i<5;i++){a=(uint32_t *)((uint32_t *)&lists)[i];if(!a)fail(4);out->words[k++]=((const volatile uint32_t *)&g_chunkResourceLists)[i]==(uint32_t)a;for(j=0;j<4;j++){out->words[k++]=a[j];if(!a[j])break;}if(j==4)fail(5);}
 for(i=0;i<2;i++){d=(const uint32_t *)(i?(const void *)&g_chunkPointScratch:(const void *)&g_chunkPrimitiveScratch);for(j=0;j<15;j++)out->words[k++]=(j==0||j>=3&&j<=10||j==14)?(d[j]!=0):d[j];out->words[k++]=d[4]==d[14];}
 out->words[k++]=g_chunkResourceLinks!=0;out->words[k++]=g_chunkResourceAppendLink==&g_chunkResourceLinks;out->words[k++]=g_nativeLineControl.opaque_prefix[0];
 for(i=8;i<10;i++){p=(GfxPrimitiveDescriptorView *)lines[i];out->words[k++]=p!=0;if(p){out->words[k++]=p->kind;out->words[k++]=p->scalar_bits;out->words[k++]=p->flags;out->words[k++]=((GfxPrimitiveKind1Parameters *)p->parameters)->count0;out->words[k++]=((GfxPrimitiveKind1Parameters *)p->parameters)->count12;if(p->kind==3){for(j=0;j<9;j++)out->words[k++]=((uint32_t *)p->parameters)[j];}
 if(profile==10&&p->kind==1){GfxPrimitiveKind1Parameters *params=(GfxPrimitiveKind1Parameters *)p->parameters;for(j=0;j<3;j++)out->words[k++]=((uint32_t *)params->storage4)[j];for(j=0;j<12;j++)out->words[k++]=((uint32_t *)params->storage16)[j];for(j=0;j<3;j++){out->words[k++]=((uint32_t *)params->storage28)[j];if(((uint32_t *)params->storage28)[j]!=403)fail(24);}}}}
 out->words[k++]=g_nativeSecondaryControl.opaque_prefix[0];for(i=2;i<4;i++){out->words[k++]=slots[i]!=0;if(slots[i])for(j=0;j<11;j++)out->words[k++]=((uint32_t *)(slots[i]+52))[j];}
 if(k>512)fail(6);
 if(g_chunkInputCursor!=(uint32_t)(input+input_size)||g_chunkInputHead||textures[2].identifier)fail(7);
}
static void cleanup(void)
{
 uint32_t i;for(i=1;i<5;i++)free((void *)((uint32_t *)&lists)[i]);for(i=8;i<16;i++)if(lines[i])Gfx_PrimitiveResourceOpNative(0,i);for(i=2;i<8;i++)if(slots[i])Gfx_SecondaryResourceOpNative(0,i);
}
static uint32_t environment_word(const char *name){char text[64];DWORD n=GetEnvironmentVariableA(name,text,sizeof(text));if(!n||n>=sizeof(text))fail(17);return strtoul(text,0,10);}
static void protect_write(unsigned char *at,const void *data,uint32_t size){DWORD old,ignored;if(!VirtualProtect(at,size,PAGE_EXECUTE_READWRITE,&old))fail(8);memcpy(at,data,size);if(!VirtualProtect(at,size,old,&ignored)||!FlushInstructionCache(GetCurrentProcess(),at,size))fail(9);}
static void *reference(void)
{
 uint32_t i,value;DWORD old;unsigned char *out=VirtualAlloc(0,sizeof(original_function),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!out)fail(10);memcpy(out,original_function,sizeof(original_function));
 for(i=0;i<sizeof(operands)/sizeof(operands[0]);i++){value=(uint32_t)operands[i].address+operands[i].addend;if(operands[i].kind==0)value=(uint32_t)out+operands[i].addend;else if(operands[i].kind==20)value-=(uint32_t)(out+operands[i].offset+4);else if(operands[i].kind!=6)fail(11);*(uint32_t *)(out+operands[i].offset)=value;}
 if(!VirtualProtect(out,sizeof(original_function),PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),out,sizeof(original_function)))fail(12);return out;
}
int main(void)
{
 uint32_t pc,rc,word,total=0;caller=(unsigned char *)Gfx_LoadMeshByFormat;patch_caller=(unsigned char *)ChunkInput_LoadResources;operand=environment_word("RACING_CHUNK_CALL_OPERAND");reference_function=reference();memcpy(saved_call,patch_caller+operand,4);
 for(profile=0;profile<11;profile++)for(option=0;option<4;option++)for(pc=0;pc<3;pc++)for(rc=0;rc<4;rc++)for(depth=0;depth<=2;depth+=2){active_case=total;if(total%96==0){printf("chunk-progress %lu\n",(unsigned long)total);fflush(stdout);}cw=(uint16_t)(0x7f+(pc==0?0:pc==1?0x200:0x300)+(rc<<10));
  for(phase=0;phase<3;phase++){setup();if(phase<2){word=(uint32_t)reference_function-(uint32_t)(patch_caller+operand+4);protect_write(patch_caller+operand,&word,4);}else protect_write(patch_caller+operand,saved_call,4);
   fp_start();invoke();observe(&current);if(phase==0)expected=current;else if(memcmp(&expected,&current,sizeof(current)))fail(18);cleanup();}
  total++;
 }
 protect_write(patch_caller+operand,saved_call,4);printf("chunk-controls %lu original %lu\n",(unsigned long)total,(unsigned long)total);return 0;
}
