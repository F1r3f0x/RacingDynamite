/* Compiler-only ABI checks retained from retired CRT source owners. */
#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <float.h>
#include <limits.h>
#include "crt_87_exception.h"
#include "crt_arithmetic.h"
#include "crt_binary_math.h"
#include "crt_calendar.h"
#include "crt_classifier_data.h"
#include "crt_collation.h"
#include "crt_environment.h"
#include "crt_environment_block.h"
#include "crt_exception.h"
#include "crt_exit.h"
#include "crt_extended_arithmetic.h"
#include "crt_extended_scale.h"
#include "crt_fdiv.h"
#include "crt_float_convert.h"
#include "crt_float_env.h"
#include "crt_float_format.h"
#include "crt_float_input.h"
#include "crt_float_output.h"
#include "crt_float_raw.h"
#include "crt_float_reset.h"
#include "crt_float_to_integer.h"
#include "crt_fmod.h"
#include "crt_fmod_entry.h"
#include "crt_fp_exception.h"
#include "crt_fp_status_raise.h"
#include "crt_integer_input.h"
#include "crt_intrinsic_dispatch.h"
#include "crt_inverse_trig.h"
#include "crt_inverse_trig_entry.h"
#include "crt_locale.h"
#include "crt_long_double_input.h"
#include "crt_math_error.h"
#include "crt_memory_move.h"
#include "crt_multibyte_setup.h"
#include "crt_pow_special.h"
#include "crt_power_kernel.h"
#include "crt_runtime_error.h"
#include "crt_seh.h"
#include "crt_small_block.h"
#include "crt_startup_scope.h"
#include "crt_stdio.h"
#include "crt_wide_output.h"
#include "crt_wide_string.h"

/* ABI declarations from decomp/src/crt_arguments.c; no definitions. */
extern char * volatile g_crtStartupCommandLine;
extern char g_crtExecutablePath[260];
typedef char Crt_ArgumentPointerWidth[(sizeof(char *) == 4) ? 1 : -1];
typedef char Crt_ArgumentCountWidth[(sizeof(int) == 4) ? 1 : -1];

/* ABI declarations from decomp/src/crt_bounded_copy.c; no definitions. */
typedef unsigned long CrtCopyWord;
typedef char Crt_CopyWordSize[(sizeof(CrtCopyWord) == 4) ? 1 : -1];
enum {
    CRT_COPY_COUNT_ENTRY = 3 * sizeof(void *),
    CRT_COPY_DEST_SAVED = 4 * sizeof(void *),
    CRT_COPY_SOURCE_SAVED = 5 * sizeof(void *),
    CRT_COPY_DEST_EDI = 2 * sizeof(void *),
    CRT_COPY_WORD_BYTES = sizeof(CrtCopyWord)
};
typedef char Crt_CopyPointerSize[(sizeof(void *) == 4) ? 1 : -1];
typedef struct CrtCountFrame {
    unsigned int saved_edi, saved_esi, return_address;
    const char *source;
    int count;
} CrtCountFrame;
enum { CRT_COUNT_ARGUMENT = offsetof(CrtCountFrame, count) };
typedef char CrtCountFrameCheck0[(sizeof(CrtCountFrame) == 20) ? 1 : -1];
typedef char CrtCountFrameCheck1[(sizeof(int) == 4) ? 1 : -1];
typedef char CrtCountFrameCheck2[(sizeof(void *) == 4) ? 1 : -1];
typedef char CrtCountFrameComplete[(offsetof(CrtCountFrame, saved_edi) == 0 && offsetof(CrtCountFrame, saved_esi) == 4 && offsetof(CrtCountFrame, return_address) == 8 && offsetof(CrtCountFrame, source) == 12 && CRT_COUNT_ARGUMENT == 16) ? 1 : -1];

