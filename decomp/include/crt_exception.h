#ifndef IGNITION_CRT_EXCEPTION_H
#define IGNITION_CRT_EXCEPTION_H

#include "crt_float_reset.h"
#include <signal.h>

typedef void (__cdecl *CrtExceptionHandler)(int signal_number);
typedef void (__cdecl *CrtFloatingExceptionHandler)(int signal_number, int floating_code);

typedef struct CrtExceptionAction {
    DWORD exception_code;
    int signal_number;
    CrtExceptionHandler action;
} CrtExceptionAction;

/* The terminal lookup aliases the first three scalar cells as an eleventh
 * record. This is a storage view of the observed overread, not an extra action. */
typedef struct CrtExceptionFields {
    CrtExceptionAction actions[10];
    int first_floating;
    int floating_count;
    int action_count;
    int floating_code;
} CrtExceptionFields;

typedef struct CrtExceptionProbe {
    CrtExceptionAction records[11];
    int floating_code;
} CrtExceptionProbe;

typedef union CrtExceptionState {
    CrtExceptionFields fields;
    CrtExceptionProbe probe;
} CrtExceptionState;

extern CrtExceptionState g_crtExceptionState;
int __cdecl Crt_FilterStartupException(DWORD code, EXCEPTION_POINTERS *information);
CrtExceptionAction *__cdecl Crt_FindExceptionAction(DWORD code);

typedef char Crt_ExceptionActionSize[(sizeof(CrtExceptionAction) == 12) ? 1 : -1];
typedef char Crt_ExceptionCodeOffset[(offsetof(CrtExceptionAction, exception_code) == 0) ? 1 : -1];
typedef char Crt_ExceptionSignalOffset[(offsetof(CrtExceptionAction, signal_number) == 4) ? 1 : -1];
typedef char Crt_ExceptionCallbackOffset[(offsetof(CrtExceptionAction, action) == 8) ? 1 : -1];
typedef char Crt_ExceptionStateSize[(sizeof(CrtExceptionState) == 136) ? 1 : -1];
typedef char Crt_ExceptionProbeSize[(sizeof(((CrtExceptionState *)0)->probe) == 136) ? 1 : -1];
typedef char Crt_ExceptionTableOffset[(offsetof(CrtExceptionFields, actions) == 0) ? 1 : -1];
typedef char Crt_ExceptionFirstOffset[(offsetof(CrtExceptionFields, first_floating) == 120) ? 1 : -1];
typedef char Crt_ExceptionCountOffset[(offsetof(CrtExceptionFields, floating_count) == 124) ? 1 : -1];
typedef char Crt_ExceptionTableCountOffset[(offsetof(CrtExceptionFields, action_count) == 128) ? 1 : -1];
typedef char Crt_ExceptionCodeCellOffset[(offsetof(CrtExceptionFields, floating_code) == 132) ? 1 : -1];
typedef char Crt_ExceptionTerminalAlias[(10 * sizeof(CrtExceptionAction) == offsetof(CrtExceptionFields, first_floating)) ? 1 : -1];
typedef char Crt_ExceptionProbeCodeCell[(offsetof(CrtExceptionProbe, floating_code) == 132) ? 1 : -1];

#endif
