# Windows skid-object initialization

## Behavioral review

The [native scenery caller](../../tests/object_radius/caller.c) starts
with a track pool and 900 free renderer objects. All 700 skid descriptors
point to objects that use the first skid mesh. Its single vertex (3, 0, −4)
gives radius 5. The following 200 scenery objects use separate empty
meshes and receive [radius 0xFC18](windows_lisa_dynamic_object.md#radius-rounding).
Track index 2 avoids allocating weather objects in this test.

The [differential test](../../tests/object_radius/skid.py) checks allocation
accounting before the null test, all seven constructor arguments, pointer
changes, and the diagnostic and exit order when a slot is unavailable.
Only −1 triggers the error. An interrupted loop leaves the cursor unchanged.
Allocator, constructor, logging and termination are controlled boundaries
in these comparisons. Cases that let a fatal handler return test the
continuation only. The [review](../../tracking/behavior/0x1ce20.json)
excludes real low-memory termination and the later drawing of skid marks.

## Historical allocation review

The authentic Windows `IGN_WIN.EXE` has SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
and preferred image base `0x00400000`. Local Ghidra 12.2 MCP identifies the
body at VA `0x0041CE20`, RVA `0x1CE20`. Its 128-byte FPO extent has record
`(128, 0, 0, 262)` and SHA-256
`b0ac20de784af9906614e5930b4ed9d18288ebe90b31020d0b76696fc442ecd8`.
Its caller is the reconstructed [stage-three scenery root](windows_race_scenery_init.md) at VA `0x0041CD70`.

The Windows body allocates `0x5780` bytes from the existing race pool, publishes
VA `0x00563CEC`, increments the allocation counter with 32-bit wrapping and
calls the existing fatal handler on failure. It then makes 700 ordered calls to
`Lisa_CreateDynamicObject`: descriptors advance by `0x20` bytes while the mesh
argument always points to VA `0x005DFE70`; the other five arguments are
`NULL, 0, 0, 0xffffffff, 0`. If the child returns -1, the original logs
`Maximum of objects reached!` with a newline and exits with status 1. Only a
successful complete loop resets the cursor at VA `0x005532F0`.

The Windows `FX_UpdateSkidMarks` computes a `0xC4` mesh stride from the cursor,
initializes mesh header words and accesses that array through the same base.
The 700 records end exactly at VA `0x00601660`, where the existing wide-HUD
source pointer begins. The reconstruction owns one 700-record block with that
stride, exposing the existing Lisa mesh prefix and preserving the remaining
bytes as opaque. The producer and this root must share this storage. The
original source filename and remaining mesh layout are not established.

The race component verifier compares original/C calls and state in seven cases
with modeled allocator, object creation, logging and fatal boundaries. These
cover all 700 calls, child-driven descriptor-pointer rebasing, accounting wrap,
allocation failure, and creation failures at the first, second, middle and final
calls. Five additional original/C cases invoke both the real Windows root and
real Lisa constructor, and both corresponding compiled production bodies. They
compare all descriptors, 42-byte object records and the slot table with an empty
or one-vertex mesh, including exhaustion at slots 0, 350 and 699. In these cases
the allocator, logging and exit remain modeled; only the per-image mesh pointer
is normalized after checking its target. The [Lisa constructor contract](windows_lisa_dynamic_object.md)
independently fingerprints the 285-byte child.

These are bounded component and integrated emulation checks. They do not cover
the real pool allocator, `FX_UpdateSkidMarks`, arbitrary out-of-range adjacency
or aliases, native race loading, whole-game startup or actual race acceptance.
The reconstructed stage-three scenery root calls this initializer; its final
helper at RVA `0x1CEA0` and other loading dependencies remain unreconstructed.

## Complete race object comparison

The 167-byte scenery parent calls the 128-byte skid initializer at 41CD73.
The stage-three caller calls the scenery parent at 418C74. Identity-first
Ghidra inspection and independent PE decoding cover all three complete ranges.
The immediate at 41CE72 addresses the writable NUL-terminated skid-limit
message at 498F58. The parent instead pushes 498F38 at 41CDD5, the existing
writable scene error message. Both calls use the original storage identities.

The skid initializer tests the pointer returned by the allocator. Every
descriptor creation reloads the published base, adds a signed byte offset
and uses the same geometry record. With those C locals the pinned compiler
emits 136 bytes and splits allocation accounting into three instructions.
Keeping the single memory ADD at 41CE39 yields the 128-byte body.

For the scenery parent, a complete-unit C pointer-loop trial emits 172 bytes.
Restoring the single memory ADD at 41CD90 gives 164 bytes. It still saves
EBP to reuse zero and changes the order of the descriptor load, particle
store and argument pushes. The loop uses documented assembly for the three
cursors and that order. Its strides and one-past-end relocation addend come
from the existing descriptor, geometry and particle types. The allocation,
failure check, outer calls and register saves remain compiler-generated.
The child error paths reload live state after logging and exit as in the
authenticated instructions. Whole-image layout and native race loading
remain unverified.
