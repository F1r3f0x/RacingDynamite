/* Observe only the game child launched from the disposable test install.
 * State addresses come from the authenticated image or its verified link map.
 * See decomp/src/platform.c and decomp/src/game_state.c. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static DWORD child;
static HWND window;

static BOOL CALLBACK find_game(HWND h, LPARAM unused)
{
    char name[64];
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid == child && IsWindowVisible(h) &&
            GetClassNameA(h, name, sizeof(name)) && !strcmp(name, "Ignition")) {
        window = h;
        return FALSE;
    }
    return TRUE;
}

static int read_game(HANDLE process, DWORD address, void *buffer, DWORD size)
{
    DWORD copied;
    return ReadProcessMemory(process, (const void *)address, buffer, size, &copied)
        && copied == size;
}

static double car_double(const unsigned char *car, int offset)
{
    double value;
    memcpy(&value, car + offset, sizeof(value));
    return value;
}

static LONG car_word(const unsigned char *car, int offset)
{
    LONG value;
    memcpy(&value, car + offset, sizeof(value));
    return value;
}

static void sample_camera(FILE *trace, HANDLE process, const DWORD *addresses)
{
    unsigned char camera[0xa8];
    DWORD base;
    LONG region;
    if (!addresses[0] || !read_game(process, addresses[0], &base, sizeof(base)) || !base ||
        !read_game(process, base, camera, sizeof(camera)) ||
        !read_game(process, addresses[1], &region, sizeof(region))) return;
    fprintf(trace, ",\"camera\":{\"pos\":[%.17g,%.17g,%.17g],\"angles\":[%.17g,%.17g,%.17g],"
                   "\"zoom\":%.17g,\"projection\":[%ld,%ld,%ld,%ld,%ld,%ld],\"region\":%ld,"
                   "\"counts\":[%ld,%ld,%ld,%ld]}",
            car_double(camera, 0), car_double(camera, 8), car_double(camera, 16),
            car_double(camera, 24), car_double(camera, 32), car_double(camera, 40),
            car_double(camera, 48), car_word(camera, 0x80), car_word(camera, 0x84),
            car_word(camera, 0x88), car_word(camera, 0x9c), car_word(camera, 0xa0), car_word(camera, 0xa4),
            region, car_word(camera, 0x5c), car_word(camera, 0x60), car_word(camera, 0x68), car_word(camera, 0x6c));
}

static void sample_race(FILE *trace, HANDLE process, const DWORD *state, const DWORD *addresses)
{
    unsigned char cars[8][0x368];
    DWORD base, track, paused;
    double countdown, seconds;
    unsigned i, count = state[6];
    if (!trace || !state[4] || state[5] || count < 1 || count > 8) return;
    if (!read_game(process, addresses[0], &base, sizeof(base)) || !base ||
        !read_game(process, addresses[1], &countdown, sizeof(countdown)) ||
        !read_game(process, addresses[2], &seconds, sizeof(seconds)) ||
        !read_game(process, addresses[3], &track, sizeof(track)) ||
        !read_game(process, addresses[4], &paused, sizeof(paused)))
        return;
    for (i = 0; i < count; ++i)
        if (!read_game(process, base + i * 0x484c, cars[i], sizeof(cars[i]))) return;

    fprintf(trace, "{\"time\":%lu,\"countdown\":%.17g,\"seconds\":%.17g,\"track\":%lu,\"paused\":%lu,\"racers\":[",
            state[7], countdown, seconds, track, paused);
    for (i = 0; i < count; ++i) {
        const unsigned char *car = cars[i];
        fprintf(trace, "%s{\"pos\":[%.17g,%.17g,%.17g],\"vel\":[%.17g,%.17g,%.17g],"
                       "\"yaw\":%.17g,\"gear\":%ld,\"rpm\":%.17g,\"section\":%ld}",
                i ? "," : "", car_double(car, 0), car_double(car, 8), car_double(car, 16),
                car_double(car, 24), car_double(car, 32), car_double(car, 40),
                car_double(car, 0xf8), car_word(car, 0x27c), car_double(car, 0x288),
                car_word(car, 0x364));
    }
    fputc(']', trace);
    if (paused) sample_camera(trace, process, addresses + 5);
    fputs("}\n", trace);
    fflush(trace);
}

int main(int argc, char **argv)
{
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;
    DWORD start, now, elapsed, limit, exit_code, count, reply;
    DWORD addresses[8], race_addresses[7] = {0}, values[8], previous[8];
    int i, ready, last_ready = -1;
    char command[] = "IGN_WIN.EXE";
    FILE *trace, *race_trace = NULL;
    if (argc != 10 && argc != 15 && argc != 17) return 10;
    limit = strtoul(argv[1], NULL, 10) * 1000;
    for (i = 0; i < 8; ++i) addresses[i] = strtoul(argv[i+2], NULL, 16);
    trace = fopen("states.txt", "w");
    if (!trace) return 11;
    if (argc > 10) {
        for (i = 0; i < argc - 10; ++i) race_addresses[i] = strtoul(argv[i+10], NULL, 16);
        race_trace = fopen("race-samples.ndjson", "w");
        if (!race_trace) return 11;
    }
    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (!CreateProcessA(".\\IGN_WIN.EXE", command, NULL, NULL, FALSE, 0,
                        NULL, NULL, &startup, &process)) {
        fprintf(trace, "launch-error %lu\n", GetLastError());
        return 12;
    }
    child = process.dwProcessId;
    CloseHandle(process.hThread);
    start = GetTickCount();
    while (WaitForSingleObject(process.hProcess, 40) == WAIT_TIMEOUT) {
        now = GetTickCount();
        elapsed = now - start;
        if (elapsed >= limit) {
            fprintf(trace, "deadline %lu\n", elapsed);
            fflush(trace);
            if (window && IsWindow(window)) PostMessageA(window, WM_CLOSE, 0, 0);
            if (WaitForSingleObject(process.hProcess, 3000) == WAIT_TIMEOUT)
                TerminateProcess(process.hProcess, 124);
            WaitForSingleObject(process.hProcess, 3000);
            if (race_trace) fclose(race_trace);
            CloseHandle(process.hProcess);
            return 0;
        }
        window = NULL;
        EnumWindows(find_game, 0);
        ready = window && SendMessageTimeoutA(window, WM_NULL, 0, 0,
                              SMTO_ABORTIFHUNG | SMTO_BLOCK, 200, &reply) != 0;
        for (i = 0; i < 8; ++i) {
            if (!ReadProcessMemory(process.hProcess, (LPCVOID)addresses[i],
                                   &values[i], sizeof(DWORD), &count) || count != sizeof(DWORD))
                break;
        }
        if (i != 8) continue;
        if (ready != last_ready || memcmp(previous, values, sizeof(values))) {
            fprintf(trace, "sample %lu %d", elapsed, ready);
            for (i = 0; i < 8; ++i) fprintf(trace, " %lu", values[i]);
            fprintf(trace, "\n");
            fflush(trace);
            if (ready) sample_race(race_trace, process.hProcess, values, race_addresses);
            memcpy(previous, values, sizeof(values));
            last_ready = ready;
        }
    }
    if (!GetExitCodeProcess(process.hProcess, &exit_code)) return 13;
    fprintf(trace, "exit %lu %lu\n", GetTickCount() - start, exit_code);
    CloseHandle(process.hProcess);
    return 0;
}