/* ABI declarations from decomp/src/crt_collation.c; no definitions. */
extern const char g_crtStringTypeEmptyA[1];
extern const wchar_t g_crtStringTypeEmptyW[1];
typedef struct CrtWideCompareFrame {
    unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
    char *left_buffer;
    int left_required;
    unsigned int return_address;
    LCID locale;
    DWORD flags;
    const wchar_t *left;
    int left_count;
    const wchar_t *right;
    int right_count;
    UINT code_page;
} CrtWideCompareFrame;
enum {
    WC_LOCAL_BYTES = 8,
    WC_LEFT_BUFFER = offsetof(CrtWideCompareFrame, left_buffer),
    WC_LEFT_REQUIRED = offsetof(CrtWideCompareFrame, left_required),
    WC_LOCALE = offsetof(CrtWideCompareFrame, locale),
    WC_FLAGS = offsetof(CrtWideCompareFrame, flags),
    WC_LEFT = offsetof(CrtWideCompareFrame, left),
    WC_LEFT_COUNT = offsetof(CrtWideCompareFrame, left_count),
    WC_RIGHT = offsetof(CrtWideCompareFrame, right),
    WC_RIGHT_COUNT = offsetof(CrtWideCompareFrame, right_count),
    WC_CODE_PAGE = offsetof(CrtWideCompareFrame, code_page)
};
typedef char Crt_WideCompareFrameSize[(sizeof(CrtWideCompareFrame) == 56) ? 1 : -1];
typedef char Crt_WideCompareLeftBuffer[(WC_LEFT_BUFFER == 16) ? 1 : -1];
typedef char Crt_WideCompareLeftRequired[(WC_LEFT_REQUIRED == 20) ? 1 : -1];
typedef char Crt_WideCompareArguments[(WC_LOCALE == 28 && WC_FLAGS == 32 &&
    WC_LEFT == 36 && WC_LEFT_COUNT == 40 && WC_RIGHT == 44 &&
    WC_RIGHT_COUNT == 48 && WC_CODE_PAGE == 52) ? 1 : -1];

/* ABI declarations from decomp/src/crt_environment_update.c; no definitions. */
typedef char Crt_EnvironmentPointerWidth[(sizeof(char *) == 4) ? 1 : -1];

/* ABI declarations from decomp/src/crt_exit.c; no definitions. */
extern CrtExitCallback g_crtPreTerminationBegin[1];
extern CrtExitCallback g_crtPreTerminationEnd[1];
extern CrtExitCallback g_crtTerminationBegin[1];
extern CrtExitCallback g_crtTerminationEnd[1];
typedef char Crt_PreTerminationBeginSize[(sizeof(g_crtPreTerminationBegin) == 4) ? 1 : -1];
typedef char Crt_PreTerminationEndSize[(sizeof(g_crtPreTerminationEnd) == 4) ? 1 : -1];
typedef char Crt_TerminationBeginSize[(sizeof(g_crtTerminationBegin) == 4) ? 1 : -1];
typedef char Crt_TerminationEndSize[(sizeof(g_crtTerminationEnd) == 4) ? 1 : -1];

/* ABI declarations from decomp/src/crt_fdiv_probe.c; no definitions. */
typedef struct CrtFdivBinary64 {
    unsigned long low;
    unsigned long high;
} CrtFdivBinary64;
typedef char Crt_FdivWordWidth[(sizeof(unsigned long) == 4) ? 1 : -1];
typedef char Crt_FdivValueWidth[(sizeof(CrtFdivBinary64) == 8) ? 1 : -1];

/* ABI declarations from decomp/src/crt_float_convert.c; no definitions. */
typedef struct CrtCarryFrame {
    unsigned int saved_esi, return_address;
    CrtMantissaWord left, right;
    CrtMantissaWord *result;
} CrtCarryFrame;
enum {
    CRT_CARRY_LEFT = offsetof(CrtCarryFrame, left),
    CRT_CARRY_RIGHT = offsetof(CrtCarryFrame, right),
    CRT_CARRY_RESULT = offsetof(CrtCarryFrame, result)
};
typedef char CrtCarryFrameCheck0[(sizeof(CrtCarryFrame) == 20) ? 1 : -1];
typedef char CrtCarryFrameCheck1[(sizeof(CrtMantissaWord) == 4 && sizeof(void *) == 4) ? 1 : -1];
typedef char CrtCarryFrameCheck2[(offsetof(CrtCarryFrame, saved_esi) == 0 && offsetof(CrtCarryFrame, return_address) == 4) ? 1 : -1];
typedef char CrtCarryFrameCheck3[(CRT_CARRY_LEFT == 8 && CRT_CARRY_RIGHT == 12 && CRT_CARRY_RESULT == 16) ? 1 : -1];

