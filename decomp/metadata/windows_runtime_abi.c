/* Compile-time ABI checks for locked compiler-private runtime objects. */
#include "crt_float_to_integer.h"
#include <stddef.h>
#include "crt_arithmetic.h"
#include "crt_memory_move.h"
#include "crt_stdio.h"
#include <io.h>

#pragma pack(push, 4)
typedef struct CrtFtolFrame {
    __int64 result;
    unsigned short truncate;
    unsigned short saved;
} CrtFtolFrame;
#pragma pack(pop)

typedef char CrtFtolFrame12[(sizeof(CrtFtolFrame) == 12) ? 1 : -1];
typedef char CrtFtolResult00[(offsetof(CrtFtolFrame, result) == 0) ? 1 : -1];
typedef char CrtFtolTruncate08[(offsetof(CrtFtolFrame, truncate) == 8) ? 1 : -1];
typedef char CrtFtolSaved10[(offsetof(CrtFtolFrame, saved) == 10) ? 1 : -1];

/* Integer conversion widths retained from the retired declaration headers. */
typedef char Crt_IntegerIntSize[(sizeof(int) == 4) ? 1 : -1];
typedef char Crt_IntegerLongSize[(sizeof(long) == 4) ? 1 : -1];
typedef char Crt_IntegerPointerSize[(sizeof(void *) == 4) ? 1 : -1];
typedef char Crt_IntegerWideSize[(sizeof(unsigned __int64) == 8) ? 1 : -1];

/* File enumeration layouts retained from the retired private header. */
typedef char Crt_FindRecordSize[(sizeof(struct _finddata_t) == 280) ? 1 : -1];
typedef char Crt_FindAttribOffset[(offsetof(struct _finddata_t, attrib) == 0) ? 1 : -1];
typedef char Crt_FindCreateOffset[(offsetof(struct _finddata_t, time_create) == 4) ? 1 : -1];
typedef char Crt_FindAccessOffset[(offsetof(struct _finddata_t, time_access) == 8) ? 1 : -1];
typedef char Crt_FindWriteOffset[(offsetof(struct _finddata_t, time_write) == 12) ? 1 : -1];
typedef char Crt_FindSizeOffset[(offsetof(struct _finddata_t, size) == 16) ? 1 : -1];
typedef char Crt_FindNameOffset[(offsetof(struct _finddata_t, name) == 20) ? 1 : -1];
typedef char Crt_FindNameSize[(sizeof(((struct _finddata_t *)0)->name) == 260) ? 1 : -1];
typedef char Crt_NativeFindSize[(sizeof(WIN32_FIND_DATAA) == 320) ? 1 : -1];
typedef char Crt_NativeFindNameOffset[(offsetof(WIN32_FIND_DATAA, cFileName) == 44) ? 1 : -1];
typedef char Crt_NativeFindSizeLowOffset[(offsetof(WIN32_FIND_DATAA, nFileSizeLow) == 32) ? 1 : -1];
typedef char Crt_FindSystemTimeSize[(sizeof(SYSTEMTIME) == 16) ? 1 : -1];
typedef char Crt_FindFileTimeSize[(sizeof(FILETIME) == 8) ? 1 : -1];

/* Formatted-input ABI assertions retained from the retired source/header. */
#include <stdarg.h>
typedef void (__cdecl *CrtScanFloatingAssignment)(int,void *,const char *);
typedef union CrtScanToken {
    char bytes[350];
    unsigned int initial_word;
} CrtScanToken;
typedef char CrtScanVaListSize[(sizeof(va_list)==4)?1:-1];
typedef char CrtScanTokenSize[(sizeof(CrtScanToken)==352)?1:-1];
typedef char CrtScanFloatingPointerSize[(sizeof(CrtScanFloatingAssignment)==4)?1:-1];

/* Retained extended-decimal and packed80 ABI views for the locked parser. */
#include "crt_extended_scale.h"
#include "crt_long_double_input.h"

/* Retained small-block region and page ABI for the whole locked allocator. */
#include "crt_small_block.h"
typedef struct CrtSbhPage {
    uint8_t *cursor;
    uint32_t run;
    uint8_t map[240];
    uint8_t sentinel;
} CrtSbhPage;
typedef char Crt_SbhPageMapOffset[(offsetof(CrtSbhPage, map) == 8) ? 1 : -1];
typedef char Crt_SbhPageSentinelOffset[(offsetof(CrtSbhPage, sentinel) == 0xf8) ? 1 : -1];

/* Retained complete formatter ABI views; no runtime definitions. */
typedef char Crt_FormatVaListSize[(sizeof(va_list) == 4) ? 1 : -1];
typedef char Crt_FormatIntSize[(sizeof(int) == 4) ? 1 : -1];
typedef char Crt_FormatShortSize[(sizeof(short) == 2) ? 1 : -1];
typedef char Crt_FormatInt64Size[(sizeof(__int64) == 8) ? 1 : -1];

extern const char g_crtFormatLookup[89];
extern const char g_crtFormatNullText[7];
extern const wchar_t g_crtFormatWideNullText[7];
extern const char *g_crtFormatNullString;
extern const wchar_t *g_crtFormatWideNullString;
typedef void (__cdecl *CrtFormatStartupCallback)(void);
typedef struct CrtFormatCountedString {
    int16_t length;
    uint16_t maximum_length;
    char *buffer;
} CrtFormatCountedString;

typedef char Crt_FormatLookupSize[(sizeof(g_crtFormatLookup) == 89) ? 1 : -1];
typedef char Crt_FormatNullSize[(sizeof(g_crtFormatNullText) == 7) ? 1 : -1];
typedef char Crt_FormatWideNullSize[(sizeof(g_crtFormatWideNullText) == 14) ? 1 : -1];
typedef char Crt_FormatNullPointerSize[(sizeof(g_crtFormatNullString) == 4) ? 1 : -1];
typedef char Crt_FormatWideNullPointerSize[(sizeof(g_crtFormatWideNullString) == 4) ? 1 : -1];
typedef char Crt_FormatCallbackSize[(sizeof(CrtFormatStartupCallback) == 4) ? 1 : -1];
typedef char Crt_FormatCountedSize[(sizeof(CrtFormatCountedString) == 8) ? 1 : -1];
typedef char Crt_FormatCountedLengthOffset[(offsetof(CrtFormatCountedString, length) == 0) ? 1 : -1];
typedef char Crt_FormatCountedMaximumOffset[(offsetof(CrtFormatCountedString, maximum_length) == 2) ? 1 : -1];
typedef char Crt_FormatCountedBufferOffset[(offsetof(CrtFormatCountedString, buffer) == 4) ? 1 : -1];

/* Retained search address/byte ABI from the removed substring source. */
#include <limits.h>
typedef char Crt_SubstringAddressWidth[(sizeof(uintptr_t) == 4) ? 1 : -1];
typedef char Crt_SubstringByteWidth[(CHAR_BIT == 8) ? 1 : -1];

/* Retained named word and widths from the removed byte-string owner. */
#include <stdint.h>
typedef uint32_t CrtStringWord;
typedef char Crt_StringWordSize[(sizeof(CrtStringWord) == 4) ? 1 : -1];
typedef char Crt_StringHalfSize[(sizeof(uint16_t) == 2) ? 1 : -1];
typedef char Crt_StringPointerSize[(sizeof(void *) == 4) ? 1 : -1];
typedef char Crt_StringByteSize[(CHAR_BIT == 8) ? 1 : -1];

#include "windows_runtime_layouts.h"
