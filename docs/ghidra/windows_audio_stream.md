# Windows real audio callback and PCM streaming

The target is authentic standard IGN_WIN.EXE, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Local bytes/FPO and the existing complete private CFG/switch contracts corroborate
these Windows routines. Ghidra MCP responds; the active authentic program is the
user-provided operating assumption. Historical Ghidra DOS/panning comments are
not evidence for this target. Original translation-unit filenames are unknown.

## Complete executed dependency closure

| Routine | RVA | VA | Bytes | SHA256 |
| --- | --- | --- | ---: | --- |
|Audio_MixCallback|0x57890|0x457890|64|`4220ca93d19cf045f4f5ba9065d1d19848e34106d3fe086ca54341d8d56c5bb3`|
|Audio_LockDirectSoundBuffer|0x67510|0x467510|727|`1833da35c07b22a722402bf81cdca2ca891b2fdc53541ca444e1df7c7d74dcc5`|
|Audio_MixPoolToOutput|0x65f20|0x465f20|122|`64535bdfe35463d1b48916a109d5ed4797ea169f9705510d3cb2959d263c2e83`|
|Audio_ReclaimFinishedVoices|0x67120|0x467120|85|`9e11193cb313485362e5dfc2b14faf484c9cf6a2913ee69f922fe8393fb49299`|
|Audio_SortVoicesByPriority|0x67240|0x467240|390|`3f69eda533c0053be4016d8eb697e77896773c019082c84ae99a4aa513e679d5`|
|Audio_ClearMixerScratchBuffers|0x660a0|0x4660a0|166|`a79bff3049045883b2b9a738067a92d1565bda20c6cf503755f609a41b2a78e6`|
|Audio_ProcessVoiceList|0x67180|0x467180|189|`87a2693cb4d54096f38794849085a9aee6568f8eab73e34e727a609a2e8f286b`|
|Audio_MixVoiceIntoBuffer|0x65dd0|0x465dd0|28|`700dda6ee9cd53980897929bca57345ae5f9640e75fb479892c0743032df8164`|
|Audio_MixVoiceKernel|0x68ee8|0x468ee8|246|`063375c1dabc4db1b17d090b5f79fdb3fd21cb0b8fbcb33fdd97f4646de710db`|
|Audio_MixVoiceChunk|0x68fde|0x468fde|87|`fe1828c505f7c27076d9863b11b36149981c1b28362ba58644fb1711423e4986`|
|Audio_MixSampleRow|0x69035|0x469035|190|`f798c9dbb7fb90848d6190d307b2ff35de9d67e5997e8b4a5e2e57b8ac76ece3`|
|Audio_ConvertScratchToOutput|0x66150|0x466150|4036|`5b498641b0c8c6aa0f03cf21a8ac109dc8ccca87b75f665aee38376a027c45cd`|
|Audio_AdvanceVoiceCursor|0x65d90|0x465d90|43|`148777878078db119c8471eb17f57a3abf2b5b41550bb82934d9bdd7267caa5a`|
|Audio_MulHighU32|0x65dc0|0x465dc0|15|`685e30da5d42aca759c963b9d861b896819d5a1b2ecae2913a3b3946cd6c5555`|
|Audio_BuildMixerVolumeTable|0x66030|0x466030|106|`5589f3fb22052fdad03ad9befd7f15906ddb46687032ced6387f6a0362d3b61c`|
|Audio_UnlockDirectSoundBuffer|0x677f0|0x4677f0|179|`0abf8767fbb2f97ec2a6656b7dda791a71e71f1c058f38bafb978d108f8d2c2d`|

`Audio_MixCallback` calls real lock/pool/unlock bodies. The pool executes actual
reclamation, sorting, scratch clearing, voice-list processing, public/private
voice mixing and output conversion. Sorting calls real unsigned high multiply;
virtualized voices call real advance. A real volume-table constructor precedes
the callback under explicit host orchestration. No successful game child is
substituted. Only external COM position/lock/unlock/play/restore responses are
modeled in the controlled cases. Additional real device observations use actual
initializer67920 and teardown678B0, independently fingerprinted as well.

## Original private priority workspace

RVA67240 has390 bytes and allocates80C stack bytes. Its pointer view begins at
post-prologue ESP+1C and scores at+41C: exactly256 four-byte pointer words then
256 score words. Instruction4672C9 writes the pointer sentinel at indexcount.
At count256 this is score0. Later score stores can change the live pointer
sentinel read through index256. Extending the pointer array or treating these
as independent C arrays would conceal this original behavior.

