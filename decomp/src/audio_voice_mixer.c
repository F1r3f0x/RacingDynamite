/* Windows voice mixing. Only the public entry has callers outside this
 * owner. The private register arguments are explicit in these C calls. */
#include "audio.h"

/* @original Audio_MixVoiceIntoBuffer (IGN_WIN.EXE @ 0x00465DD0) */
void Audio_MixVoiceIntoBuffer(SoundVoice *voice, int16_t *out_buf, int32_t sample_count,
    const volatile AudioMixerBinding *binding)
{
    Audio_MixVoiceKernel(voice, out_buf, sample_count, binding);
}

/* @original Audio_MixVoiceKernel (IGN_WIN.EXE @ 0x00468EE8) */
void Audio_MixVoiceKernel(volatile SoundVoice *voice, int16_t *output, int32_t count,
    const volatile AudioMixerBinding *binding)
{
    const volatile SoundSample *sample;
    uint32_t frequency, rate, high, low, divisor, step, chunk;
    unsigned i;

    g_mixerVoiceScratch.requested_count = count;
    g_mixerVoiceScratch.destination = output;
    g_mixerVoiceScratch.voice = (SoundVoice *)voice;
    g_mixerVoiceScratch.binding = binding;
    frequency = voice->frequency;
    rate = binding->sample_rate;
    g_mixerVoiceScratch.step_integer = frequency / rate;
    high = frequency % rate;

    /* Expand the remainder to a binary fraction with four low bits clear. */
    step = 0;
    for (i = 0; i < 28; ++i) {
        uint32_t carry = high >> 31;
        high <<= 1;
        step <<= 1;
        if (carry || high >= rate) {
            high -= rate;
            ++step;
        }
    }
    g_mixerVoiceScratch.step_fraction = step << 4;

    do {
        /* Subtract the current 32.32 position from the next boundary. */
        if (voice->loop_remaining) {
            sample = voice->sample;
            high = sample->loop_start;
            high += sample->loop_length;
        } else {
            sample = voice->sample;
            high = sample->length;
        }
        high -= voice->position_int;
        low = 0u - voice->position_frac;
        high -= low != 0;

        if (g_mixerVoiceScratch.step_integer) {
            /* Only four bits of the integer step survive this shift. */
            divisor = g_mixerVoiceScratch.step_fraction >> 4;
            divisor |= g_mixerVoiceScratch.step_integer << 28;
            low = (low >> 4) | (high << 28);
            high >>= 4;
        } else {
            divisor = g_mixerVoiceScratch.step_fraction;
        }

        /* Windows faults on a zero divisor or a quotient wider than
         * 32 bits. Divide one bit at a time and round up on a remainder. */
        if (high >= divisor) {
            volatile uint32_t numerator = 1, zero = 0;
            volatile uint32_t fault = numerator / zero;
            (void)fault;
        }
        for (i = 0; i < 32; ++i) {
            uint32_t carry = high >> 31;
            high = (high << 1) | (low >> 31);
            low <<= 1;
            if (carry || high >= divisor) {
                high -= divisor;
                ++low;
            }
        }
        chunk = low + (high != 0);
        if (g_mixerVoiceScratch.requested_count < (int32_t)chunk) {
            g_mixerVoiceScratch.chunk_count = g_mixerVoiceScratch.requested_count;
            sample = voice->sample;
            Audio_MixVoiceChunk(voice, binding, sample->data);
            return;
        }

        g_mixerVoiceScratch.chunk_count = chunk;
        sample = voice->sample;
        Audio_MixVoiceChunk(voice, binding, sample->data);
        if (!voice->loop_remaining) {
            voice->frequency = 0;
            return;
        }
        /* Two separate byte advances are visible in the shared scratch. */
        chunk = g_mixerVoiceScratch.chunk_count;
        g_mixerVoiceScratch.destination = (int16_t *)((uintptr_t)g_mixerVoiceScratch.destination + chunk);
        g_mixerVoiceScratch.destination = (int16_t *)((uintptr_t)g_mixerVoiceScratch.destination + chunk);
        g_mixerVoiceScratch.requested_count = (int32_t)((uint32_t)g_mixerVoiceScratch.requested_count - chunk);
        voice->loop_remaining = (int32_t)((uint32_t)voice->loop_remaining - 1);
        sample = voice->sample;
        high = sample->loop_length;
        voice->position_int = (int32_t)((uint32_t)voice->position_int - high);
    } while (g_mixerVoiceScratch.requested_count > 0);
}

