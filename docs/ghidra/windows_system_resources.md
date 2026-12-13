# Authentic Windows system graphics and font initializer

## Primary checkout validation after startup integration

Main checkout `C:/Stuff/Proyects/RacingDynamite` now contains commit `d071a82`.
Its actual local DLLs, native probes and result artifacts have been regenerated
and validated; no copied isolated artifacts are used as a substitute. Final
metadata/export snapshot is `7820ba0be0952380dca2b90605b13407c6534b5da0e348e7d0affac8256e5fc5`, with240 fresh
compilation/emulation routines and52 bounded native results. Reviewed RVAs are
`0x120A0`, `0x18130`, `0x18500`, `0x56180` and `0x17EA0`. Direct coverage remains
114 WinMain cases including24 alternate bases,8 native GUID prefix pairs,531
resource cases,270 display-mode cases,510 font initializer cases plus20 lifecycle
followups, and4 resource-orchestration cases. Audit/export/check pass; final
staged provenance and tracked hooks are required for the renewal commit.

Next reconstruct WinMM joystick setup at `0x596A0` and correct the inherited
sound label, then close actual frame, DirectSound and CRT initializer dependencies.
A DirectSoundCreate import thunk at VA `0x004787A2` has a verified call at
VA `0x004679E2` inside candidate `0x67920`; this is a preliminary lead, not a
reconstructed audio driver. Joystick state/capability layout and API evidence are
being recovered separately. Original compiler/instruction equality and all native
whole-game acceptance items remain open. Older dated notes below are historical.

## Startup integration from the newer primary inventory, 2026-10-16

Integration branch `codex/windows-startup-integration` now starts at main-checkout
commit `e21728a`, retaining all240 reconstructed records and the completed file
rename feature. It combines startup work from `f67d8bb` and `81cbfa4` without
replacing the newer database. One direct `Game_InitFonts` implementation now
resides in resources.c, retaining the primary public name; the obsolete DOS
loader and duplicate asset globals are removed. Shared, platform, and font-chain
builds link the resource module with explicit dependency boundaries.

Reviewed RVAs are `0x120A0`, `0x18130`, `0x18500`, `0x56180` and the resource
orchestrator dependency `0x17EA0`. Resolution mode is captured once, matching the
original load. Platform results count each routine's actual root comparisons;
resource coverage adds the stronger531-case caller/real dependency-chain contract.
Success/no-op harness dependencies are changed to nonreturning interception
boundaries. Unimplemented frame and sound initialization are still open game
requirements and cannot be used as successful native implementations.

An alternate-base probe exposed an inherited optimization bug: PE constructors
reused mutable instances and mapped bytes stayed cached after relocation.
Removing those global PE/mapping caches restores independent parsing/relocation.
Synthetic PE tests reproduce two failures before the fix and all three pass
afterwards. A real native probe passes eight paired WinMain registration-failure
calls with the rebuilt DLL relocated to `0x72070000`; this is supplemental focused
evidence, not a full final-input result or native game startup. Full registered renewal and fidelity/export checks pass for all240 reconstructed
routines, with52 bounded native results. Final metadata/export snapshot is
`84e4a256f7eb21b7a4b1a713740f79279be406a29e27a04c0ff1dc258b861ff6` (the completed verifier handoff before notes
was `69208407688d69a7`). Specific reviewed results are114 WinMain
comparisons including24 alternate-base cases,8 native GUID prefix pairs,531
resource comparisons,270 resolution comparisons,510 font initializer comparisons
plus20 persistent lifecycle followups, and4 resource-orchestrator comparisons.
The staged provenance gate and tracked-hook integration commit remain required.
This current validation state supersedes historical isolated status notes below. Original compiler identity, instruction
equality, diagnostic storage extent, CRT initializer integration and every native
whole-game acceptance item remain open.

Additional binary review identifies legacy `Audio_InitSound` harness target
VA `0x004596A0` as WinMM joystick capability/scale initialization, not sound. Its
authenticated import is joyGetDevCapsA at IAT VA `0x0064C464`; devices0/1 share a
404-byte capability buffer. The initializer remains a modeled boundary until a
separate input-owned feature corrects the name and reconstructs its behavior.
Do not treat that boundary as recovered sound. Actual frame/audio/CRT initializer
closure and original assets in native execution remain required.


Target: standard IGN_WIN.EXE, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Preferred base `0x00400000`. `Game_InitFonts`: RVA `0x18130`,
VA `0x00418130`, 405 FPO bytes, SHA-256
`8b27c1333b4f0805ad58002f32ad42770199f1073fbf52b41e03df6e33661340`.
Local fingerprint/instructions and live Ghidra corroborated on 2026-10-15.
Active Ghidra program selection remains the user-provided assumption.

## Contract and ownership

Zero-argument cdecl-compatible routine; normal caller ignores EAX. Preserves
EBX/ESI/EDI/EBP and balances its stack on normal return. CRT exit does not return.
Original source filename is unknown. Directly compiled resources.c owns system
payload references, eight font IDs and startup diagnostic backing. It replaces
the untrusted DOS body and its globals formerly in geputget.c.

Loads `n_Sysgfx.pic`, `n_Sysg_2.pic` and `SYS.COL`, in that order. Each result
is stored before its null test. Null logs the fixed diagnostic and exits with 1
before later loads. SYS.COL is first formatted into a stack buffer by sprintf.
Dependencies: File_LoadToMemory VA `0x004574A0`, Font_Load `0x00456420`,
Log_Printf `0x0045B5C0`, sprintf `0x004695C0`, exit `0x004697E0`.

