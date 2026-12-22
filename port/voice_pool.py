"""Bind the Windows voice list to the engine's movable slot storage."""
from pathlib import Path
import sys

FUNCTIONS = ('Audio_InitVoicePool', 'Audio_ReclaimFinishedVoices',
             'Audio_SortVoicesByPriority', 'Audio_ProcessVoiceList')


def generate(source):
    def body(name):
        start = source.index('{', source.index('@original ' + name + ' '))
        end = source.index('\n}', start)
        return source[start:end + 2].replace('SoundVoice', 'Voice')

    init, reclaim, sort, process = map(body, FUNCTIONS)
    # Keep native pointers and scores in separate arrays. At capacity the
    # x86 sentinel aliases score zero, but a later score is never a valid link.
    sort = sort[:sort.index('    AudioVoicePriorityWorkspace')] + '''
    Voice* links[257];
    uint32_t scores[256];
''' + sort[sort.index('    volatile Voice'):]
    sort = sort.replace('volatile ', '').replace('(uint32_t)(uintptr_t)', '')
    sort = sort.replace('(Voice *)(uintptr_t)', '').replace('Audio_MulHighU32', 'rd_audio_mul_high')
    sort = sort.replace('sample->envelope[index]', 'energy(*sample, index)')
    sort = sort.replace('*(const uint8_t *)&sample->envelope_shift', 'uint8_t(sample->envelope_shift)')
    sort = sort.replace('*(int32_t *)&g_mixerMaxVoices', 'g_mixerMaxVoices')
    sort = sort.replace('links[count] = 0;', 'links[count] = nullptr;\n    if (count == 256) scores[0] = 0;')
    # A wrapped negative audible score and no positive challenger leave
    # Windows with a stale index. Never dereference it or relink a cycle.
    sort = sort.replace('if (maximum <= minimum)', 'if (maximum == 0 || maximum <= minimum)')
    process = process.replace('volatile ', '').replace('Audio_AdvanceVoiceCursor', 'rd_voice_cursor')
    process = process.replace('voice->position_int >=', 'int32_t(voice->position_int) >=')
    process = process[:process.index('                int32_t count')] + '''                mix_voice(*voice, mono);
''' + process[process.index('            }\n        }'):]
    return '''
#include <rd/core/audio/mixer.hpp>
#include <algorithm>
#include <cstdint>

namespace rd::audio {
namespace {
using SoundSample = formats::SoundSampleData;
struct Pool {
    Voice* voices;
    Voice* active_head;
    Voice* free_stack[256];
    int32_t free_count;
    int32_t master_volume;
};

uint32_t energy(const SoundSample& s, uint32_t index) {
    // A partial final chunk can address the descriptor after the envelope.
    if (index < 64) return s.envelope[index];
    if (index >= 80) return 0;
    const u32 fields[] = {u32(s.bits_per_sample), u32(s.sample_rate),
                          s.chunk_reciprocal, u32(s.envelope_shift)};
    return u8(fields[(index - 64) / 4] >> ((index % 4) * 8));
}

int Audio_InitVoicePool(Pool* pool) ''' + init + '''
int Audio_ReclaimFinishedVoices(Pool* pool) ''' + reclaim + '''
int Audio_SortVoicesByPriority(Pool* pool, int32_t g_mixerMaxVoices) ''' + sort.replace(
        'voice->sample;', 'voice->sample.get();') + '''
} // namespace

void AudioEngine::init_pool() {
    Pool pool;
    pool.voices = voices_.data();
    Audio_InitVoicePool(&pool);
    count_ = 0;
    master_ = pool.master_volume;
    for (int i = 0; i < pool.free_count; ++i)
        free_[i] = u8(pool.free_stack[i] - pool.voices);
}

void AudioEngine::process_pool(std::span<i16> mono) {
    // Only materialize links during a tick. Between calls the engine can move.
    Pool pool;
    pool.voices = voices_.data();
    pool.active_head = nullptr;
    pool.free_count = 256 - count_;
    for (u32 i = count_; i; --i) {
        auto& v = voices_[active_[i - 1]];
        v.next_active = pool.active_head;
        pool.active_head = &v;
    }
    Audio_ReclaimFinishedVoices(&pool);
    for (int i = 256 - int(count_); i < pool.free_count; ++i) {
        free_[i] = u8(pool.free_stack[i] - pool.voices);
        *pool.free_stack[i] = {};
    }
    const auto g_mixerMaxVoices = i32(limit_);
    const auto g_mixerStepDivisor = (rate_ << 8) / tick_frames();
    Audio_SortVoicesByPriority(&pool, g_mixerMaxVoices);
    std::fill(mono.begin(), mono.end(), 0);
    auto Audio_ProcessVoiceList = [&](Voice* head) ''' + process.replace(
        'voice->sample;', 'voice->sample.get();') + ''';
    Audio_ProcessVoiceList(pool.active_head);
    count_ = 0;
    for (auto* v = pool.active_head; v;) {
        active_[count_++] = u8(v - pool.voices);
        auto* next = v->next_active;
        v->next_active = nullptr;
        v = next;
    }
}
} // namespace rd::audio
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
