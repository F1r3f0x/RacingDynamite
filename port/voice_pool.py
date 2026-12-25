"""Bind the Windows voice list to the engine's movable slot storage."""
from pathlib import Path
import sys

FUNCTIONS = ('Audio_InitVoicePool', 'Audio_ReclaimFinishedVoices',
             'Audio_SortVoicesByPriority', 'Audio_ProcessVoiceList', 'Audio_MixPoolToOutput')


def generate(source):
    def body(name):
        start = source.index('{', source.index('@original ' + name + ' '))
        end = source.index('\n}', start)
        return source[start:end + 2].replace('SoundVoice', 'Voice')

    init, reclaim, sort, process, output = map(body, FUNCTIONS)
    output = output.replace('Audio_SortVoicesByPriority(pool)', 'Audio_SortVoicesByPriority(pool, g_mixerMaxVoices)')
    output = output.replace('Audio_ClearMixerScratchBuffers()', 'scratch_.clear()')
    output = output.replace('Audio_ConvertScratchToOutput', 'scratch_.convert')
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
    process = process[:process.index('                int32_t count')] + '''                mix_voice(*voice, mono, g_mixerMasterVolume);
                scratch_.clean[0] = 0;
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

void AudioEngine::mix_tick(u32 first) {
    struct Lock {
        i16 *ptr1, *ptr2;
        u32 samples1, samples2;
    };
    // Queue the second range for the next pull without advancing voices twice.
    auto* dst = buffer_.data();
    Lock lock{dst, first < tick_frames() ? dst + 2 * first : nullptr, first, tick_frames() - first};
    auto mono = std::span(scratch_.data).first(tick_frames());
    i32 g_mixerMasterVolume;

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
    pool.master_volume = master_;
    const auto g_mixerMaxVoices = i32(limit_);
    const auto g_mixerStepDivisor = (rate_ << 8) / tick_frames();
    auto Audio_ProcessVoiceList = [&](Voice* head) ''' + process.replace(
        'voice->sample;', 'voice->sample.get();') + ''';
    auto Audio_MixPoolToOutput = [&](const Lock* lock_info, Pool* pool) ''' + output + ''';
    if (!Audio_MixPoolToOutput(&lock, &pool))
        std::fill(buffer_.begin(), buffer_.end(), 0);
    cursor_ = 0;
    for (int i = 256 - int(count_); i < pool.free_count; ++i) {
        free_[i] = u8(pool.free_stack[i] - pool.voices);
        *pool.free_stack[i] = {};
    }
    count_ = 0;
    for (auto* v = pool.active_head; v;) {
        active_[count_++] = u8(v - pool.voices);
        auto* next = v->next_active;
        v->next_active = nullptr;
        v = next;
    }
}

void AudioEngine::advance_tick_only() {
    Pool pool;
    pool.voices = voices_.data();
    pool.active_head = nullptr;
    pool.free_count = 256 - count_;
    for (u32 i = count_; i; --i) {
        auto& v = voices_[active_[i - 1]];
        v.next_active = pool.active_head;
        pool.active_head = &v;
    }
    pool.master_volume = master_;
    const auto g_mixerMaxVoices = i32(limit_);
    const auto g_mixerStepDivisor = (rate_ << 8) / tick_frames();
    Audio_ReclaimFinishedVoices(&pool);
    Audio_SortVoicesByPriority(&pool, g_mixerMaxVoices);
    for (auto* voice = pool.active_head; voice; voice = voice->next_active) {
        if (!voice->frequency || !voice->sample) continue;
        rd_voice_cursor(voice->frequency, &voice->position_int, &voice->position_frac, g_mixerStepDivisor);
        const auto* sample = voice->sample.get();
        while (voice->loop_remaining) {
            const u32 span = u32(sample->loop_length);
            const i32 position = i32(voice->position_int);
            const i32 end = i32(u32(sample->loop_start) + span);
            if (position < end) break;
            voice->position_int = u32(position) - span;
            voice->loop_remaining = i32(u32(voice->loop_remaining) - 1u);
        }
        if (i32(voice->position_int) >= sample->length) voice->frequency = 0;
    }
    for (int i = 256 - int(count_); i < pool.free_count; ++i) {
        free_[i] = u8(pool.free_stack[i] - pool.voices);
        *pool.free_stack[i] = {};
    }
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
