#ifndef IGNITION_CRT_MULTIBYTE_SETUP_H
#define IGNITION_CRT_MULTIBYTE_SETUP_H
#include <stdint.h>
#include <stddef.h>

typedef union CrtMultibyteCaseInfo {
    uint16_t values[6];
    uint32_t words[3];
} CrtMultibyteCaseInfo;
typedef struct CrtMultibyteCodePage {
    uint32_t code_page;
    CrtMultibyteCaseInfo case_info;
    uint8_t byte_ranges[4][8];
} CrtMultibyteCodePage;

extern CrtMultibyteCaseInfo g_crtMultibyteCaseInfo;
extern int32_t g_crtMultibyteUsesDefault;
extern uint8_t g_crtMultibyteGroupMasks[4];
extern CrtMultibyteCodePage g_crtMultibyteCodePages[5];
int __cdecl _setmbcp(int code_page);
uint32_t __cdecl getSystemCP(int code_page);
uint32_t __cdecl CPtoLCID(uint32_t code_page);
void __cdecl setSBCS(void);
void __cdecl __initmbctable(void);

typedef char Crt_MbCaseInfoSize[(sizeof(CrtMultibyteCaseInfo) == 12) ? 1 : -1];
typedef char Crt_MbCodePageSize[(sizeof(CrtMultibyteCodePage) == 48) ? 1 : -1];
typedef char Crt_MbCaseOffset[(offsetof(CrtMultibyteCodePage, case_info) == 4) ? 1 : -1];
typedef char Crt_MbRangesOffset[(offsetof(CrtMultibyteCodePage, byte_ranges) == 16) ? 1 : -1];
#endif
