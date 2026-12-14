# Windows raw samples and volume envelopes

The [directory loader](../ghidra/windows_audio_banks_native.md) dispatches a numbered `.RW8` file to [Audio_LoadRawSample](../../tracking/behavior/0x586a0.json). A successful load keeps the original bytes, stores a rate of 22,050 Hz and a width of eight bits, and sets a loop covering the entire sample. The [native test](../../tests/audio_sample/caller.c) creates a 129-byte file, loads it through the directory and bank routines, and checks sample three in bank one, group two. It also checks all 64 envelope values.

## File and allocation failures

The game opens the file in binary mode to measure its size. It saves the descriptor, closes it, then rejects **descriptor zero**. An empty file opened with a positive descriptor can reach a divide fault. The second open uses the shared `rb` string. A short read releases the sample before closing the stream. A failed stream close or rejected bank registration also releases the sample. The underlying sample allocator writes through its return pointer without checking for null. A failed allocation can therefore fault before the loader reaches its own null check. See the [original file call sequence](../ghidra/windows_audio_raw_matching.md).

## Signed sample differences

[Audio_BuildSampleEnvelope](../../tracking/behavior/0x59580.json) subtracts one from the length with 32-bit wrap, divides by 64 with signed truncation and calls the [reciprocal helper](audio-reciprocal.md). Lengths zero through 64 give a zero divisor. The helper faults before the reciprocal, shift or envelope is written.

Each bin averages the absolute differences between adjacent samples. The second sample in one pair is read again as the first sample of the next pair, even across bins. The eight-bit path treats bytes as signed and shifts the sum left eight bits before division. All other widths use signed 16-bit words. The game shifts the peak down until it fits in a byte, stores eight minus the shift count, then writes all 64 shifted bin values. The [voice priority calculation](audio-mixer.md) later uses this metadata. See the [original envelope instructions](../ghidra/windows_audio_envelope_matching.md).

## Comparison limits

The [differential cases](../../tests/audio_sample/contract.py) compare argument values, memory access order, state, results, selected faults, and the original directory and raw callers. They model CRT file, directory and heap services. A separate calculation checks normal bins. The native caller exercises the compiled objects with the pinned runtime and a real temporary file. Changing the rate or the published shift fails that run.

The fixtures exclude arbitrary corrupt sizes, caller stack aliases, exception recovery, concurrent file changes, full bank discovery and sound quality.
