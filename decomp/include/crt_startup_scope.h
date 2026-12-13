#ifndef IGNITION_CRT_STARTUP_SCOPE_H
#define IGNITION_CRT_STARTUP_SCOPE_H
#include <windows.h>
#include <stddef.h>
#include <stdint.h>
/* Code-address fields only; these are private borrowed-frame entries. */
typedef struct CrtStartupScopeRecord {
    int32_t enclosing;
    const unsigned char *filter;
    const unsigned char *handler;
} CrtStartupScopeRecord;
enum { CRT_STARTUP_FILTER = 339, CRT_STARTUP_HANDLER = 366, CRT_STARTUP_CODE_BYTES = 404 };
extern const CrtStartupScopeRecord g_crtStartupScope;
/* Existing112 bytes below EBP, including the16-byte registration record. */
typedef struct CrtStartupNativeFrame {
    STARTUPINFOA startup;
    unsigned char transient[12];
    DWORD code; /* Avoid EXCPT.H's exception_code macro. */
    DWORD transient_word;
    void *saved_stack;
    EXCEPTION_POINTERS *information;
    void *previous;
    void *handler;
    const CrtStartupScopeRecord *scope;
    int32_t level;
} CrtStartupNativeFrame;
typedef char Crt_StartupScopeSize[(sizeof(CrtStartupScopeRecord)==12)?1:-1];
typedef char Crt_StartupScopeFields[(offsetof(CrtStartupScopeRecord,enclosing)==0&&offsetof(CrtStartupScopeRecord,filter)==4&&offsetof(CrtStartupScopeRecord,handler)==8)?1:-1];
typedef char Crt_StartupNativeFrameSize[(sizeof(CrtStartupNativeFrame)==112)?1:-1];
typedef char Crt_StartupNativeFrameFields[(offsetof(CrtStartupNativeFrame,startup)==0&&offsetof(CrtStartupNativeFrame,transient)==68&&offsetof(CrtStartupNativeFrame,code)==80&&offsetof(CrtStartupNativeFrame,saved_stack)==88&&offsetof(CrtStartupNativeFrame,information)==92&&offsetof(CrtStartupNativeFrame,previous)==96&&offsetof(CrtStartupNativeFrame,handler)==100&&offsetof(CrtStartupNativeFrame,scope)==104&&offsetof(CrtStartupNativeFrame,level)==108)?1:-1];
#endif
