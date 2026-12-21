/* Whole native scene caller; only its loader target switches to the reference. */
#include "menu.h"
#include "crt_heap.h"
#include "mem.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern uint8_t * volatile g_menuTexturePagesRawBuffer;
extern uint8_t * volatile g_menuSceneScratchBuffer;
extern uint8_t * volatile g_menuScriptModelsBuffer;
extern void * volatile g_menuModelBufferPrimary;
extern void * volatile g_menuModelBufferAuxiliary;
extern void * volatile g_menuModelBufferSecondary;
extern void * volatile g_menuModelChunkLi02Table;
extern void * volatile g_menuModelChunkLi03Table;
extern char g_menuTextureFilePaths[8][50];
typedef struct ReferenceOperand {uint32_t offset;const void *address;uint32_t addend,kind;} ReferenceOperand;
#include "reference.h"
typedef struct Observation {uint32_t words[512];} Observation;
static Observation expected,current;
static unsigned profile,mode,depth,active_case,phase;
static unsigned char *caller,saved_call[4];
static uint32_t call_operand;static void *reference_function,*direct_target;
static uint32_t actual_esp,actual_abi,guard[8];
static unsigned short cw;
static unsigned char before_fp[108],after_fp[108];
static struct {uint32_t before;LisaCamera camera;uint32_t after;} camera;
static struct {uint32_t before;LisaObjectDescriptor item[11];uint32_t after;} descriptors;
static LisaSpatialObject objects[11];
static LisaSpatialObject *queue[12];
static void *owned[32];static uint8_t *texture_cell;
static unsigned char palette[768],shade[65536];
static uint32_t model[23]={
 0x3030696c,4,0x1234,
 0x3230696c,16,0xffff8000,0x00048001,0x0006abcd,1,
 0x3130696c,8,0x1235,0x1236,
 0x3030696c,4,0x1237,
 0x3330696c,16,0xffff8000,0x00048001,0x0006abcd,0x00070001,
 0x7878696c};
static void fail(unsigned field){printf("model-failure %u %u %u\n",active_case,phase,field);fflush(stdout);ExitProcess(181);}
#define CHECK(value,field) do {if(!(value))fail(field);} while(0)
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
  push offset completed
  mov ebx,11223344h
  mov esi,55667788h
  mov edi,99aabbcch
  mov ebp,0ddeeff00h
  jmp Menu_InitSceneResources
 completed:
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
static void fp_start(void)
{
 __asm {fninit}
 __asm {fldcw cw}
 if(depth){__asm {fld1} __asm {fldz}}
 __asm {fnsave before_fp}
 __asm {frstor before_fp}
}
/* The historical pool-exhaustion control also observed incoming DF=1.
 * Supply unreadable null arguments, check the leaf ABI/DF, then clear DF
 * before returning to C observer code. */
