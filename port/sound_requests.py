"""Compile the audio.c request defaults, admission fields and handle calculations."""
from pathlib import Path
import sys

FUNCTIONS = ('Audio_InitSoundRequest', 'Audio_SetMasterVolume', 'Audio_ResolveVoiceHandle',
             'Audio_PlaySoundRequest', 'Audio_SuspendSound', 'Audio_ResumeSound')


def generate(text):
    def body(name):
        start = text.index('{', text.index('@original ' + name + ' '))
        return text[start+1:text.index('\n}', start)]

    master = body(FUNCTIONS[1]).replace('g_soundMasterVolume', '*master')
    resolve = body(FUNCTIONS[2]).replace('return NULL;', 'return -1;')
    resolve = resolve.replace('return &g_soundVoices[slot];', 'return slot;')
    resolve = resolve.replace('slot = handle >> 16;', '''slot = handle >> 16;
    if (slot < 0 || slot >= 256) return -1;''')
    # Linux owns the shared sample reference, free slots and active list.
    # Keep the original frequency fallback, cap, signed generation and wrap.
    play = body(FUNCTIONS[3])
    setup = play[play.index('    voice->volume ='):play.index('    voice->next_active =')]
    setup = setup.replace('sample->sample_rate', 'rate')
    generation = play[play.index('    gen = (int16_t)'):]
    return f'''#include <rd/core/audio/request.h>

#define g_soundInitialized (*initialized)
#define Audio_ShutdownDirectSound() suspend(context)
#define Audio_InitDirectSound() resume(context)
int32_t rd_suspend_sound(int32_t *initialized, int32_t g_soundDisabled,
                         RdDeviceAction suspend, void *context) {{{body('Audio_SuspendSound')}
}}
int32_t rd_resume_sound(int32_t *initialized, int32_t g_soundDisabled,
                        RdDeviceAction resume, void *context) {{{body('Audio_ResumeSound')}
}}
#undef g_soundInitialized

int32_t rd_init_request(RdSoundRequest *req) {{{body(FUNCTIONS[0])}
}}

int32_t rd_master_volume(int32_t *master, int32_t volume, int32_t g_soundDisabled) {{{master}
}}

int32_t rd_voice_slot(int32_t handle, int32_t g_soundInitialized, int32_t g_soundDisabled,
                      const int16_t *g_voiceGenerationIds) {{{resolve}
}}

int32_t rd_voice_start(const RdSoundRequest *req, int32_t rate, uint32_t slot,
                       int16_t *generation, RdSoundRequest *voice) {{
    int16_t gen;
{setup}{generation}
}}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
