# Windows triangle parent behavior

The ordinary and workspace A parents copy geometry and UV words into shared
scratch, find the X range before sorting, and sort the three vertices by the
original Y comparison order. Equal Y values retain that comparison order. Four
viewport checks route to their clipped children. The clipped entries consume
that prepared state; they do not decode and sort a fresh packet independently.
[Original ordinary/clipped analysis](../ghidra/windows_triangle_parents.md)

Both paths retain the original edge assignments, upper/lower row halves,
right-X minus left-X minus one span counts, long-edge continuation and live
cursor, stride, header and workspace-slot reads. The workspace A parent reads
its published maximum before publishing the initial minimum. Local volatile
captures preserve these shared operations with the pinned C compiler. The four
production definitions contain no assembly and use the accepted typed C helpers.

The [differential fixture](../../tests/triangle_parents/oracle.py) executes the
authenticated original helper bodies. Test-only register adapters expose their
old private ABI to the candidate parent; they are not production code. The
comparison checks the complete original image and input/texture/lookup/frame/edge
arena after execution, and hashes every ordered non-stack memory access, retaining
a trace prefix for review. Cases cover vertex permutations, equal/subpixel and
collinear geometry, clipping and signed coordinate extremes, varied and extreme
UVs, aliases, first pointer/write/division faults and helper-return changes to
texture/lookup, cursor/stride, row counts and workspace slots. The direct clipped
tests obtain their prepared state by executing the real original outer parent.

The [native fixture](../../tests/triangle_parents/caller.c) checks the original zero
packet/cursor/texture/range values and the frozen
original full-frame expectations for ordinary and clipped triangles in both
workspaces. It also exercises the actual transformed-sprite caller and the
installed draw-list path. Draw-list triangles check the full original pixel
plane for ordinary, left-clipped and right-clipped geometry. Native linking
binds every tested body, its data/calls and the actual production caller. Each
parent has a separate arithmetic or rejection mutation and negative native run.
[Ordinary](../../tracking/behavior/0x5ca50.json),
[clipped](../../tracking/behavior/0x5d170.json),
[workspace A](../../tracking/behavior/0x5d8a0.json) and
[workspace A clipped](../../tracking/behavior/0x5dfb0.json) reviews record the evidence.

The test runner renews the frozen pixel expectations with the original image.
The tests supply valid caller-owned edge capacity. Private stack/code aliases,
incidental EAX/scratch flags, exception recovery, invalid nonzero direction flags,
concurrent rendering and exhaustive geometry/assets are excluded. A bounded
memory-access limit protects malformed trials; it does not establish completion
past that limit. These contracts and native pixel cases do not establish visual,
audio or whole-game fidelity. Gameplay integration is reviewed separately.
