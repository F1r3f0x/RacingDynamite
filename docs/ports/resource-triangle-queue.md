# Windows resource rotation and triangle submission

The combined rotation uses two triples of fixed phases. It samples all
twelve sine and cosine values before publishing any matrix element. The
first five scaled integer samples fit in binary64. Subsequent binary32
rounding at particular intermediate stores coexists with wider values
used by later products. The [rotation comparison](../../tests/resource_queue/rotation.py)
checks ordered table reads and matrix writes, aliases, x87 rounding and
precision modes, and one live incoming x87 value in the tested case.
[Original rotation evidence](../ghidra/windows_resource_combined_rotation.md) ·
[Reviewed behavior record](../../tracking/behavior/0x5eb40.json)

The triangle queue compares signed wrapped cross products after shifting
screen coordinates. Equal products survive culling. Each depth must be
positive, and a face needs a material ID table and a copied descriptor
with a parameter block of kind one. The queue rereads face indices during
point publication, wraps the depth sum before selecting the bucket, and
overlays the new link on shared bucket storage. Six UV values are scaled
and converted in order. Each publication reloads the vertex cursor and
adds the color-byte offset for that axis. Copied material descriptors
are released even when their parameter tests reject them.
[Original triangle queue evidence](../ghidra/windows_resource_triangle_queue.md) ·
[Reviewed behavior record](../../tracking/behavior/0x5f030.json)

The [triangle comparison](../../tests/resource_queue/triangles.py) runs the
original CRT conversion, supplies named and sprite descriptors at their call
boundaries, and observes aliasing, partial faults and shared scratch writes.
The [native fixture](../../tests/resource_queue/caller.c) uses a real instance
call with three vertices and one face. It checks projected coordinates,
packet pointers and the six converted UV words before a supplied invalid slot
ends scene traversal. This covers submission to queue storage. Flush and
display output are outside this fixture.
