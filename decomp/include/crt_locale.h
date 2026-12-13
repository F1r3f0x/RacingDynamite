#ifndef IGNITION_CRT_LOCALE_H
#define IGNITION_CRT_LOCALE_H

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <windows.h>

enum CrtCharacterClass {
    Crt_Upper = 0x01,
    Crt_Lower = 0x02,
    Crt_Digit = 0x04,
    Crt_Space = 0x08,
    Crt_Punctuation = 0x10,
    Crt_Control = 0x20,
    Crt_Blank = 0x40,
    Crt_HexDigit = 0x80,
    Crt_LeadByte = 0x8000
};

extern uint16_t g_crtCharacterTypes[257];
extern uint16_t *g_crtCharacterClass;
extern int32_t g_crtCtypeLocale;
extern int32_t g_crtMultibyteMax;
extern uint32_t g_crtLocaleCodePage;

typedef char Crt_LocaleWideSize[(sizeof(wchar_t) == 2) ? 1 : -1];
typedef char Crt_LocaleSizeType[(sizeof(size_t) == 4) ? 1 : -1];
typedef char Crt_LocaleBoolSize[(sizeof(BOOL) == 4) ? 1 : -1];
typedef char Crt_LocalePointerSize[(sizeof(void *) == 4) ? 1 : -1];

extern char g_crtDecimalPoint; /* Native locale byte at VA 0x004BC588. */

#endif
