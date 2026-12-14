# Windows WAVE sample loading

[Audio_LoadWavSample](../../tracking/behavior/0x587d0.json) opens a file in binary mode and checks for RIFF and WAVE. The [directory loader](../ghidra/windows_audio_sample_loaders.md) calls it for numbered `.WAV` files. See the [original chunk reader](../ghidra/windows_audio_wav_loader_schedule.md) and the [C implementation](../../decomp/src/audio.c).

## Chunk order and sizes

The game walks the declared RIFF size minus four bytes for the WAVE tag. Each chunk counts as an eight-byte header plus its declared length, with a one-byte seek after a positive odd running total. Unknown chunks are skipped. A format chunk reads 16 bytes and a fact chunk reads four, even when the declared size is smaller. The game skips any extra bytes. The fact value does not set the sample length.

A sampler chunk reads up to 84 bytes. When the loop count is nonzero, the game uses only the first loop and computes the length as end minus start, with no inclusive adjustment. A second shorter sampler chunk can leave the earlier loop fields in place. A missing loop uses the full sample. A zero span is replaced by sample length minus loop start after [envelope calculation](audio-sample.md).

## Sample conversion and errors

The game accepts data before the format. It checks for mono PCM only after closing the file. It stores the rate, rounds the bit count with `(bits + 7) & 0xf8`, then divides eight times the data size by that width. A zero width faults before the width and length are stored. Eight-bit samples have their sign bit flipped. Other widths keep their bytes and the envelope routine interprets them as 16-bit words.

A short data read frees the sample before closing the stream. Invalid format and bank insertion failures free the current sample. A second data chunk overwrites the previous pointer, leaking the first sample. A later parse error or a failed close also leaves an already read sample allocated.

## Evidence and limits

The [differential cases](../../tests/audio_wave/contract.py) compare file operations and offsets, allocation and release order, visible memory accesses, decoded data, bank state and selected faults. They use controlled CRT services and the authenticated group caller. The [native caller](../../tests/audio_wave/caller.c) reads an actual temporary file with 129 samples and a loop after a pad byte. It checks the PCM, envelope, rate and loop fields and detects a change to the sign conversion.

The comparison treats private read buffers by role. It excludes indeterminate fields in an undersized first sampler chunk, arbitrary corrupt sizes, caller stack aliases, concurrent file edits and recovery after a fault. These tests do not measure audio fidelity.
