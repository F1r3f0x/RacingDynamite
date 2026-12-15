# Authentic Windows DirectSound initializer

Target standard `IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Ghidra MCP responds; the active authentic program is the user-provided assumption.
Local fingerprint, FPO, instructions, import thunk and loaded-image initializers
independently corroborate the evidence. No DOS binary evidence is used.

## Provenance and interfaces

`Audio_InitDirectSound`: RVA0x67920 / VA0x467920,1531 bytes,369 instructions,
FPO `(1531,58,0,5152)`, SHA256
`42ce2a233fdf4841ab27ec7fc3f8227bad8e826a93b0273d2d448a1184835b74`.
Actual teardown RVA678B0 / VA4678B0 has110 bytes, FPO `(110,0,0,264)`, SHA256
`28ec654aed0f653fe6057a3a4913fae8dce57d1415bf45431486a49aeaab6941`.
Its bytes/FPO are independently checked before paired execution.
Three actual RETs end at467D2C/467F0D/467F1A. The only direct call is4679E2
through the authentic DirectSoundCreate thunk4787A2; remaining calls are stdcall
COM vtable entries. The no-argument public cdecl ABI preserves EBX/ESI/EDI/EBP.
A decompiler's stdcall guess with zero arguments cannot distinguish that ABI.
Original translation-unit filename and compiler remain unknown.

Typed device entries are Release08, CreateSoundBuffer0C, GetCaps10 and
SetCooperativeLevel18. Buffer entries are Release08, GetCaps0C, Play30 and
SetFormat38; existing cursor/lock/unlock/restore slots remain unchanged.
Original layout is PCMWAVEFORMAT16, DSBUFFERDESC20, DSBCAPS20 and DSCAPS96,
not the larger later WAVEFORMATEX/DSBUFFERDESC versions. Compile-time sizes
check the binding. HWND493738 already belongs to surface.c and is reused.
Device pointer63C614 and all negotiated parameters retain existing audio state.
Opaque63C634 is zero initially and receives4; no unsupported semantic name is
invented. Actual loaded PE BSS is zero-filled independently of raw file offsets.

## Original behavior

Already initialized1 returns0. Otherwise store opaque4, clear primary/secondary,
primary-only and initialized, then call DirectSoundCreate(NULL,&device,NULL).
Try WRITEPRIMARY4; on failure try EXCLUSIVE3. Create the primary buffer with
flags1. Both paths try six formats in this order:

| index | channels | Hz | bits |
| --- | ---: | ---: | ---: |
|0|1|22050|16|
|1|2|22050|16|
|2|1|44100|16|
|3|1|22050|8|
|4|2|22050|8|
|5|2|44100|8|

After every SetFormat, including a failure, publish negotiated rate/channel/bits
and byte-depth fields. Requested channels63C63C do not choose this table.
The primary path queries buffer caps, chooses tick=Hz/100 and latency*tick*align.
The secondary path creates flagsE8 with one second of bytes, queries its actual
buffer size, chooses (latency+27)*tick*align, then reduces27 to2 only if device
caps succeeds and flag20 is clear. Both paths clamp using signed comparison
against buffer_bytes-tick*align, preserving wrapped32-bit arithmetic and even
negative lead sizes. Play(0,0,1) results are ignored. Successful setup publishes
is-playing/initialized1 and returns1.

Failure returns0 without releasing or rolling back partially created objects.
Actual existing shutdown678B0 also refuses to release when initialized is not1.
Tests must preserve this original partial-failure behavior. No invented retry,
silence fallback, cleanup or audio redesign is part of reconstruction.

## Reproducible validation

`uv run python tools/verify_audio_directsound_init.py` builds the complete central
production modules, including real audio and the surface-owned HWND. Its346
original/C emulator scenarios compare return values, every selected DirectSound
state word,64KiB fixture arena, API order/arguments/format bytes and state at
each boundary. They execute actual initializer and conditional actual110-byte
shutdown, with stack and four nonvolatile registers checked. DirectSoundCreate
and COM responses are explicit test models, not production dependencies.
The same346 native controlled cases and345 actual teardown calls compare API
records, format bytes, boundary/final state and returns through owned Win32
threads. Hardware execution breakpoints observe both actual entries; public
nonvolatile registers/stack and twelve masked x87 precision/rounding settings
are checked. Original mapped code receives standard HIGHLOW relocations and
IAT API bindings; no instruction patches. The rebuilt DLL is forced away from
its preferred base. Audio is compiled as a complete GCC i386 C89 module in the
central Clang/GCC harness; existing unrelated validation boundaries are retained
in that broader DLL but are not initializer or teardown dependencies.

A separate owned hidden HWND test binds the host's real DirectSoundCreate and
executes actual device initialization/teardown in both images. On the current
host both selected primary-only22050Hz16-bitmono,32768-byte buffer,tick220,
lead1320; teardown succeeded. These observations are recorded separately from
controlled API models and can vary by host. Playback HRESULTs remain ignored
by the original; a successful initializer does not establish audible output.
The native archive preserves DLL, probe, generated cases, full audio object,
production command, import definitions, result log, host/compiler manifest.
Fresh `--record`, full119-contract renewal/audits/exports/staged gates are
required for completion. The binding is ADAPTED DEV-013.

## Limitations and next work

Original compiler/code generation, Win95, raw/instruction/linked equality,
arbitrary external mutation, image/stack aliases and fault prefixes are unproven.
Modeled COM coverage and separate actual initialization observations do not establish streaming or audible output. Actual
streaming, loaded-sample lifetime, complete mixer/device integration and all
whole-game startup/menu/render/input/audio/race acceptance remain open.

## Playback cursor and lock storage

The original DirectSound consumers use thirteen consecutive DWORDs at
VA 0x00520418 through 0x00520448. The words belong to the virtual
zero-filled tail of the writable data section. In order, they hold
the lead byte count, target cursor, write cursor, two lock pointers,
primary-buffer selector, last lock result, next write offset, play
cursor, two locked byte counts, block alignment and buffer size.

The original has 134 HIGHLOW operands addressing these words. They
occur in the silence routine at RVA 0x673D0, lock at 0x67510, unlock
at 0x677F0 and initialization at 0x67920. For example, the lock call
passes the two pointer slots and two byte-count slots as four separate
output arguments. The unlock call reads those same four slots. These
typed externals now resolve into the shared zero-filled region.

### Cooperative path and stack format candidates

At RVA `0x67920`, the authenticated initializer allocates 232 bytes and
places three adjacent six-DWORD arrays of channels, rates and bit depths at
saved-register ESP + 0x3c, + 0x54 and + 0x6c. All 18 entries are written
before the early return. The successful level-4 branch stays on the primary
path. The level-3 fallback negotiates its format independently. The two
SetFormat calls are at VAs `0x467b1e` and `0x467e2b`. The initializer
writes the shared mode flag twice in its instruction stream and never reads
it. The distinct paths also publish channel and bit-depth fields in different
orders. The source now keeps those paths and the candidate arrays local.
The linked build reproduces the frame size, table offsets and two distinct
SetFormat calls. Across 34 ordinary negotiation fixtures the original, prior
and current builds agreed. When the SetFormat callback overwrote the shared
flag, 26 of the 34 prior traces diverged. The current traces agreed in all
34 cases, including call arguments, return values and twelve playback
fields. The 1,303-byte initializer still differs from the original 1,531-byte
body in instruction scheduling and control flow.

### Negotiation frame and zero initialization

The original entry at VA 0x467920 saves four registers and reserves 232
bytes for the negotiation frame. The PCM format begins 232 bytes below the
entry stack pointer. Relative to the format, the secondary-path tick count
is at +16, block alignment at +20, the 20-byte buffer descriptor at +24,
and six-element channel, rate and depth tables at +44, +68 and +92. The
20-byte buffer capability record follows at +116 and the 96-byte device
capability record at +136. Their combined extent is exactly 232 bytes.
The source frame checks these offsets individually.

Both cooperative paths clear all five descriptor DWORDs before populating
the primary buffer request. Each format attempt clears all four PCM DWORDs.
On successful secondary negotiation the routine clears and reconstructs
both records before creating the secondary buffer. The fallback retains the
selected rate and depth across SetFormat, rereads the channel count and uses
the saved alignment word. The primary path retains the channel and bit-depth
values and reloads the sample rate after SetFormat. Signed division by eight
computes alignment and bytes per sample. The sample tick calculation uses
unsigned division by 100.

The store at VA 0x4679A7 sets the writable DWORD at 0x63C634 to four.
It follows the already-initialized return and precedes DirectSoundCreate.
This cell lies in the authenticated virtual zero-fill between the bytes-per-
sample flag and the latency count. No runtime meaning beyond that store is
established. The initializer still differs in instruction selection and
control flow.

The [reviewed C startup](../ports/audio-startup.md) checks both cooperative branches, live state and the native sound-system caller. Its measured build uses the pinned C toolchain.
