# Windows sample directories

[Menu_InitAudio](../../decomp/src/menu.c) loads bank zero from `baltazar\data\sound\`. [Race sound initialization](../../decomp/src/race_sound_init.c) loads individual groups for effects, the level and each car. Both paths use the same directory walk. See the [original bank and group analysis](../ghidra/windows_audio_banks_native.md).

## Bank walk

[Audio_LoadSampleBank](../../tracking/behavior/0x59140.json) accepts banks zero through seven. It frees the old bank before searching. It visits directories whose first character is not a dot, including hidden and system directories. A leading decimal number selects the group. Other names select group zero. A failed group load does not stop enumeration or change the bank's success result.

## Group walk

[Audio_LoadSampleGroup](../../tracking/behavior/0x58e00.json) checks the same bank limits and accepts groups zero through 127. It frees the old group before searching. It skips directories, hidden files, system files and names without a leading digit. Both walks accumulate the prefix modulo 2³². The group walk passes the resulting index to the decoder without checking the 16-slot sample table.

The decoder sees the original filename. The group uppercases only the suffix from the first dot, so `12-engine.rW8` selects slot 12 and `12.engine.rW8` is skipped. The exact recognized suffixes are [WAV](audio-wave.md), [PAT](audio-instruments.md), [RW8](audio-sample.md) and [XI](audio-instruments.md), each including the leading dot. A decoder must return exactly one. Any other value stops the group walk with zero and leaves its search handle open.

Both walks save the wildcard before freeing existing data and accept a trailing backslash. A failed initial search still calls the close routine with the invalid handle and returns one. When the path is empty, the preceding scratch byte can change the search pattern.

## Evidence and limits

The [differential cases](../../tests/audio_directories/contract.py) compare bank and group memory, public reads, directory operations, file paths, dispatch arguments, handle lifetime, cleanup and returns against the Windows executable. Directory services and heap release are controlled. The bank comparison controls group results. The group comparison controls decoder results. Cases with out-of-range sample indices end at the decoder boundary. The empty path cases use two initial stack fills.

The [native test](../../tests/audio_directories/caller.c) creates a private directory and a real raw sample. It sets the DirectSound initialized flag so that the game takes the sound-disabled branch and still loads the menu bank. It checks both the group and the sample at index 12. Changing either number parser to use base eleven puts the data in slot 13 and fails the check.

The comparisons exclude arbitrary stack contents, overflowing paths and extensions, non-ASCII case mappings, concurrent directory changes, invalid writes beyond the sample table and audio device behavior.
