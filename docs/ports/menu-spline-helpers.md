# Windows spline selection and filtered track mean

The complete `Menu_ComputeTrackCentroid` and `Menu_FindTrackSplineNode`
definitions use assembly-free C in the existing `menu.c` production owner.
Existing declarations, cdecl interfaces, backing arrays and build entries
remain in place. Borrowed layout assertions describe the consumed 8-byte model
header, 44-byte triangle, 12-byte vertex and 24-byte road record; they allocate
no game state. The pinned complete-owner invocation uses `/TC /G5`.

## Filtered vertex mean

The centroid helper selects the first 50 eligible triangles in input order.
Eligibility uses the flags' high 16 bits: values below 40 whose remainder
modulo 10 is neither 5, 6 nor 7. For each model vertex it counts every matching
index occurrence, including repeated indices within one triangle. It retains
vertices with exactly one or two occurrences, stopping after 50. This is an
incidence heuristic, without a geometric boundary test.

It accumulates X and Z with wrapping 32-bit additions of vertex coordinate,
world coordinate and the original `0x6400` bias. Signed division truncates the
wrapped sums toward zero. No matches leaves both means zero. This is a
filtered integer mean, without a physical-centroid guarantee for the mesh.

Triangle selection, matched-vertex reset and mean reset occur in separate
phases. An earlier failure retains later phase state. Cursor/count publication,
fresh model/triangle/vertex roots and the cached world-Z pointer are preserved.
World X reloads the root for each selected vertex. Volatile captures preserve
ordered shared inputs under VC4.2; failed private drafts remain retained.

[Complete-body oracle](../../tests/menu_spline/oracle.py),
[native controls](../../tests/menu_spline/caller.c) and
[review](../../tracking/behavior/0x15ee0.json).

## Section and rail search

Section normalization makes one correction: compare the signed low-word
section against the full signed count, then subtract the count's low word,
or add a freshly read low word for a negative section. It is not general
modulo normalization. Section/rail arithmetic wraps at 16 bits; predecessor
selection decrements with that width and clamps a negative result to zero.

A missing primary entry toggles the rail once with `1 - rail`. A nonzero
secondary-node first byte, the original previous-section rail transition, or
track zero's sections `0xAB` through `0xAD` advances by the supplied step.
The result stores section, reads the road root, stores rail, reads the node
DWORD at road offset 0 for rail zero or 12 for any other rail, then publishes
its low word. No bounds, null, zero-step or termination guard is added.

[Complete-body oracle](../../tests/menu_spline/oracle.py),
[actual caller boundaries](../../tests/menu_spline/original_controls.py) and
[review](../../tracking/behavior/0x160b0.json).

## Verification boundary

Original and C execute identical supplied records. Comparisons cover ordered
shared reads/writes, full mapped game data and fixture RAM, first fault,
normal-return stack/argument words/nonvolatiles/DF and incoming FP state.
Fixtures include selection caps, repeated indices, flags, signed/wrapped sums,
count/rail boundaries, both directions, track-zero exclusions, aliases,
synthetic root/cursor changes and null/truncated/protected inputs. Two lookup
loops stop at the same 128th secondary-root read: bounded prefix agreement,
without an arbitrary termination verdict.

Native controls compare the complete authenticated original helper against C
through a real loader CALL for the mean and the AI caller's positive-step
argument pushes/CALL/cleanup for lookup. Full caller bodies and relocations
are authenticated, including the loader's 16-byte switch table. Temporary
continuation RETs exclude full parent routing and subsequent work; both
parents remain open. Function-scoped mutations remove degree-two vertices or
shorten the track-zero exclusion and must fail differential final-state and
native result comparisons.

Native controls use normally returning supplied records, three masked FP
precisions, four rounding modes and empty/two-value FP stacks. Faults,
synthetic changes and negative-step lookup are model coverage. Private
stack/code aliases, arbitrary concurrency, trap delivery/recovery, exception
register context, arbitrary termination, exhaustive assets and whole-game
timing/visual/audio fidelity remain outside acceptance. The paired `701206f`
game checkpoint predates these conversions. Live progress is reported by
`python tools/port_status.py`.
