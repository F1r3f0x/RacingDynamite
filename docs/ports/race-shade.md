# Indexed color shading on Windows

[Race_ShadeBlit](../../tracking/behavior/0x46240.json) combines two palette indices into a lookup offset. The source byte selects one of 256 rows. The current destination byte selects a column. For example, a source of 3 and a destination of 7 select byte 775. The result replaces the destination pixel. Zero has no special handling.

The source rectangle includes the left and top edges and excludes the right and bottom edges. The destination coordinate identifies the first output pixel. Row strides are independent byte offsets. The routine visits rows in order and pixels from left to right, reading the source, destination and shade table before each write. When the buffers overlap, later lookups can observe pixels written earlier in the same row. There is no clipping.

## The loading screen

[Race_DrawLoadingProgress](../ghidra/windows_race_draw_loading_progress.md) restores part of the background, then shades two adjoining spans. The first uses source rows 50 through 74, the second rows 100 through 124. Both start at destination row 4. In the [native caller test](../../tests/race_shade/caller.c), the font returns a width of two pixels. At a screen width of 320 and progress of 50, the split falls at x = 119. The test checks the complete 320 × 200 buffer at the surface copy callback.

## Frame presentation

[Race_PresentScreen](../../tracking/behavior/0x46410.json) reads the viewport mode, height and width in that order. The same width goes to the pixel copy as both the row stride and the rectangle width. Mode one copies to the primary surface. Every other tested mode copies to the first type 1 surface and requests presentation of that same surface, even when the copy reports failure.

Changing the viewport inside the copy callback does not change this decision. Replacing the presentation callback during the copy does take effect for the current frame. The [comparison](../../tests/race_present/contract.py) exercises both paths through the loading routine, changes the width after the height read, and checks callback order, arguments and selected missing callback faults. The [native control](../../tests/race_present/caller.c) changes the viewport and callback in both paths and rejects selection of the wrong surface. See the [earlier analysis](../ghidra/windows_frame_presentation_schedule.md).

The [surface pixel-copy review](surface-pixel-copy.md) also drives the installed implementation through `Race_PresentScreen`, checking the primary and type-1 output bytes and lock restoration.

## Verification limits

The [comparison](../../tests/race_shade/contract.py) exercises all 65,536 byte pairs, signed and zero strides, overlapping source, destination and lookup storage, empty rectangles, address wrap and selected faults after partial writes. It compares ordered access traces, using a digest for the large cases. The loading case executes both calls from the original caller and checks the image at presentation. Changing the source shift from eight to seven fails the native test.

The fixtures use synthetic pixels and a controlled surface copy. They do not verify palette generation, other fonts, arbitrary fault recovery, physical display output or the full loading sequence.
