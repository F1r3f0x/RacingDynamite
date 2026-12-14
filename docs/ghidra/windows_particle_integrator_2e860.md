# Point-particle integrator at RVA2E860

## Two frames of a point particle

Type 2 renders its current position before adding velocity. A new particle
sets up a single vertex and chooses style 2 only for variant 1, otherwise
style 1. The object gets the current size divided by 1024, truncated toward
zero. The particle keeps its full fixed-point size. It adds growth last,
even on the frame that removes it.

The [frame test](../../tests/point_particle/caller.c) sends slot 1 through
the production gateway twice. The first frame places it ahead of another
object. The second publishes X 301, advances the age to 2, unlinks it and
clears the particle type. The previous cell head is restored. The detached
object retains its link, and the descriptor still points to it.

Placement skips world bounds checks and sets the descriptor state to 1
before it reads the destination head. Removal clears that state only after
unlinking. A broken chain can fault with state still 1. The
[grid comparisons](../../tests/point_particle/visibility.py) check signed
cell boundaries, repeated link reads, live pointer changes and partial
faults. See the [placement](../../tracking/behavior/0x46eb0.json) and
[removal](../../tracking/behavior/0x47150.json) reviews.

The horizontal velocity calculation multiplies by drag before scaling by
1/1024. Scaling first changed the low 32 bits after conversion with
extreme inputs at 24-bit precision. The [motion comparisons](../../tests/point_particle/point.py)
check both conversions with the original CRT helper across twelve masked
x87 settings. They check the order of shared accesses and calls with
controlled renderer and logging responses. The native case runs the real
renderer object routines. The [motion review](../../tracking/behavior/0x2e860.json)
excludes unmasked traps, arbitrary memory corruption, log delivery,
on-screen appearance and other particle types.

## Historical assembly review

### Identity, ownership and complete scope

The authenticated Windows image has SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
and image base00400000. The complete497-byte FPO extent atVA0042E860 belongs to
the reconstruction race unit. Its original source filename is unknown.
`build/particle-2e860-ghidra.json` retains identity-first full instructions,
decompilation and caller xrefs. The read-only session closed without saving
analysis changes. `build/particle-2e860-data-ghidra.json` separately retains
identity, numeric/string reads, caller bytes and canonical backing xrefs.

The real caller at4341BC in frame gateway34190 pushes slot then particle pointer;
this is ordinary cdecl void(SceneryParticle *, signed32 slot), not the decompiler's
one-argument interpretation. The source covers initialization, movement, drag,
growth, expiry, hiding and diagnostics. It calls actual existing production
Lisa_SetDynamicObjectMesh47070, Lisa_MoveDynamicObject46EB0,
Lisa_UpdateObjectSpatialGrid46F30, visibility removal47150, Log_Printf5B5C0 and
CRT `_ftol`6950C. There is no stub, DOS body or partial executable region.

## Canonical data and types

| Existing/new source definition | Original VA | Evidence-backed view |
|---|---|---|
| g_sceneryGeometryRecords | 00528800 | existing200 records *800 bytes, reused without duplicate backing |
| g_pSceneryObjectDescriptors | 0054F994 | existing volatile pointer to32-byte Lisa descriptors |
| g_racePointParticleScale | 0047A0F0 | new distinct immutable double1/1024 |
| g_racePointParticleMoveError | 004993D8 | new immutable35-byte string including newline and NUL |

The complete string is `FEL VID LI_MOVEOBJECT HANDLE PLOT\n` plus NUL. Its full35
bytes and the complete eight-byte numeric cell are authenticated against the PE
and compiled definitions. These are semantic initializers, not copied instructions.
The two mutable definitions already exist in race.c and are now given original
address correspondences; no new mutable storage is allocated.

The original initializer1CD70 allocates200*32 descriptor bytes and visits200
800-byte geometry records. The frame gateway walks the200 canonical100-byte
particle records at5DB040..5DFE5F. The new32-byte point-mesh prefix is a consumed
view within each existing800-byte geometry record, not an inferred allocation.
It names counts, the first integer vertex and size; field14/18 remain opaque.
Private assertions retain the32/800/100-byte strides and particle field offsets
1C/20/24/28/2C/30/34. Every pre-existing layout assertion remains unchanged.
Signed slot indices are unchecked; address arithmetic preserves native low32-bit
wrap. No new array bounds or arena capacity is guessed.

