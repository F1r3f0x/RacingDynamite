#include "audio.h"
#include "platform.h"
#include <string.h>

extern int32_t Game_InitState(void);
extern char g_cdAudioReturnString[256];

typedef MCIERROR (WINAPI *SendString)(LPCSTR, LPSTR, UINT, HWND);
static unsigned next_call;

static MCIERROR WINAPI reply(LPCSTR command, LPSTR output, UINT capacity, HWND callback)
{
    static const char *const commands[] = {
        "status cdaudio media present", "status cdaudio length", "status cdaudio position",
        "status cdaudio current track", "status cdaudio mode", "status cdaudio position track 2",
        "status cdaudio number of tracks", "status cdaudio length",
        "status cdaudio position track 1", "status cdaudio position track 2", "status cdaudio position track 3",
        "seek cdaudio to 00:09:00",
    };
    static const char *const responses[] = {
        "false", "03:14:02", "00:08:00", "2", "playing", "00:09:00", "3", "03:14:02",
        "00:02:00", "00:09:00", "00:12:00", "",
    };
    if (next_call >= sizeof(commands) / sizeof(commands[0]) || strcmp(command, commands[next_call]) ||
        output != g_cdAudioReturnString || capacity != 256 || callback)
        ExitProcess(72 + next_call);
    strcpy(output, responses[next_call]);
    return ++next_call == 12 ? 277 : 0;
}

static int install_reply(void)
{
    uint8_t *image = (uint8_t *)GetModuleHandleA(NULL);
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)image;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(image + dos->e_lfanew);
    IMAGE_IMPORT_DESCRIPTOR *lib = (IMAGE_IMPORT_DESCRIPTOR *)(image +
        nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    for (; lib->Name; ++lib) {
        uint32_t *names;
        SendString *slots;
        if (lstrcmpiA((const char *)image + lib->Name, "winmm.dll") != 0)
            continue;
        names = (uint32_t *)(image + (uintptr_t)lib->OriginalFirstThunk);
        slots = (SendString *)(image + (uintptr_t)lib->FirstThunk);
        for (; *names; ++names, ++slots) {
            IMAGE_IMPORT_BY_NAME *name;
            DWORD old, discard;
            if (*names & IMAGE_ORDINAL_FLAG)
                continue;
            name = (IMAGE_IMPORT_BY_NAME *)(image + *names);
            if (strcmp((const char *)name->Name, "mciSendStringA") != 0)
                continue;
            if (!VirtualProtect(slots, sizeof(*slots), PAGE_READWRITE, &old))
                return 0;
            *slots = reply;
            return VirtualProtect(slots, sizeof(*slots), old, &discard);
        }
    }
    return 0;
}

int CdSeekFixture(void)
{
    if (Audio_SeekCDTrack(0) != 0 || Audio_SeekCDTrack(2) != 1 || next_call != 12)
        return 69;
    return 0;
}

int main(void)
{
    if (!install_reply())
        return 70;
    g_cdLastLengthRaw = -1;
    g_cdTrackStartFrames[0] = 7;
    if (Game_InitState() != 1 || next_call != 11 || g_gameMainState != 1)
        return 71;
    if (g_cdAudioMediaPresent != 1 || g_cdDiscChanged != 1 || g_cdLastLengthRaw != 3 ||
        g_cdCurrentTrack != 2 || g_cdIsPlaying != 1 || g_cdCurrentFrame != 600 ||
        g_cdTrackElapsedFrames != -75 || g_cdTrackElapsedSeconds != 255)
        return 66;
    if (g_cdTrackCount != 3 || g_cdTrackStartFrames[0] != 150 || g_cdTrackStartFrames[1] != 150 ||
        g_cdTrackStartFrames[2] != 675 || g_cdTrackStartFrames[3] != 900 ||
        g_cdTrackStartFrames[4] != 14559 || g_cdTrackLengths[0] != 14552 ||
        g_cdTrackLengths[1] != 525 || g_cdTrackLengths[2] != 225 || g_cdTrackLengths[3] != 13659)
        return 67;
    return CdSeekFixture();
}
