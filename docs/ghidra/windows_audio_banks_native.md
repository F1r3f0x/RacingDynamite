# Native Windows directory and multiformat sound-bank loading

Authentic standard IGN_WIN.EXE SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
image base0x400000. Local complete routine hashes/FPO and fresh Ghidra instructions
corroborate these existing Windows roots. Active authentic Ghidra program is the
user-provided assumption; historical DOS comments are not evidence. Original
translation-unit filenames and compiler configuration remain unknown.

| Routine | RVA | VA | Bytes | SHA256 |
| --- | --- | --- | ---: | --- |
|Audio_LoadPatSample|`0x582b0`|`0x4582b0`|535|`ec8a4fe87b3ce89b8165826ba3a3a2067f083bc74d7e803f1f2f30a2164c0720`|
|Audio_LoadXiSample|`0x584d0`|`0x4584d0`|461|`b828bf8bb7a1b318670fbb1d7e3bd1e98945f24f235a3ebe0f17ec898f7a38d7`|
|Audio_LoadRawSample|`0x586a0`|`0x4586a0`|294|`9c1867bc2655ee824681485830513350f5f322955dc625c742c09823194156d6`|
|Audio_LoadSampleGroup|`0x58e00`|`0x458e00`|832|`71a02956737f12f0658f713c7f8dce6a6ba73e7356edf34d4efef80d1bd4bba4`|
|Audio_LoadSampleBank|`0x59140`|`0x459140`|481|`85b40b330460d4ae00783e470be3e6407edc119f4625a797c0448f32c755c0f4`|

All five use public Win32 x86 cdecl. Owned native threads check actual entries
with hardware breakpoints and verify ESP plus EBX/ESI/EDI/EBP. Compilation and
modeled differential emulation remain separately recorded by existing contracts.

## Reconstruction corrections

[Group 0x58E00](../ports/audio-directories.md) copies the suffix starting at the
first dot to stack offset 0x1C. The path starts at 0x30, twenty bytes later.
This spacing does not establish the declared capacity. The game uppercases
the suffix and compares exact .WAV/.PAT/.RW8/.XI strings. It
does not uppercase the whole path or search parent/filename substrings. Its256-byte
path is reused for directory search and file construction. Numeric sample indices
use32-bit wrapping accumulation before dispatch.

INC/CMP/SBB at458EC8..CE detects failed find and branches to459109, which closes
the failed handle and returns1. A missing group therefore succeeds. Each recognized
loader must return1; failure returns0 immediately and leaks the active search.
The earlier C ignored child failure and returned0 for a missing group. Exact
extension parsing, error propagation and missing-group semantics are corrected.

Raw586A0 keeps the descriptor in ESI and length in EDI. TEST ESI at4586D6 rejects
descriptor0, not length0. The C length check was incorrect. The saved descriptor
check now preserves fd0 rejection and the original possibility of an empty file
reaching the reciprocal division fault. No empty-file safety return was added.

These fix reconstruction errors while retaining original bugs. No new gameplay
fix or default behavior toggle is introduced. Private stack identity, unchecked
path/extension overflow and arbitrary wrapping indices remain unverified.

## Native boundaries and fixtures

The existing loaded-sample probe now shares its host support through
`tools/native_audio_loaded_support.h`; its entry/test body is unchanged. The bank
probe uses the same actual heap6AE90/descriptor6EF10/stdio6A6A0 original bootstrap,
real KERNEL32 imports and separate original versus modern opaque FILE/heap objects.
See [loaded-sample evidence](windows_audio_loaded_samples.md) and
[CRT startup](windows_crt_startup.md). No allocator/file/find or successful child
models are used natively. Original maps30000000, host20000000; reserving10000000
forces rebuilt relocation. There are no instruction patches or assembly.

Complete production audio.c/surface.c compile directly with strict C89 Clang,
-O2/no-inline/no-builtin and Win32 GNU ABI. Real msvcrt supplies file/find/heap APIs.
Headers request `_findfirst32`/`_findnext32`; this host exports their matching
32-bit-time signatures as `_findfirst`/`_findnext`. Explicit LLD alternate names
bind those calls. A native compile assertion checks280-byte find-data/name+20.
This is a provisional validation binding, not original toolchain identification.
Actual imports, commands and production objects are archived. No unavailable
boundary may survive the production link map.

The four original menu WAVs, two COP PATs and two XI samples below are copied
into four numbered group directories with one deterministic257-byte RW8. Original
assets remain untouched. Independent RIFF/GUS/XI parsers derive signed PCM,
delta decoding, loop metadata, reciprocal and64 envelope bins. Actual bank loading
and group loading each execute twice, including trailing-slash group paths. Every
decoded byte, field and envelope bin is checked for all nine samples.

Actual direct PAT/XI/raw roots, missing files/groups/banks, invalid bank/group
bounds, unsupported/suffix/non-numeric/directory filters and owner cleanup also
execute. A corrupt recognized WAV aborts group loading and leaks exactly one
directory search on each side. The native observer watches actual CRT findfirst
entry and return, captures the successful returned search, and requires zero
findclose entries during the failing group call. The original helpers are
RVA6A1B0 (321 bytes, SHA256
`75703a8128a997110846c4bdce2191fb774293126b002c2b3db16fa39748bd7c`)
and6A440 (34 bytes, SHA256
`f3937cd423c620800a40030fba45746139900a9315dfc3f3c584787e434ac704`).
Fresh local Ghidra inspection independently verifies cdecl and direct Win32 search
handle forwarding. The rebuilt observer binds the actual imported msvcrt exports.
No code bytes, imports or return values are replaced.

