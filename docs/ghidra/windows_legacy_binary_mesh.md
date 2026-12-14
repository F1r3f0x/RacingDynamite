# Legacy binary mesh importer and shared numeric data

The direct call at VA 0x461c52 passes a hidden 20-byte result destination,
input cursor, two unused argument slots and a resource prefix. The caller
removes 20 stack bytes and consumes the returned five list words. The
original routine spans RVA 0x62110 through 0x62439 inclusive.

For each mesh, signed vertex counts below 50, 5,000 and 50,000 select
primitive templates 5, 6 and 7. Counts of 50,000 or more immediately return
the accumulated lists without appending their normal terminators. Negative
counts retain the wrapped allocation size and signed loop behavior.

Each vertex contains three signed DWORD coordinates followed by two binary32
UVs. The original scales U and (1 − V) by 65,535 before calling the CRT
integer conversion helper twice. Triangle indices select pairs of these
integers. Six integer-to-float conversions multiply by 1/65,536. Thus the
input and output scales differ. Each face consumes a NUL-terminated
material name. Missing names go through the legacy image loader. Each
completed mesh frees its temporary UVs, publishes its primitive, appends
a nonzero ID, then releases the descriptor. The normal return appends zero
IDs to the named, image and primitive lists in that order.

The HIGHLOW operands at RVAs 0x621fb and 0x62212 reference binary32
65,535 at VA 0x47af70. The six face conversions reference the adjacent
scale at 0x47af74. RVA 0x62206 references 1.0 at VA 0x47af10. The lighting
routine at RVA 0x655f0 uses the same unit twice and the following zero.
Vec3d_Normalize also references that zero at VA 0x47af14. One two-float
definition in math3d.c restores both bytes and spacing. The two remaining
private constants in Math3d_ApplyLight now have names $T652 and $T653.
Their verified data and operands remain VA 0x47afb8 and 0x47afc0.
Separate scalar declarations perturbed the register schedule of the
previously matched lightmap quad routine. The shared array preserves it.

## Reviewed format 3 reader

The [C reader](../../decomp/src/graphics_resources.c) keeps the two UV
scales separate. For example, U = 1 becomes 65,535 and the face receives
65,535/65,536. V = 0.5 becomes 32,767 and the face receives 32,767/65,536.
The [native format dispatcher test](../../tests/binary_mesh/caller.c)
checks these values on a three-vertex mesh with a synthetic legacy image.
Its mutation writes a face size of two and fails the packet check.

The [comparison](../../tests/binary_mesh/contract.py) executes the Windows
initializer and the pinned conversion helper. It checks memory order, changes
to destination pointers between stores, signed count boundaries, absent
terminators on an oversized second mesh, non-finite inputs and selected
faults. The reader loads the V origin before the first UV write, which
matters when allocation returns null. An unaligned next face is possible
because a material name ends at its first zero byte.

The [review](../../tracking/behavior/0x62110.json) uses controlled allocation,
material, descriptor and list services. Positive threshold probes stop at
the first inaccessible vertex. These checks do not establish full-capacity
imports, general malformed input handling, exception recovery or rendering.

## Historical matching trial

An ordinary C implementation compiled as a complete unit emitted 745
bytes. It changed cursor advances, frame layout, integer conversions and
the ordering of live buffer reads. The assembly exception uses typed frame
and record offsets, symbolic callees and the original nine numeric data
references. The 810-byte complete-unit comparison resolves all 23 COFF
relocations. A separate diagnostic compared the original, C trial and
symbolic implementation on 96 cases, checking output storage and
allocation, descriptor, lookup and list call boundaries. Those controlled
call boundaries do not exercise the full file-loading stack.
