"""Bind menu display and audio calls to per-engine services."""
from pathlib import Path
import sys


FUNCTIONS = ('Menu_PlaySound', 'Menu_InitAudio', 'Menu_UpdateAudio', 'Menu_PollAudio',
             'Menu_InitDisplayMode', 'Menu_FlipScreen', 'Menu_Tick', 'Menu_DrawPageFrame')


def music(text):
    start = text.index('{', text.index('static void Menu_PollAndStartCDTrack(void)\n{'))
    play = text[start:text.index('\n}', start) + 2]
    start = text.index('            if (*(const int32_t *)(settings + 0xfb) != 0 &&')
    poll = text[start:text.index('            if (g_menuKeyConflictTimer', start)]
    start = text.index('    {\n        int32_t cd_en =', start)
    apply = text[start:text.index('    {\n        int32_t vol =', start)]
    code = f'''
static void start_track(int32_t mode, RdMusicCall call, void* context)
{play}

void rd_menu_music(RdMenuMusic* state, int32_t steps, int32_t apply, int32_t language,
                   double intro, int32_t enabled, int32_t mode, RdMusicCall call, void* context)
{{
    while (steps-- > 0) {{
{poll}    }}
    if (!apply) return;
{apply}}}
'''
    bindings = {
        'Audio_SilenceOutputThunk()': 'call(context, RD_MUSIC_SILENCE, 0)',
        'Audio_CheckCDMediaPresent()': 'int32_t g_cdAudioMediaPresent = call(context, RD_MUSIC_MEDIA, 0)',
        'Audio_InitCDTracks()': 'int32_t g_cdTrackCount = call(context, RD_MUSIC_INIT, 0);\n        if (g_cdTrackCount <= 0) return',
        'Crt_Random()': 'call(context, RD_MUSIC_RANDOM, 0)',
        'Audio_PlayCDTrack(track)': 'call(context, RD_MUSIC_PLAY, track)',
        'Audio_IsCDPlaying()': 'call(context, RD_MUSIC_PLAYING, 0)',
        'Audio_SetCDAudioEnabled(': 'call(context, RD_MUSIC_ENABLE, ',
        'Menu_PollAndStartCDTrack()': 'start_track(mode, call, context)',
        '*(const int32_t *)((const uint8_t *)&g_menuPersistentSettings + 0xf7)': 'mode',
        '*(const int32_t *)(settings + 0xf7)': 'mode',
        '*(const int32_t *)(settings + 0xfb)': 'enabled',
        'g_menuCdPollTimer': 'state->poll',
        'g_menuAppliedCdMusicLevel': 'state->level',
        'g_menuAppliedCdTrackMode': 'state->mode',
        '(uint32_t)g_menuItemPointers[0x54 / 4] != g_menuPageRuntime.saved_current_page': '!language',
        '!Menu_StoredDoubleNonZero(&g_menuTimer850)': 'intro == 0.',
        # Windows starts polling at 1278 inclusive. The reconstructed C
        # comparison here is reversed (see replay_music.check_schedule).
        'Menu_LtOrUnord(g_menuTimer850.value, c[2])': 'intro >= 1278.',
        '!Menu_LeOrUnord(g_menuTimer850.value, c[2])': 'intro > 1278.',
        'c[18]': '25.5',
    }
    for name, replacement in bindings.items():
        if name not in code:
            raise ValueError(name)
        code = code.replace(name, replacement)
    return code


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
    # Map the packed menu table to the selector's maximum and Right edge.
    start = text.index('    if (tracks > 0)', text.index('tracks = *(volatile int32_t *)&g_cdTrackCount;'))
    selector = text[start:text.index('    g_joystickDevices[0].enabled', start)]
    selector = selector.replace('        item = g_menuItemPointers[10];\n', '')
    selector = selector.replace('((volatile int32_t *)item->sub_data)[16]', '*maximum')
    selector = selector.replace('        maximum = (volatile int32_t *)item->sub_data + 16;\n', '')
    selector = selector.replace('        selected = g_menuPersistentSettings.cd_track_mode;\n', '')
    selector = selector.replace('g_menuPageRuntime.settings_control[0xcd]', 'right')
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

int32_t rd_menu_track_limit(int32_t tracks, int32_t selected, int32_t* maximum)
{{
    int32_t right = 0;
{selector}    return right;
}}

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
''' + music(text)


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
