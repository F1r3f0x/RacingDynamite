/* Windows register voice mixer; original source filename unknown.
 * Complete public bridge and private code closure468EE8..4690F3.
 * Symbolic assembly exceptions preserve the non-C private ABI, PUSHAD,
 * instruction-ordered live state and real unsigned DIV faults.
 * See docs/ghidra/windows_audio_register_mixer_matching.md.
 */
#include "audio.h"

/* The audio state owner supplies the sole initialized mixer scratch. */

/* @original Audio_MixVoiceIntoBuffer (IGN_WIN.EXE @ 0x00465DD0, original source unknown)
 * @fidelity EXACT
 */
/* The public cdecl bridge saves the three nonvolatile register inputs.
 * Private entries below retain their original register ABI and fault context.
 * See docs/ghidra/windows_audio_register_mixer_matching.md. */
void Audio_MixVoiceIntoBuffer(SoundVoice *voice, int16_t *out_buf, int32_t sample_count,
    const volatile AudioMixerBinding *binding)
{
    __asm {
        mov esi, voice
        mov ebx, out_buf
        mov eax, sample_count
        mov edi, binding
        call Audio_MixVoiceKernel
    }
}

/* @original Audio_MixVoiceKernel (IGN_WIN.EXE @ 0x00468EE8, original source unknown)
 * @fidelity EXACT
 */
__declspec(naked)
void Audio_MixVoiceKernel(volatile SoundVoice *voice, int16_t *output, int32_t count,
    const volatile AudioMixerBinding *binding)
{
    __asm {
        mov g_mixerVoiceScratch.requested_count, eax
        mov g_mixerVoiceScratch.destination, ebx
        mov g_mixerVoiceScratch.voice, esi
        mov g_mixerVoiceScratch.binding, edi
        mov eax, [esi]SoundVoice.frequency
        xor edx, edx
        mov ebx, [edi]AudioMixerBinding.sample_rate
        div ebx
        mov g_mixerVoiceScratch.step_integer, eax
        xor eax, eax
        div ebx
        and eax, 0fffffff0h
        mov g_mixerVoiceScratch.step_fraction, eax
mix_segment:
        cmp [esi]SoundVoice.loop_remaining, 0
        je mix_nonloop
        mov ecx, [esi]SoundVoice.sample
        mov edx, [ecx]SoundSample.loop_start
        add edx, [ecx]SoundSample.loop_length
        sub edx, [esi]SoundVoice.position_int
        jmp mix_distance
mix_nonloop:
        mov ecx, [esi]SoundVoice.sample
        mov edx, [ecx]SoundSample.length
        sub edx, [esi]SoundVoice.position_int
mix_distance:
        xor eax, eax
        sub eax, [esi]SoundVoice.position_frac
        sbb edx, 0
        cmp g_mixerVoiceScratch.step_integer, 0
        je mix_fractional
        mov ebx, g_mixerVoiceScratch.step_fraction
        mov ecx, g_mixerVoiceScratch.step_integer
        shr ebx, 4
        shl ecx, 28
        or ebx, ecx
        shrd eax, edx, 4
        shr edx, 4
        div ebx
        cmp edx, 0
        je mix_count
        jmp mix_round_up
mix_fractional:
        div g_mixerVoiceScratch.step_fraction
        cmp edx, 0
        je mix_count
mix_round_up:
        inc eax
mix_count:
        cmp g_mixerVoiceScratch.requested_count, eax
        jge mix_boundary
        mov eax, g_mixerVoiceScratch.requested_count
        mov g_mixerVoiceScratch.chunk_count, eax
        mov eax, [esi]SoundVoice.sample
        mov eax, [eax]SoundSample.data
        call Audio_MixVoiceChunk
        ret
mix_boundary:
        mov g_mixerVoiceScratch.chunk_count, eax
        mov eax, [esi]SoundVoice.sample
        mov eax, [eax]SoundSample.data
        call Audio_MixVoiceChunk
        cmp [esi]SoundVoice.loop_remaining, 0
        je mix_stop
        mov eax, g_mixerVoiceScratch.chunk_count
        add g_mixerVoiceScratch.destination, eax
        add g_mixerVoiceScratch.destination, eax
        sub g_mixerVoiceScratch.requested_count, eax
        dec [esi]SoundVoice.loop_remaining
        mov eax, [esi]SoundVoice.sample
        mov eax, [eax]SoundSample.loop_length
        sub [esi]SoundVoice.position_int, eax
        cmp g_mixerVoiceScratch.requested_count, 0
        jg mix_segment
        ret
mix_stop:
        mov [esi]SoundVoice.frequency, 0
        ret
    }
}