__declspec(naked) static void invoke_pool_failure(void)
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
  push 0
  push 0
  push 0
  push offset direct_completed
  mov ebx,11223344h
  mov esi,55667788h
  mov edi,99aabbcch
  mov ebp,0ddeeff00h
  std
  jmp direct_target
 direct_completed:
  mov actual_abi,0
  add esp,12
  cmp eax,-1
  jne direct_failed
  mov eax,actual_esp
  sub eax,32
  cmp esp,eax
  jne direct_failed
  cmp ebx,11223344h
  jne direct_failed
  cmp esi,55667788h
  jne direct_failed
  cmp edi,99aabbcch
  jne direct_failed
  cmp ebp,0ddeeff00h
  jne direct_failed
  xor ecx,ecx
 direct_guard:
  mov eax,[esp+ecx*4]
  cmp eax,dword ptr guard[ecx*4]
  jne direct_failed
  inc ecx
  cmp ecx,8
  jb direct_guard
  pushfd
  pop eax
  test eax,400h
  jz direct_failed
  mov actual_abi,1
 direct_failed:
  cld
  mov esp,actual_esp
  pop ebp
  pop edi
  pop esi
  pop ebx
  ret
 }
}
static void file(const char *name,const void *data,unsigned bytes)
{
 FILE *f=fopen(name,"wb");CHECK(f,1);CHECK(fwrite(data,1,bytes,f)==bytes,2);CHECK(!fclose(f),3);
}
static void files(void)
{
 uint32_t table=0,placement[56],mesh[5]={1,0,3,4,12},end=0x7878696c;
 unsigned i;unsigned char value=0x5a;
 CreateDirectoryA("baltazar",0);CreateDirectoryA("baltazar\\data",0);
 CreateDirectoryA("baltazar\\data\\TEXTURES",0);CreateDirectoryA("levels",0);CreateDirectoryA("levels\\canada",0);
 memset(placement,0,sizeof(placement));placement[0]=11;
 for(i=0;i<65536;i++)shade[i]=(unsigned char)(i^0x5a);
 file("baltazar\\data\\default.psq",&table,4);
 if(profile==0)file("baltazar\\data\\test.pfm",&end,4);else file("baltazar\\data\\test.pfm",model,sizeof(model));
 file("baltazar\\data\\menucar.plc",placement,sizeof(placement));
 file("baltazar\\data\\menucar.msh",mesh,sizeof(mesh));
 file("baltazar\\data\\menucar.tex",&value,1);
 for(i=0;i<8;i++){value=(unsigned char)(0x10+i);file(g_menuTextureFilePaths[i],&value,1);}
 file("levels\\canada\\canada.SHD",shade,sizeof(shade));
}
static void setup(void)
{
 unsigned i;
 memset(&camera,0x5a,sizeof(camera));memset(&descriptors,0xa5,sizeof(descriptors));
 memset(objects,0x3c,sizeof(objects));memset(owned,0,sizeof(owned));memset(palette,0,sizeof(palette));
 camera.before=camera.after=0x1badcafe;descriptors.before=descriptors.after=0x76543210;
 for(i=0;i<11;i++)queue[i]=objects+i;queue[11]=(LisaSpatialObject *)0xffffffffu;
 for(i=0;i<256;i++)g_memPools[i]=profile==2?(MemPool *)1:0;
 if(profile==4)g_memPools[0]=(MemPool *)1;
 for(i=0;i<16;i++)g_menuModelSprites[i]=0x65430000u+i;
 for(i=0;i<32;i++)g_menuTexturePages[i]=0;
 g_menuMemoryPool=42;g_menuModelBufferSizeA=profile==3?40:24;g_menuModelBufferSizeB=profile==3?32:16;
 g_menuModelChunkTable=0;g_menuModelChunkLi02Table=0;g_menuModelChunkLi03Table=0;
 g_menuModelBufferPrimary=0;g_menuModelBufferAuxiliary=0;g_menuModelBufferSecondary=0;
 g_menuModelObjects=descriptors.item;g_menuCameraObject=&camera.camera;
 g_lisaNextFreeObjectSlot=queue;g_lisaOwnedAllocations=owned;g_lisaOwnedAllocationCount=0;
 g_menuActivePalette=palette;g_menuShadeTablePtr=0;texture_cell=0;g_lisaTextureSheets=&texture_cell;
 for(i=0;i<8;i++)guard[i]=0x1badcafeu^(i*0x1234567u);
 g_menuResolutionMode=0;
 files();
}
static void observe(void)
{
 unsigned i,j;uint32_t *words,*descriptor;const unsigned char *site;
 MemPool *pool;MemAllocationRecord *record;LisaTextureBinding *binding;
 static const uint32_t expanded[6]={0xff800000,0xffffff00,0x800100,0x400,0xabcd00,0x600};
 static const uint32_t sizes_empty[4]={6,24,16,0},sizes_full[6]={28,32,6,24,16,24},sizes_sticky[6]={28,32,10,40,32,24};
 __asm {fnsave after_fp}
 CHECK(actual_abi,58);
 CHECK(!memcmp(before_fp,after_fp,2)&&!((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800)&&!memcmp(before_fp+8,after_fp+8,2),59);
 if(depth)CHECK(!memcmp(before_fp+28,after_fp+28,20),60);
 CHECK(g_menuScriptTableByteSize==4,10);CHECK(g_menuScriptModelByteSize==(profile?92:4),11);
 CHECK(g_menuCarPlacementByteSize==224&&g_menuCarMeshByteSize==20&&g_menuCarTextureByteSize==1,12);
 CHECK(g_menuPreviewPhase.words.low==0&&g_menuPreviewPhase.words.high==0,13);
 CHECK(camera.before==0x1badcafe&&camera.after==0x1badcafe,14);
 CHECK(descriptors.before==0x76543210&&descriptors.after==0x76543210,15);
 words=(uint32_t *)&camera.camera;
 CHECK(words[0]==0&&words[1]==0x408f4000&&words[2]==0&&words[3]==0x40913000&&words[4]==0&&words[5]==0x40890000,16);
 CHECK(camera.camera.target_position[0]==1000&&camera.camera.target_position[1]==1000&&camera.camera.target_position[2]==1000&&camera.camera.target_roll==0,17);
 CHECK(camera.camera.screen_center_x==g_menuStartupTables.resolution_slots[0].width/2,18);
 CHECK(words[12]==0&&words[13]==0x3ff00000,19);
 CHECK(g_lisaNextFreeObjectSlot==queue+11,20);
 for(i=0;i<11;i++){
  LisaObjectDescriptor *d=descriptors.item+i;LisaSpatialObject *o=objects+i;
  CHECK(d->object==o&&d->position_x==1000&&d->position_y==1000&&d->position_z==1000,21);
  CHECK(!d->parameter_x&&!d->parameter_y&&!d->parameter_z&&!d->runtime_state,22);
  CHECK(o->self==o&&o->mesh==(LisaObjectMesh *)g_menuCarMeshBuffer&&!o->auxiliary,23);
  CHECK(o->position_x==1000&&o->position_y==1000&&o->position_z==1000&&o->radius==13,24);
 }
 CHECK(g_lisaOwnedAllocationCount==1&&owned[0],25);binding=(LisaTextureBinding *)owned[0];
 CHECK(texture_cell==(uint8_t *)binding->expanded_planes,26);
 for(i=0;i<5;i++)CHECK(binding->mip_levels[i]==binding->expanded_planes[0],27);
 CHECK(*binding->expanded_planes[0]==0x5a&&(uint32_t)binding->expanded_planes[0]==(((uint32_t)g_menuCarTextureRawBuffer+65535u)&~65535u),28);
 for(i=1;i<16;i++)CHECK(!binding->expanded_planes[i],29);
 for(i=0;i<8;i++){CHECK(g_menuTexturePages[i]&&g_menuTexturePages[i][0]==0x10+i,30);CHECK(!((uint32_t)g_menuTexturePages[i]&65535),31);}
 CHECK(!g_menuTexturePages[8]&&!g_menuShadeLookupPages[2],32);
 for(i=0;i<65536;i++)CHECK(g_menuShadeLookupPages[0][i]==(unsigned char)(i^0x5a),33);
 for(i=0;i<256;i++)for(j=0;j<256;j++)CHECK(g_menuShadeLookupPages[1][i*256+j]==(unsigned char)(i?i:j),34);
 if(profile==2){
  CHECK(g_menuMemoryPool==-1&&!g_menuModelChunkTable&&!g_menuModelBufferPrimary&&!g_menuModelBufferAuxiliary&&!g_menuModelBufferSecondary,35);
  for(i=0;i<16;i++)CHECK(g_menuModelSprites[i]==0x65430000u+i,36);
  return;
 }
 CHECK(g_menuMemoryPool==(profile==4?1:0),37);pool=g_memPools[g_menuMemoryPool];CHECK(pool&&!strcmp(pool->name,"Script Player"),38);
 CHECK(pool->pages[0]&&pool->pages[0]->blocks[0],39);record=pool->pages[0]->blocks[0];
 for(i=0;i<(profile?6u:4u);i++)CHECK(record[i].size==(profile==3?sizes_sticky[i]:profile?sizes_full[i]:sizes_empty[i]),40+i);
 CHECK(g_menuModelBufferSizeA==(profile==3?40:24)&&g_menuModelBufferSizeB==(profile==3?32:16),46);
 for(i=0;i<16;i++)CHECK(g_menuModelSprites[i]==(i<2?(uint32_t)g_menuShadeLookupPages[i]:0x65430000u+i),47);
 CHECK(g_menuModelChunkTable&&g_menuModelBufferPrimary&&g_menuModelBufferAuxiliary&&g_menuModelBufferSecondary,48);
 CHECK(g_menuModelBufferPrimary==record[profile?2:0].pointer&&g_menuModelBufferAuxiliary==record[profile?3:1].pointer&&g_menuModelBufferSecondary==record[profile?4:2].pointer&&g_menuModelChunkTable==record[profile?5:3].pointer,49);
 if(!profile)return;
 CHECK(g_menuModelChunkLi02Table==record[0].pointer&&g_menuModelChunkLi03Table==record[1].pointer,50);
 descriptor=(uint32_t *)g_menuModelChunkTable;
 CHECK(descriptor[0]==(uint32_t)g_menuScriptModelsBuffer+8&&descriptor[3]==(uint32_t)g_menuScriptModelsBuffer+60,51);
 CHECK(descriptor[1]==descriptor[2]&&descriptor[1],52);site=(const unsigned char *)descriptor[1];
 CHECK(site[-5]==0xe8&&descriptor[1]+*(const int32_t *)(site-4)==(uint32_t)Mem_Alloc,53);
 CHECK(descriptor[4]==(uint32_t)g_menuScriptModelsBuffer+44&&descriptor[5]==2,54);
 words=(uint32_t *)g_menuModelChunkLi02Table;
 CHECK(words[0]==0x8000&&words[1]==0xffff&&words[2]==0x8001&&words[3]==4&&words[4]==0xabcd&&words[5]==6&&words[6]==(uint32_t)g_menuTexturePages[1],55);
 words=(uint32_t *)g_menuModelChunkLi03Table;
 for(i=0;i<6;i++)CHECK(words[i]==expanded[i],56);
 CHECK(words[6]==(uint32_t)g_menuTexturePages[1]&&words[7]==0x65430007u,57);
}
static void cleanup(void)
{
 unsigned i;void *zero=profile==0?(void *)g_menuModelChunkTable:0;
 if(profile!=2)Mem_DestroyPool(g_menuMemoryPool);if(zero)free(zero);
 for(i=0;i<256;i++)g_memPools[i]=0;
 free(g_menuTexturePagesRawBuffer);free(g_menuSceneScratchBuffer);free(g_menuLoadedFileBuffer);
 free(g_menuScriptModelsBuffer);free(g_menuCarPlacementsBuffer);free(g_menuCarMeshBuffer);free(g_menuCarTextureRawBuffer);
 for(i=0;i<(unsigned)g_lisaOwnedAllocationCount;i++)free(owned[i]);
}
/* Capture actual scalar values and pointer relationships, without allocation
 * addresses or the parser's implementation-dependent code-pointer value. */
static void capture(Observation *out)
{
 unsigned i,j,k=0;const uint32_t *words;MemAllocationRecord *records;
 const LisaTextureBinding *binding=(const LisaTextureBinding *)owned[0];
 memset(out,0,sizeof(*out));
 out->words[k++]=*(unsigned short *)after_fp;
 out->words[k++]=*(unsigned short *)(after_fp+4);
 out->words[k++]=*(unsigned short *)(after_fp+8);
 words=(const uint32_t *)&camera.camera;
 for(i=0;i<42;i++)out->words[k++]=words[i];
 out->words[k++]=g_menuMemoryPool;out->words[k++]=g_menuModelBufferSizeA;out->words[k++]=g_menuModelBufferSizeB;
 out->words[k++]=g_menuScriptTableByteSize;out->words[k++]=g_menuScriptModelByteSize;
 out->words[k++]=g_menuCarPlacementByteSize;out->words[k++]=g_menuCarMeshByteSize;out->words[k++]=g_menuCarTextureByteSize;
 out->words[k++]=g_menuPreviewPhase.words.low;out->words[k++]=g_menuPreviewPhase.words.high;
 for(i=0;i<16;i++)out->words[k++]=profile!=2&&i<2?g_menuModelSprites[i]==(uint32_t)g_menuShadeLookupPages[i]:g_menuModelSprites[i];
 for(i=0;i<8;i++)out->words[k++]=(uint32_t)g_menuTexturePages[i]-(uint32_t)g_menuTexturePages[0];
 for(i=0;i<5;i++)out->words[k++]=binding->mip_levels[i]==binding->expanded_planes[0];
 out->words[k++]=(uint32_t)g_menuShadeLookupPages[1]-(uint32_t)g_menuShadeLookupPages[0];
 if(profile!=2){
  records=g_memPools[g_menuMemoryPool]->pages[0]->blocks[0];
  for(i=0;i<(profile?6u:4u);i++)out->words[k++]=records[i].size;
  if(profile){
   words=(const uint32_t *)g_menuModelChunkTable;
   out->words[k++]=words[0]-(uint32_t)g_menuScriptModelsBuffer;
   out->words[k++]=words[1]==words[2];
   out->words[k++]=words[3]-(uint32_t)g_menuScriptModelsBuffer;
   out->words[k++]=words[4]-(uint32_t)g_menuScriptModelsBuffer;out->words[k++]=words[5];
   words=(const uint32_t *)g_menuModelChunkLi02Table;
   for(i=0;i<6;i++)out->words[k++]=words[i];
   out->words[k++]=words[6]==(uint32_t)g_menuTexturePages[1];
   words=(const uint32_t *)g_menuModelChunkLi03Table;
   for(i=0;i<6;i++)out->words[k++]=words[i];
   out->words[k++]=words[6]==(uint32_t)g_menuTexturePages[1];out->words[k++]=words[7];
  }
 }
 for(i=0;i<11;i++){
  const LisaObjectDescriptor *d=descriptors.item+i;const LisaSpatialObject *o=objects+i;
  out->words[k++]=d->object==o;words=(const uint32_t *)&d->position_x;
  for(j=0;j<7;j++)out->words[k++]=words[j];
  out->words[k++]=o->self==o;out->words[k++]=o->mesh==(LisaObjectMesh *)g_menuCarMeshBuffer;out->words[k++]=o->auxiliary==0;
  out->words[k++]=o->position_x;out->words[k++]=o->position_y;out->words[k++]=o->position_z;
  out->words[k++]=o->parameter_x;out->words[k++]=o->parameter_y;out->words[k++]=o->parameter_z;
  out->words[k++]=o->option_a;out->words[k++]=o->option_b;out->words[k++]=o->radius;
  out->words[k++]=o->option_c;out->words[k++]=o->spatial_link;
 }
 CHECK(k<=512,64);
}
static uint32_t environment_word(const char *name)
{
 char text[64];DWORD n=GetEnvironmentVariableA(name,text,sizeof(text));
 CHECK(n&&n<sizeof(text),65);return strtoul(text,0,10);
}
static void protect_write(unsigned char *at,const void *data,uint32_t size)
{
 DWORD old,ignored;CHECK(VirtualProtect(at,size,PAGE_EXECUTE_READWRITE,&old),66);memcpy(at,data,size);
 CHECK(VirtualProtect(at,size,old,&ignored)&&FlushInstructionCache(GetCurrentProcess(),at,size),67);
}
static void *reference(void)
{
 uint32_t i,value;DWORD old;unsigned char *out=VirtualAlloc(0,sizeof(original_function),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
 CHECK(out,68);memcpy(out,original_function,sizeof(original_function));
 for(i=0;i<sizeof(operands)/sizeof(operands[0]);i++){
  value=operands[i].address?(uint32_t)operands[i].address:environment_word("RACING_MODEL_POOL_NAME_ADDRESS");
  value+=operands[i].addend;
  if(operands[i].kind==20)value-=(uint32_t)(out+operands[i].offset+4);else CHECK(operands[i].kind==6,69);
  *(uint32_t *)(out+operands[i].offset)=value;
 }
 CHECK(VirtualProtect(out,sizeof(original_function),PAGE_EXECUTE_READ,&old)&&FlushInstructionCache(GetCurrentProcess(),out,sizeof(original_function)),70);
 return out;
}
static void model_state(uint32_t *out)
{
 unsigned i;out[0]=(uint32_t)g_menuModelChunkTable;out[1]=g_menuModelBufferSizeB;
 out[2]=(uint32_t)g_menuModelChunkLi03Table;out[3]=(uint32_t)g_menuModelBufferPrimary;
 out[4]=(uint32_t)g_menuModelBufferSecondary;out[5]=(uint32_t)g_menuModelChunkLi02Table;
 for(i=0;i<16;i++)out[6+i]=g_menuModelSprites[i];out[22]=g_menuModelBufferSizeA;out[23]=(uint32_t)g_menuModelBufferAuxiliary;
}
int main(void)
{
 static const unsigned short precisions[3]={0,0x200,0x300};
 char directory[48];uint32_t word,before[24],after[24];unsigned i;
 caller=(unsigned char *)Menu_InitSceneResources;call_operand=environment_word("RACING_MODEL_CALL_OPERAND");
 CHECK(call_operand&&caller[call_operand-1]==0xe8,71);memcpy(saved_call,caller+call_operand,4);
 reference_function=reference();active_case=0;
 for(mode=0;mode<12;mode++)for(depth=0;depth<2;depth++)for(profile=0;profile<5;profile++){
  for(phase=0;phase<3;phase++){
   sprintf(directory,"case-%03u-phase-%u",active_case,phase);CHECK(CreateDirectoryA(directory,0),61);CHECK(SetCurrentDirectoryA(directory),62);
   setup();cw=(unsigned short)(0x7f|precisions[mode/4]|((mode%4)*0x400));
   if(phase<2){word=(uint32_t)reference_function-(uint32_t)(caller+call_operand+4);protect_write(caller+call_operand,&word,4);}
   else protect_write(caller+call_operand,saved_call,4);
   printf("model-start %u %u %u %u %u\n",active_case,phase,profile,mode,depth);fflush(stdout);
   fp_start();invoke();observe();capture(&current);
   if(phase==0)expected=current;else CHECK(!memcmp(&expected,&current,sizeof(current)),72);
   cleanup();CHECK(SetCurrentDirectoryA(".."),63);
   printf("model-pass %u %u\n",active_case,phase);fflush(stdout);
  }
  active_case++;
 }
 for(mode=0;mode<12;mode++)for(depth=0;depth<2;depth++){
  for(phase=0;phase<3;phase++){
   for(i=0;i<256;i++)g_memPools[i]=(MemPool *)1;
   g_menuMemoryPool=42;g_menuModelBufferSizeA=24;g_menuModelBufferSizeB=16;
   g_menuModelChunkTable=0;g_menuModelChunkLi02Table=0;g_menuModelChunkLi03Table=0;
   g_menuModelBufferPrimary=0;g_menuModelBufferAuxiliary=0;g_menuModelBufferSecondary=0;
   for(i=0;i<16;i++)g_menuModelSprites[i]=0x65430000u+i;
   for(i=0;i<8;i++)guard[i]=0x1badcafeu^(i*0x1234567u);
   model_state(before);cw=(unsigned short)(0x7f|precisions[mode/4]|((mode%4)*0x400));
   direct_target=phase<2?reference_function:(void *)Menu_LoadModelChunks;
   fp_start();invoke_pool_failure();
   __asm {fnsave after_fp}
   CHECK(actual_abi&&g_menuMemoryPool==-1,74);model_state(after);CHECK(!memcmp(before,after,sizeof(before)),75);
   CHECK(!memcmp(before_fp,after_fp,2)&&!((*(uint16_t *)(before_fp+4)^*(uint16_t *)(after_fp+4))&0x3800)&&!memcmp(before_fp+8,after_fp+8,2),76);
   if(depth)CHECK(!memcmp(before_fp+28,after_fp+28,20),77);
   for(i=0;i<256;i++){CHECK(g_memPools[i]==(MemPool *)1,78);g_memPools[i]=0;}
   printf("model-pool-df1 %u %u\n",active_case,phase);fflush(stdout);
  }
  active_case++;
 }
 protect_write(caller+call_operand,saved_call,4);CHECK(VirtualFree(reference_function,0,MEM_RELEASE),73);
 printf("model-controls %u original %u\n",active_case,active_case);return 0;
}
