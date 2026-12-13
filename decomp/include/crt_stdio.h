#ifndef IGNITION_CRT_STDIO_H
#define IGNITION_CRT_STDIO_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <windows.h>

typedef struct CrtLowIoDescriptor {
    HANDLE native_handle;
    uint8_t flags;
    uint8_t pipe_lookahead;
    uint8_t reserved[2];
} CrtLowIoDescriptor;

typedef char Crt_StdioPointerSize[(sizeof(void *) == 4) ? 1 : -1];
typedef char Crt_StdioFileSize[(sizeof(FILE) == 32) ? 1 : -1];
typedef char Crt_StdioPtrOffset[(offsetof(FILE, _ptr) == 0) ? 1 : -1];
typedef char Crt_StdioCountOffset[(offsetof(FILE, _cnt) == 4) ? 1 : -1];
typedef char Crt_StdioBaseOffset[(offsetof(FILE, _base) == 8) ? 1 : -1];
typedef char Crt_StdioFlagOffset[(offsetof(FILE, _flag) == 12) ? 1 : -1];
typedef char Crt_StdioFileOffset[(offsetof(FILE, _file) == 16) ? 1 : -1];
typedef char Crt_StdioCharOffset[(offsetof(FILE, _charbuf) == 20) ? 1 : -1];
typedef char Crt_StdioBufferSizeOffset[(offsetof(FILE, _bufsiz) == 24) ? 1 : -1];
typedef char Crt_StdioTemporaryOffset[(offsetof(FILE, _tmpfname) == 28) ? 1 : -1];
typedef char Crt_LowIoSize[(sizeof(CrtLowIoDescriptor) == 8) ? 1 : -1];
typedef char Crt_LowIoHandleOffset[(offsetof(CrtLowIoDescriptor, native_handle) == 0) ? 1 : -1];
typedef char Crt_LowIoFlagsOffset[(offsetof(CrtLowIoDescriptor, flags) == 4) ? 1 : -1];
typedef char Crt_LowIoLookaheadOffset[(offsetof(CrtLowIoDescriptor, pipe_lookahead) == 5) ? 1 : -1];
typedef char Crt_LowIoReservedOffset[(offsetof(CrtLowIoDescriptor, reserved) == 6) ? 1 : -1];
typedef char Crt_IoStartupSize[(sizeof(STARTUPINFOA) == 68) ? 1 : -1];
typedef char Crt_IoStartupCountOffset[(offsetof(STARTUPINFOA, cbReserved2) == 50) ? 1 : -1];
typedef char Crt_IoStartupDataOffset[(offsetof(STARTUPINFOA, lpReserved2) == 52) ? 1 : -1];

extern char g_crtStdinBuffer[4096];
extern FILE _iob[20];
extern int32_t volatile g_crtStreamCount;
extern FILE ** volatile g_crtStreamTable;
extern CrtLowIoDescriptor * volatile g_crtIoBlocks[64];
extern int32_t volatile g_crtIoCapacity;
extern uint8_t volatile g_crtExitReturns;

void __cdecl _freebuf(FILE *stream);
int Crt_FlushBuffer(FILE *stream);
#ifdef __cplusplus
extern "C" {
#endif
int __cdecl _commit(int file);
#ifdef __cplusplus
}
#endif
int __cdecl _fcloseall(void);
int __cdecl _flushall(void);
int Crt_FlushStreamTable(int mode);
void Crt_InitStreamTable(void);
void Crt_TerminateStreams(void);
FILE *__cdecl _getstream(void);
void __cdecl _ioinit(void);

#endif
