# Windows square-table and sprite-packing initialization

## Square table

`Color_InitTableOfSquares` publishes the center of the existing square-table storage before filling indices (0) through (299) and their negative counterparts. Each positive-side write is followed by a fresh read of the center pointer and a read of the stored value before the mirror write. Index zero is written twice. A call with the center already published returns without refreshing the contents. The two end words of the recovered 601-word backing remain untouched. [Original instructions and center binding](../ghidra/windows_color_square_center_matching.md) · [C implementation](../../decomp/src/color.c)

The original-image fixtures check fresh initialization, the already-current path, altered square data, and redirection of the center pointer between the positive write and mirror lookup. An unmapped redirect checks the fault prefix. Replacing the reload with arithmetic fails the altered-value case. The native exact shading caller checks twelve color indices in a reversed grayscale palette, the published center, all written entries and both end words. The original caller uses the same fixture under emulation. [Differential cases](../../tests/table_init/contract.py) · [Native shading fixture](../../tests/table_init/squares.c) · [Reviewed verdict](../../tracking/behavior/0x2260.json)

## Sprite packing reset

`Gfx_InitSpritePackingState` clears the template in the order previous, next, children, range start, range end, pixels. It clears 257 bucket pointers in ascending order, then publishes a null page head and returns zero. The original repeated store assumes a clear direction flag on ordinary Windows calls. A guard at the next page verifies the completed bucket prefix and the still-published old page head at the fault. [Original instructions and consumer layout](../ghidra/windows_gfx_sprite_packing_reset.md) · [C implementation](../../decomp/src/graphics_resources.c)

The original primitive initializer runs the reset with a modeled heap allocation for its other initialization work. Its native counterpart uses the real linked heap. The fixture seeds the old template, bucket pointers and page head, then checks that all are cleared. Skipping the last bucket fails the native test. The native fixtures cover successful caller execution. Set direction flag, arbitrary concurrent writes, fault-time scratch state, and full rendering remain outside coverage. [Native primitive fixture](../../tests/table_init/packing.c) · [Reviewed verdict](../../tracking/behavior/0x614d0.json)
