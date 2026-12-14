# DirectSound buffer handling on Windows

[Audio_MixCallback](../../decomp/src/audio.c) tries to lock the next output region, runs the [pool mixer](audio-mixer.md) on each successful lock and unlocks it before trying again. The callback stops when the lock routine returns a null pointer. The [original call chain](../ghidra/windows_audio_stream.md) and [DirectSound layout](../ghidra/windows_audio_directsound_and_lifecycle.md) identify the routines and shared cells.

## Choosing a region

[Audio_LockDirectSoundBuffer](../../tracking/behavior/0x67510.json) requires the initialized flag to equal one. It selects the primary slot only when the primary-only setting is one. It reads the object from the selected slot again before each device call. If playback has not started, it calls Play and sets the playing flag even if Play fails.

The game replaces the device write cursor with the play cursor plus the configured lead. It treats the next tick of audio there as busy. In a 32-byte buffer with a play cursor of 4, lead of 4 and eight-byte tick, offsets 8 through 15 are busy. With the play cursor at 24, the interval wraps, protecting offsets 28 through 31 and 0 through 3. The game subtracts the size at most once from each endpoint. It compares signed offsets and uses the low 32 bits of the arithmetic.

If Lock reports a lost buffer, the game requests Restore and Play and returns without mixing. A different nonzero error also prevents mixing. On success, it publishes both pointers before dividing each byte count by the same block alignment. A zero alignment can fault after those pointer stores. A five-byte region with an alignment of two supplies two samples, while Unlock still receives five bytes.

## Advancing after an unlock

[Audio_UnlockDirectSoundBuffer](../../tracking/behavior/0x677f0.json) ignores the device return code. After Unlock it reads the tick count first and block alignment second. It advances by their product, regardless of the byte counts in the two regions. The [ordered traces](../../tests/audio_buffer/contract.py) check those reads even when reversing them would give the same offset. The signed wrapping loop rereads the buffer size before each subtraction and uses that size for the next comparison. The routine returns zero even after a successful advance.

## Evidence and limits

The [comparisons](../../tests/audio_buffer/contract.py) use controlled DirectSound methods and the authenticated callback. They compare arguments, access order, receiver changes, result, state, divide faults and selected invalid receivers. Cases include two successive successful locks, changed cursor arithmetic during Unlock and a size change during wrapping. The [native callback](../../tests/audio_buffer/caller.c) drives the compiled pool mixer, checks split silence output and observes a replacement receiver after Restore. Its controls change the lock length or the advance.

The earlier lock definition received inherited C credit because it dispatched through an included header. That header contained inline assembly. Both buffer routines now have self-contained C definitions and independent reviews. The fixtures assume the Win32 calling conventions and bounded cursor loops. They do not establish hardware timing, actual device recovery, arbitrary concurrent changes, nonterminating malformed sizes or audio fidelity.
