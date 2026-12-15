# Windows triangle texture gradients

Gradient setup reads the shared triangle, stores both wrapped height
differences and substitutes one for a stored zero second height. The comparison
still uses the captured original second height. Equal captured heights choose
the observed fixed ratio. Other inputs use unsigned paired-word division and
the following right shift.

The function publishes signed high products for the interpolated X, U and V
values. A near-zero denominator is mapped to the original signed four-unit
value. U division, U gradient and the entire U correction table precede V
division and its corresponding stores. A division exception preserves the
earlier publications.
[Original arithmetic and layout](../ghidra/windows_triangle_gradients.md)

The [differential comparison](../../tests/raster_gradients/oracle.py) authenticates
all four rasterizer callers and checks shared reads, stores, correction tables
and divide exceptions against the original. The native fixture draws one
supplied triangle through both ordinary rasterizers, checks the resulting
gradient words and checks that drawing changed the framebuffer. Its mutation
changes the U gradient and fails the native check.
[Native fixture](../../tests/raster_gradients/caller.c) ·
[Reviewed contract](../../tracking/behavior/0x24ea80.json)

The complete C function uses the existing paired-word division operations.
Its cdecl return preserves the compiler's nonvolatile registers. The current
rasterizer callers consume its shared state. Private register and condition-flag
values, exception recovery, generalized triangle coverage and visual fidelity
remain outside this review.

The native fixture also exercises both clipped rasterizers, checks complete
framebuffer bytes against original execution for an interior triangle and
triangles crossing the left and right clip boundaries. The public adapters
prepare the shared state required by the clipped children. This checks the adapted call chain,
without claiming exhaustive triangle or pixel fidelity.

[Original pixel replay](../../tests/raster_gradients/original_pixels.py) verifies
the [native expectations](../../tests/raster_gradients/expected_pixels.h) on every
contract run. Directly calling a clipped child after a completed draw is invalid:
the previous draw has advanced its shared framebuffer cursor.
