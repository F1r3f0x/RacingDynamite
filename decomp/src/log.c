/**
 * @file log.c
 * @brief Authentic Windows Diagnostic Logging Subsystem
 */

#include "log.h"
#include <stdarg.h>
#include <string.h>
#include "lisa_lookup_paths.h"

typedef char LogFileLayoutMustBe32Bytes[(sizeof(FILE) == 32) ? 1 : -1];

char volatile g_logFileName[32] = "Default.fil"; /* VA 0x004BAB88 */
uint8_t volatile g_logActive = 0; /* VA 0x004BAC88 */
uint8_t volatile g_logEchoToStdout = 0; /* VA 0x004BAC89 */
uint8_t volatile g_logWriteToFile = 0; /* VA 0x004BAC8A */
extern FILE * volatile g_logFileHandle; /* VA 0x0063C688 */
#pragma data_seg(".MHEAD$R4")
char g_logStringFormat[] = "%s"; /* VA 0x004920E8 */
#pragma data_seg()

/*
 * @original Log_Init (IGN_WIN.EXE @ 0x0045B550, unknown original source)
 * @fidelity EXACT
 */
int32_t Log_Init(void) {
    FILE *handle;

    g_logActive = 1;
    g_logFileHandle = NULL;
    if (g_logWriteToFile == 1) {
        handle = fopen((const char *)g_logFileName, IGNITION_FILE_WRITE_MODE);
        g_logFileHandle = handle;
        if (handle == NULL) {
            return 0;
        }
    }
    return 1;
}

/*
 * @original Log_Shutdown (IGN_WIN.EXE @ 0x0045B590, unknown original source)
 * @fidelity EXACT
 */
int32_t Log_Shutdown(void) {
    FILE *handle;
    g_logActive = 0;
    handle = g_logFileHandle;
    if (handle != NULL) {
        if (fclose(handle) != 0) {
            return 0;
        }
    }
    return 1;
}

/*
 * @original Log_Printf (IGN_WIN.EXE @ 0x0045B5C0, unknown original source)
 * @fidelity EXACT
 */
int32_t Log_Printf(const char *format, ...) {
    char buffer[200];
    va_list ap;
    FILE *handle;

    if (g_logActive == 0) {
        return 0;
    }

    va_start(ap, format);
    vsprintf(buffer, format, ap);
    va_end(ap);

    if (g_logEchoToStdout == 1) {
        printf(g_logStringFormat, buffer);
        fflush(stdout);
    }

    if (g_logWriteToFile == 1) {
        handle = g_logFileHandle;
        if (handle == NULL) {
            handle = fopen((const char *)g_logFileName, IGNITION_FILE_WRITE_MODE);
            g_logFileHandle = handle;
            if (handle == NULL) {
                return 0;
            }
        }
    } else {
        handle = g_logFileHandle;
    }

    if (g_logWriteToFile == 1) {
        g_logFileHandle = handle;
        fprintf(handle, g_logStringFormat, buffer);
        fflush(g_logFileHandle);
    } else {
        g_logFileHandle = handle;
    }

    return 1;
}

/*
 * @original Log_SetFileName (IGN_WIN.EXE @ 0x0045B520, unknown original source)
 * @fidelity EXACT
 */
void Log_SetFileName(const char *filename) {
    strcpy((char *)g_logFileName, filename);
}