/* ABI declarations from decomp/src/crt_float_format.c; no definitions. */
extern uint8_t volatile g_crtFloatGeneralMode;
typedef char Crt_FloatFormatModeSize[(sizeof(g_crtFloatGeneralMode) == 1) ? 1 : -1];
typedef struct CrtFloatingBits {
    uint32_t low;
    uint32_t high;
} CrtFloatingBits;
extern CrtFloatingDigits * volatile g_crtGeneralDigits;
extern int32_t volatile g_crtGeneralExponent;
extern uint8_t volatile g_crtGeneralRounded;
typedef char Crt_FloatingBitsSize[(sizeof(CrtFloatingBits) == 8) ? 1 : -1];
typedef char Crt_FloatingBitsLowOffset[(offsetof(CrtFloatingBits, low) == 0) ? 1 : -1];
typedef char Crt_FloatingBitsHighOffset[(offsetof(CrtFloatingBits, high) == 4) ? 1 : -1];
typedef char Crt_FloatingDigitsSize[(sizeof(CrtFloatingDigits) == 16) ? 1 : -1];
typedef char Crt_FloatingSignOffset[(offsetof(CrtFloatingDigits, sign) == 0) ? 1 : -1];
typedef char Crt_FloatingPointOffset[(offsetof(CrtFloatingDigits, decimal_point) == 4) ? 1 : -1];
typedef char Crt_FloatingStatusOffset[(offsetof(CrtFloatingDigits, status) == 8) ? 1 : -1];
typedef char Crt_FloatingMantissaOffset[(offsetof(CrtFloatingDigits, mantissa) == 12) ? 1 : -1];
typedef char Crt_GeneralDigitsPointerSize[(sizeof(g_crtGeneralDigits) == 4) ? 1 : -1];
typedef char Crt_GeneralExponentSize[(sizeof(g_crtGeneralExponent) == 4) ? 1 : -1];
typedef char Crt_GeneralRoundedSize[(sizeof(g_crtGeneralRounded) == 1) ? 1 : -1];

/* ABI declarations from decomp/src/crt_fp_exception.c; no definitions. */
#pragma pack(push,4)
typedef struct CrtFpResultFrame {
    unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
    CrtBinary64Words fraction;
    int power;
    void *return_address;
    unsigned int flags;
    double *value;
    unsigned int control;
} CrtFpResultFrame;
#pragma pack(pop)
typedef char CrtFpResultFrameSize[(sizeof(CrtFpResultFrame)==44)?1:-1];
typedef char CrtFpResultLocals[(offsetof(CrtFpResultFrame,fraction)==16 && offsetof(CrtFpResultFrame,power)==24 && offsetof(CrtFpResultFrame,return_address)==28)?1:-1];
typedef char CrtFpResultArguments[(offsetof(CrtFpResultFrame,flags)==32 && offsetof(CrtFpResultFrame,value)==36 && offsetof(CrtFpResultFrame,control)==40)?1:-1];
typedef char CrtFpBridgeSdkFlagsSize[(sizeof(_FPIEEE_EXCEPTION_FLAGS)==4 && sizeof(_FPIEEE_EXCEPTION_FLAGS)==sizeof(CrtFpExceptionFlags))?1:-1];
typedef char CrtFpBridgeSdkFlagsOffsets[(offsetof(_FPIEEE_RECORD,Cause)==4 && offsetof(_FPIEEE_RECORD,Enable)==8 && offsetof(_FPIEEE_RECORD,Status)==12)?1:-1];

/* ABI declarations from decomp/src/crt_locale.c; no definitions. */
extern uint16_t *g_crtCharacterClass;
extern uint16_t g_crtCharacterTypes[257];
extern int32_t g_crtMultibyteMax;
extern char g_crtDecimalPoint;
extern int32_t g_crtCtypeLocale;
extern uint32_t g_crtLocaleCodePage;
typedef char Crt_LocaleTableSize[(sizeof(g_crtCharacterTypes) == 514) ? 1 : -1];
typedef char Crt_LocaleClassCellSize[(sizeof(g_crtCharacterClass) == 4) ? 1 : -1];
typedef char Crt_LocaleSelectorSize[(sizeof(g_crtCtypeLocale) == 4) ? 1 : -1];
typedef char Crt_LocaleMaxSize[(sizeof(g_crtMultibyteMax) == 4) ? 1 : -1];
typedef char Crt_LocaleCodePageSize[(sizeof(g_crtLocaleCodePage) == 4) ? 1 : -1];
typedef char Crt_LocaleDecimalPointSize[(sizeof(g_crtDecimalPoint) == 1) ? 1 : -1];
extern int32_t g_crtWideStringTypeBackend;
extern int32_t g_crtStringTypeBackend;
typedef char Crt_StringTypeBackendSize[(sizeof(g_crtStringTypeBackend) == 4) ? 1 : -1];
typedef char Crt_WideStringTypeBackendSize[(sizeof(g_crtWideStringTypeBackend) == 4) ? 1 : -1];