FindNextFileA must still accept that exact search after the game returns
(success or ERROR_NO_MORE_FILES). Fixture cleanup calls the actual CRT close;
FindNextFileA must then reject the same search with ERROR_INVALID_HANDLE.
Two independent real CRT searches establish an equal process-handle count delta,
and both control and leaked-search cleanup must restore the starting budget.
The original root hardware entry, ESP/nonvolatile and paired bank counters remain
required. This observes search identity and lifetime directly in addition to
checking the calibrated process-handle budget.

On this Wine11.20 host, disposable SDK and msvcrt diagnostics report zero process
handles before, during and after a live search; even a second FindClose reports
success. FindNextFileA distinguishes the live versus closed search correctly.
Therefore the old fixed GetProcessHandleCount increase of one cannot establish
this bug here. Historical failed runs remain intact. Direct lifetime observation
replaces that proxy; no production audio bug is fixed and no native case is skipped.

All canonical fixtures here are8-bit mono; existing modeled tests cover additional
16-bit formats. Fresh runtime UUID directories prevent stale fixtures. Relative
names, types, Windows attributes and file hashes are captured before execution
and checked afterward. Every fixture file/directory, including corrupt and filter
cases, is archived. Fixed source hashes:

| Protected original source | SHA256 |
| --- | --- |
|`Ignition/Ignition/BALTAZAR/DATA/SOUND/0_GRP0/0_SEL.WAV`|`cc0fa1056e0192041db6c20a8e046821cb4c88ea5d6182e3ab09cee685f3b138`|
|`Ignition/Ignition/BALTAZAR/DATA/SOUND/0_GRP0/1_FLIP.WAV`|`6acd7075dd4ddde9406b36c838ad0af1b0834e54d17209409b52d83d8b762b4f`|
|`Ignition/Ignition/BALTAZAR/DATA/SOUND/0_GRP0/2_NO.WAV`|`0b578ddab4b4419fd6d0791bce2cbdccb3c43beddda3b0764fed84504b1854ce`|
|`Ignition/Ignition/BALTAZAR/DATA/SOUND/0_GRP0/3_INTRO.WAV`|`bbbc798afc1790b7544d4315116faf79a93888033471ac75e2b6267c731880f9`|
|`Ignition/Ignition/CARS/COP/SOUND/00_A.PAT`|`906394555c81ccaaf4cb1de6f37d5b638c6c2b5a267d26daa6588bf122e28fbb`|
|`Ignition/Ignition/CARS/COP/SOUND/01_A.PAT`|`1cb4186875a747d97beb5235fd786dae7077648285c88a9c3cea81b37a601f52`|
|`Ignition/Ignition/GENERAL/SOUND/ROLL/00_R_ASF.XI`|`42da4fa817897686eacd9c932f8ad6ed8e33b1b30772f2fa13f76060e09a1598`|
|`Ignition/Ignition/GENERAL/SOUND/COLL/01_ME_JO.XI`|`3a0f41d9033e7f8dd1b7faf574b6b582464ff1f8559653489c3c91286f870245`|

## Differential evidence and commands

`uv run python tools/verify_audio_sample_loaders.py` executes147 original/C trials,
including nine independent-filesystem directory edge cases. They check missing
search close(-1), exact suffix/first-dot matching, mixed case, WAV/PAT/XI failures,
fd0 rejection and empty raw divide faults, with independent expected returns/leak
counts and paired ordered find events. The empty-file case requires an actual
DIV CPU exception inside each reciprocal routine. Private exception stack/register
equality is unproven. Recorded per-routine counts now use actual original direct
invocations instead of the previous fixed20 placeholder.

`uv run python tools/verify_audio_banks_native.py --record` records fresh native
proof for these five roots. Its archive includes DLL/production objects, host
probe/object, generated header, link map, commands, full fixture tree and stdout.
The loaded-WAV/device-stream contract is rerun after sharing its host support.
Full122-contract/fidelity/export/staged gates are required for completion.

This adds no new submitted-device/audibility or full sound-system/menu/frame/
startup/race acceptance. Modern CRT/Clang is provisional. Original compiler,
Win95, raw/instruction/linked equality, opaque CRT internals, arbitrary malformed/
OOM/fault/alias/concurrent states, long paths and real16-bit assets remain open.
Original group-reset64-byte allocation versus128-entry revisit remains retained
and is not exercised natively. Source/archive hashes bind execution; staged
freshness cannot certify arbitrary later ignored-installation asset changes.
Counts remain489 reconstructed /590 pending of1,079 incomplete candidates.

## Sample bank search frame at RVA 0x59140

The bank loader copies the first four wildcard bytes and its fifth byte
from VA 0x004BA9DC before checking the bank index or freeing the bank.
It appends the saved DWORD and a zero byte to the search path. A change
to the shared wildcard during Audio_FreeSampleBank affects later calls
but leaves this search unchanged.

The 548-byte local frame contains a name-length spill, five suffix
bytes, three alignment bytes, one 256-byte path, and the 280-byte
find record. The path serves both the initial enumeration and the
group calls. At VA 0x004591C1 the loader checks the byte before the end
of the base string even when its length is zero. In that case a
backslash in the preceding stack byte produces the search pattern
`*.*`. Other stack contents produce `\*.*`. The separator check at
0x00459281 likewise reads the preceding byte for an empty base.

A complete-unit C trial with one path and an explicit suffix snapshot
emitted 466 bytes. The previous two-buffer C implementation emitted
540. The symbolic assembly preserves the REP scan/copy direction,
the observed stack slot and the 32-bit wrapping numeric prefix.
The loader ignores each group result and closes even a failed search
handle. All 481 original instruction bytes agree after applying the
verified address correspondences.

The unchanged C source for Audio_InitDirectSound in the same compilation
unit emits a 964-byte body instead of 971. VC4.2 changes register use
and scheduling in the format and latency calculations. This routine
remains different from its 1,531-byte original.
