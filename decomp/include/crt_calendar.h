#ifndef IGNITION_CRT_CALENDAR_H
#define IGNITION_CRT_CALENDAR_H
#include <time.h>
#include <stddef.h>
#include <windows.h>

extern long g_crtTimezone;
extern char g_crtStandardTimezoneName[64], g_crtDaylightTimezoneName[64];
extern char *g_crtTimezoneNames[2], *g_crtCachedTimezone;
extern const char g_crtTimezoneEnvironmentName[3];
extern int g_crtDaylight;
extern long g_crtDstBias;
extern int g_crtTimezoneInitialized;
extern int g_crtMonthDays[13];
typedef struct CrtTransitionDate {
    int year;
    int day;
    int milliseconds;
} CrtTransitionDate;
extern CrtTransitionDate g_crtDstStart, g_crtDstEnd;
extern int g_crtNativeTimezone;
extern TIME_ZONE_INFORMATION g_crtTimezoneInformation;
extern int g_crtLeapMonthDays[13];
void __cdecl Crt_ConvertTransitionDate(int start, int relative, int year,
    int month, int week, int weekday, int day, int hour, int minute,
    int second, int milliseconds);
long __cdecl __loctotime_t(int year, int month, int day,
    int hour, int minute, int second, int daylight);
void __cdecl __tzset(void);
void __cdecl _tzset(void);
int __cdecl _isindst(struct tm *time);

typedef char Crt_CalendarLongSize[(sizeof(long) == 4) ? 1 : -1];
typedef char Crt_CalendarTimeSize[(sizeof(struct tm) == 36) ? 1 : -1];
typedef char Crt_CalendarHourOffset[(offsetof(struct tm, tm_hour) == 8) ? 1 : -1];
typedef char Crt_CalendarMonthOffset[(offsetof(struct tm, tm_mon) == 16) ? 1 : -1];
typedef char Crt_CalendarYearOffset[(offsetof(struct tm, tm_year) == 20) ? 1 : -1];
typedef char Crt_CalendarDayOffset[(offsetof(struct tm, tm_yday) == 28) ? 1 : -1];
typedef char Crt_TransitionDateSize[(sizeof(CrtTransitionDate) == 12) ? 1 : -1];
typedef char Crt_TransitionDayOffset[(offsetof(CrtTransitionDate, day) == 4) ? 1 : -1];
typedef char Crt_TransitionTimeOffset[(offsetof(CrtTransitionDate, milliseconds) == 8) ? 1 : -1];
typedef char Crt_TimezoneInfoSize[(sizeof(TIME_ZONE_INFORMATION) == 172) ? 1 : -1];
typedef char Crt_StandardDateOffset[(offsetof(TIME_ZONE_INFORMATION, StandardDate) == 68) ? 1 : -1];
typedef char Crt_DaylightDateOffset[(offsetof(TIME_ZONE_INFORMATION, DaylightDate) == 152) ? 1 : -1];
#endif