/* ABI declarations from decomp/src/crt_locale_mapping.c; no definitions. */
extern const char g_crtStringTypeEmptyA[1];
extern const wchar_t g_crtStringTypeEmptyW[1];
extern int g_crtLocaleMapBackend;
typedef char Crt_LocaleMapBackendSize[(sizeof(g_crtLocaleMapBackend) == 4) ? 1 : -1];
typedef struct CrtMapFrame {
    unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx, return_address;
    LCID locale;
    DWORD flags;
    const void *source;
    int source_count;
    void *destination;
    int destination_count;
    UINT code_page;
} CrtMapFrame;
enum {
    MAP_LOCALE = offsetof(CrtMapFrame, locale),
    MAP_FLAGS = offsetof(CrtMapFrame, flags),
    MAP_SOURCE = offsetof(CrtMapFrame, source),
    MAP_COUNT = offsetof(CrtMapFrame, source_count),
    MAP_DESTINATION = offsetof(CrtMapFrame, destination),
    MAP_CAPACITY = offsetof(CrtMapFrame, destination_count),
    MAP_CODE_PAGE = offsetof(CrtMapFrame, code_page)
};
typedef char Crt_MapFrameSize[(sizeof(CrtMapFrame) == 48) ? 1 : -1];
typedef char Crt_MapWideSize[(sizeof(wchar_t) == 2) ? 1 : -1];
typedef char Crt_MapFrameArguments[(MAP_LOCALE == 20 && MAP_FLAGS == 24 &&
    MAP_SOURCE == 28 && MAP_COUNT == 32 && MAP_DESTINATION == 36 &&
    MAP_CAPACITY == 40 && MAP_CODE_PAGE == 44) ? 1 : -1];

/* ABI declarations from decomp/src/crt_multibyte.c; no definitions. */
extern uint8_t g_crtMultibyteTypes[257];
typedef char Crt_MultibyteTableSize[(sizeof(g_crtMultibyteTypes) == 257) ? 1 : -1];

/* ABI declarations from decomp/src/crt_multibyte_setup.c; no definitions. */
extern CrtMultibyteCodePage g_crtMultibyteCodePages[5];
typedef char Crt_MbTableSize[(sizeof(g_crtMultibyteCodePages) == 240) ? 1 : -1];
typedef char Crt_MbCPInfoSize[(sizeof(CPINFO) == 20) ? 1 : -1];
typedef char Crt_MbCPInfoLeadOffset[(offsetof(CPINFO, LeadByte) == 6) ? 1 : -1];

/* ABI declarations from decomp/src/crt_startup.c; no definitions. */
extern char * volatile g_crtStartupCommandLine;
typedef char Crt_StartupInfoSize[(sizeof(STARTUPINFOA) == 68) ? 1 : -1];
typedef char Crt_StartupFlagsOffset[(offsetof(STARTUPINFOA, dwFlags) == 44) ? 1 : -1];
typedef char Crt_StartupShowOffset[(offsetof(STARTUPINFOA, wShowWindow) == 48) ? 1 : -1];
typedef void (__cdecl *CrtStartupInitializer)(void);
typedef char Crt_StartupInitializerPointerSize[(sizeof(CrtStartupInitializer) == 4) ? 1 : -1];
extern unsigned int _except_list;
typedef char Crt_FpLinkageWordSize[(sizeof(int) == 4) ? 1 : -1];

