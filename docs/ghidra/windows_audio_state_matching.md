# Native sound/mixer state and callee correspondence recovery

Authenticated original Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner: complete production audio translation unit, `decomp/src/audio.c`, and
its existing shared native types/layout assertions. Original source filename
and translation-unit boundaries remain unknown.

This is an investigation checkpoint, before implementation. The baseline at
`c35ec32` is 185 relocation-aware function matches, 398 different and 36 blocked
among 619 reconstructed functions. No new address correspondences, source
changes or audio matches are claimed here. All 71 sourced audio routines must
be compared when the implementation resumes.

The declared audio blocker RVAs are `0x577a0`, `0x57890`, `0x578d0`, `0x57920`,
`0x57950`, `0x579b0`, `0x57aa0`, `0x586a0`, `0x65f20`, `0x65fa0`, `0x660a0`
and `0x678b0`. They cover lifecycle, voice handles, raw sample loading, mixer
buffers and DirectSound shutdown. Their shared global/callee correspondences
remain unfinished. Preserve the existing matches and layout assertions while
recovering those correspondences from original instructions and callers.

Local inspection artifacts are `build/audio-state-original.txt`,
`build/audio-state-callers.json` and `build/audio-state-ghidra.json`. They are
working evidence, not committed comparison results. Old behavioral receipts
are historical and cannot establish an instruction match. Relocation-aware
function equality also does not establish exact executable equality.


## State correspondence implementation

Original lifecycle instructions at VA4577a0..457aef establish initialized=-1
at4ba7a4, disabled50ed40, sample-bank pointer50ed44, generation array50ed48
and voice pool63caa0. Init uses REP STOSD count128 for the 256 signed16
IDs. Play uses 36-byte voice slots, generation increment skipping zero and
signed generation addition into the handle. No handle bounds guard is added.
Pool members are active_head+0, voices+4, free_stack+2404h, free_count+2804h
and master_volume+2808h; one base symbol preserves actual member addends.
Original465fd0 initializes the pool through those same offsets.

Mixer initializer465df0, output driver465f20, free465fa0 and clear4660a0
establish the state and seven separate configuration cells below. Binding is
one12-byte record: table+0, sample_rate+4, master_volume+8. No overlapping
aliases are introduced. Original allocation failures and free-without-clearing
behavior are retained. Clear routines reload buffer/count within each loop.

Lifecycle4577a0 supplies DirectSound latency/requested channels and copies
five DS format values into mixer configuration. Shutdown4678b0 establishes
object, secondary, primary and initialized cells; it releases secondary then
primary then object only when object exists, returns0, and leaves buffer
pointers alone when object is null. Original flags4ba7a4 and4bad4c remain
file-backed -1/0. Every other listed state is within the authenticated PE's
loader-zero virtual tail and uses a tentative C definition rather than an
explicit initialized-data definition. No original section data is copied.

Raw sample loader4586ad calls470e90 with path and binary-open flag8000h.
The complete26-byte CRT wrapper470e90 forwards path/flags/mode plus40h to
470eb0. `__open` is the COFF spelling of SDK `_open`, not a new source stub.

