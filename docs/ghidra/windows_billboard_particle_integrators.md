# Four-point and snapshot-quad particle handlers

## Identity, full extents and owners

The authenticated Windows target has image base00400000 and SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Race owns the complete767-byte RVA2EA60 and831-byte RVA31D00 FPO extents.
Original source translation-unit identity is unknown.

`build/billboard-particle-ghidra.json` retains identity-first full disassembly,
decompilation and callers. `build/billboard-particle-original.txt` independently
lists all original instructions. The read-only data session is
`build/billboard-particle-data-ghidra.json`; it authenticates numeric/string cells
and the gateway caller window. Sessions close without saving analysis changes.

Gateway34190 calls these handlers at4341F2 and4341FB, pushing slot then particle
pointer. The observed ABI is ordinary cdecl void(SceneryParticle *, signed32 slot).
Both complete sources invoke actual existing Lisa mesh replacement47070,
grid updater46F30, mover46EB0, visibility removal47150 and logger5B5C0. The
four-point handler also calls actual CRT conversion6950C. There are no stubs,
partial function regions, DOS implementations or copied instruction bodies.

## Canonical storage and new consumed views

Both handlers reuse the established200*800-byte scenery geometry,200*100-byte
particle records and pointer to32-byte descriptors. No mutable backing is added.
The104-byte four-point mesh prefix and144-byte quad prefix are consumed views
inside those800-byte records, not inferred allocations. Named sizes/offsets are
asserted, including12-byte point faces,44-byte triangle faces, size64, UV72,
second face100 and texture140. VC4.2 rejects array-subscript expressions in these
new offsetof assertions; equivalent sums of member offsets and element sizes
retain every constraint. No existing assertion is removed or weakened.

Point meshes contain four signed integer vertices and four three-DWORD faces.
Quad meshes contain four integer vertices and two44-byte faces, each with an
opaque primitive word, three indices, six coordinates and a texture word.
The opaque words remain literal observed1/2 or19 values; no additional renderer
format or arena capacity is guessed. Signed slot/frame addresses preserve native
low32-bit wrap with no new bounds/clamps.

| New immutable definition | Original VA | Complete semantic initializer |
|---|---|---|
| g_raceBillboardPointScale | 0047A0F8 | distinct double1/1024,8 bytes |
| g_raceBillboardPointMoveError | 004993FC | `FEL VID LI_MOVEOBJECT SUPER PLOT\n` plus NUL,34 bytes |
| g_raceBillboardQuadMoveError | 00499468 | `FEL VID LI_MOVEOBJECT WATER SPLASH\n` plus NUL,36 bytes |

All78 semantic readonly bytes are checked against both the authenticated PE and
compiled definitions. These source initializers and address correspondences are
not an original section-order/padding recipe. Existing equal-valued doubles at
other native addresses retain their own definitions and correspondences.

## Four-point handler2EA60

Before callbacks, cache size24, growth28, variant2C and angular deltas3C/44/40
in native read order. Variant is clamped to0 unless0/1. Age48 equal0 creates a
four-vertex/four-face mesh with corners(+10,0,+10),(-10,0,+10),(+10,0,-10),
(-10,0,-10); face words are variant+1, vertex index0..3 and signed size/1024.
The seven replacement arguments are descriptor,mesh,null,200,0,0,0.

Reload signed position and orientation30/34/38 values for descriptor stores,
each divided by1024 with truncation toward zero. Republish the cached size/1024
to all four faces before moving/updating the actual spatial object. A nonzero
updater result uses the original diagnostic. Preserve original unchecked
addresses, cached/reloaded values and faults.

Motion wraps32-bit position additions and retains signed drag on the x87 stack
across two actual `_ftol` calls. The source's scoped assembly follows the observed
FILD/FILD/FMUL/scale phases; it neither copies bytes nor forces a register-only
match. Z velocity is cached before conversion, while Y velocity is reloaded after
the first conversion. Angular values add the pre-callback deltas with wrap.
Read lifetime4C before publishing final Z orientation, increment age48, hide and
clear type on signed expiry, and publish cached size+growth last. Renderer changes
to the original size/growth/delta fields do not replace the cached values.

## Snapshot quad31D00

Read all four vertex triples, frames34, texture38, anchor3C/40/44, frame48,
step4C, lifetime54 and age50 before any callback, in the observed phases. These
are a different particle layout from the four-point handler. Age zero initializes
four vertices and two faces with word19 and indices(0,1,2)/(0,2,3), preserving
their pre-existing coordinate words until the later per-frame update. Both faces
and the replacement call use the cached texture. Radius is20, not auto-derived.

Publish cached anchor/1024 and zero orientation, then invoke the actual spatial
mover/updater. Advance the **cached** frame by the cached step only after that
call. Select the unchecked16-byte rectangle from cached frames plus signed
frame/1024. Each coordinate is reread and shifted left8 with wrap. The two UV
patterns are(0,3,0,1,2,1) and(0,3,2,1,2,3); ordering matters when frame data aliases
mesh fields. Increment cached age, compare with cached lifetime, hide/clear type
on expiry, then publish age50 and frame48 last. Callback mutations do not replace
snapshotted vertices, anchor, frames, step, age or lifetime.

## Validation scope and limitations

