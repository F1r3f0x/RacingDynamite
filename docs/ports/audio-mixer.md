# The Windows mixer tick

[Audio_MixPoolToOutput](../../decomp/src/audio.c) copies the pool volume, reclaims and sorts voices, clears dirty scratch buffers, then processes the active list. The first output span starts at sample zero. If the second span has a pointer and a nonzero length, conversion restarts there at the first span's sample count. The [native caller test](../../tests/audio_mixer/caller.c) uses two frames followed by three. Its real sample row reads a synthetic volume table aligned to 512 bytes because the row replaces the low byte of the halfword index. See the [row instructions and layout](../ghidra/windows_audio_voice_mixer.md).

## Priority and the full pool

[Audio_SortVoicesByPriority](../../tracking/behavior/0x67240.json) computes each score from the sampled envelope, frequency, volume and priority bias. It uses the [unsigned high product](audio-high-product.md) for the envelope index, masks the shift to five bits and keeps the low 32 bits of each multiplication. Each round scans for the minimum score in the live slots and the maximum in the remaining list. Strict comparisons keep the first winner on ties. The game swaps those two voices if the maximum exceeds the minimum. The tail search starts at zero, so a nonpositive tail can leave the index from an earlier round in use.

At 256 voices the terminating zero overwrites the first score in the shared work array. Promoting a voice into slot zero can replace that terminator with its score. In the synthetic `full` case a later swap reads that score as a link, leaving a next pointer of 1,152. The comparison stops after inspecting the pointer. It does not dereference it or establish whether this happens in play. See the [original workspace evidence](../ghidra/windows_audio_voice_scheduling_matching.md).

## Clearing and processing

[Audio_ClearMixerScratchBuffers](../../tracking/behavior/0x660a0.json) handles the common, first-side and second-side buffers in that order. A nonzero flag skips the whole buffer. A zero flag causes one 16-bit zero store per sample, with a fresh buffer pointer and signed tick count on each iteration. The flag becomes one after the last write, including when the count starts at zero or below. Changing the pointer after the first write redirects the rest of the writes with the index already advanced.

[Audio_ProcessVoiceList](../../tracking/behavior/0x67180.json) counts list entries against the live voice limit. A stopped voice or one already at the end of its sample still takes a slot. A voice that plays uses the common buffer and clears its flag after mixing. Voices beyond the limit advance their [virtual cursor](audio-voice-cursor.md) without mixing. A single advance can consume several loops. The game subtracts the loop length and decrements the remaining count for each wrap, then stops the voice if its position reaches the sample length.

## Playing voices

The [public entry](../../tracking/behavior/0x65dd0.json) takes a voice,
an output pointer, a signed sample count and the mixer binding. The
[original call sites](../ghidra/windows_audio_voice_mixer.md#authenticated-complete-boundaries)
pass these values to three private helpers in registers. All their callers
are in [one C file](../../decomp/src/audio_voice_mixer.c). The C helpers take
explicit arguments. The row returns the new source position and fraction
in an `AudioMixRowCursor`. Existing outside callers still use the same
four-argument cdecl entry. The old private register calls are incompatible
with these helpers.

The [kernel](../../tracking/behavior/0x68ee8.json) divides unsigned frequency
by sample rate and drops four low bits of the fractional step. When the
integer step is nonzero only its low four bits contribute to the divisor
for the boundary calculation. For example, a step of 16 with zero fraction
causes a divide error. The row still advances by the full integer step when
mixing succeeds. A request that reaches the loop boundary exactly consumes
one loop and rewinds the integer position even when no output remains.
Reaching the sample end without loops clears the frequency.

The [chunk](../../tracking/behavior/0x68fde.json) caps signed volume at
65,535 without a lower clamp. It uses the low 32 bits of the product with
master volume. The [row](../../tracking/behavior/0x69035.json) substitutes
each source byte for the low eight bits of the resulting halfword index.
Each pair adds as a single 32-bit quantity. A carry from the first sample
therefore changes the second. The first source byte of the next pair is
read before the current pair is written and the second byte afterwards.
The odd tail adds just one word. Subtracting two from the count also
admits a one-word tail for −2,147,483,648 and −2,147,483,647 after wraparound.

The [comparison](../../tests/audio_voice/contract.py) starts each run at
the public entry. It checks shared reads and writes, private arguments,
cursor and loop changes, public stack and saved registers on return, and
selected access and divide faults. It includes overlapping source, table,
destination and scratch regions. The [native caller](../../tests/audio_mixer/caller.c)
mixes through the real pool and voice list. Mutations suppress the request
at three different stages or subtract the final pair. The tests exclude
exception resumption, private fault registers, concurrent mixers, unbounded
loops, device delivery and perceived sound quality.

## Converting to PCM

[Audio_ConvertScratchToOutput](../../tracking/behavior/0x66150.json) snapshots the three pointers and combines the three clear flags into a source mask. The common source feeds both stereo channels. The buffer called `g_mixerRightBuffer` contributes to the **first** channel and `g_mixerSurroundBuffer` to the second. Mono sums all selected sources. The low 16 bits wrap, unsigned output flips bit 15 and 8-bit output keeps the high byte. Mono silence uses four-byte stores with a word or byte tail.

The converter stores the first channel before rereading the common sample. Signed 8-bit stereo with mask 5 reads common before the second side on the right channel. Other routes combining the two read the second side first. Unsupported formats can return success without writing, even with a mask above 7. The same mask fails inside a supported format.

The first three format branches can reach another pass after writing. In the synthetic `live-width` case, a stereo word pair overwrites the width with 8. The next output pass writes bytes at the same destination. The `live-sign` and `live-stereo` cases exercise similar state overlaps. These are tests of observable order. They do not imply normal DirectSound buffers overlap game globals. See the [historical dispatch investigation](../ghidra/windows_audio_live_output_c_recovery.md).

## What the comparisons cover

The [Windows comparisons](../../tests/audio_mixer/contract.py) check scratch and mixer accesses, result and fault prefixes, the voice calls and selected changes to pointers, counts and links. They run the original game children in emulation and check all 64 normal output routes against a separate arithmetic calculation. The native caller uses the compiled game objects with an empty pool, a playing voice, a virtual voice and a pair that changes priority order. The negative controls change the right clear flag, unsigned bias, priority offset or publication of the common buffer after mixing.

These fixtures assume the Win32 calling convention with the direction flag clear. They exclude backward string operations with the flag set, unbounded or corrupt lists, invalid divisors, arbitrary races, exception resumption, real DirectSound submission and audible fidelity.
