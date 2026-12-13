# Vehicle setup data correspondences

This batch owns the data dependencies of the complete setup root at RVA1D190
(5552 bytes), through the already declared `race_vehicle_setup` module. Existing
code consumers remain in `race`, `platform` and `menu`; physical zero storage
remains in `windows_zero_fill`. Baseline0733a3f has640 relocation-aware function
matches,427 differences and one blocker among1068 reconstructed functions.
No new function is classified as reconstructed by this data batch.

## Authenticated instructions and callers

Target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The identity-first, read-only Ghidra session is retained at
`build/race-vehicle-setup-data-ghidra.json`, with terminal log beside it. Its11
memory windows are at most655 bytes each. The independent PE/loader-zero check
is `build/race-vehicle-setup-data-authentication.json`. The preceding complete
root inspection remains in `build/race-vehicle-setup-current-ghidra.json` and
the1333-instruction full-range decode in `build/race-setup-producer-original.json`.
Original files and Ghidra analysis are unchanged.

The root's reported direct caller is418C03 inside the existing complete
`sub_00418BE0` owner. Its call sequence invokes the root between progress22h
and progress28h. The new correspondences follow actual instruction operands:

| Source symbol | Original VA | Instruction evidence |
| --- | --- | --- |
| `g_pCarsMSH` | 527F34 | 419CD8/419CF2 stores and419CEC reload in `Race_LoadMeshFiles`; root reads41D2F4,41D3BA,41D7B2 |
| `g_gameStateArray54F920` | 54F920 | 409F06/409F1B indexed read/write in `Menu_UpdateCheatCodes`; 4180D8/4180F8 ten-DWORD initialization in `Game_InitResources`; root41D347 reads element0 |
| `g_raceSetupProjection` | 527F80 | 41D8CC loads the output base intoESI; 41E338 begins the model7 header writes; record advance is200 bytes |
| `g_raceFirstPositionX5530BC` | 5530BC | 41E412 loads first-racer double+0; real46950C `_ftol` call at41E414; EAX store41E419 |
| `g_raceFirstPositionY5530C0` | 5530C0 | 41E423 loads double+8; `_ftol` call41E426; EAX store41E42B |
| `g_raceFirstPositionZ5530C4` | 5530C4 | 41E435 loads double+10h; `_ftol` call41E438; EAX store41E43D |

The last three stores execute only when the live racer byte offset is zero.
Each source cell is an exact signed32-bit, volatile view of the published low
DWORD. No replacement floating-point conversion is introduced. The full root
and its float-stack lifetimes still require source reconstruction.

## Shared storage and preserved views

The pointer and ten-DWORD array previously had independent zero definitions in
`race.c` and `platform.c`. Their verified original addresses lie inside the
existing authenticated PE loader-zero region. Replace only those definitions
with exact typed extern declarations and add their labels to the same backing
recipe. Preserve their types, dimensions, qualifiers and every function body.
No second storage definition survives. The existing declaration in `menu.h`
continues to name the same ten-DWORD view.

The four new declarations live in the setup module header. Projection storage
is deliberately incomplete: the existing `g_raceBodyProjection` at527F94 is
20 bytes after the producer/header base. The root advances by200 bytes using
the live racer count, so neither the stride nor adjacent labels establish an
allocation capacity. No maximum, clamp, padding or replacement arena is added.
The first-position cells also label the common PE reservation, rather than
three separately allocated globals.

All584 prior recipe labels and all prior global correspondences stay unchanged.
These six additions give590 data labels; the two observer anchors,160 initialized
zero bytes and1634688 virtual zero bytes retain their prior meanings and spans.
The complete numeric producer and code-free renderer remain mandatory. Only
section-relative data labels and zero definitions change; original code is
never copied, synthesized or patched.

## Required validation and remaining work

Run focused comparisons for19BD0,17EA0 and9EF0, then full workflow completion.
Audit every prior complete function byte/reference tuple and every unaffected
unit's runtime sections. The only removed source-owned data must be the pointer
DWORD and40-byte array; all retained initialized data and all other COMMON spans
must agree. Audit append-only DB history, the six exact map additions and the
unchanged original ranges, compiler flags, assertions, assets and recipe spans.

Run the native shared-region observer against fresh complete color code and
fresh backing, checking all590 relative addresses, zero bytes, prefix/tail
adjacency, palette overlap and the actual square initializer. This observes a
native data/color component, not the original or complete game. Run a fresh
production-link diagnostic using actual source objects and import/SEH/data
support. Preserve every established match through the normal actual-index gate.
Export authoritative DB/SQL/inventory/registry/both dashboards and run the184
tests, fidelity and export checks before committing. Current receipts use the
`build/race-vehicle-setup-data-` prefix; native/link tools retain unique manifests.

The root remains analyzed and unsourced. Its complete mesh mutation, allocation,
torque, camera, projection and shadow behavior is unfinished, as are the other
missing game roots, the differing functions, LISA code-region mapping, original
absolute executable layout and native game acceptance. Address correspondence,
relocation-aware function matching and exact executable equality remain separate
claims. No new match follows merely from these six data labels.