Pinned VC4.2 compiles the full production race unit. The four-point body emits773
bytes against767 original; the quad emits728 against831. Both remain **different**.
Strict comparisons retain complete COMDAT extents and all verified operands;
there is no trimming, patched code, invented region split or match claim.

`/tmp/probe-billboard-particles.py` loads seven actual compiled functions from four
complete production units (race, Lisa, visibility and conversion). All seven are
entered. The source engine erases original executable sections and rejects any
original-code fallback. No successful service models are supplied. Error cases
stop at Log_Printf with no simulated return and are explicit diagnostic prefixes.

The728 paired cases include both handlers, signed slot/age/lifetime/size/growth/
angle extremes, variant clamps, wrapped frame updates, all descriptor states,
position faults, six masked x87 control words, populated x87 stacks, protected
memory, malformed spatial lists, mesh/particle/frame aliasing and mutations at
real renderer/conversion boundaries. There are623 independent motion, growth,
angular, mesh, snapshot and UV oracles,33 faults and18 diagnostic prefixes.
Ordered game writes, actual calls/arguments, fault points, final observed data
and every measured x87 register agree. Saved GPRs and cdecl stack agree on normal
returns; all728 full GPR/flag states differ. This does not prove exhaustive alias/
concurrency behavior, unmasked exceptions, native hardware or whole-game acceptance.

All66 prior race bodies and98 other runtime units must remain unchanged, as must
all495 established relocation-aware matches. Full workflow, tests, audits,
append-only SQLite evidence, both dashboards and the actual-index staged gate
are renewed for this batch. Indexed-expression matching experiments are recorded
in [the sprite follow-up](windows_polygon_particle_integrators.md); no such source
or header trial is retained.

Gateway34190 still lacks six particle handlers and five other game callees
(11 bodies). The Lisa code-region blocker, differing functions, complete linking,
original image layout and exact executable equality remain unfinished.

The later native sprite/billboard integrators and renewed private compiler labels
are documented in [the native integrator evidence](windows_particle_integrators_native.md).
Earlier measurements and labels remain historical evidence; they are not current
matching or executable-equality claims.

The later [native volume/quad/emission evidence](windows_race_native_effects.md)
supersedes the corresponding differing-producer status and earlier private labels.
It also qualifies removal of the unreferenced12-byte compiler tail while preserving
all retained readonly bytes and assertions. Earlier measurements remain historical.

## Writable particle movement diagnostics

The authenticated image stores seven adjacent particle diagnostics in writable `.data` at VA `0x4993B4` through `0x4994AB`. The earlier reconstruction defined seven read-only character arrays. Their strings agreed individually, but the linker put all seven in `.rdata`. The original storage permissions and spacing supersede the earlier descriptions of these diagnostics as immutable.

| Original VA | Diagnostic suffix | Bytes with NUL | Further zero bytes |
|---|---|---:|---:|
| `0x4993B4` | TRAN SPRITE | 35 | 1 |
| `0x4993D8` | HANDLE PLOT | 35 | 1 |
| `0x4993FC` | SUPER PLOT | 34 | 2 |
| `0x499420` | FLYING PARTS | 36 | 0 |
| `0x499444` | LIGHTENING | 34 | 2 |
| `0x499468` | WATER SPLASH | 36 | 0 |
| `0x49948C` | WEATHER | 31 | 1 |

The shared prefix is `FEL VID LI_MOVEOBJECT `. Each payload ends in a newline and NUL. A C record expresses the observed byte spans and checks each member offset and the complete 248-byte size. Nine original relocated PUSH operands address members, and each immediately calls the real `Log_Printf`. The existing error branches and spellings remain intact. The three sprite readers share the first member. The production check compares the writable bytes, the complete set of relocated uses, each original FPO extent, each complete linked COFF function extent, the argument instruction and the direct logger call.

Removing `const` alone preserved all 104 race function tuples and restored writable storage, but left the strings scattered. Consecutive individual declarations, including packed controls, placed each array on an eight-byte boundary, producing a 40-byte stride where the original uses 36. Separate named subsections still requested eight-byte alignment. Typed member and offset controls are retained with their full compiler outputs. In the selected complete owner, two C assignments capture the volatile particle timer before adding its float step. This preserves the native FLD followed by FADD in the dispatch routine at RVA `0x34190`.

The old 3,588-byte race read-only contribution contained the seven arrays and its own alignment cells. Removing exactly their seven complete compiler storage intervals accounts for all 272 removed bytes. Every remaining byte agrees with the new complete 3,316-byte read-only contribution. It has no relocations. The private numeric identities still require the full contribution hash, their exact offsets and values, the original operands, and an owner-wide check for ambiguity. The new writable span contains all 241 original string bytes and seven observed zero cells. `build/particle-diagnostic-recovery/identity-proof.json` records the complete range and symbol evidence. The physical location relative to the preceding skid diagnostic and following POS diagnostic remains open.


The environmental emitter at RVA `0x2ACB0` takes the result of
`Random_GetUnitFloat` at VA `0x42B164` and multiplies it by the binary64
scalars at `0x479F70` and `0x479F98`, in that order, before integer conversion.
Separate C statements retain both x87 operations without an intermediate memory
store. In the shadow descriptor paths of `0x2ED60` and the body logger path of
`0x3D540`, the original reloads the live global base before adding the byte
offset. Capturing the base explicitly preserves that order after regrouping
the diagnostic data. These three functions still differ over their full ranges.
