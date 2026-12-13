/* Host-side wall clock for the vintage LINK process on Linux. */
#define _GNU_SOURCE
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

int clock_gettime(clockid_t clock, struct timespec *value)
{
    if (clock == CLOCK_REALTIME || clock == CLOCK_REALTIME_COARSE) {
        value->tv_sec = IGNITION_LINK_TIMESTAMP;
        value->tv_nsec = 0;
        return 0;
    }
    return syscall(SYS_clock_gettime, clock, value);
}