/* ABI declarations from decomp/src/crt_stdio.c; no definitions. */
extern char g_crtStdinBuffer[4096];
extern CrtLowIoDescriptor * volatile g_crtIoBlocks[64];
typedef char Crt_StdinBufferSize[(sizeof(g_crtStdinBuffer) == 4096) ? 1 : -1];
typedef char Crt_IobArraySize[(sizeof(_iob) == 640) ? 1 : -1];
typedef char Crt_LowIoBlockTableSize[(sizeof(g_crtIoBlocks) == 256) ? 1 : -1];
typedef char Crt_LowIoStartupSize[(sizeof(STARTUPINFOA) == 68) ? 1 : -1];
typedef char Crt_LowIoStartupReservedSizeOffset[(offsetof(STARTUPINFOA, cbReserved2) == 50) ? 1 : -1];
typedef char Crt_LowIoStartupReservedPointerOffset[(offsetof(STARTUPINFOA, lpReserved2) == 52) ? 1 : -1];
typedef struct CrtSeekWords {
    DWORD low;
    LONG high;
} CrtSeekWords;
typedef union CrtSeekPosition {
    __int64 whole;
    CrtSeekWords words;
} CrtSeekPosition;
typedef char Crt_SeekPositionSize[(sizeof(CrtSeekPosition) == 8) ? 1 : -1];
typedef char Crt_SeekWordsSize[(sizeof(CrtSeekWords) == 8) ? 1 : -1];
typedef char Crt_SeekPositionHighOffset[(offsetof(CrtSeekWords, high) == 4) ? 1 : -1];
typedef char Crt_SeekPositionWordsOffset[(offsetof(CrtSeekPosition, words) == 0) ? 1 : -1];
typedef struct CrtOsErrorEntry {
    unsigned long system_error;
    int crt_error;
} CrtOsErrorEntry;
typedef char Crt_OsErrorEntrySize[(sizeof(CrtOsErrorEntry) == 8) ? 1 : -1];
typedef char Crt_OsErrorValueOffset[(offsetof(CrtOsErrorEntry, crt_error) == 4) ? 1 : -1];
extern CrtOsErrorEntry g_crtOsErrorMap[45];
typedef char Crt_OsErrorMapSize[(sizeof(g_crtOsErrorMap) == 360) ? 1 : -1];
extern FILE _iob[20];
extern volatile unsigned int g_crtStreamActivityCount;
typedef char Crt_StreamActivityCounterSize[(sizeof(g_crtStreamActivityCount) == 4) ? 1 : -1];
extern int g_crtDefaultCommitFlags;
typedef char Crt_DefaultCommitFlagsSize[(sizeof(g_crtDefaultCommitFlags) == 4) ? 1 : -1];
extern int g_crtDefaultFileMode;
extern int g_crtPermissionMask;
typedef char Crt_DefaultFileModeSize[(sizeof(g_crtDefaultFileMode) == 4) ? 1 : -1];
typedef char Crt_PermissionMaskSize[(sizeof(g_crtPermissionMask) == 4) ? 1 : -1];
typedef char Crt_OpenSecuritySize[(sizeof(SECURITY_ATTRIBUTES) == 12) ? 1 : -1];
typedef char Crt_OpenSecurityLengthOffset[(offsetof(SECURITY_ATTRIBUTES, nLength) == 0) ? 1 : -1];
typedef char Crt_OpenSecurityDescriptorOffset[(offsetof(SECURITY_ATTRIBUTES, lpSecurityDescriptor) == 4) ? 1 : -1];
typedef char Crt_OpenSecurityInheritOffset[(offsetof(SECURITY_ATTRIBUTES, bInheritHandle) == 8) ? 1 : -1];
extern int g_crtApplicationType;
typedef char Crt_ApplicationTypeSize[(sizeof(g_crtApplicationType) == 4) ? 1 : -1];
extern CrtLowIoDescriptor g_crtInvalidIoDescriptor;
extern char *g_crtTemporaryStreamBuffers[2];
typedef char Crt_InvalidIoDescriptorSize[(sizeof(g_crtInvalidIoDescriptor) == 8) ? 1 : -1];
typedef char Crt_TemporaryStreamBufferTableSize[(sizeof(g_crtTemporaryStreamBuffers) == 8) ? 1 : -1];
typedef char Crt_BlockIoSizeType[(sizeof(size_t) == 4) ? 1 : -1];
extern CrtOsErrorEntry g_crtOsErrorMap[45];
extern int g_crtDefaultCommitFlags;
