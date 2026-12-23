"""Compile the audio.c request defaults, admission fields and handle calculations."""
from pathlib import Path
import sys

FUNCTIONS = ('Audio_InitSoundRequest', 'Audio_SetMasterVolume', 'Audio_ResolveVoiceHandle',
             'Audio_PlaySoundRequest', 'Audio_SuspendSound', 'Audio_ResumeSound',
             'Audio_InitSoundSystem', 'Audio_ShutdownSoundSystem', 'Audio_MixCallback',
             'Audio_BuildMixerVolumeTable', 'Audio_AdvanceVoiceCursor', 'Audio_MulHighU32',
             'Audio_ComputeReciprocal32', 'Audio_ConvertSampleSign', 'Audio_BuildSampleEnvelope')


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

#include <stddef.h>
#define g_soundInitialized state->initialized
#define g_soundDisabled state->disabled
#define g_dsLatencyTicks state->latency
#define g_dsRequestedChannels state->channels
#define g_mixerConfigChannels state->mixer_channels
#define g_mixerConfigMaxVoices state->voices
#define g_mixerConfigSampleRate state->rate
#define g_mixerConfigBitsPerSample state->bits
#define g_mixerConfigFlags state->flags
#define g_mixerConfigSamplesPerTick state->tick
#define g_mixerConfigOutputBufferBytes state->output
#define g_voiceGenerationIds state->generations
// Linux requests signed 16-bit stereo at the device rate.
#define g_dsSampleRate rate
#define g_dsBitsPerSample 16
#define g_dsChannelFlags 1
#define g_dsSamplesPerTick (rate / 100)
#define g_dsBytesPerSampleFlag 1
#define Audio_InitSampleBanks() (service(ctx, RD_BANKS_INIT) ? ctx : NULL)
#undef Audio_InitDirectSound
#define Audio_InitDirectSound() service(ctx, RD_DEVICE_OPEN)
#define Audio_InitMixerBuffers() service(ctx, RD_BUFFERS_INIT)
#define Audio_InitVoicePool(pool) service(ctx, RD_POOL_INIT)
#define Audio_FreeAllSampleBanks() service(ctx, RD_BANKS_FREE)
#undef Audio_ShutdownDirectSound
#define Audio_ShutdownDirectSound() service(ctx, RD_DEVICE_CLOSE)
#define Audio_FreeMixerBuffers() service(ctx, RD_BUFFERS_FREE)
#define Audio_LockDirectSoundBuffer() (service(ctx, RD_OUTPUT_LOCK) ? ctx : NULL)
#define Audio_MixPoolToOutput(lock,pool) service(ctx, RD_OUTPUT_MIX)
#define Audio_UnlockDirectSoundBuffer() service(ctx, RD_OUTPUT_UNLOCK)
typedef void SoundLockInfo;
int32_t rd_sound_init(RdSoundState *state, const RdSoundConfig *cfg, int32_t rate,
                      RdSoundService service, void *ctx) {{
    void *g_soundSampleBanksPtr;
{body('Audio_InitSoundSystem')}
}}
int32_t rd_sound_shutdown(RdSoundState *state, RdSoundService service, void *ctx) {{{body('Audio_ShutdownSoundSystem')}
}}
int32_t rd_sound_mix(RdSoundState *state, RdSoundService service, void *ctx) {{{body('Audio_MixCallback')}
}}
#undef g_soundInitialized
#undef g_soundDisabled
#undef g_voiceGenerationIds
uint32_t rd_voice_cursor(uint32_t frequency, uint32_t *pos_int, uint32_t *pos_frac,
                         uint32_t divisor) {{{body('Audio_AdvanceVoiceCursor').replace('unsigned __int64', 'unsigned long long')}
}}
uint32_t rd_audio_mul_high(uint32_t a, uint32_t b) {{{body('Audio_MulHighU32').replace('unsigned __int64', 'unsigned long long')}
}}
void rd_volume_table(int16_t *g_mixerVolumeTable, volatile int32_t step) {{{body('Audio_BuildMixerVolumeTable')}
}}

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

uint32_t Audio_ComputeReciprocal32(uint32_t divisor) {{{body('Audio_ComputeReciprocal32')}
}}

typedef RdSoundSample SoundSample;
int32_t rd_audio_convert_sign(RdSoundSample *sample) {{{body('Audio_ConvertSampleSign')}
}}

int32_t rd_audio_build_envelope(RdSoundSample *sample) {{{body('Audio_BuildSampleEnvelope')}
}}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
