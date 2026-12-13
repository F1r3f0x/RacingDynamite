#ifndef IGNITION_CRT_COLLATION_H
#define IGNITION_CRT_COLLATION_H
#include <stddef.h>
#include <stdint.h>
#include <windows.h>
extern uint32_t g_crtMultibyteCodePage;
extern uint32_t g_crtMultibyteLocale;
extern int g_crtCompareBackend;
size_t __cdecl Crt_CountCompareBytes(const char *source, size_t count);
int __cdecl Crt_CompareStringLocale(LCID locale, DWORD flags,
    const char *left, int left_count, const char *right, int right_count, UINT code_page);
int __cdecl _mbsnbicoll(const unsigned char *left, const unsigned char *right, size_t count);
typedef char Crt_CompareIntSize[(sizeof(int) == 4) ? 1 : -1];
typedef char Crt_CompareWideSize[(sizeof(wchar_t) == 2) ? 1 : -1];
typedef char Crt_CompareCPInfoSize[(sizeof(CPINFO) == 20) ? 1 : -1];
typedef char Crt_CompareCPLeadOffset[(offsetof(CPINFO, LeadByte) == 6) ? 1 : -1];
typedef char Crt_CompareCPLeadSize[(sizeof(((CPINFO *)0)->LeadByte) == 12) ? 1 : -1];
#endif
