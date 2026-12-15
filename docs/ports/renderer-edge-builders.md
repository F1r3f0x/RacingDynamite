# Windows triangle edge records and builders

The raw emitter stores U, V and X for at least one row, advancing all three
values with wrapped word arithmetic. It decrements only the low 16 bits of its
count. The corrected emitter uses the X fraction to select one of eight U/V
correction pairs, then decrements the complete count. Both preserve the
original signed `DEC`/`JG` condition: signed-minimum counts emit one record,
even though the wrapped decrement becomes signed-positive. Expressing the loop
condition against the previous count preserves this overflow-flag behavior.
[Original emitter analysis](../ghidra/windows_renderer_emitter_native_matching.md)

Ordinary builders publish the starting row before loading the end row, publish
the wrapped count, and skip only a zero count. They initialize shared steps,
then reload the count and initial V, X and U values before emitting records.
Clipped builders first publish an empty header for vertically rejected edges.
Accepted edges publish the advanced output pointer before the header. An active
split equal to one copies the current endpoint to the start, restores the saved
endpoint, clamps it, adds the continuation count, and emits into the saved output
pointer. The second emission does not republish that pointer.
[Original builder analysis](../ghidra/windows_renderer_edge_native_matching.md) ·
[Original clipped analysis](../ghidra/windows_renderer_clipped_native_matching.md)

The two emitters and their three original direct call sites per emitter now
share an explicit private emission object carrying the five input/output
register values. All four builders use cdecl packet and output parameters at
their six original rasterizer call sites each. No relocated original entry
pointer was found for these six functions. The public rasterizer boundary is
preserved.

The [emitter comparisons](../../tests/raster_builders/emitter.py) check records,
step read order, correction buckets, count boundaries, aliased output, first
faults and the complete returned emission state. The [builder comparisons](../../tests/raster_builders/builders.py)
check headers, reject boundaries, child forwarding, split continuation, aliases
and partial faults using explicit child-boundary effects. Child arithmetic is
covered by its separate accepted contracts and by the native closure. Each
function has a scoped mutation and a [native caller test](../../tests/raster_builders/caller.c).
The latter checks fixed records and headers and every framebuffer byte for six
constant-texture triangles against full original execution.

The private emission object must be separate from the output and shared state,
as it is in the converted builders. Scratch registers, flags at internal returns,
fault recovery and arbitrary stack aliases are excluded. Native pixel cases
cover supplied geometry and a constant texture; they do not establish exhaustive
rasterization, texture or gameplay fidelity.
