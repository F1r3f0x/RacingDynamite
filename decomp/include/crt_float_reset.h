#ifndef IGNITION_CRT_FLOAT_RESET_H
#define IGNITION_CRT_FLOAT_RESET_H

#include <windows.h>
#include <stddef.h>
#include "crt_float_env.h"

extern EXCEPTION_POINTERS *g_crtExceptionPointers;
void __cdecl _fpreset(void);

typedef char Crt_ResetInformationSize[(sizeof(EXCEPTION_POINTERS) == 8) ? 1 : -1];
typedef char Crt_ResetContextPointerOffset[(offsetof(EXCEPTION_POINTERS, ContextRecord) == 4) ? 1 : -1];
typedef char Crt_ResetContextFlagsOffset[(offsetof(CONTEXT, ContextFlags) == 0) ? 1 : -1];
typedef char Crt_ResetFloatSaveOffset[(offsetof(CONTEXT, FloatSave) == 0x1c) ? 1 : -1];
typedef char Crt_ResetStatusOffset[(offsetof(CONTEXT, FloatSave) + offsetof(FLOATING_SAVE_AREA, StatusWord) == 0x20) ? 1 : -1];
typedef char Crt_ResetTagOffset[(offsetof(CONTEXT, FloatSave) + offsetof(FLOATING_SAVE_AREA, TagWord) == 0x24) ? 1 : -1];
typedef char Crt_ResetStatusWidth[(sizeof(((FLOATING_SAVE_AREA *)0)->StatusWord) == 4) ? 1 : -1];
typedef char Crt_ResetTagWidth[(sizeof(((FLOATING_SAVE_AREA *)0)->TagWord) == 4) ? 1 : -1];
typedef char Crt_ResetFloatingAreaSize[(sizeof(FLOATING_SAVE_AREA) == 112) ? 1 : -1];
typedef char Crt_ResetContextSize[(sizeof(CONTEXT) == 204) ? 1 : -1];
typedef char Crt_ResetFloatingFlag[(CONTEXT_FLOATING_POINT == 0x00010008) ? 1 : -1];

#endif
