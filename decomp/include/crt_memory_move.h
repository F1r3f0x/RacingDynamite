#ifndef IGNITION_CRT_MEMORY_MOVE_H
#define IGNITION_CRT_MEMORY_MOVE_H
#include <stddef.h>
#include <stdint.h>

typedef char Crt_MoveByteSize[(sizeof(uint8_t) == 1) ? 1 : -1];
typedef char Crt_MoveHalfSize[(sizeof(uint16_t) == 2) ? 1 : -1];
typedef char Crt_MoveWordSize[(sizeof(uint32_t) == 4) ? 1 : -1];
typedef char Crt_MoveAddressSize[(sizeof(uintptr_t) == 4) ? 1 : -1];
typedef char Crt_MoveCountSize[(sizeof(size_t) == 4) ? 1 : -1];
#ifdef __cplusplus
extern "C" {
#endif
void *__cdecl memmove(void *destination, const void *source, size_t count);
#ifdef __cplusplus
}
#endif

#endif
