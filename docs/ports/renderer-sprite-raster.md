# Windows sprite packet rasterization

A packet with coefficients publishes the four transformed-input fields in order
and calls preparation. Otherwise the rasterizer combines a prepared V word
with one byte from the near U field, adds the texture base, and publishes width
and height before loading position and origins. Clipping retains wrapped word
arithmetic and the original signed subtraction conditions, including overflow.
[Original packet rasterizer](../ghidra/windows_sprite_packet.md)

The ordinary path composites from the right toward the left. Its grouped path
prefetches two pending pixels across four-byte framebuffer stores, then drains
the pending bytes and tail. This ordering is observable when framebuffer,
texture or lookup data overlap. Lookup pointers retain only their upper word;
the source and previous destination bytes select the lower word. Source rows
advance by 256 bytes; the destination stride and shared width are reread between
rows.

Only executed clipping subtractions can reject nonpositive dimensions. There
is no unconditional extent guard. The row countdown wraps from zero and stops
only at zero after decrementing. The C implementation preserves these behaviors
and the original first-fault publications. Volatile captures prevent the pinned
compiler from deferring shared pointer reads or pixel prefetches.

The [comparison](../../tests/sprite_raster/oracle.py) checks complete image/data
state, pixel buffers, ordered accesses, grouped and tail widths, clipping,
overflow boundaries, overlapping buffers, direction flag and first faults.
The transformed child boundary is checked separately; preparation has its own
accepted contract. Long and wrapping row paths are bounded at 64 observed shared
width reads, without claiming their complete execution time or every iteration.

The [native fixture](../../tests/sprite_raster/caller.c) checks the original
32-byte blit/input layout, its zero values, and the framebuffer field's offset
from the viewport. It reuses the frozen draw protocol cases to check every
ordinary pixel, identity-transform parameters and real triangle writes. Its
scoped width mutation fails that pixel check.
[Reviewed contract](../../tracking/behavior/0x65bb5.json)

The sole original direct caller already passes a cdecl packet; no relocated
entry pointer was found. Private scratch registers, condition flags, private
stack/code aliases, fault recovery, exhaustive geometry and gameplay fidelity
are excluded. Native transformed checks establish visible writes, rather than
complete transformed pixel fidelity.
