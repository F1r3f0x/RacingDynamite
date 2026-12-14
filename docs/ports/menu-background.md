# How the Windows menu joins background tiles

[Menu_DrawBackgroundNode](../../tracking/behavior/0x11c0.json) fills a band and then draws its border. The band's origin is at the node's x coordinate and row `19 * y + field_c`. The 24 interior spans start 13 pixels to the right and 8 pixels down. Each takes its color from the last 24 bytes of the 37,720-byte [MenuBkg.dat buffer](../../decomp/src/menu.c), starting at offset `0x9340`.

The renderer scans the entire list for neighbors one row above or below. The left edges can differ by up to 13 pixels and the right edges by up to 15 for a close joint. A joint uses a 32-pixel tile with an offset determined by the signed edge difference. Wider overlaps can add 16-pixel pieces. Unjoined corners get 16-pixel caps, drawn left before right, top before bottom on each side.

**List order changes the bottom-right corner.** For three aligned rows, the middle row joins the upper row. If the renderer encounters that upper neighbor first, the upper-right joint prevents the lower neighbor from suppressing the bottom-right cap. If it encounters the lower row first, the cap is suppressed. The [native test](../../tests/menu_node/caller.c) checks the same pixel in both list orders. A control that checks the bottom-right flag in place of the upper-right flag fails.

## Drawing the list

[Menu_DrawBackground](../../tracking/behavior/0x1190.json) saves the current head, publishes the drawing surface and then the pitch even if the list is empty. It reads each node's successor after rendering that node. The [comparison](../../tests/menu_walk/contract.py) changes the head during publication and changes links at node entry to check which list elements the game visits. The renderer has no cycle check.

The pause menu draws two separate lists on the same temporary surface. The first holds four labels. The second holds the CD track value and uses remapping. Both lists are cleared before the final shading pass. The [native pause test](../../tests/menu_walk/caller.c) uses a width-two font mode, controlled graphics dispatch and a shade table that exposes the source byte. It checks pixels from both passes on the final frame. The differential substitutes allocation, freeing, formatting and graphics configuration. Neither test checks localized text layout or display hardware.

## Tile pixels

[Menu_DrawGlyph](../../tracking/behavior/0x1730.json) always visits 19 rows. The height argument selects the starting source row, normally 18 for a height of 19. Source rows proceed backwards while the destination advances by its signed byte pitch. Each row runs left to right. A zero source byte leaves the existing pixel untouched, even when palette entry zero is nonzero.

An upper joint uses the upper neighbor's flags for the first ten rows and the current node's mode for the last nine. The tile routine samples the second mode at the split. Only a value of one remaps colors. The renderer restores both tile modes to the span mode before drawing caps.

## Evidence and limits

The [node comparison](../../tests/menu_node/contract.py) records call arguments, mode changes and ordered memory writes using the original span and tile routines. It covers alignment thresholds, larger overlaps, duplicate neighbors, signed pitch, changed state during the first span and a partial write fault. The [tile comparison](../../tests/menu_glyph/contract.py) binds all ten original call sites and compares ordered accesses, output and selected faults. Its [native caller](../../tests/menu_glyph/caller.c) checks a whole corner and rejects dropping the final row.

The inputs are synthetic. The checks assume a finite list and the normal Windows x86 calling convention. They do not establish safe clipping, file loading, arbitrary invalid pointers, concurrent rendering or the appearance of every menu.
