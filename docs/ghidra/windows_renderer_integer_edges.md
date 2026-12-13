# Integer scanline edge builders in the renderer code section

The 805 bytes between Gfx_BuildRawTriangleEdge and
Gfx_BuildClippedCorrectedTriangleEdge contain two complete private routines.
The original file-backed section is named `code` and has flags 0xC0000040.
The entries use the neighboring renderer convention. ESI points to an edge
packet, EBX points to the output header, and the routines save and restore EBP.
No stack argument is read. Each control-flow graph has one shared POP EBP/RET
exit. All branches target instruction boundaries inside its own extent.

| RVA | Bytes | Contents |
| --- | ---: | --- |
| 0x24EC7B | 5 | Alignment after the preceding RET |
| 0x24EC80 | 286 | Integer edge builder, SHA-256 `8eeb1646ad00aebd5b417ec79d49ba6a8042e3710964b327b3614e7deb008aea` |
| 0x24ED9E | 2 | Alignment after RET |
| 0x24EDA0 | 501 | Vertically clipped integer edge builder, SHA-256 `77cfaa4e484b373a788bef6ac921ba60ba530d55620d55a488d798ee76e99f53` |
| 0x24EF95 | 11 | Alignment before the next established entry |

The alignment consists of self-exchanges of EBX and single-byte NOPs. The
original has no FPO records for these two entries. A file-backed section scan
found no incoming E8/E9 transfer to either entry or literal entry pointer.
The boundaries follow from the independent prologues, balanced exits, complete
branch graphs and alignment between the already authenticated adjacent routines.
Computed callers and historical function names are unknown.

Both functions write the integer first row and row count, returning early for
a zero count. A vertical delta of at most eight in the unsigned comparison
selects zero slopes. Otherwise signed IDIV produces the V, U and X increments
in that order. The low 32 bits of each fractional correction are shifted
arithmetically. Each 12-byte output record receives integer V, U and X. The
loop decrements CX and uses signed JG. The clipped entry first rejects or
mutates endpoints against the existing top and bottom bounds. This modifies
the input packet in place, preserving the unsigned DIV and signed high product.

The unclipped entry directly references scratch words at 0x4BAE5C, 60, 64,
68, 70 and 74 (low address bytes). Its clipped counterpart uses 0x4BAE80,
84, 88, 8C, 94 and 98. The two 28-byte views lie within the existing source-built
432-byte initialized renderer span. Offset 16 in each view is unreferenced here.
The base references at 0x64ED1B and 0x64EF12 bind the views independently.