/* @original Audio_MixVoiceChunk (IGN_WIN.EXE @ 0x00468FDE, original source unknown)
 * @fidelity EXACT
 */
__declspec(naked)
void Audio_MixVoiceChunk(volatile SoundVoice *voice, const volatile AudioMixerBinding *binding,
    uint8_t *source_data)
{
    __asm {
        mov g_mixerVoiceScratch.source_base, eax
        pushad
        push esi
        push edi
        mov ebx, [edi]AudioMixerBinding.volume_table
        sar ebx, 1
        mov eax, [esi]SoundVoice.volume
        cmp eax, 10000h
        jl mix_unclamped
        mov eax, 0ffffh
mix_unclamped:
        mov ecx, [edi]AudioMixerBinding.master_volume
        mul ecx
        shr eax, 16
        sar eax, 1
        add ebx, eax
        mov ecx, g_mixerVoiceScratch.chunk_count
        mov edx, [esi]SoundVoice.position_frac
        mov eax, g_mixerVoiceScratch.source_base
        add eax, [esi]SoundVoice.position_int
        mov esi, eax
        mov edi, g_mixerVoiceScratch.destination
        call Audio_MixSampleRow
        mov eax, esi
        pop edi
        pop esi
        sub eax, g_mixerVoiceScratch.source_base
        mov [esi]SoundVoice.position_int, eax
        mov [esi]SoundVoice.position_frac, edx
        popad
        ret
    }
}

/* @original Audio_MixSampleRow (IGN_WIN.EXE @ 0x00469035, original source unknown)
 * @fidelity EXACT
 */
__declspec(naked)
void Audio_MixSampleRow(AudioMixRowCursor *cursor)
{
    __asm {
        mov ebp, edx
        sub ecx, 2
        jl row_tail
        mov eax, g_mixerVoiceScratch.step_fraction
        mov edx, g_mixerVoiceScratch.step_integer
        add ebp, eax
        mov bl, [esi]
        adc esi, edx
        add ebp, eax
        mov eax, ebx
        mov al, [esi]
        adc esi, edx
        lea edi, [edi+4]
        mov dl, [eax*2]
        sub ecx, 2
        mov dh, [eax*2+1]
        jl row_last_pair
row_pairs:
        shl edx, 16
        mov eax, g_mixerVoiceScratch.step_fraction
        mov dl, [ebx*2]
        add ebp, eax
        mov dh, [ebx*2+1]
        mov bl, [esi]
        adc esi, g_mixerVoiceScratch.step_integer
        add edx, [edi-4]
        add ebp, eax
        mov eax, ebx
        mov [edi-4], edx
        mov al, [esi]
        mov edx, g_mixerVoiceScratch.step_integer
        lea edi, [edi+4]
        adc esi, edx
        mov dl, [eax*2]
        sub ecx, 2
        mov dh, [eax*2+1]
        jge row_pairs
row_last_pair:
        shl edx, 16
        mov eax, [edi-4]
        mov dl, [ebx*2]
        mov dh, [ebx*2+1]
        add edx, eax
        mov [edi-4], edx
row_tail:
        cmp ecx, -1
        jl row_done
        mov bl, [esi]
        add ebp, g_mixerVoiceScratch.step_fraction
        adc esi, g_mixerVoiceScratch.step_integer
        mov ax, [ebx*2]
        add word ptr [edi], ax
row_done:
        mov edx, ebp
        ret
    }
}

/* All address-bearing accesses above use these existing typed fields. */
typedef char Audio_MixerVoiceFields[(offsetof(SoundVoice, sample) == 0 && offsetof(SoundVoice, position_int) == 4 && offsetof(SoundVoice, position_frac) == 8 && offsetof(SoundVoice, volume) == 12 && offsetof(SoundVoice, frequency) == 16 && offsetof(SoundVoice, loop_remaining) == 20) ? 1 : -1];
typedef char Audio_MixerSampleFields[(offsetof(SoundSample, data) == 0 && offsetof(SoundSample, length) == 4 && offsetof(SoundSample, loop_start) == 8 && offsetof(SoundSample, loop_length) == 12) ? 1 : -1];
typedef char Audio_MixerScratchFields[(offsetof(AudioMixScratch, requested_count) == 0 && offsetof(AudioMixScratch, destination) == 4 && offsetof(AudioMixScratch, voice) == 8 && offsetof(AudioMixScratch, binding) == 12 && offsetof(AudioMixScratch, chunk_count) == 16 && offsetof(AudioMixScratch, step_integer) == 20 && offsetof(AudioMixScratch, step_fraction) == 24 && offsetof(AudioMixScratch, source_base) == 28) ? 1 : -1];
