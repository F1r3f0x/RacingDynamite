# LISA scene sequencing and random memory sampling

The current C owner is [lisa3d.c](../../decomp/src/lisa3d.c). The original
[scene analysis](../ghidra/windows_lisa_scene_pipeline.md) and [memory utility
notes](../ghidra/windows_lisa_utilities.md) describe earlier matching work.
Here the test is observable behavior, not compiler instruction selection.

## Scene entry (RVA 0x466d0)

[Review](../../tracking/behavior/0x466d0.json) ·
[comparison](../../tests/lisa_scene/oracle.py) ·
[native menu caller](../../tests/lisa_scene/caller.c)

The cdecl entry publishes left and top shifted by eight. Right and bottom
are incremented before shifting, with DWORD wrap throughout. The camera's
flags at +0x38, +0x3c, +0x40 and +0x50 gate orientation, collection, vertex
transform and submesh emission, in that order. The camera pointer is read
again **after an enabled child returns**, not just once per frame.

Flag +0x54 drains the depth queues, visiting buckets 5999 down to 0 and
clearing every visited head. A head packet is read before the output root,
and its link is tested after that first write. If nonempty, the tail reloads
the root once and follows live links, including the second read of the
first link. The terminator uses the current output root. Disabling this pass
also skips the terminator. The final return is a fresh draw-list pointer.

Iteration zero skips sampling. Other signed values below 10 request 40
regions, values at least 10 request two. The live counter then increments
modulo 2^32, even on a nonpositive region count. A separate read resets
exactly 100 to zero; an incoming 100 therefore advances to 101.

## Standalone sampler (RVA 0x48910)

[Review](../../tracking/behavior/0x48910.json) ·
[compiler and native bindings](../../tests/lisa_scene/run_common.py)

The original has two inline loops in the scene and a separate cdecl utility
with the same per-region behavior. No direct original call to the utility
was identified. The C scene reuses that utility; the new call is not
evidence of a historical call site. Its caller owns the iteration update.
The region count is the signed word count divided by two toward zero.
Nonpositive counts or iteration requests do nothing. One real CRT random
draw selects a region. Its base and signed span are captured once. Each of
three further draws is shifted left 10 and reduced by **signed** remainder.
A signed byte at that offset accumulates into the live DWORD checksum. The
first remainder faults on span zero **after** the second random draw; an
inaccessible later sample leaves earlier additions visible.

The first C trial decremented the argument itself. With one iteration
and seed zero the first observable difference was a zero in the caller's
argument word instead of one. A separate volatile countdown keeps that
word intact. The stack guard in the oracle must stay in place when
changing the loop or compiler settings.

## Verification boundary

The [two runners](../../tests/lisa_scene/) compare the authenticated entries
to relocated complete-owner /TC bodies. The sampler runs the original CRT
RNG on both sides. The scene also executes the candidate's actual sampler.
The oracle checks the complete non-stack image and fixture RAM, ordered
reads, writes and child calls, cdecl state, return pointer, and first fault.
It covers all 32 pass masks, camera replacement, depth-list aliases, signed
counter boundaries, short/odd region counts, signed spans, and guard faults.
An independent integer model checks seeded outputs. The two negative controls
respectively reduce the early scene budget to 39 and subtract sampled bytes.

In Wine the actual C menu car caller reaches the scene and the sampler.
Two supplied projected points overlap: reversed depth and equal-depth
trials check list order, all bucket clears and the final 64×64 indexed
framebuffer through the production dispatcher. The linked CRT seed and
generator are checked against the original after relocating the state word.
The driver also invokes the utility directly. The emulated pass children
are controlled boundaries; the native packet path enables submesh and
depth passes only. These checks do not validate scene geometry, arbitrary
corrupt or cyclic lists, recovery from faults, race callers, live gameplay,
visual equivalence of complete frames or audio.
