#ifndef IGNITION_CRT_SEH_H
#define IGNITION_CRT_SEH_H
#include <windows.h>
#include <stddef.h>

typedef char Crt_SehPointerSize[(sizeof(void *) == 4) ? 1 : -1];
typedef char Crt_SehFlagsOffset[(offsetof(EXCEPTION_RECORD, ExceptionFlags) == 4) ? 1 : -1];
int __cdecl Crt_SehCollisionHandler(const volatile EXCEPTION_RECORD *exception,
    void *establisher_frame, CONTEXT *context, void **dispatcher);

/* Native registration views used by the unwind query, not historical typedefs. */
/* Funclet pointer widths only; native callers supply the application EBP. */
typedef int (__cdecl *CrtSehFilter)(void);
typedef void (__cdecl *CrtSehHandler)(void);
typedef struct CrtSehScopeEntry {
    int enclosing_level;
    CrtSehFilter filter;
    CrtSehHandler handler;
} CrtSehScopeEntry;
typedef char Crt_SehScopeEntrySize[(sizeof(CrtSehScopeEntry) == 12) ? 1 : -1];
typedef char Crt_SehScopeFilter[(offsetof(CrtSehScopeEntry, filter) == 4) ? 1 : -1];
typedef char Crt_SehScopeHandler[(offsetof(CrtSehScopeEntry, handler) == 8) ? 1 : -1];
typedef struct CrtSehRegistration {
    void *previous;
    void *handler;
    CrtSehScopeEntry *scope_table;
    int try_level;
} CrtSehRegistration;
typedef struct CrtSehLocalUnwindFrame {
    void *previous;
    void *handler;
    int enclosing_level;
    CrtSehRegistration *registration;
} CrtSehLocalUnwindFrame;
typedef char Crt_SehRegistrationLevel[(offsetof(CrtSehRegistration, try_level) == 12) ? 1 : -1];
typedef char Crt_SehLocalRegistration[(offsetof(CrtSehLocalUnwindFrame, registration) == 12) ? 1 : -1];
typedef char Crt_SehLocalLevel[(offsetof(CrtSehLocalUnwindFrame, enclosing_level) == 8) ? 1 : -1];
typedef char Crt_SehLocalHandler[(offsetof(CrtSehLocalUnwindFrame, handler) == 4) ? 1 : -1];
void __cdecl Crt_SehGlobalUnwind(void *registration);
int __cdecl Crt_SehIsLocalUnwind(void);

typedef struct CrtSehNotification {
    DWORD signature;
    void *destination;
    DWORD frame_argument;
    void *frame;
} CrtSehNotification;
typedef char Crt_SehNotificationSize[(sizeof(CrtSehNotification) == 16) ? 1 : -1];
typedef char Crt_SehNotificationDestination[(offsetof(CrtSehNotification, destination) == 4) ? 1 : -1];
typedef char Crt_SehNotificationArgument[(offsetof(CrtSehNotification, frame_argument) == 8) ? 1 : -1];
typedef char Crt_SehNotificationFrame[(offsetof(CrtSehNotification, frame) == 12) ? 1 : -1];
extern volatile CrtSehNotification g_crtSehNotification;
/* Private funclet ABI: incoming EBP addresses the application's saved frame. */
void __cdecl _local_unwind2(CrtSehRegistration *registration, int stop_level);
/* Private EAX/EBP inputs; consumes one pushed marker with RET4, not a C call. */
void __cdecl Crt_SehNotifyFromEbp(void);
int __cdecl _except_handler3(EXCEPTION_RECORD *exception,
    CrtSehRegistration *registration, CONTEXT *context, void *dispatcher);
void __stdcall Crt_SehUnwindFrame(void *descriptor);
#endif
