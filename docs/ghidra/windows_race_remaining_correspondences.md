# Remaining race data operands and zero-state positions

Owner: `race`, complete production `decomp/src/race.c`. This batch binds
fourteen previously unresolved data identities and restores three existing
scalar views to the shared original-relative zero region. It changes no
function instructions or relocation references. All affected functions remain
different; an address correspondence is not an instruction or image match.

## Scope and evidence

| Function | RVA | Complete original bytes |
| --- | --- | ---: |
| Race_LoadSavedSettings | `0x19260` | 1080 |
| Race_InitVehicleConfigs | `0x1E740` | 589 |
| Race_DrawPauseMenu | `0x383B0` | 1228 |
| Race_ConfigureScreenResolution (investigation only) | `0x3DEA0` | 1021 |
| Race_InitGraphicsScene | `0x3E2A0` | 1015 |
| Race_RecalculateStandings | `0x40C90` | 1066 |

Identity-first, read-only Ghidra sessions inspected all six complete roots,
callers and callees, the original data and all four mutable-data xrefs. The
sessions discarded changes. All 7,118 returned code/caller/data bytes were
independently checked against the authenticated original. Scratch transcripts
are `/tmp/ignition-race-remaining-evidence.json` and
`/tmp/ignition-race-remaining-data-evidence.json`; read hashes are retained in
`build/remaining-correspondences/race-ghidra-reads.json`. The existing target
SHA-256 binding remains unchanged.

## Seven private numeric identities

Each correspondence follows the complete compiled definition, its complete
consumer's operand kind and its original instruction. The initialized double
payloads agree exactly; the original cells are read-only, file-backed, non-code
storage without base fixups. Similar constants elsewhere are not substituted.

| Current COFF name | Original VA | Value | Native instructions |
| --- | --- | ---: | --- |
| `$T30113` | `0x47A9B8` | 250.0 | FCOMP m64 at `0x440D3F`, `0x440FEE` |
| `$T30156` | `0x47A848` | 0.5 | FMUL m64 at `0x43E2D0` |
| `$T30157` | `0x47A850` | 204.796875 | FMUL m64 at `0x43E313` |
| `$T30158` | `0x47A858` | 327.675 | FMUL m64 at `0x43E329` |
| `?kRandomTrackOne@?1??Race_LoadSavedSettings@@9@9` | `0x479828` | 1.0 | FADD m64 at `0x419465` |
| `?kVehicleHeight@?1??Race_InitVehicleConfigs@@9@9` | `0x479960` | 1400.0 | FADD m64 at `0x41E7F4` |
| `?kVehicleOffsetScale@?1??Race_InitVehicleConfigs@@9@9` | `0x479978` | -0.5 | FMUL m64 at `0x41E885`, `0x41E8CE` |

These are nine native references and nine current source references, with zero
DIR32 addends. The opaque bytes between the vehicle cells are not assigned a
meaning or included in a new aggregate. No source storage is reordered here.

## Mutable state and track selection

| Source name | Original VA | Native evidence |
| --- | --- | --- |
| g_CameraViewportWidth | `0x5285C4` | store `0x43E2F8`; six loads at `0x43E379`, `0x43E3C1`, `0x43E44E`, `0x43E482`, `0x43E4F2`, `0x43E528` |
| g_CameraViewportHeight | `0x552F50` | store `0x43E30E`; six loads at `0x43E39B`, `0x43E3D6`, `0x43E46E`, `0x43E4AA`, `0x43E513`, `0x43E549` |
| g_raceCdAudioVolume | `0x527F30` | store `0x4194BA` |
| g_raceTrackSequence | `0x4984A0` | indexed DWORD load `0x41934F` |

Ghidra's xrefs and the whole-image HIGHLOW census agree on the fifteen scalar
references and the one indexed table reference. All three scalar VAs lie in
the authenticated writable virtual zero region. Exact typed extern declarations
retain the names, int32 width and volatility. The existing zero-fill producer
supplies their twelve bytes at the original relative positions and rejects
duplicate storage. No new buffer capacity or input validation is inferred.