Published pointers are at VAs `0x0054F998`, `0x00553088` and `0x00563BFC`.
Eight font IDs start at `0x00552FD0`. All eight Font_Load calls (mode 0) finish
before validation. Paths are red_dark/red_lite/bluedark/bluelite/red_grey/bluegrey
under baltazar/data, then fonts/mini.lft and fonts/small.lft; production uses the
authenticated Windows backslash strings.
The race medium-font view at VA `0x00552FD4` is `g_SystemFonts[1]`, sharing
the resource initializer's storage rather than a second independent value.

Verified FontSlot table: VA `0x0063F2E0`, stride 1600. The loop captures an ID,
computes its wrapped 32-bit slot address, and writes 1 to is_proportional (offset
12, base `0x0063F2EC`) and extra_spacing (offset 16, base `0x0063F2F0`) BEFORE
rejecting ID -1. It does not write alignment/field_08. The DOS draft had different
fields/order and is not retained. On -1, existing diagnostic storage at
`0x006035F0` is the first Log_Printf format argument; the intended diagnostic and
failing index are extra arguments. Graphics error flag `0x0054F970` is set after
logging; exit receives -1. These oddities are preserved without a behavior fix.

Reconstruction diagnostic backing is 256 bytes. Only its start and current
accesses are independently verified; original complete extent/adjacent layout
remain unresolved. No native packing claim follows.

## Current verification and limits

`uv run tools/verify_system_resources.py` directly compiles complete production
resources.c and passes 504 original/C caller comparisons over 24 seeds. Checks
cover owned state, surrounding font bytes, ordered public stores and boundary
calls, logger mutations, exit arguments and normal stack/callee-saved ABI.
All three file failures and eight failed-font positions are covered; normal
IDs vary across all 30 slots. EAX is not asserted for the void routine.

Loader/font/log/format/exit dependencies are explicit models at nonreturning
harness boundaries. Padded font backing is test-owned and its actual contiguous
placement is checked. Arbitrary aliases, faults/SEH, real CRT formatting and native resource/game
execution remain open. The additional real-chain scope below closes game-body
loader/font integration in differential emulation.
Instruction equality and original compiler version/flags are unproven.

## Real file/font dependency chain

The same command adds 27 paired comparisons through actual File_LoadToMemory,
File_CheckReadable/GetSize/GetStreamSize, Mem_Alloc, Font_Load/Parse, Mem_Free,
and lazy Font_InitSystem/handle registration. The harness compiles complete
production resources.c, file.c and mem.c, plus the existing approved extracted
font bodies without a second C implementation. The parser builder accepts
explicit extra objects/exports and test padding; its ordinary contracts retain
their default build configuration. Authenticated platform import checks pass.

Across the 27 cases, visits per side are 270 File_LoadToMemory, 270 readability,
259 size/stream-size/allocation, 192 Font_Load, 184 Font_Parse/free and eight
lazy font initializer/handle allocation/registration calls. Missing files at
all eleven paths, malformed fonts at the first/last position, occupied tables
(including exhaustion), and lazy resets are exercised. Independent assertions
check font IDs, glyph counts, file-load counts, temporary frees, image payload
pointers and exit outcomes. File reads actually transfer fixture bytes and
sprite boundaries inspect transferred glyph pixels; freed buffers are poisoned.
Complete logical state, pool hierarchy, heap bytes, calls and interleaved caller
stores are compared. Only verified context/callback pointer relocation is
normalized; no broad operand or state masking is used.

CRT I/O/heap, sprite creation, formatting/logging and termination remain explicit
models; this is not native resource execution. Font guard arrays are test-owned,
word-aligned, and checked for actual adjacency. Helper memory lowering is not
asserted equal; caller stores and named calls are interleaved in one trace.
The diagnostic buffer's original complete extent remains unverified.

Combined coverage is 531 paired comparisons (504 isolated caller, 27 real chain).
Full `workflow.py complete --rva 0x18130 --rva 0x56180` passes all registered contracts,
fidelity auditing and synchronized export/check at snapshot `15a8e4486eea`.
There are 192 routines with fresh compilation/emulation and 52 with scoped native
evidence; the resource initializer has no native result. Nine ownership and thirteen
tracking guard tests pass. Source, evidence and exports require the staged
provenance/LF gate before the separate feature commit.

The observed provisional tools are GCC16.2.0 for the direct resource module,
Clang19.1.1 for the existing file/memory/font chain, and LLD19.1.1. Result records
retain actual command lines/source inputs. Original compiler identity and flags
remain unresolved; these versions do not imply matching original code generation.

## Source-context cleanup and renewal

Removing the obsolete DOS loader also removes its unused BootLog declaration.
The adjacent DOS Font_LoadHUDFonts body and annotation region are byte-for-byte
unchanged and receive no Windows promotion. Asset declarations preceding the
verified Font_InitSystem (RVA0x56180) move to resources.c; its function body is
unchanged. This companion RVA is included in preflight, renewal and commit
trailers because its scanned declaration context changes. Existing initializer
and persistent lifecycle coverage must remain current.

Final renewal for RVAs `0x18130` and `0x56180` passes at snapshot
`15a8e4486eea5232a6d0f6e218569907d8cee928477926f54ac78d5b59d06d49`.
All 192 reconstructed routines have fresh compilation/emulation results; 52 have
bounded native evidence. The unchanged font initializer retains its 510 initializer
and 20 persistent lifecycle comparisons. Staged provenance checks and tracked
commit hooks remain required before committing.