| C object | Verified original VA | Bytes |
|---|---|---:|
| `g_soundInitialized` | `0x004ba7a4` | 4 |
| `g_soundDisabled` | `0x0050ed40` | 4 |
| `g_soundSampleBanksPtr` | `0x0050ed44` | 4 |
| `g_voiceGenerationIds` | `0x0050ed48` | 512 |
| `g_voicePool` | `0x0063caa0` | 10252 |
| `g_mixerRightClearFlag` | `0x005203d0` | 4 |
| `g_mixerSamplesPerTick` | `0x005203d4` | 4 |
| `g_mixerChannels` | `0x005203d8` | 4 |
| `g_mixerMonoOrLeftBuffer` | `0x005203dc` | 4 |
| `g_mixerSurroundBuffer` | `0x005203e0` | 4 |
| `g_mixerVolumeTableRaw` | `0x005203e4` | 4 |
| `g_mixerStepDivisor` | `0x005203e8` | 4 |
| `g_mixerSurroundClearFlag` | `0x005203ec` | 4 |
| `g_mixerFormatFlags` | `0x005203f0` | 1 |
| `g_mixerMaxVoices` | `0x005203f4` | 4 |
| `g_mixerBinding` | `0x005203f8` | 12 |
| `g_mixerOutputBufferBytes` | `0x00520404` | 4 |
| `g_mixerBitsPerSample` | `0x00520408` | 4 |
| `g_mixerScratchRaw` | `0x0052040c` | 4 |
| `g_mixerLeftClearFlag` | `0x00520410` | 4 |
| `g_mixerRightBuffer` | `0x00520414` | 4 |
| `g_mixerConfigMaxVoices` | `0x0063c670` | 2 |
| `g_mixerConfigChannels` | `0x0063c672` | 2 |
| `g_mixerConfigSampleRate` | `0x0063c674` | 4 |
| `g_mixerConfigBitsPerSample` | `0x0063c678` | 4 |
| `g_mixerConfigFlags` | `0x0063c67c` | 4 |
| `g_mixerConfigSamplesPerTick` | `0x0063c680` | 4 |
| `g_mixerConfigOutputBufferBytes` | `0x0063c684` | 4 |
| `g_dsInitialized` | `0x004bad4c` | 4 |
| `g_dsObject` | `0x0063c614` | 4 |
| `g_dsSampleRate` | `0x0063c620` | 4 |
| `g_dsBitsPerSample` | `0x0063c624` | 4 |
| `g_dsChannelFlags` | `0x0063c628` | 4 |
| `g_dsSamplesPerTick` | `0x0063c62c` | 4 |
| `g_dsBytesPerSampleFlag` | `0x0063c630` | 4 |
| `g_dsLatencyTicks` | `0x0063c638` | 4 |
| `g_dsRequestedChannels` | `0x0063c63c` | 4 |
| `g_dsSecondaryBuffer` | `0x0063c640` | 4 |
| `g_dsPrimaryBuffer` | `0x0063c660` | 4 |

Raw-loader CALL4586c3 targets4787c0, the complete138-byte file-length routine.
It validates descriptor capacity/open-bit, calls46f820 with(fd,0,1) to save
position, then(fd,0,2) for end, and restores(fd,saved,0) when needed. Invalid
descriptors set errno9/doserrno0. This establishes `__filelength`=4787c0
without substituting an implementation or guessing from its inventory name.


## Focused results and remaining differences

The complete71-routine audio comparison preserves all29 baseline matches and
adds ten: InitSoundSystem(237 bytes), MixCallback(64), ShutdownSoundSystem(52),
SuspendSound(39), ResumeSound(39), PlaySoundRequest(238), ResolveVoiceHandle(58),
MixPoolToOutput(122), FreeMixerBuffers(34), ShutdownDirectSound(110). All twelve
previous audio blockers are resolved as address comparisons; two remain different.
PlaySoundRequest now names the pointer to the signed16 generation cell explicitly,
preserving increment, zero-skipping and signed final reload/addition. That source
view produces the original EDX-based cell access rather than the previous ECX
allocation, with the complete238 bytes agreeing after relocation resolution.

Six additional EOF assertions lock pool member offsets and generation-table size;
all existing header assertions remain. Storage checks verify39 objects/10913 bytes:
37 loader-zero definitions and two file-backed initializers, with no overlaps.

LoadRawSample remains294 bytes with one differing CMP register-encoding byte at
+88h (equality comparison after fread); swapping source comparison operands did
not change code generation, so that experiment is discarded. Its original bug
checking fd==0 after measuring length remains. ClearMixerScratchBuffers is166
bytes with six differing CMP/Jcc bytes (operand direction in three loop tests).
InitVoicePool is88 bytes with42 register/scheduling differences; its untouched
sample/next fields and initialized voice fields are preserved. Other mixer,
conversion, sample loader and DS routines remain different and unfinished.
No code bytes, comparison masks, extent truncation or synthetic callee stubs are
used. Object equality does not establish final linked layout or executable equality.
