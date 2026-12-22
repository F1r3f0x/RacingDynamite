"""Generate per-call voice scratch and per-engine output operations from Windows C."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Audio_MixVoiceIntoBuffer', 'Audio_MixVoiceKernel', 'Audio_MixVoiceChunk',
             'Audio_MixSampleRow', 'Audio_ClearMixerScratchBuffers', 'Audio_ConvertScratchToOutput')


def body(source, name):
    start = source.index('{', source.index('@original ' + name + ' '))
    return source[start:source.index('\n}', start) + 2]


def kernel(source, header):
    # Keep the binding, cursor and temporary fields native-width without the
    # Windows packing rules or the process-wide mutable scratch instance.
    types = header[header.index('typedef struct AudioMixerBinding'):header.index('#pragma pack(pop)', header.index('typedef struct AudioMixerBinding'))]
    types = types.replace('volatile ', '').replace('SoundVoice', 'Voice').replace('uint8_t *', 'const uint8_t *')
    entry, mix, chunk, row = [body(source, name) for name in FUNCTIONS[:4]]
    mix = mix.replace('(SoundVoice *)voice', 'voice').replace('const volatile SoundSample', 'const formats::SoundSampleData')
    mix = mix.replace('voice->sample;', 'voice->sample.get();').replace('sample->data', 'sample->pcm.data()')
    # The x86 DIV fault is outside the valid mixer domain. Handle an
    # overshot short loop as an empty chunk and bound long runs by the pull.
    mix = mix.replace('high -= voice->position_int;', 'const bool past = high <= voice->position_int;\n        high -= voice->position_int;')
    mix = mix[:mix.index('        if (high >= divisor)')] + """
        if (past) {
            low = high = 0;
        } else if (high >= divisor) {
            g_mixerVoiceScratch.chunk_count = g_mixerVoiceScratch.requested_count;
            Audio_MixVoiceChunk(voice, binding, voice->sample->pcm.data());
            return;
        }
""" + mix[mix.index('        for (i = 0; i < 32;'):]
    mix = mix.replace('if (g_mixerVoiceScratch.requested_count < (int32_t)chunk)',
                      'if (uint32_t(g_mixerVoiceScratch.requested_count) < chunk)')
    mix = mix.replace('chunk = low + (high != 0);', 'chunk = low == UINT32_MAX ? low : low + (high != 0);')
    # Gain is an index relative to row zero. The host table needs no special alignment.
    chunk = chunk.replace('(int32_t)(uintptr_t)binding->volume_table >> 1', '0')
    chunk = chunk.replace('volatile uintptr_t', 'uintptr_t').replace('(uint8_t *)', '(const uint8_t *)')
    row = row.replace('volatile uint32_t *out = (volatile uint32_t *)cursor->output;', 'int16_t *out = cursor->output;')
    row = row.replace('((const volatile uint8_t *)(a))', '(reinterpret_cast<const uint8_t *>(g_mixerVoiceScratch.binding->volume_table) + (a))')
    row = row.replace('*(const volatile uint16_t *)first', 'uint16_t(g_mixerVoiceScratch.binding->volume_table[first / 2])')
    row = row.replace('*out += pair;', 'write_pair(out, read_pair(out) + pair);').replace('++out;', 'out += 2;')
    row = row.replace('prior = *out;', 'prior = read_pair(out);').replace('*out++ = prior + pair;', 'write_pair(out, prior + pair); out += 2;')
    row = row.replace('*(volatile uint16_t *)out += sample;', '*out = int16_t(uint16_t(*out) + sample);')
    row = row.replace('(uint8_t *)source', '(const uint8_t *)source')
    return types + '''
struct Kernel {
    AudioMixScratch g_mixerVoiceScratch{};
    // An odd loop length can leave the next pair only two-byte aligned.
    static u32 read_pair(const i16* p) { return u16(p[0]) | (u32(u16(p[1])) << 16); }
    static void write_pair(i16* p, u32 pair) {
        p[0] = i16(pair);
        p[1] = i16(pair >> 16);
    }
    void Audio_MixSampleRow(AudioMixRowCursor* cursor) ''' + row + '''
    void Audio_MixVoiceChunk(Voice* voice, const AudioMixerBinding* binding, const u8* source_data) ''' + chunk + '''
    void Audio_MixVoiceKernel(Voice* voice, i16* output, i32 count, const AudioMixerBinding* binding) ''' + mix + '''
    void Audio_MixVoiceIntoBuffer(Voice* voice, i16* out_buf, i32 sample_count, const AudioMixerBinding* binding) ''' + entry + '''
};
} // namespace

void AudioEngine::mix_voice(Voice& v, std::span<i16> mono, i32 master) {
    AudioMixerBinding binding{table_.data(), i32(rate_), master};
    Kernel{}.Audio_MixVoiceIntoBuffer(&v, mono.data(), i32(mono.size()), &binding);
}
'''


def channels(source):
    clear, convert = [body(source, name) for name in FUNCTIONS[4:]]
    for name, index in [('Left', 0), ('Right', 1), ('Surround', 2)]:
        flag = 'g_mixer' + name + 'ClearFlag'
        clear = clear.replace(flag, f'clean[{index}]')
        convert = convert.replace('*(volatile int32_t *)&' + flag, f'clean[{index}]')
        buf = 'g_mixer' + ('MonoOrLeft' if not index else name) + 'Buffer'
        ptr = '*(int16_t *volatile *)&' + buf
        clear = clear.replace(ptr, f'data.data() + {index} * frames')
        convert = convert.replace('(uint32_t)(uintptr_t)' + ptr, f'(uintptr_t)(data.data() + {index} * frames)')
    clear = clear.replace('g_mixerSamplesPerTick', 'frames')
    convert = re.sub(r'uint32_t (common|first|second|output) = ', r'uintptr_t \1 = ', convert)
    convert = convert.replace('(uint32_t)(uintptr_t)dst', '(uintptr_t)dst')
    for field, arg in [('BitsPerSample', 'bits'), ('FormatFlags', 'stereo_flag'), ('OutputBufferBytes', 'is_signed')]:
        convert = re.sub(r'\*\(volatile \w+ \*\)&g_mixer' + field, arg, convert)
    convert = convert.replace('    uint32_t offset =', '    if (src_offset > u32(frames) || sample_count > u32(frames) - src_offset) return 0;\n    uint32_t offset =')
    # Device locks are byte ranges. Avoid assuming alignment for any store.
    convert = re.sub(r'\*\(volatile (uint\d+_t) \*\)\(uintptr_t\)output = (.*?);',
                     r'store<\1>(output, \2);', convert)
    return '''
void MixerScratch::clear() ''' + clear + '''

int MixerScratch::convert(void* dst, u32 sample_count, u32 src_offset, int bits, int stereo_flag, int is_signed) const ''' + convert + '''
} // namespace rd::audio
'''


if __name__ == '__main__':
    audio, voice, header, output = map(Path, sys.argv[1:])
    output.write_text('''
#include <rd/core/audio/mixer.hpp>
#include <bit>
#include <cstdint>
#include <cstring>

namespace rd::audio {
namespace {
static_assert(std::endian::native == std::endian::little);
template<class T> void store(uintptr_t address, T value) {
    std::memcpy(reinterpret_cast<void*>(address), &value, sizeof value);
}
''' + kernel(voice.read_text(), header.read_text()) + channels(audio.read_text()))
