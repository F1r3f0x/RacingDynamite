# Windows startup application GUID ownership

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


Target: authentic standard `IGN_WIN.EXE`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Image base `0x00400000`; inspected locally and through live Ghidra on 2026-10-15.
Ghidra target selection is the user-provided operating assumption, not an
independent program fingerprint check. Local binary identity is verified.

## Authenticated contract

`WinMain`, RVA `0x120A0`, VA `0x004120A0`, 390 bytes, SHA-256
`3460e40b77123335ede23ae49d122053a852b6398f037253ce07ca5520b2a88c`,
is a four-argument stdcall entry returning a signed 32-bit result. Its instruction
at VA `0x004120A7` stores `0x00479558` at VA `0x004C53A0`. Both the destination
operand at RVA `0x120A9` and pointer immediate at RVA `0x120AD` have HIGHLOW PE
relocations. An absolute C integer cast does not retain that pointer relocation.

The 16 file-backed bytes at RVA `0x79558` are
`a4fd291d5e95d011983300400523dffd`, SHA-256
`76bcf133b4620d56f294a49be162673ff1ca2620f3a25a7134e22e20c10508e8`.
They encode GUID `1d29fda4-955e-11d0-9833-00400523dffd`; none of these 16 bytes
has a PE relocation. Production platform.c owns this immutable `GUID` and its
startup pointer. The original Windows translation-unit name remains unknown.

Two independently authenticated original consumers corroborate the meaning:

- RVA `0x5A9D0`, 369 FPO bytes, SHA-256
  `e874686df9cd33fd35f96ccbf674d00201b832f9e39de014d2daf6e3612b2e23`:
  VA `0x0045AA73` loads the pointer, copies four dwords to VA `0x0050F950`,
  and constructs a descriptor at VA `0x0050F938` with size `0x50`.
- RVA `0x5AB50`, 225 FPO bytes, SHA-256
  `f5d2a149a62586b4a1dce1b6cd456808c9d8d52ca37d7ca2dd72d8ff79efb10c`:
  VA `0x0045ABD4` loads the same pointer and copies four dwords into the
  corresponding stack descriptor field. This is application identity storage,
  not an original-image function or opaque platform object.

The installed Win32 SDK-compatible `dplay.h` defines DPSESSIONDESC2 with an
application GUID at byte offset 24, matching descriptor VA `0x0050F938` plus
`0x18` and its 80-byte size on x86. This independently supports the semantic
name; it does not identify the original compiler.

These consumers are supporting analysis only; this feature neither reconstructs
nor promotes their inventory stages. Session/network execution is unvalidated.

## Reconstruction and verification

The production C89 entry now stores `&g_nativeApplicationGuid`; the pointer is
named `g_nativeApplicationGuidPtr` and typed `const GUID * volatile`. This retains
the authenticated pointer-to-owned-data contract without a behavioral deviation.
EXACT describes the reconstructed contract, not instruction equality.

`uv run tools/verify_platform.py` compiles the complete production platform module.
It authenticates the original GUID and relocation entries, checks all 16 rebuilt
bytes, and requires each WinMain output pointer to equal its own exported constant.
Only that verified pointer is normalized for comparisons. Other state is compared
unchanged. Existing entry scenarios cover registration failure, subsystem failure,
message processing, timer fallback and lifecycle paths under explicit API models.

An additional 24 original/C comparisons relocate the actual rebuilt PE to
`0x18000000`, `0x28000000` and `0x38000000`, with registration failure/success
and four exit codes. The original absolute address is outside these mapped images.
The verifier records per-routine direct comparison counts separately from suite size.

Focused compilation and emulation pass 1,939 suite comparisons, including 114
direct WinMain comparisons (90 existing scenarios plus 24 alternate-base checks).
The native companion command is `uv run tools/verify_platform_guid_native.py`.
It compiles the same complete C89 platform module into a dedicated focused DLL
and builds `tools/native_platform_guid_probe.c` as a 32-bit native host.

The host reserves preferred rebuilt base `0x10000000` before LoadLibraryA. It maps
the authentic original at `0x30000000`, applies only authenticated HIGHLOW PE
relocations, and resolves real User32/Gdi32 imports. A host-owned pre-existing
Ignition window class causes both real WinMain entries to return at the original
registration-failure branch. Eight paired calls pass, with zero results, owned
pointers and all 16 GUID bytes checked on each side. The standalone native run
uses its own DLL/output directory and never overwrites shared verifier artifacts.

This proves bounded native early-failure behavior and native rebuilt pointer
relocation. Manual RWX original mapping, test-owned class setup and the dedicated
host remain explicit boundaries. Later platform/CRT/game initialization and the
focused DLL lifecycle fixtures are not executed. Full native startup, DirectPlay
sessions, whole-game acceptance and instruction equality remain unverified. GCC/Clang/LLD remain provisional
behavioral-validation toolchains; original compiler version/flags are unresolved.
Full `workflow.py complete --rva 0x120a0` passes the registered verifier and
fidelity/export checks. The native companion then records its fresh result;
`verify_fidelity.py`, `db.py update` and `db.py update --check` pass at snapshot
`80f19161c233`. Current evidence contains 191 fresh compilation/emulation records
and 52 routines with bounded native evidence; instruction/linked equality and
whole-game validation remain unproven. Nine ownership and thirteen tracking
guard tests pass. A separate feature commit requires the staged provenance/export/LF gates.
