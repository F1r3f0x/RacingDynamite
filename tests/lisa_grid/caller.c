/* Native bounded real-CRT allocation controls. The menu test deliberately
 * enters its original argument/call/cleanup span and stops at the reviewed
 * continuation. It does not execute the complete menu initializer. */
#include "menu.h"
#include <stdlib.h>
#include <stdio.h>
#include <malloc.h>
#include <string.h>
#include <windows.h>
static void *owned[32];
static uint32_t invoke_width,invoke_height,invoke_count,invoke_args;
static void *invoke_entry;
static uint32_t actual_esp,actual_result,actual_abi;
static unsigned char fp_before[108],fp_after[108];
static uint16_t control_word;
static int depth;
static uint32_t active_case,phase;
__declspec(naked) static void invoke(void)
{
 __asm {
  push ebx
  push esi
  push edi
  push ebp
  mov actual_esp,esp
  mov ebx,11223344h
  mov esi,55667788h
  mov edi,99aabbcch
  mov ebp,0ddeeff00h
  cmp invoke_args,0
  je boundary
  push invoke_count
  push invoke_height
  push invoke_width
  call invoke_entry
  add esp,12
  jmp checked
 boundary:
  call invoke_entry
 checked:
  mov actual_result,eax
  mov actual_abi,0
  cmp esp,actual_esp
  jne failed
  cmp ebx,11223344h
  jne failed
  cmp esi,55667788h
  jne failed
  cmp edi,99aabbcch
  jne failed
  cmp ebp,0ddeeff00h
  jne failed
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
static void fail(void){printf("grid-failure %lu %lu\n",(unsigned long)active_case,(unsigned long)phase);fflush(stdout);ExitProcess(181);}
static void fp_start(void)
{
 __asm {
  fninit
  fldcw control_word
 }
 if(depth) {
  __asm {
   fld1
   fldz
  }
 }
 __asm {
  fnsave fp_before
  frstor fp_before
 }
}
static void fp_check(void)
{
 __asm {fnsave fp_after}
 if(memcmp(fp_before,fp_after,2)||memcmp(fp_before+4,fp_after+4,2)||
    memcmp(fp_before+8,fp_after+8,2)||memcmp(fp_before+28,fp_after+28,80))fail();
}
static void zeros(void *ptr,uint32_t bytes)
{
 uint32_t i;for(i=0;i<bytes;i++)if(((unsigned char *)ptr)[i])fail();
}
static void one(int32_t w,int32_t h,uint32_t n,int boundary)
{
 uint32_t i,cols=(uint32_t)((w+255)/256),rows=(uint32_t)((h+255)/256);
 LisaSpatialObject **slots;LisaSpatialObject *objects;
 active_case++;phase=1;
 for(i=0;i<32;i++)owned[i]=(void *)(0x12340000u+i);
 g_lisaOwnedAllocations=owned;g_lisaOwnedAllocationCount=2;
 g_lisaGridCells=(LisaSpatialObject **)0x11111111;
 g_lisaFreeObjectSlots=(LisaSpatialObject **)0x22222222;
 g_lisaSpatialObjects=(LisaSpatialObject *)0x33333333;
 g_lisaNextFreeObjectSlot=(LisaSpatialObject **)0x44444444;
 invoke_width=w;invoke_height=h;invoke_count=n;invoke_args=!boundary;
 invoke_entry=boundary?(void *)((unsigned char *)Menu_InitMenuData+MENU_GRID_START):(void *)Lisa_InitSpatialGrid;
 fp_start();invoke();phase=2;fp_check();phase=3;
 if(!actual_abi||actual_result||g_lisaWorldWidth!=w||g_lisaWorldHeight!=h||
    g_lisaGridColumns!=(int32_t)cols||g_lisaOwnedAllocationCount!=5||
    !g_lisaGridCells||!g_lisaFreeObjectSlots||!g_lisaSpatialObjects||
    g_lisaNextFreeObjectSlot!=g_lisaFreeObjectSlots||owned[2]!=(void *)g_lisaGridCells||
    owned[3]!=(void *)g_lisaFreeObjectSlots||owned[4]!=(void *)g_lisaSpatialObjects)fail();
 for(i=0;i<32;i++)if((i<2||i>=5)&&owned[i]!=(void *)(0x12340000u+i))fail();
 phase=4;zeros(g_lisaGridCells,rows*cols*4);
 objects=g_lisaSpatialObjects;slots=g_lisaFreeObjectSlots;
 if(n==0x80000000u) {
  /* Pinned calloc multiplies modulo32: object request is zero; slots20. */
  zeros(objects,16);if((uint32_t)slots[0]!=0xffffffffu)fail();zeros(slots+1,16);
 } else {
  zeros(objects,n*42);
  for(i=0;i<n;i++)if(slots[i]!=(LisaSpatialObject *)((unsigned char *)objects+i*42u))fail();
  if((uint32_t)slots[n]!=0xffffffffu)fail();zeros(slots+n+1,16);
 }
 phase=5;free(g_lisaGridCells);free(slots);free(objects);
 if(_heapchk()!=_HEAPOK)fail();
}
int main(void)
{
 static const int32_t sizes[]={0,1,255,256,257,2000};
 static const uint32_t counts[]={0,1,2,7,11,64,1500};
 static const uint16_t pcs[]={0,0x200,0x300};
 uint32_t a,b,c,p,r,d,cases=0;DWORD old;unsigned char saved;
 unsigned char *continuation=(unsigned char *)Menu_InitMenuData+MENU_GRID_END;
 /* All original complete caller bytes, the real CALL, cleanup and offsets
  * are authenticated against the freshly linked image before execution. */
 if(!VirtualProtect(continuation,1,PAGE_EXECUTE_READWRITE,&old))fail();
 saved=*continuation;*continuation=0xc3;FlushInstructionCache(GetCurrentProcess(),continuation,1);
 for(p=0;p<3;p++)for(r=0;r<4;r++)for(d=0;d<2;d++) {
  control_word=0x7f|pcs[p]|(r<<10);depth=d;
  for(a=0;a<6;a++)for(b=0;b<6;b++)for(c=0;c<7;c++) {one(sizes[a],sizes[b],counts[c],0);cases++;}
  one(51200,51200,1500,0);cases++;
  one(2000,2000,11,1);cases++;
  one(0,0,0x80000000u,0);cases++;
 }
 *continuation=saved;FlushInstructionCache(GetCurrentProcess(),continuation,1);
 if(!VirtualProtect(continuation,1,old,&old)||cases!=6120)fail();
 printf("grid-controls %lu menu-boundaries 24\n",(unsigned long)cases);
 return 0;
}
