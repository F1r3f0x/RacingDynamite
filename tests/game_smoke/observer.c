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

int main(int argc, char **argv)
{
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;
    DWORD start, now, elapsed, limit, exit_code, count, reply;
    DWORD addresses[8], values[8], previous[8];
    int i, ready, last_ready = -1;
    char command[] = "IGN_WIN.EXE";
    FILE *trace;
    if (argc != 10) return 10;
    limit = strtoul(argv[1], NULL, 10) * 1000;
    for (i = 0; i < 8; ++i) addresses[i] = strtoul(argv[i+2], NULL, 16);
    trace = fopen("states.txt", "w");
    if (!trace) return 11;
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
            memcpy(previous, values, sizeof(values));
            last_ready = ready;
        }
    }
    if (!GetExitCodeProcess(process.hProcess, &exit_code)) return 13;
    fprintf(trace, "exit %lu %lu\n", GetTickCount() - start, exit_code);
    CloseHandle(process.hProcess);
    return 0;
}
