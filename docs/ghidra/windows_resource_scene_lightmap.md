# Resource scene drawing and lightmap baking

The graphics resource translation unit owns both entries. Ghidra read the
authenticated image (SHA-256 7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782).
The 284-byte coordinator at RVA 0x5e760 has no recorded incoming direct call.
Its CALL at VA 0x45e7dd is the sole direct reference to the 3,760-byte lightmap
baker at RVA 0x63cd0. Both extents end with a near return.

The two writable DWORDs at VA 0x4bacf0 start at 1 and 0. The first gates the
palette setup and allocation of 65,536 bytes. The second gates both cube
construction and baking. The coordinator retains the camera parameter pointer
before baking, then resets the first DWORD, configures an 8-bit target and
scans occupied secondary slots from index one. Each draw copies the 96-byte
object and 44-byte camera records by value. The source leaves stack descriptor
ownership and the unchecked allocation as observed.

| Original VA | Evidence and use |
|---|---|
| 0x51ab34 | Palette pointer published at 0x45e77c and read at 0x4646fd |
| 0x51fe48 | Allocated cube pointer stored at 0x45e789 and read at 0x4647b7 |
| 0x51fb70 | Base of overlapping RGB, expanded, modulated and indexed work areas |
| 0x51fcd8 | Successive four-byte secondary IDs collected at 0x463deb, reloaded at 0x464663 |
| 0x47af08 | Binary64 zero used by the final UV clamp at 0x464a93 |
| 0x47af88 | Binary32 cells per unit, followed by four alignment bytes |
| 0x47af90 | Binary64 one used in size conversion and the upper UV comparison |
| 0x47af98, 0x47af9c | Binary32 world units per cell and centroid coefficient |
| 0x47afa0, 0x47afa8 | Binary64 inverse texture-coordinate scale and one half |

Both arrays share the canonical zero-filled backing. Their lengths depend on live
counts. No separate allocation isolates their overlapping contents from the
existing draw buckets, resource tables, lightmap vertices or audio state.

For camera kind two, the baker clears the second flag and creates a one-pixel
fallback image with value 45. Its first scan collects kind-three light IDs.
Its second scan updates kind-one mesh triangles. For each triangle the routine
builds a world-space normal and quad, reduces the lighting grid to a maximum
dimension of 128 and derives a separate texture resolution from camera distance.
The power call at 0x46436c consumes two x87 stack operands. The code accumulates
lights, expands the palette, modulates, quantizes and registers the replacement
image. It updates six UV coordinates, registers the replacement material, then
stores a new primitive ID in the secondary record. UVs strictly outside zero
and one become 0.0000001 and 0.999999 respectively. Exact endpoints survive.
The source retains the early exits, signed size comparisons and unchecked loops.

Complete-unit C trials produced a 284-byte coordinator with two different
bytes in the final CMP/Jcc. The lightmap baker also differs throughout its
extent, including loop generation, x87 evaluation and register allocation.

A Wine observer ran 60 paired cases against the authenticated and production
images. It called the actual CRT heap, descriptor constructors, image packing
and resource registration code. Fifty-two one-triangle cases agreed on all six
UV bit patterns, replacement ID, texture dimensions and every indexed pixel.
Six other baker calls covered the disabled flag, wrong kind, light collection,
empty slots and a zero-face mesh. Both coordinator cases reached the same read
fault at offset 246 with address one. In these fixtures the draw-queue reset
fills the secondary control slots with the overlapping sentinel address.
No successful complete scene draw is established by those two cases.

The production link placed the eight control bytes in writable data and
the 40-byte numeric contribution and separate binary64 zero in read-only
data. All 56 bytes agree at their verified symbol locations.

## Secondary slot traversal at RVA 0x5E760

The original initializes EBX to slot 1 before dispatch setup and EBP to
byte offset 4 after the first capacity check. Each iteration reloads the
slot table, tests the object pointer, advances EBP by four, increments EBX
and rereads capacity. Declaring the logical slot index before the two
by-value descriptors reproduces both register assignments with VC++ 4.2.

In the C build, two instruction bytes differ. At VA 0x45E867 the original compares
EBX against capacity and the signed JL at 0x45E86D continues the loop.
The compiler reverses the comparison operands and emits signed JG.
The loop selects the same slots. The comparison flags can differ, and
twenty complete-owner C trials with alternate loop forms and operand orders
retained the same two differences.

The production coordinator uses symbolic inline assembly to retain the
original CMP and JL and the flags visible to the flush call. The 104-byte
frame retains both existing descriptor types, and the by-value copies use
their declared sizes. All 284 code bytes agree after verified relocation.
The fresh Ghidra inspection found no direct callers and confirmed the
baker and draw-instance calls at 0x45E7DD and 0x45E858.

The original FPO row describes a 14-byte prologue, 26 DWORD locals,
three argument words, four saved registers and no EBP frame chain.
VC++ 4.2 emits a naked-function FPO row without the manual stack and
register information. Completion and the staged rebuild authenticate the
original frame against the full matching body and the compiled COFF record.
The production link binds those frame fields in its own COFF copy and checks
the linked FPO via the existing debug-overlay verifier.

The [reviewed C scene](../ports/resource-scene.md) retains the live slot checks and complete argument copies. It also reproduces an original first fault when queue reset aliases the table root in the supplied case. The fresh link checks the compiler-generated frame.

The [reviewed C baker](../ports/resource-lightmap-bake.md) retains the binary32 lighting fractions and the UV scale-before-division order. Its native fixture checks a replacement image, primitive and material before the supplied scene fault.
