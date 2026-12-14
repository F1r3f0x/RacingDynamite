# Windows PAT and XI samples

The [sample group routine](../ghidra/windows_audio_sample_loaders.md) routes numbered files to the appropriate decoder. Both decoders read a single sample, close the stream and publish its length and loop fields in bytes. For 16-bit samples they then halve each field with signed division toward zero. An odd trailing byte stays in memory outside the decoded sample count.

## Patch files

[Audio_LoadPatSample](../../tracking/behavior/0x582b0.json) copies the writable signature before opening the file. The first 335 bytes must begin with `GF1PATCH110` and its terminating zero. Byte offsets 247, 251 and 255 hold the wave length and two loop endpoints. The game subtracts the endpoints with 32-bit wrap **before** converting the span to samples. For example, a 16-bit wave with endpoints 5 and 22 has a loop start of 2 and length 8. A reversed span can remain negative.

The rate is an unsigned word at offset 259. Bit zero of byte 294 selects 16-bit samples. Bit one requests a sign-bit flip in each complete sample before envelope calculation.

## Extended instruments

[Audio_LoadXiSample](../../tracking/behavior/0x584d0.json) seeks directly to offset 298 and reads 40 bytes. The first three little-endian words of 32 bits give wave length, loop start and loop span. Bit four of byte 14 selects 16-bit samples. The rate is always 22,050 Hz. The decoder starts at zero and accumulates deltas in place, wrapping at eight or sixteen bits. It does not check the instrument prefix.

## Storage and failures

Both loaders build the [volume envelope](audio-sample.md) on the decoded data before filling a zero loop span with the sample length minus the start. This includes a one-byte span truncated to zero. A short wave read frees the allocation before closing the stream. A close failure or failed bank insertion frees the allocation. Very short samples can fault in the reciprocal calculation.

The [comparisons](../../tests/audio_instrument/contract.py) use the original caller, controlled directory, file and allocation services, and a separate calculation of decoded samples and envelopes. They compare public memory accesses, calls, results and selected faults. Private header destinations are compared by role. The [native caller](../../tests/audio_instrument/caller.c) loads two temporary files through the group routine and checks that both decode to the same 129 signed samples. Changing the sign flag test or subtracting XI deltas fails that check.

These cases cover bounded inputs and selected malformed fields. They do not establish behavior for arbitrary allocation sizes, stack aliases, concurrent file edits, multiple instrument layers, audio playback quality or recovery after faults.
