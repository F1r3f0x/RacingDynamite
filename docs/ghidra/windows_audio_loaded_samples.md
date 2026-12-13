# Windows native loaded samples and resource lifetime

Target: authentic standard IGN_WIN.EXE, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
image base 0x400000. Local bytes and existing Windows instruction/FPO evidence
bind the routines below. Ghidra MCP responds; active IGN_WIN.EXE is the
user-provided assumption, not an automated program-identity assertion.
Original source filenames remain unknown. Existing reconstructed C89 bodies and
Windows sample layouts are unchanged by this feature.

## Executed public roots

All roots use Win32 x86 cdecl, four-byte pointer/stack slots and caller cleanup.
The probe checks actual entry with hardware execution breakpoints and verifies
ESP plus EBX/ESI/EDI/EBP on owned Win32 threads for every direct invocation.
Existing audio/sample-loader contracts retain compilation and differential
emulation responsibility; this contract records only fresh native evidence.

| Routine | RVA | VA | Bytes | SHA256 |
| --- | --- | --- | ---: | --- |
|Audio_InitSampleBanks|`0x58260`|`0x458260`|22|`dea168f3a02199324a7736538fce3604780639b01dada574028a7c779ac6d8de`|
|Audio_FreeAllSampleBanks|`0x58280`|`0x458280`|38|`b2447994cd36d623dd1379dad3d6075bb85afd474ec4f71c23e445b823c51ef6`|
|Audio_FreeSampleBank|`0x58cb0`|`0x458cb0`|97|`ce55ea88a4520d1af656391757be0fbdc551b4775040d079adf06d96a944d1d9`|
|Audio_FreeSampleBankGroup|`0x58d20`|`0x458d20`|89|`73380b5a6169c370d963376b9cc209fcc4b979ad974bbe86374ef10c35085837`|
|Audio_FreeSampleEntry|`0x58d80`|`0x458d80`|113|`280cd203576590f3e6ad353c8646afa8a3b169ffc811364b0767147c53374c78`|
|Audio_GetSample|`0x59330`|`0x459330`|40|`fe58957821100167bed56b013c8c03214e291cc2dc4ccace9ea121583d674681`|
|Audio_AllocSample|`0x59360`|`0x459360`|29|`b9d5525217d1748276d01a3810fe06c3a7e6c2e4f36f403267ad821732611005`|
|Audio_StoreSample|`0x59380`|`0x459380`|107|`19ec550fba5d23ceb7b04d788560d9430f8723fe02687deab0ecd9fa21473cb1`|
|Audio_InitOrResetSampleBank|`0x593f0`|`0x4593f0`|93|`e6f273509568e49ee850d43453eb743bc308e3da022d713c9b854c486e1ee210`|
|Audio_InitOrResetSampleGroup|`0x59450`|`0x459450`|115|`a95b4752a47c6a8339b8a5acc7025778276af6fd19be76e204e248b03b74bf36`|
|Audio_FreeSampleGroup|`0x594d0`|`0x4594d0`|53|`37133490a229fe1b88ccbf7066df6314fe38476029f7575eb34edac7e1a876e7`|
|Audio_FreeSample|`0x59510`|`0x459510`|19|`963494d4a3efe18cecfcd9e85e9892cb22f1e83f358930555e9acd36658a5575`|
|Audio_ConvertSampleSign|`0x59530`|`0x459530`|74|`bcbda7c1d23d84325d9a96d5117052cc6c906df5aa4e68755bb84c6a6d9223e3`|
|Audio_BuildSampleEnvelope|`0x59580`|`0x459580`|288|`f434ed34b4d62e6a8b2e2b1bf23172fdc858d0020ff0fba5e351ebcc2460af76`|
|Audio_ComputeReciprocal32|`0x58240`|`0x458240`|18|`d8eee9bc4e5497d3cd1d69cec6a12fe3c6c1f452319e1579eee4f6c96ca177f4`|
|Audio_InitSoundRequest|`0x57980`|`0x457980`|39|`5fbc89d1e29b7c4ef6ec5ae0da468bacf4efb06903dfd2967cbd6882e15be88c`|
|Audio_PlaySoundRequest|`0x579b0`|`0x4579b0`|238|`8547b979d942f873924324d4c5d7c751f7013c985b0a93681e3abb6c61322535`|
|Audio_ResolveVoiceHandle|`0x57aa0`|`0x457aa0`|58|`d6649c02e230173285a7353f6c16b5c4ddc7920ad90fe3bc166c5dc2f8f1eda9`|
|Audio_InitVoicePool|`0x65fd0`|`0x465fd0`|88|`21ebc1a922c93959c82465feff242c583eec4de5fc62300fed90777c76b6f242`|
|Audio_LoadWavSample|`0x587d0`|`0x4587d0`|1236|`1ca4881c231457b8c317fbd4724987e8cb6cbd9320598dc86443e57a0c4e2b87`|