The current graphics-scene C function caches some viewport halves; it has
three static references to each scalar against the native seven. Its six
source references are not falsely counted as fourteen or certified as a match.
The settings store has one reference in both versions. That scheduling remains
unfinished, with all original instructions still included in comparison.

The existing 28-DWORD track-table initializer matches all 112 original bytes:
`0,1,2,3,4,0,0,3,2,0,4,1,5,0,4,3,5,1,0,2,6,5,0,4,6,2,1,3`.
SHA-256 is `671268e0e927deaee69b049e7e1c150cd06d4ecb81f6a7af7806b391bcc45d04`.
The complete source definition and unchecked index arithmetic are retained.
This payload check does not infer a larger original capacity or establish
absolute source-built table placement.

## Three pooled literals

| Complete current COFF symbol | Original VA | Native PUSH instructions | Initialized bytes |
| --- | --- | --- | ---: |
| `??_C@_02EEGL@00?$AA@` | `0x499504` | `0x438578` | `00` plus NUL, 3 |
| `??_C@_02MECO@?$CFd?$AA@` | `0x493C78` | `0x438728` | `%d` plus NUL, 3 |
| `??_C@_0CB@HLJF@Error?5while?5initializing?5lisaGM?6@` | `0x4995C8` | `0x43E5EF`, `0x43E64C` | `Error while initializing lisaGM` plus LF/NUL, 33 |

All 39 initialized bytes, four source zero-addend DIR32 operands and four
original PUSH targets are checked. The original mutable literal section and
actual spelling are preserved. Pooling and final absolute placement remain open.

## Rejected arithmetic and placement trials

`$T30168` contains 0.01 in the current resolution function. The original does
not load that value: each of its three rain paths multiplies by the double
0.02 at `0x47A830`, then by the double 0.5 at `0x47A838`. Original FMUL pairs
are at `0x43DFB9`/`0x43DFC0`, `0x43E0ED`/`0x43E0F4`, and
`0x43E222`/`0x43E229`. Assigning `$T30168` either address would be false.
It therefore remains unresolved while that differing function is unfinished.

A complete-owner trial with two named `const volatile` doubles emits a shared
two-read tail instead of the six native reads, reverses their operand order,
and changes instruction/register scheduling in 25 other race functions. It is
rejected; its source, command, object and comparison remain in
`build/race-resolution-numeric-trial/`. No new arithmetic, private-name binding,
processor flag or numeric layout is adopted from that trial.

An independent placement-loader trial at RVA `0x19A90` retains the first two
C calls and spells the subsequent register schedule as inline assembly. VC4.2
introduces an EBP frame and changes stack addressing; it emits 316 bytes against
315 original. It is rejected in `build/placement-hybrid-trial/`. The new complete
315-byte loader and 1156-byte caller inspection is independently authenticated.
No placement source, extra error string, scheduling NOP, comparison relaxation,
assembly exception or original opcode bytes enter production from this trial.

## Validation boundary

The adopted three extern substitutions retain all 105 complete race code bodies
and every relocation reference byte-for-byte relative to commit `26a65b6b`.
Full fresh comparisons protect all established matches. The initialized payloads,
original/current operand identities, shared zero backing, linked source code and
actual linked scalar destinations are checked separately. The remaining code,
including cached viewport values and the folded rain factor, is explicitly
unfinished. This batch does not claim a new function match, original executable
layout, native game acceptance or exact executable equality.

## Stage3 complete-owner private-name refresh

The Stage3 change renumbers only the private target names in the unchanged
1058-byte standings and878-byte graphics-scene source consumers. Their original
1066/1015-byte bodies and the native scalar cells were freshly authenticated
(2433 bytes including incoming contexts). Current names are `$T30115` for250 at
47A9B8 and `$T30158`/`$T30159`/`$T30160` for0.5/204.796875/327.675 at
47A848/47A850/47A858. Source readonly offsets3472/3480/3488/3496, exact initializers
and zero DIR32 addends remain unchanged. No other complete owner references the
changed private names. Obsolete bindings are removed; the two functions remain
different. See [the current evidence](windows_race_load_stage3.md#remaining-generated-numeric-names).
