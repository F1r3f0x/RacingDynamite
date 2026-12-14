#include "menu.h"
#include "input_directinput.h"

extern LPDIRECTINPUTDEVICEA volatile g_nativeKeyboardDevice;
static IDirectInputDeviceAVtbl methods;
static IDirectInputDeviceA keyboard = {&methods};
static uint8_t pixels[16];
static uint8_t frame[] = {1, 247, 253, 3, 63, 246, 255, 255};
static uint8_t next_file[800] = {'C', 'D', 'P', 0, 100, 0, 4, 0, 1, 0, 64, 1, 200, 0};
static int polls;

static HRESULT WINAPI read_keys(LPDIRECTINPUTDEVICEA device, DWORD size,
    DIDEVICEOBJECTDATA *records, LPDWORD count, DWORD flags)
{
    *count = 0;
    ++polls;
    return 0;
}

static int restore(void)
{
    return 1;
}

int main(void)
{
    methods.GetDeviceData = read_keys;
    g_nativeKeyboardDevice = &keyboard;
    g_surfaceRestore = restore;
    g_nativeLastFrameTime = 0;
    g_menuLastTime = 0.0;
    g_menuSubState = 0;
    g_menuAudioEnabled = 0;
    g_menuTimer850.value = 100.0;
    g_menuTimer560.value = 3.0;
    g_menuUnknown4be828 = 1;  /* Leave after the first tick, before rendering. */
    g_menuUnknown4be5a0 = 76;
    g_menuUnknown4be56c = 0;
    g_menuCdpFileBuffers[1] = next_file;
    g_menuCdpStream.is_open = 1;
    g_menuCdpStream.frame_count = 1;
    g_menuCdpStream.pixel_buffer = pixels;
    g_menuCdpStream.frame_data_start = frame;
    g_menuCdpStream.cur_frame_ptr = frame;
    if (Menu_Tick() != 76 || polls != 1)
        ExitProcess(40);
    if (g_menuUnknown4be56c != 1 || g_menuCdpStream.file_data != next_file)
        ExitProcess(41);
    if (pixels[0] != 1 || pixels[1] || pixels[2] || pixels[3] != 63 ||
        pixels[4] != 63 || pixels[5] != 63 || pixels[6] != 255 || pixels[7])
        ExitProcess(42);
    if (g_menuCdpStream.is_open != 1 || g_menuCdpStream.current_frame ||
        g_menuCdpStream.frame_count != 4 || g_menuCdpStream.loop_flag != 1 ||
        g_menuCdpStream.width != 320 || g_menuCdpStream.height != 200 ||
        g_menuCdpStream.cur_frame_ptr != next_file + 784 ||
        g_menuCdpStream.frame_data_start != next_file + 784 ||
        g_menuCdpStream.palette != next_file + 16 || g_menuCdpStream.pixel_buffer != pixels)
        ExitProcess(43);
    return 0;
}
