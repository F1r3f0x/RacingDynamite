# Snapshot quad particles

`Race_UpdateSnapshotQuadParticleType9` (original RVA `0x31d00`, 831 bytes) is the type9 quad update in
[race.c](../../decomp/src/race.c). Its complete C definition keeps the existing
`void __cdecl(SceneryParticle *, int32_t)` interface. The
[behavioral record](../../tracking/behavior/0x31d00.json) links the reviewed
source, comparisons, mutation and native evidence. Use
`python tools/port_status.py` for live progress.

The [fresh original inspection](../../build/race-quad-next/original-inspection-v1.json)
authenticates the complete root and 496-byte particle gateway. The original
type9 route pushes slot and packet before CALL `0x4341fb`, then jumps to shared
argument cleanup. The native fixture executes the complete compiled gateway;
it does not assume those original register allocations or immediate cleanup.

The local 100-byte packet view names four vertices at offset4, frame-table
pointer52, texture56, anchor60, frame72, step76, age80 and lifetime84. Layout
assertions retain those offsets and the existing packet size. The last12 bytes
remain opaque. This is a consumed view of the existing storage, not a claim
about the original source struct or allocation capacity.

All21 input DWORD reads occur before renderer callbacks. The first Y precedes
X; the frame pointer precedes the fourth vertex Z; lifetime precedes age. The
fourth Z comes from the original cached register value. The earlier native
frame contained only three vertices and the fourth X/Y; that did not make Z
uninitialized. Callback changes to packet anchors, frame pointer, step, age or
lifetime do not replace the cached inputs in the current update.

On age0, the existing 800-byte geometry slot receives four vertices and two
44-byte primitive19 faces, with indices `(0,1,2)` and `(0,2,3)`. Both retain the
cached texture. The real mesh setter receives descriptor, geometry, cached
texture as auxiliary, option200, option0, radius20 and option0. The radius is
not recomputed from extreme vertices.

Anchor coordinates use signed division by1024 toward zero. The descriptor root
is read afresh for each position and zero-orientation publication, then again
for the move/update decision. Runtime state0 calls the real move routine;
nonzero state calls spatial update. Any nonzero update result logs the original
water-splash diagnostic. All248 bytes of the existing diagnostic aggregate,
including its other strings and zero padding, are authenticated in the native
images; no message correction or duplicate backing is introduced.

The cached frame adds cached step with32-bit wrap. Its signed quotient by1024
selects a 16-byte rectangle through unchecked pointer arithmetic. Twelve
separate rectangle reads are interleaved with twelve UV writes, each shifting
left8 with32-bit wrap. They must not become a cached rectangle copy. For
example, when the rectangle aliases the first UV words, a first value11 becomes
`11 << 8`; a later read of that updated word then publishes `11 << 16`.

Age increments with32-bit wrap. When the new signed age reaches cached
lifetime, the current descriptor is hidden before packet type is cleared.
Age publishes at offset80 and frame at72, in that order. The ordinary separate
packet tail is not reset; geometry/table aliases can still affect overlapping
bytes. Slots, frame indices, roots and aliases are not repaired or bounded.

The reviewed comparison covers5,328 identical-input original/C cases:
4,224 returns and1,104 first faults. Controls include three masked x87
precisions, four rounding modes, zero/two incoming live values and sticky
exceptions, while the root itself uses integer operations. Cases include signed
frame/age wrap, division boundaries, descriptor redirection, mutable callbacks,
caller-saved clobbers, aliased UV feedback, readonly storage and first invalid
accesses. Complete supplied memory, shared access/call order, normal ABI and
floating state are compared. Private temporary stack/register context and
unmasked trap recovery are excluded from fault comparisons.

Native pairs run16 ordinary scenarios across the24 precision/rounding/depth
controls, with1..4 complete dispatcher frames per scenario. Original and C
phases start with identical particles, geometry, descriptors, objects, grid,
notifications, rectangles and configuration. Results are compared after each
frame through birth, update, expiry and subsequent inactive dispatch. The full
root, gateway including private switch labels, real mesh/move/update/hide/log
providers and diagnostic data are bound to the linked images. Only the
reference-phase target CALL operand is patched, then restored; the parent
entry, cleanup and continuation run normally.

Native coverage uses valid separate buffers and ordinary spatial paths. Model
callbacks, malformed roots, first faults, aliases and error returns are not
native recovery claims. No other particle types, count-driven emitters,
rasterization, device/audio output, arbitrary concurrency/MMIO, exhaustive
game histories or pixel/timing/game-fidelity verdict is implied. The paired
game controls on `c23cf26` precede this quad C body; see
[whole-game smoke coverage](../game_smoke.md) separately.

The [reviewed result](../../build/race-quad/9a1693fdd87044beb1140344600d5f75/result.json) records all5,328 comparisons,3,552 primitive-mutation detections and384 native original/C scenario pairs. The native mutation exits181 at its first candidate frame comparison. A fresh production gate is required for promotion.