/* @original Audio_MixVoiceChunk (IGN_WIN.EXE @ 0x00468FDE) */
void Audio_MixVoiceChunk(volatile SoundVoice *voice, const volatile AudioMixerBinding *binding,
    uint8_t *source_data)
{
    AudioMixRowCursor row;
    uint32_t half_index, gain;
    int32_t volume;
    volatile uintptr_t source;

    g_mixerVoiceScratch.source_base = source_data;
    half_index = (int32_t)(uintptr_t)binding->volume_table >> 1;
    volume = voice->volume;
    if (volume >= 65536)
        volume = 65535;
    gain = (uint32_t)volume * binding->master_volume;
    row.table_half_index = half_index + (gain >> 17);
    row.count = g_mixerVoiceScratch.chunk_count;
    row.fraction = voice->position_frac;
    source = (uintptr_t)g_mixerVoiceScratch.source_base;
    row.sample_position = (uint8_t *)(source + voice->position_int);
    row.output = g_mixerVoiceScratch.destination;
    Audio_MixSampleRow(&row);
    voice->position_int = (int32_t)((uintptr_t)row.sample_position -
                                    (uintptr_t)g_mixerVoiceScratch.source_base);
    voice->position_frac = row.fraction;
}

/* @original Audio_MixSampleRow (IGN_WIN.EXE @ 0x00469035) */
void Audio_MixSampleRow(AudioMixRowCursor *cursor)
{
    uintptr_t source = (uintptr_t)cursor->sample_position;
    volatile uint32_t *out = (volatile uint32_t *)cursor->output;
    uint32_t table = cursor->table_half_index & 0xffffff00u;
    uint32_t phase = cursor->fraction;
    int32_t count = (int32_t)cursor->count;
    uint32_t step, whole, first, second, pair;
    volatile uint32_t prior;

    /* Replacing the low byte of the halfword index discards any
     * misalignment within the 256-entry volume row. */
#define SAMPLE_ADDRESS() ((table | *(const volatile uint8_t *)source) * 2u)
#define TABLE_BYTES(a) ((const volatile uint8_t *)(a))
    if (count >= 2) {
        step = g_mixerVoiceScratch.step_fraction;
        whole = g_mixerVoiceScratch.step_integer;
        first = SAMPLE_ADDRESS();
        phase += step;
        source += whole + (phase < step);
        second = SAMPLE_ADDRESS();
        phase += step;
        source += whole + (phase < step);
        pair = (uint32_t)TABLE_BYTES(second)[0] << 16;
        pair |= (uint32_t)TABLE_BYTES(second)[1] << 24;
        count -= 2;

        while (count >= 2) {
            /* Fetch the next pair across the previous packed write.
             * The low sample can carry into the high sample. */
            step = g_mixerVoiceScratch.step_fraction;
            pair |= TABLE_BYTES(first)[0];
            pair |= (uint32_t)TABLE_BYTES(first)[1] << 8;
            first = SAMPLE_ADDRESS();
            phase += step;
            source += g_mixerVoiceScratch.step_integer + (phase < step);
            *out += pair;
            ++out;
            second = SAMPLE_ADDRESS();
            phase += step;
            source += g_mixerVoiceScratch.step_integer + (phase < step);
            pair = (uint32_t)TABLE_BYTES(second)[0] << 16;
            pair |= (uint32_t)TABLE_BYTES(second)[1] << 24;
            count -= 2;
        }
        prior = *out;
        pair |= TABLE_BYTES(first)[0];
        pair |= (uint32_t)TABLE_BYTES(first)[1] << 8;
        *out++ = prior + pair;
    }

    /* The original tail tests the signed value after subtracting two,
     * which also admits INT_MIN and INT_MIN + 1 after wraparound. */
    if ((int32_t)((uint32_t)count - 2) >= -1) {
        uint16_t sample;
        first = SAMPLE_ADDRESS();
        step = g_mixerVoiceScratch.step_fraction;
        phase += step;
        source += g_mixerVoiceScratch.step_integer + (phase < step);
        sample = *(const volatile uint16_t *)first;
        *(volatile uint16_t *)out += sample;
    }
#undef TABLE_BYTES
#undef SAMPLE_ADDRESS
    cursor->sample_position = (uint8_t *)source;
    cursor->fraction = phase;
}

/* All address-bearing accesses above use these existing typed fields. */
typedef char Audio_MixerVoiceFields[(offsetof(SoundVoice, sample) == 0 && offsetof(SoundVoice, position_int) == 4 && offsetof(SoundVoice, position_frac) == 8 && offsetof(SoundVoice, volume) == 12 && offsetof(SoundVoice, frequency) == 16 && offsetof(SoundVoice, loop_remaining) == 20) ? 1 : -1];
typedef char Audio_MixerSampleFields[(offsetof(SoundSample, data) == 0 && offsetof(SoundSample, length) == 4 && offsetof(SoundSample, loop_start) == 8 && offsetof(SoundSample, loop_length) == 12) ? 1 : -1];
typedef char Audio_MixerScratchFields[(offsetof(AudioMixScratch, requested_count) == 0 && offsetof(AudioMixScratch, destination) == 4 && offsetof(AudioMixScratch, voice) == 8 && offsetof(AudioMixScratch, binding) == 12 && offsetof(AudioMixScratch, chunk_count) == 16 && offsetof(AudioMixScratch, step_integer) == 20 && offsetof(AudioMixScratch, step_fraction) == 24 && offsetof(AudioMixScratch, source_base) == 28) ? 1 : -1];