## Behavior and floating-point exception

Cache size24 and growth28 before any renderer call. Clamp variant2C to0 unless it
is0/1. Age30 equal0 initializes counts1/1, zero vertex, opaque fields variant+1/0
and signed size/1024, then replaces the actual object's mesh with the native seven
arguments (descriptor, mesh, null,200,0,0,0). Reload the canonical descriptor base
for position/orientation stores and later renderer calls. Positions divide signed
fixed-point coordinates by1024 with truncation toward zero. Parameter XYZ become
zero; geometry size is published again. A nonzero descriptor state invokes the
real grid updater and logs a nonzero result; zero state invokes the real mover.

After rendering, read position/velocity values in native phases. Publish wrapped
X/Y/Z motion, while retaining signed drag as a live x87 value. The first FILD/FILD/
FMUL/scale computation converts drag*velocityX/1024 through actual `_ftol` and
keeps its low32 bits. Read the current Y velocity before publishing X velocity;
read gravity and update Y with wrapped addition. Convert the cached pre-call Z
velocity using the still-live drag and the same exact scale. The source uses
scoped assembly for this live two-conversion x87 sequence; ordinary C arithmetic
would otherwise permit a spill or early loss of that stack value. No opaque
instruction blob or register-forcing byte-match exception is used.

Add cached growth to cached size with wrapped arithmetic. Read lifetime34 before
incrementing age30; compare them as signed32 values. Expired particles invoke the
actual visibility-removal routine, then clear type. Publish cached size+growth
last, including after hiding. Renderer-induced changes do not replace the cached
size/growth values. Original faults, unchecked accesses and overflow behavior
remain observable.

## Focused component evidence

Pinned VC4.2 compiles the complete production race unit. The new body emits530
bytes against497 original bytes, so it remains **different**. Complete extent
comparison is unchanged; behavioral agreement is not a byte-match claim.

`/tmp/probe-particle-2e860.py` loads six actual compiled functions from four complete
production units (race, Lisa, visibility removal and CRT conversion). All six are
entered. Original executable sections are erased in the source engine and any
original-code fallback is rejected. There are no successful service models.
Diagnostic error cases stop at the real Log_Printf boundary without simulating a
return, and are reported as prefixes rather than complete handler acceptance.

The307 paired cases include slots0/1/7/199/-1/200, initial/continued/wrapped ages,
variant clamping, size/growth overflow, signed drag/velocity extremes, six masked
x87 control words, populated x87 stacks, all descriptor states, renderer-induced
changes, aliasing, invalid grids and protected memory. Ordered game writes,
actual calls and arguments, fault points, final observed data and every measured
x87 register agree. There are267 independent integer motion/drag/growth oracles,
nine fault cases and nine diagnostic prefixes. Saved GPRs and cdecl stack agree
on complete returns; all307 full processor states differ in scratch registers or
flags. This is not full processor-state equality, exhaustive alias/concurrency
proof, native hardware acceptance or a whole-game execution claim.

## Deferred gateway and independent matching experiments

The original gateway34190 remains unsourced. Its full496-byte extent comprises
449 instruction bytes, three padding bytes and an eleven-entry44-byte jump table.
Every handler receives particle pointer and slot. After this leaf, ten other
particle handlers and five other game callees still lack source. No partial
parent, fake success boundary or invented code-region split is introduced.
`build/particle-and-small-leaf-ghidra.json` records the fresh read-only inspection;
the concrete remaining dependency is recorded in SQLite.

Independent complete-font/audio C trials for one-byte SIB/CMP differences made no
gain. Their sources were restored byte for byte; manifests and hypotheses are
recorded in [the small-leaf follow-up](windows_small_leaf_matching.md).

The full queue, all established matches, shared data, tests, audits, append-only
SQLite results, both dashboard exports and actual-index objects must be checked
before committing. Final source-to-image layout, the Lisa code-region blocker,
unmatched functions, production linking and exact executable equality remain open.

The later native schedule and mandatory frame/text/private-numeric checks supersede
the older differing-producer status above. See
[the native reconstruction evidence](windows_particle_ghost_hud_native.md).
Historical component receipts remain limited evidence, not current match claims.
