# Windows triangle clipping and split state

The edge splitter clips the starting Y against the top, then the ending Y
against the bottom. Each unsigned paired-word division precedes interpolation
of V, U and X, in that order. A divide fault retains earlier publications.
The subsequent horizontal stages compare against the right boundary and
publish the split flag and saved endpoint before interpolation can fault.
The final stage substitutes an all-ones quotient when the captured distance
and denominator are equal, including their zero case.
[Original edge helper](../ghidra/windows_renderer_clipped_native_matching.md)

The original horizontal branches have been preserved literally: when the
starting X exceeds the right bound and the ending X reaches or exceeds it,
the function corrects both endpoints to that bound. An ending X below that
bound takes the saved-endpoint split path. This helper does not clip X against
the left bound; the surrounding rasterizers and span paths handle that case.
Top and bottom interpolation publish V before U; right-bound splitting
publishes U before V and Y.

Both clipped builder callers pass their ESI packet as a C parameter. The
C implementation uses the existing unsigned division operation and the
unchanged, authenticated VC4.2 multiplication helper where the compiler
requires it. A volatile captured coordinate keeps the pinned compiler's
shared reads in the original order.

The [comparison](../../tests/raster_clip_split/oracle.py) covers endpoint and
viewport thresholds, equal-height edges, wrapped values, aliases, ordered
reads and writes, partial memory faults and division faults. The native fixture
checks the split reset and all framebuffer bytes for interior, left-crossing
and right-crossing triangles in both workspaces against original execution.
Its scoped mutation changes the reset flag and fails the native check.
[Native fixture](../../tests/raster_clip_split/caller.c) ·
[Reviewed contract](../../tracking/behavior/0x24f270.json)

Private scratch registers, flags, fault recovery and exhaustive edge or texture
coverage are excluded. The native pixel cases use a constant texture and do
not establish general visual or gameplay fidelity.
