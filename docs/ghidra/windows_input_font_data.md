# Writable keyboard and font data
The verified Windows data span begins with the two native timer words at VA
`0x4BA658`. The 84-byte US keyboard translation starts at `0x4BA660`.
Four zero bytes precede the 12-byte NUL-terminated font version at `0x4BA6B8`.
The initialized flag, exit context, alignment byte and signature occupy the next
20 bytes beginning at `0x4BA6C4`. The final address is exclusive at `0x4BA6D8`.

Eight native functions have 15 relocated operands into this span. The only
keyboard lookup uses a signed upper bound. Negative indices -8 through -1
therefore read the timer words. The timer values, all key values, all zero cells
and every linked operand have independent checks.

The font parser stores the return from the sprite-handle dispatcher into the
glyph table. The draw and release routines pass its entries back to the graphics
dispatchers. Entries are 32-bit sprite-handle pointers. The existing slot and
frame layout assertions still apply. The version, integer flag and strings in
the font producer use their native field widths.

The two m64 FCOMP operands in the input hotkey unit still read the native
negative-one sentinel at VA `0x479A20`. Moving the table into writable storage
changes the compiler's private symbol from `$T25653` to `$T25654`.

## Complete owners and compiler controls

The authenticated image has SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Its sole NB10 record identifies the original PDB signature and age. It does
not name a language for either owner. The keyboard lifecycle calls use the
DirectInput SDK ABI. The font handle layout is supported by application
calls between the parser, sprite dispatcher, release and draw routines.
Neither observation establishes a source language.

Under the pinned compiler, default C and `/G4` match all seven font functions
and 15 of the 18 input functions. `/G5` matches three and 13 respectively.
Natural C++ compiles the font owner after giving its glyph entries their
observed sprite-handle pointer type. All seven function names become
decorated. With explicit C linkage and external definitions of the two
numeric constants, five font functions match. The unchanged input source
under C++ conflicts with the SDK declarations of `strstr` and `_strupr`.
Including the SDK first and assigning explicit C linkage allows compilation.
External definitions of the existing constants then give 14 input matches.
The production frontend stays C for both complete owners.

The first C placement trial restored the 128 bytes and all 15 operands but
changed the registers used by the unfinished hotkey loop. Placing the writable
table definition at the end of the input unit retains its complete earlier
instruction sequence. Its two private minus-one references change names in
COFF. The former 200-byte readonly contribution loses the 84-byte table
and four alignment bytes. Its remaining 112 bytes, two GUIDs, every public
numeric anchor and the full minus-one cell are checked against the preceding
complete object. The four zeros between the table and the font version
come from the linker's ordinary alignment of the following contribution.

Exposing all font fields in the shared graphics header gives seven font matches
in isolation but loses 16 established complete matches across the project.
The selected form exports the integer flag used by the font routines and keeps
the contiguous string fields in their owner. The compiler places the flag at
offset 12 and the string block at offset 16. Separately declaring the context
and signature produces a four-byte gap. The original bytewise backward
comparison consumes the end of the context on the direction-flag path.
The input lookup uses unsigned pointer-width arithmetic for the original
32-bit address calculation, retaining the signed upper-bound check and
unchecked negative indices.

Read-only Ghidra captures for the storage/readers and glyph dispatches contain
43 and 286 responses. Complete-unit sources, compiler commands, COFF results,
and paired native executions are retained in
`build/input-font-writable-data/`. Absolute placement and whole-image
equality remain open.
