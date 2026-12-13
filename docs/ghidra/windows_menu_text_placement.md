# Writable menu messages and credits

The original writable text starts at VA 0x47c6ac, immediately after eleven
four-byte driver tags at VA 0x47c680. It ends at 0x47dad8 inclusive.
The pool holds credit names and translated menu strings with their original
terminators and alignment. A single C aggregate preserves the full 5,209
bytes of tags and text. Separate eight-aligned VC++ contributions introduced
four bytes between the tags and the first credit name in trial builds.

Authenticated Ghidra reads cover the whole pool, the 317 pointer slots
starting at 0x47dfe8 and their null terminator, 28 visual-record operands,
the complete menu frame and background routines at RVAs 0x9fb0 and 0xb820,
the CD prompt at 0x182d0 and the mesh loader at 0x61a90. The original
relocation directory identifies all 347 references into the text. The CD
prompt pushes the loading label at 0x47d814. The mesh loader passes the
empty string at 0x47dab0. The visual records include references to
interior bytes of translated strings.

The production linker combines the tagged aggregate with the existing
writable data prefix. The previous dedicated .mntxt contribution included
50,860 leading zero bytes. The new source has no such prefix. The linked
comparison checks each live pointer slot against its original target and
its actual consumer, including the two instruction operands. Absolute pointer
low words remain sensitive to the placement of the complete .data section.
The menu credits overlay can observe those bits.

The menu compiler renumbered five local numeric symbols. The complete raw
bodies and relocation sites are unchanged for Menu_DrawNotifications,
Menu_GetDeltaTime and Menu_FormatLapTime. The numeric operands at offsets 0x27 in the notification
routine, 0x3d and 0x4b in the delta-time routine, and 0x06 and 0x46 in
the lap formatter still identify the same original cells.
