# The sprite color lookup pointer

The writable cell at VA `0x63F2D8` holds a pointer to palette lookup bytes.
Startup and menu code copy the values of other table pointers into this cell.
The scene and HUD routines switch tables while drawing. Across the authenticated
image, 16 functions reference the cell at 42 relocated operands. There are
40 writes and two reads. Menu_DrawWidgetElement saves the prior pointer in
EDI and restores it on either drawing branch.

The adapter at RVA `0x57370` loads the cell and publishes the value at offset
28 of the prepared sprite descriptor. The rasterizer at RVA `0x65BB5` loads
that word into EBX and copies it to EDX. Its direct drawing path sets the high
and low bytes of BX or DX from a source pixel and a destination pixel before
reading one table byte. The high 16 bits of the table address survive. This
preserves the original lookup behavior for a base with a nonzero low word.

The reconstruction declares the cell as a volatile pointer to const bytes.
The pointer slot remains four bytes. The backing is still the original zero
region. Pinned VC4.2 complete-owner controls retain the emitted instructions
and relocation targets in menu, platform, race, race scene initialization,
renderer and graphics sprite. The lookup declaration alone does not identify
the historical source language.

The separate eight-word prepared descriptor at VA `0x4BA758` is linked to
the raster packet by the pointer at `0x4BA780`. Giving the whole descriptor
a public structure type changed unrelated compiler output in the menu and
race owners. That trial remains experimental. Original instructions, callers
and data were checked in the identity-first Ghidra capture under
`build/sprite-packet-initializers/ghidra`.
