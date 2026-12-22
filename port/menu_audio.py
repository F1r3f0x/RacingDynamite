"""Bind menu display and audio calls to per-engine services."""
from pathlib import Path
import sys


FUNCTIONS = ('Menu_PlaySound', 'Menu_InitAudio', 'Menu_UpdateAudio', 'Menu_PollAudio',
             'Menu_InitDisplayMode', 'Menu_FlipScreen')


def generate(source):
    text = source.read_text()
    start = text.index('{', text.index('int32_t Menu_PlaySound('))
    body = text[start + 1:text.index('\n}', start)]
    def routine(name):
        start = text.index('{', text.index('@original Menu_' + name + ' ('))
        return text[start:text.index('\n}', start) + 2]

    resolutions = next(line.strip().rstrip(',') for line in text.splitlines()
                       if line.strip().startswith('{{320, 200}, {640, 480}, {800, 600}}'))
    # SDL offers a configured audio output or none. The blocking Win32
    # soundcard prompt (result 2) remains outside this adapter.
    init = routine('InitAudio').replace('    char buf[100];', '')
    init = init[:init.index('    if (result == 2')] + '    ' + init[init.index('if (result == 0)'):]
    start = text.index('        int32_t vol = *(const int32_t *)(settings + 0xff)')
    volume = text[start:text.index('\n    }', start)].replace('*(const int32_t *)(settings + 0xff)', 'level')
    display = routine('InitDisplayMode').replace('g_menuCameraObject->screen_center_x', 'io->center')
    display = display.replace('g_menuCameraObject->zoom', 'io->zoom')
    flip = routine('FlipScreen').replace('g_menuStartupTables.resolution_slots', 'g_screenResolutions')
    return f'''#include <rd/core/audio/menu_audio.h>

static const struct {{ int32_t width, height; }} g_screenResolutions[] = {resolutions};
#define g_menuResolutionMode io->mode
#define g_menuSkipInitPresentation io->skip
#define g_nativeSurfaceWidth io->width
#define g_nativeSurfaceHeight io->height
#define g_nativeSurfaceBitDepth io->depth
#define g_nativeBackbufferCount io->buffers
#define g_menuAudioEnabled io->enabled
#define g_menuAudioActive io->preview_audio
#define g_menuAudioInitialized io->initialized
#define g_menuSoundConfig io->sound
#define g_menuMasterVolume io->volume
#define Audio_MixCallback() io->call(io->context, RD_MENU_MIX, 0, 0)
#define Audio_InitSoundSystem(config) io->call(io->context, RD_MENU_AUDIO_INIT, 0, 0)
#define Audio_LoadSampleBank(dir, bank) io->call(io->context, RD_MENU_BANK, bank, 0)
#define Audio_SetMasterVolume(value) io->call(io->context, RD_MENU_VOLUME, value, 0)
#define Menu_UpdateAudio() rd_menu_update_audio(io)
#define Gfx_SetPaletteNative(rgb) io->call(io->context, RD_MENU_PALETTE, 0, 0)
#define Gfx_ClearSurfaceNative(s) io->call(io->context, RD_MENU_CLEAR, 0, 0)
#define Gfx_PresentSurfaceNative(s) io->call(io->context, RD_MENU_PRESENT, 0, 0)
#define Gfx_Rebuild() io->call(io->context, RD_MENU_REBUILD, io->width, io->height)
#define Gfx_SurfaceCopyPixelsDispatch(p,stride,x,y,w,h,s,dx,dy) io->call(io->context, RD_MENU_COPY, w, h)

int32_t rd_menu_update_audio(RdMenuIO* io)
{routine('UpdateAudio')}
int32_t rd_menu_poll_audio(RdMenuIO* io)
{routine('PollAudio')}
void rd_menu_init_audio(RdMenuIO* io)
{init}
void rd_menu_volume(RdMenuIO* io, int32_t level)
{{
{volume}
}}
void rd_menu_init_display(RdMenuIO* io)
{display}
void rd_menu_flip(RdMenuIO* io)
{flip}

#undef g_menuAudioEnabled
#define Audio_PlaySoundRequest(request) submit(context, request)
int32_t rd_menu_play_sound(int32_t g_menuAudioEnabled, int32_t sample_id, int32_t priority,
                           int32_t volume_or_pan, int32_t frequency, RdSubmitSound submit, void* context)
{{
    RdMenuRequest g_menuSoundRequest;{body}
}}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
