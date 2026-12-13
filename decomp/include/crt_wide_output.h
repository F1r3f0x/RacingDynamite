#ifndef IGNITION_CRT_WIDE_OUTPUT_H
#define IGNITION_CRT_WIDE_OUTPUT_H
#include <stdlib.h>
#include <stddef.h>
typedef char Crt_WideOutputCharacterSize[(sizeof(wchar_t) == 2) ? 1 : -1];
typedef char Crt_WideOutputCountSize[(sizeof(size_t) == 4) ? 1 : -1];
#endif
