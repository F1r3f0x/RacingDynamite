#ifndef IGNITION_CRT_WIDE_STRING_H
#define IGNITION_CRT_WIDE_STRING_H
#include <stddef.h>
#include <wchar.h>
size_t __cdecl Crt_CountWideCharactersIncludingNull(const wchar_t *source, size_t count);
typedef char Crt_WideStringCharacterSize[(sizeof(wchar_t) == 2) ? 1 : -1];
typedef char Crt_WideStringCountSize[(sizeof(size_t) == 4) ? 1 : -1];
#endif
