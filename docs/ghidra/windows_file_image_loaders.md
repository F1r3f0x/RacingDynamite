# Windows file image resource loaders

Owner: `graphics_resources`, existing complete production translation unit
`decomp/src/graphics_resources.c`. RVAs `0x63250` (332 bytes) and
`0x633A0` (479 bytes). Semantic names are `Gfx_LoadLegacyImageResource`
and `Gfx_LoadTgaImageResource`; historical source names are unknown.
Both use four cdecl arguments: filename, path prefix, caller-owned list state,
and caller-owned count state, returning the named resource ID.

## Authenticated evidence

Target SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first Ghidra inspection is retained in
`build/graphics-image-loaders-ghidra-next.json` and its launcher log.
The nine successful requests cover identity, metadata, complete disassembly,
decompilation and callers for both functions, without truncated output.
Original calls are VA `0x462334` in RVA `0x62110` for the legacy loader,
and VAs `0x462E3C` and `0x4686B8` in RVAs `0x62540` and `0x68300`
for the TGA loader. Independent PE instruction-boundary checks accompany the
build audit. Neither function introduces global storage or new callee mappings.

## Preserved behavior

The legacy loader ignores the file-buffer return value and leaves the output
pointer indeterminate on open failure. It constructs the named and sprite
records, then reads signed bytes 7/6 for width and 9/8 for height; the low
byte is independently sign extended. Pixel data starts at file plus `0x34E`.
No format extension or historical format identity is inferred from this offset.
Width is reloaded before storing height and stride.

The TGA loader returns zero immediately when the file-buffer result is zero.
It accepts only byte 1 equal to 1 and byte 16 equal to 8; rejected buffers are
freed. It does not add image-type, bounds, orientation or palette-start checks.
It caches bytes 0, 7, 6 and 5 before descriptor construction, then reads width
from bytes 13/12 and height from 15/14. Stride is stored before height.
Pixels begin at file plus ID length plus signed palette-bit-product divided
by eight plus 18. Individual volatile byte reads preserve access widths/order.

Both register a sprite, release its temporary descriptor and input buffer,
allocate a 16-byte packet containing `[12, 1, image_id, 0]`, register a named
primitive, release its owned fields, and free the live parameters field at
packed offset 33. Subsequent packet stores and final cleanup reload that field.
The original unchecked allocation behavior is retained. The legacy function
always appends named/image IDs. TGA appends only when list state is nonnull;
count state is not separately checked. Minimal local list/count views assert
only the observed pointer/count offsets 4 and 16 and do not claim complete
caller allocation layouts. Existing descriptor assertions remain intact.

## Validation and unfinished work

Focused pinned VC++ 4.2 compilation uses the complete production unit.
Legacy source has the same 332-byte extent but 57 differing bytes; TGA source
has a 469-byte extent versus 479 original bytes. Both remain `different`.
No padding, copied original instruction bytes, guessed addresses or relaxed
comparison is used. The full workflow and actual-index gate protect all
established relocation-aware matches and synchronize database exports.
These comparisons do not establish runtime equivalence, native rendering,
complete dependency behavior, executable layout or exact executable equality.
Failure-path stack-slot identity and processor-state equivalence remain unproven.

## Legacy input pointer and descriptor publication

In the original, the load at VA 0x463292 reads the stack slot written by
Gfx_LoadFileBuffer. The following instruction publishes the filename to the
descriptor. The original later reloads the same stack slot before adding the
0x34E pixel offset. A volatile file-pointer slot and a separate read before
the filename store preserve this order in the complete graphics resources
owner. An open failure can still leave the slot uninitialized.

The resulting 332-byte C body has 31 differing bytes, down from 57. The first
difference is at offset 0x4A. The remaining differences involve the timing of
the descriptor call's stack cleanup, height and stride register choices, and
the scheduling of the pixel pointer. Thirty-six complete-unit trials of byte
signedness, arithmetic order and pointer lifetimes did not improve that result.
