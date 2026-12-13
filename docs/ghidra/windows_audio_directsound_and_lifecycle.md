# Windows Sound System Lifecycle, DirectSound Buffer Management, and Voice List Processing (`0x577A0..0x678B0`)

## Target Binary
- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Image Base**: `0x00400000`

## Authenticated Routine Inventory

| Symbol | RVA | VA | Size | FPO `(size, locals, args, flags)` | SHA-256 |
|---|---:|---:|---:|---|---|
| `Audio_InitSoundSystem` | `0x577A0` | `0x004577A0` | 237 B | `(237, 0, 1, 521)` | `91f50fdf46ede172c85be89c2e51354447a89e998ddaf6eb88a924626f0cf2a4` |
| `Audio_MixCallback` | `0x57890` | `0x00457890` | 64 B | `(64, 0, 0, 0)` | `4220ca93d19cf045f4f5ba9065d1d19848e34106d3fe086ca54341d8d56c5bb3` |
| `Audio_ShutdownSoundSystem` | `0x578D0` | `0x004578D0` | 52 B | `(52, 0, 0, 0)` | `759c92a7a752db27e62ce6c331eafb39befaf5d2a090673fa038e7ca1147d2ea` |
| `Audio_SilenceOutputThunk` | `0x57910` | `0x00457910` | 5 B | `(5, 0, 0, 0)` | `42cfa1ac91d65ef91191af818fef4239798ef8bd0049da229a050535ce0bb142` |
| `Audio_SuspendSound` | `0x57920` | `0x00457920` | 39 B | `(39, 0, 0, 0)` | `ab2f2ffb81d2a2eafd9be3b8f219fc4887d716bc49800ffe311fb02b535e1da3` |
| `Audio_ResumeSound` | `0x57950` | `0x00457950` | 39 B | `(39, 0, 0, 0)` | `a174c3ab3bb8acce17fe53cac21d144a37e0409d37f5314f6466fac1685a2553` |
| `Audio_MixPoolToOutput` | `0x65F20` | `0x00465F20` | 122 B | `(122, 0, 2, 257)` | `64535bdfe35463d1b48916a109d5ed4797ea169f9705510d3cb2959d263c2e83` |
| `Audio_ProcessVoiceList` | `0x67180` | `0x00467180` | 189 B | `(189, 0, 1, 775)` | `87a2693cb4d54096f38794849085a9aee6568f8eab73e34e727a609a2e8f286b` |
| `Audio_SilenceDirectSoundBuffer` | `0x673D0` | `0x004673D0` | 309 B | `(309, 0, 0, 0)` | `516b90ee1260de743ab53d71aaeca3a136d00beb137633622c3e43139a264cc8` |
| `Audio_LockDirectSoundBuffer` | `0x67510` | `0x00467510` | 727 B | `(727, 0, 0, 0)` | `1833da35c07b22a722402bf81cdca2ca891b2fdc53541ca444e1df7c7d74dcc5` |
| `Audio_UnlockDirectSoundBuffer` | `0x677F0` | `0x004677F0` | 179 B | `(179, 0, 0, 0)` | `0abf8767fbb2f97ec2a6656b7dda791a71e71f1c058f38bafb978d108f8d2c2d` |
| `Audio_ShutdownDirectSound` | `0x678B0` | `0x004678B0` | 110 B | `(110, 0, 0, 264)` | `28ec654aed0f653fe6057a3a4913fae8dce57d1415bf45431486a49aeaab6941` |

## Authenticated Global State