## Real CRT and operating-system boundaries

The original maps at 0x30000000 with standard HIGHLOW relocations and real
KERNEL32 import bindings. The probe reproduces four GetVersion-derived stores
from the authentic startup, then executes actual __heap_init RVA6AE90 (57 bytes),
__ioinit RVA6EF10 (472 bytes) and Crt_InitStreamTable RVA6A6A0 (193 bytes).
Their immutable byte hashes are checked and archived in the result manifest.
Existing [CRT startup evidence](windows_crt_startup.md) and
[CRT evidence](windows_crt.md) retain their original identities and stages.
This bootstrap is original-only execution, not a new C reconstruction or CRT
parity claim. Calling all of cinit would additionally run the game's menu model
constructor; this probe deliberately orchestrates the three necessary helpers.

Original fopen/fread/fseek/fclose, allocator and internal CRT routines execute
unchanged against real files/OS APIs. The rebuilt complete production audio.c
and surface.c compile directly with Clang in strict C89 mode, -O2, Win32 GNU
ABI, no inline/builtin/sibling-call shortcuts. Modern msvcrt provides its real
external FILE/heap API. Opaque original and modern FILE/heap objects never cross
runtime boundaries. The probe is GCC32 C89, with no CRT, handwritten assembly or
instruction patch. Its image is 0x20000000; reserving 0x10000000 forces rebuilt
DLL relocation. The surface module owns the sole HWND backing object.
Unreached external references are nonreturning link boundaries, all required to
be discarded; no successful game-child substitute is retained. The archive
retains commands, tool versions, actual imports, link map and production objects.

## Fixtures and observed behavior

Two fixed-hash original USA WAVs (02_SYRSA.WAV and 03_CITY.WAV) are copied into
ignored runtime directories. Originals are never modified. A separate host RIFF
parser derives signed PCM, loop metadata, reciprocal and 64 envelope bins using
integer arithmetic. Actual game Audio_LoadWavSample reads both files, allocates,
converts, builds envelopes and populates real banks. Every PCM byte, every bin
and metadata are checked against that independent oracle on both sides.

The test executes actual initialization/allocation/store/get, entry/group/bank
and all-bank release, direct allocation/sign/envelope/reciprocal/free, fresh
bank/group setup and a missing-file loader failure. Actual sound request init,
queueing, voice ownership, pool silence and generation reuse execute on both
sides; paired public handles agree. Authentically, pool silence does not itself
invalidate a resolvable handle; reusing the slot changes its generation.
Direct group free does not clear its parent pointer; the fixture caller clears
that cell before later owner cleanup, explicitly rather than changing production.

For the first loaded WAV, both images execute real DirectSound initialization,
mixer allocation/table construction, request playback, Audio_MixCallback and
its complete mixing/conversion/lock/unlock closure, mixer free and device shutdown.
A fixture HWND and latency3 configure real device setup. Each submitted byte is
read back from the real buffer and checked against an independent quarter-volume
sample/resampling/output-format oracle. Actual device rate/bits/channels, byte
count and advancing playback cursors are archived separately for each side;
timing-dependent byte/cursor values need not equal. The device is released and
the probe's window destroyed. This is submitted PCM and cursor evidence, not
subjective audibility or integrated game-loop acceptance.

## Reproduce and limits

Run `uv run python tools/verify_audio_loaded_samples.py --record`. The native
archive includes the DLL, both production objects, probe/object, generated case
header, fixture WAV copies, link map, commands/bootstrap hashes and full stdout.
Input/source and archive hashes bind the proof. Fixed source asset hashes plus
fresh copied/installation hashes are checked during execution; staged freshness
does not certify arbitrary later changes to ignored installation assets.

This is a bounded native resource-to-device contract. Modern msvcrt/Clang is a
provisional validation binding, not the recovered original toolchain. Original
compiler, Win95, raw/instruction/linked equality, opaque CRT internals, OOM,
malformed/fault/concurrent/arbitrary alias cases and generation wrap remain open.
The original 64-byte group allocation versus 128-entry existing-group reset scan
is retained; the invalid revisit path is not executed natively. No new production
behavior or deviation is introduced. Directory discovery, Audio_LoadSampleBank,
PAT/XI/RW8 real-file loading, complete sound-system startup, menu/script-player
frame, music and whole-game startup/render/input/races remain open. Earlier unit
and modeled loader tests must not be described as real-file/native coverage.
