#ifndef IGNITION_CRT_HEAP_H
#define IGNITION_CRT_HEAP_H

#include <stdint.h>

typedef int32_t (*CrtNewHandler)(uint32_t size);
extern CrtNewHandler volatile g_crtNewHandler; /* VA00525C1C */

int32_t Crt_CallNewHandler(uint32_t size);
void *Crt_HeapAllocRaw(uint32_t size);
void *Crt_AllocateWithNewHandler(uint32_t size, int32_t handler_mode);
void *Crt_New(uint32_t size);
void Crt_Delete(void *block);

#endif
