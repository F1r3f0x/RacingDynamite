#ifndef IGNITION_LOG_H
#define IGNITION_LOG_H

#include <stdint.h>
#include <stdio.h>

/*
 * Authentic 1997 MSVC CRT stdio mapping:
 * __iob is the array of 32-byte _iobuf structures where _iob[1] is stdout.
 * Modern MinGW headers default to UCRT __acrt_iob_func(1); override to match
 * authentic MSVC binary layout (&_iob[1] == _iob + 32).
 */
#undef _iob
#undef stdout
extern FILE _iob[];
#define stdout (&_iob[1])

extern char volatile g_logFileName[32]; /* VA 0x004BAB88 */
extern uint8_t volatile g_logActive; /* VA 0x004BAC88 */
extern uint8_t volatile g_logEchoToStdout; /* VA 0x004BAC89 */
extern uint8_t volatile g_logWriteToFile; /* VA 0x004BAC8A */
extern FILE * volatile g_logFileHandle; /* VA 0x0063C688 */

void Log_SetFileName(const char *filename);
int32_t Log_Init(void);
int32_t Log_Shutdown(void);
int32_t Log_Printf(const char *format, ...);

#endif /* IGNITION_LOG_H */