| Symbol | VA | Size | Description |
|---|---:|---:|---|
| `g_dsIsPlaying` | `0x004BAD48` | 4 B | Nonzero when the active DirectSound output buffer is playing |
| `g_dsInitialized` | `0x004BAD4C` | 4 B | Nonzero (`1`) when DirectSound has been initialized |
| `g_soundSampleBanksPtr` | `0x0050ED44` | 4 B | Root pointer returned by `Audio_InitSampleBanks` (`&g_soundSampleBanks[0]`) |
| `g_dsLeadBytes` | `0x00520418` | 4 B | Lead distance in bytes added to play cursor to form write cursor |
| `g_dsTargetCursor` | `0x0052041C` | 4 B | End of safe write window (`g_dsWriteCursor + g_dsSamplesPerTick * g_dsBlockAlign`, wrapped) |
| `g_dsWriteCursor` | `0x00520420` | 4 B | Wrapped safe write cursor derived from play cursor + `g_dsLeadBytes` |
| `g_dsLockPtr1` | `0x00520424` | 4 B | First locked DirectSound buffer segment pointer |
| `g_dsLockPtr2` | `0x00520428` | 4 B | Second locked DirectSound buffer segment pointer |
| `g_dsUsePrimaryOnly` | `0x0052042C` | 4 B | `1` when mixing directly into `g_dsPrimaryBuffer` (`DSSCL_WRITEPRIMARY`), `0` when using `g_dsSecondaryBuffer` |
| `g_dsLastError` | `0x00520430` | 4 B | Last `HRESULT` returned by `IDirectSoundBuffer::Lock` |
| `g_dsNextWriteOffset` | `0x00520434` | 4 B | Next byte offset to lock in the circular DirectSound buffer |
| `g_dsPlayCursor` | `0x00520438` | 4 B | Current play cursor filled by `IDirectSoundBuffer::GetCurrentPosition` |
| `g_dsLockBytes1` | `0x0052043C` | 4 B | Byte length of first locked DirectSound buffer segment |
| `g_dsLockBytes2` | `0x00520440` | 4 B | Byte length of second locked DirectSound buffer segment |
| `g_dsBlockAlign` | `0x00520444` | 4 B | Bytes per output sample frame (`nBlockAlign`) |
| `g_dsBufferByteSize` | `0x00520448` | 4 B | Total byte capacity of the circular DirectSound buffer |
| `g_dsObject` | `0x0063C614` | 4 B | `IDirectSound *` COM interface pointer |
| `g_dsSampleRate` | `0x0063C620` | 4 B | Negotiated DirectSound sample rate (Hz) |
| `g_dsBitsPerSample` | `0x0063C624` | 4 B | Negotiated DirectSound bits per sample (`8` or `16`) |
| `g_dsChannelFlags` | `0x0063C628` | 4 B | Negotiated channel mode (`channels - 1`) |
| `g_dsSamplesPerTick` | `0x0063C62C` | 4 B | Number of sample frames per mixer sub-buffer tick |
| `g_dsBytesPerSampleFlag` | `0x0063C630` | 4 B | `(bits_per_sample / 8) - 1` |
| `g_dsLatencyTicks` | `0x0063C638` | 4 B | Requested latency ticks from `SoundInitConfig` |
| `g_dsRequestedChannels` | `0x0063C63C` | 4 B | Requested channel count from `SoundInitConfig` |
| `g_dsSecondaryBuffer` | `0x0063C640` | 4 B | `IDirectSoundBuffer *` secondary streaming buffer |
| `g_dsLockInfo` | `0x0063C650` | 16 B | `SoundLockInfo` (`ptr1`, `ptr2`, `samples1`, `samples2`) returned by `Audio_LockDirectSoundBuffer` |
| `g_dsPrimaryBuffer` | `0x0063C660` | 4 B | `IDirectSoundBuffer *` primary buffer |

## Behavioral Contracts
1. **`Audio_InitSoundSystem` (`0x577A0`)**:
   - Requires `g_soundInitialized == -1` on entry (otherwise returns `0`).
   - Clears `g_soundDisabled = 0`, calls `Audio_InitSampleBanks()`, and stores the result in `g_soundSampleBanksPtr` (`0x0050ED44`); returns `0` if `NULL`.
   - Copies `cfg->latency_ticks` and `cfg->channels` into `g_dsLatencyTicks` and `g_dsRequestedChannels`, then calls `Audio_InitDirectSound()`.
   - If `Audio_InitDirectSound()` returns `0`, sets `g_soundDisabled = 1` and returns `1` (graceful silent fallback).
   - Otherwise sets `g_soundInitialized = 1`, copies negotiated DirectSound parameters into `g_mixerConfig*`, and calls `Audio_InitMixerBuffers()`. On failure, calls `Audio_FreeAllSampleBanks()` and `Audio_ShutdownDirectSound()` and returns `0`.
   - Calls `Audio_InitVoicePool` on the global pool (`0x0063CAA0`), zeroes `g_voiceGenerationIds` (`512` bytes), and returns `1`.