Production now uses one named2048-byte `AudioVoicePriorityWorkspace` with512
uint32 slots, named256-slot capacity, explicit pointer/score views and a size
assertion. Original IMUL products and priority+128 are reduced modulo2^32 before
signed SAR/selection. This removes C signed-overflow and array-adjacency reliance
for the supported workspace while retaining the original alias and bug. The
prior tested GCC layout happened to match the original; this is a representation
repair, not a claim that a previously failing game case was fixed. No new clamp,
cleanup, safety return or original-bug toggle is introduced. ADAPTED DEV-014
records the private word/Win32 pointer binding; private stack identity is unproven.

## Controlled emulated and native execution

`uv run python tools/verify_audio_stream.py --record` compiles complete production
audio/surface/shared modules through the central GCC/Clang builder. The116 paired
callback cases compare returns, complete1MiB fixture arenas, all selected state,
API order/arguments and every PCM byte submitted at each unlock. The state set
includes the full10252-byte voice pool,12-byte mixer binding,32-byte private
scratch and16-byte lock record, with existing single backing objects. Only the
scratch binding pointer exactly identifying its known production object is
normalized symbolically. All other arena/state pointer values remain raw.

Cases cover8/16-bit output mono/stereo,1/2/3/17/220-frame ticks, ring wrapping, loops,
virtualization,0/3/256 voices, silent voice retention, disabled/uninitialized
states, buffer-loss restore/play, ignored unlock errors and twelve masked x87
precision/rounding settings. Deliberate model-edge fixtures also supply offset
equal to ring capacity and a zero first span; these test game handling of the
supplied API response, not acceptance by real drivers. Four additional emulated
oracles cover the256-voice alias and wrapped signed priority products separately
from the116 callback roots.

All sixteen roles have actual emulated entry counters. Native uses owned Win32
threads, public stack/nonvolatile checks and four rotated hardware execution
breakpoints; per-role native counts describe the watched fixtures, not all calls.
Original image30000000 receives standard HIGHLOW relocations; the rebuilt DLL is
forced away from10000000. The host probe uses20000000 and reserves fixture RAM
01000000 before loading UI libraries; source file bytes use50000000. There are no
instruction patches. Complete native arenas/state/ordered API/PCM streams compare,
and PCM length/FNV checks additionally bind the native stream to emulated output.
SHA256 hashes, rather than FNV, protect immutable provenance artifacts.

## Original assets and separate actual device observations

The verifier reads these fixed-hash originals, creates disposable runtime copies,
and decodes the copies as mono unsigned8-bit11025Hz WAV. XOR80 prepares the known
signed sample representation. This is host fixture preparation, not an executed
original game loader, bank or sample-lifetime path.

| Fixture | Bytes | SHA256 |
| --- | ---: | --- |
|LEVELS/USA/SOUND/02_SYRSA.WAV|21258|`afd279998ef0165976e49136b257a87bf7d0137d47458323ec16004548f24a30`|
|LEVELS/USA/SOUND/03_CITY.WAV|35974|`db1288e937ed37ca17c9ba8b4e097a788c07d276b3bb08a67845fd1724235558`|

A separate owned window/device observation executes actual original and rebuilt
DirectSound initialization, pauses for fixture setup, calls the real constructor,
starts playback and invokes the actual callback. Real DirectSound lock/unlock
writes the resulting PCM. A subsequent real lock reads it back and checks every
submitted byte against an independent integer asset/position/volume oracle:
signed sample*32 for the seeded band, floor(frame*11025/device_rate), with the
observed output format. Hardware counters confirm actual callback/pool/converter
entries; cursor queries around100ms verify playback progress, then actual teardown
releases the device and the test window closes/restores prior foreground focus.

Pilot observations on this host: both original and rebuilt submitted2640 verified
bytes /1320 mono16-bit frames at22050Hz, Play HRESULT0 and advancing cursors. Run
manifests retain the fresh actual counts; real timing may change byte totals.
The source prefix contains642 nonzero samples among the first660, so this is
not an all-silence fixture. These bounded stream observations do not certify
subjective audibility, music or game-level audio acceptance.

## Provenance and limits

The native archive includes DLL, complete audio object, probe, generated cases,
commands/compiler/host manifest, results and both fixed-hash asset copies. Staged
freshness checks declared source inputs and the complete archive, not arbitrary
later installation-asset changes. No original asset/binary or generated output is
committed. Source inputs, real verifier recording, full120-contract renewal,
fidelity audit, synchronized exports and staged/normal commit gates are required.

Original compiler/version/flags, Win95 and raw/instruction/linked equality remain
unproven. Input/global access ordering, arbitrary alias/concurrency/fault prefixes,
private stack/register/exception state and out-of-capacity voice data remain
unverified. Actual game loader/bank/resource lifetime, full initialization/frame,
CDAudio/music, menu/race integration and all whole-game acceptance remain open.