2. **`Audio_MixCallback` (`0x57890`), `Audio_ShutdownSoundSystem` (`0x578D0`), `Audio_SilenceOutputThunk` (`0x57910`), `Audio_SuspendSound` (`0x57920`), `Audio_ResumeSound` (`0x57950`)**:
   - `Audio_MixCallback` pumps `Audio_LockDirectSoundBuffer()`, `Audio_MixPoolToOutput()`, and `Audio_UnlockDirectSoundBuffer()` until no more sub-buffers are ready to mix.
   - `Audio_ShutdownSoundSystem` shuts down DirectSound and mixer buffers (when not disabled), frees all sample banks, and sets `g_soundInitialized = -1`.
   - `Audio_SilenceOutputThunk` forwards directly to `Audio_SilenceDirectSoundBuffer()`.
   - `Audio_SuspendSound` and `Audio_ResumeSound` toggle `g_soundInitialized` between `1` and `0` around `Audio_ShutdownDirectSound()` / `Audio_InitDirectSound()` when `g_soundDisabled == 0`.
3. **`Audio_MixPoolToOutput` (`0x65F20`) and `Audio_ProcessVoiceList` (`0x67180`)**:
   - `Audio_MixPoolToOutput` copies `pool->master_volume` to `g_mixerMasterVolume`, reclaims finished voices, sorts voices by priority, clears scratch buffers, mixes active voices via `Audio_ProcessVoiceList`, and converts up to two locked output spans via `Audio_ConvertScratchToOutput` (`0x466150`).
   - `Audio_ProcessVoiceList` mixes up to `g_mixerMaxVoices` active voices via `Audio_MixVoiceIntoBuffer` (`0x465DD0`, clearing `g_mixerLeftClearFlag`), and for any remaining active voices beyond `g_mixerMaxVoices` advances their playback cursors via `Audio_AdvanceVoiceCursor`, wraps loops, and zeroes `frequency` when `position_int >= sample->length`.
4. **`Audio_SilenceDirectSoundBuffer` (`0x673D0`), `Audio_LockDirectSoundBuffer` (`0x67510`), `Audio_UnlockDirectSoundBuffer` (`0x677F0`), `Audio_ShutdownDirectSound` (`0x678B0`)**:
   - Operate on `g_dsPrimaryBuffer` when `g_dsUsePrimaryOnly == 1`, or `g_dsSecondaryBuffer` otherwise.
   - `Audio_LockDirectSoundBuffer` starts playback if `g_dsIsPlaying == 0`, queries `GetCurrentPosition`, checks whether `g_dsNextWriteOffset` lies outside the protected `[g_dsWriteCursor, g_dsTargetCursor)` window, calls `Lock` for `g_dsSamplesPerTick * g_dsBlockAlign` bytes (restoring and restarting playback on `DSERR_BUFFERLOST = 0x88780096`), and populates `g_dsLockInfo`.
   - `Audio_UnlockDirectSoundBuffer` calls `Unlock` and advances `g_dsNextWriteOffset` modulo `g_dsBufferByteSize`.
   - `Audio_ShutdownDirectSound` clears `g_dsInitialized` and releases `g_dsSecondaryBuffer`, `g_dsPrimaryBuffer`, and `g_dsObject`.

### DirectSound buffer selection and published lock result

The silence thunk at VA 0x457910 jumps to RVA 0x673D0. Audio_MixCallback
calls lock at 0x4578A5 and 0x4578C1 and unlock at 0x4578BC. Each of
these three routines selects the primary slot only when the mode is one.
The secondary slot is used otherwise. Silence and lock retain the selected
slot across COM calls and fetch its current pointer for the next call.
For example, the primary silence path fetches VA 0x63C660 before Stop,
Lock and Unlock. A saved interface pointer could become stale after Stop
or Lock. On lock failure the original returns before clearing the buffer.
On success it clears the configured byte count starting at the first span.

Both silence paths write zero to the initialized writable playback flag
at VA 0x4BAD48 (instruction starts 0x4673FC and 0x46748A). Both lock
paths read that cell before Play and write one after Play. On success,
lock publishes the two pointers and the two unsigned sample counts into
the 16-byte result at VA 0x63C650. The primary path writes offsets
0, 4, 8 and 12 at 0x467657, 0x467661, 0x467671 and 0x46767D.
The secondary path performs the same writes at 0x4677B6, 0x4677C0,
0x4677D0 and 0x4677DC. Both return the address of the first field.
The original PE places all four fields in writable virtual zero-fill.
The adjacent primary buffer pointer begins at 0x63C660.

Pinned VC4.2 inlines the slot helpers into each complete audio function.
Silence reproduces all 309 bytes under verified relocation. Lock and
unlock reproduce the 727- and 179-byte extents. Their operand selection
still differs, including the order of the write-window comparisons in
lock and the wrap-loop comparisons in unlock.

### Unlock cursor comparison order

The call at VA 0x4578BC in Audio_MixCallback reaches the complete
179-byte unlock routine. Ghidra verified the call and both DirectSound
paths in the Windows image with SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Each path invokes vtable slot 19 and advances the cursor using the globals
read after Unlock returns. At 0x46783D and 0x46787F the guard first loads
the write offset, compares the buffer length against it and exits on signed
greater-than. Each subtraction loads a fresh length into EAX. The following
signed test uses that same length against the updated offset in memory.
A zero buffer length can keep the routine in this loop.

The prior C while loop gave the same extent but ten different bytes.
Complete VC4.2 trials with separate guard and do/while tests, reversed
conditions, volatile operands and a local subtraction length still
reordered the reads or reversed the comparison encoding. A scoped inline
assembly block in the existing slot helper retains these eight instructions.
The COM call, byte-count arithmetic, return and primary/secondary selection
remain C. Both inlined paths match across the complete extent. The lock
routine at RVA 0x67510 still differs.

### Lock write-window access order

The authenticated image has calls at 0x4578A5 and 0x4578C1 in Audio_MixCallback.
Both buffer paths in the 727-byte lock routine start from the play cursor, read
the buffer length and then add the lead distance. Each subtracts the length
at most once. The read of the current target at 0x4675AE and the comparison
against the live next-write offset separate the two sides of a wrapped interval.
The nonwrapping test uses both bounds. Signed comparisons, including their
equality cases, determine whether the method gets called.

Complete pinned VC4.2 trials produced the original extent with the C window
tests but changed read order and comparison direction. After restoring the
write and overlap checks, the C target/length guards still differed by two
bytes per path. The slot-specific inline assembly keeps the target in EAX
and the requested byte count in ECX through the checks. A single private
header instantiates the same code for both globals, so the successful path
reloads its selected buffer after the cursor query. The Lock method offset
comes from AudioDSBufferVtbl. The initial calls, lost-buffer handling and
publication of the lock result remain C. Both paths agree across the complete
function under verified relocation.


### Current high-level unlock recovery controls

Fifteen complete-owner C/C++ controls preserve the existing assembly reference.
The nearest ordinary C candidate has ten differing bytes; the C++ cursor-snapshot
candidate has seven and also regresses five accepted siblings. No replacement or
frontend is adopted. Fresh authenticated instructions/callers, explicit storage/
frame diagnostics and independent comparisons are recorded in
[the source-context controls](windows_color_audio_source_context_controls.md).
