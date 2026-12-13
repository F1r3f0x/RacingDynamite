# Menu raster state in direct C

The eight existing raster globals now occupy their authenticated native relative
positions in one complete 284-byte source contribution. Their original types and
initializers remain unchanged. Definitions are grouped after the functions under
one scoped `#pragma data_seg(".data$RZ")`, then the default segment is restored.
The selected reconstruction frontend is C; original language, aggregate type and
allocation boundaries remain unknown. No function match is added.

## Complete observed window

The target is SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
VA `0x4BCC40..0x4BCD5C` contains exactly 284 file-backed writable zero bytes,
with no stored HIGHLOW overlapping the interval. The eight current typed views
cover it without holes:

| Offset | Bytes | Existing global |
| ---: | ---: | --- |
| 0 | 4 | g_menuDrawPitch |
| 4 | 4 | g_menuDrawSurface |
| 8 | 256 | g_menuCharRemapTable |
| 264 | 4 | g_menuGlyphRemapLower |
| 268 | 4 | g_menuBackgroundNodeTail |
| 272 | 4 | g_menuBackgroundBuffer |
| 276 | 4 | g_menuGlyphRemapUpper |
| 280 | 4 | g_menuSpanRemapMode |

The 256-byte view is established by the native byte initialization loop and its
256-iteration bound, not by the distance to a later symbol. The original interval
has 70 incoming HIGHLOW operands. Each view retains its existing header declaration
and original address correspondence. The preceding 12 and following four native
zero bytes are not assigned to this contribution. Unknown indirect/private views
and individual allocation extents remain outside the claim.

## Pinned compiler and source context

The baseline COFF emitted the definitions in source encounter order: tail0,
buffer4, table8, mode264, surface268, pitch272, upper276 and lower280. A native-order
block before the functions produced the correct data but changed instructions and
FPO. That candidate was rejected. The accepted source form preserves the exact
function-parsing prefix of the definitions-only control and emits the real block
at EOF. All 114 raw function bodies and raw FPO records then repeated exactly.
No declarations, function statements, headers, flags, padding or assembly were added.

The new `.data$RZ` section contains exactly 284 initialized zero bytes, eight
strong real globals and no relocation or code. Its compiler-emitted flags are
`C0400040`, with natural eight-byte alignment. The ordinary `.data` tail remains
byte-identical after the measured shift: the old eight fields used 284 bytes and
four compiler alignment bytes preceded g_menuSceneResourcePaths at offset288.
No replacement filler is introduced. The normal linker must demonstrate actual
RI-before-RZ-before-ZA placement and preserve every other data/layout audit.

## Compiler-private readonly identities

EOF changes eight function reference tuples solely by private identifier spelling;
all instruction bytes and FPO remain exact. Four `$L` label pairs retain the same
complete code section and local offset and use the existing code-label resolver.
They receive no invented global address.

Twenty-four `$T` pairs retain storage class3, type0, identical offsets in the same
complete 544-byte readonly `.rdata` payload, flags `40400040`, and the same section
relocations. Each actual instruction reads eight bytes. Both compiled cells equal
the eight original readonly bytes at the already canonical old alias address;
there is no overlapping stored HIGHLOW. Seven direct native operand anchors in
four previously matched functions independently corroborate the binding. Already
different functions do not use a guessed current-code offset as native evidence.
No next-symbol distance is treated as an object extent.

All 67 current production objects were audited: only menu.c consumes the new names.
Thus the current matching namespace can be updated narrowly, including explicitly
replacing stale collisions, without changing another owner. These are comparator
address correspondences for actual current private labels, not new executable
aliases, data duplication, byte rewriting or name normalization. Older bindings
and sources remain reachable in the baseline and candidate trees.

The coupled CDP literal guards renew `$T28120` to `$T28121` for original
zero at `0x479140` and `$T28157` to `$T28158` for centiseconds at `0x479200`.
Their numeric values, readonly payload checks and actual native FCOM/FADD operand
checks remain unchanged. Historical documents retain their dated old identifiers.

| Old private alias | Current alias | COFF offset | Original view VA | Bytes |
| --- | --- | ---: | --- | ---: |
| $T28119 | $T28120 | 344 | `0x479110` | 8 |
| $T28120 | $T28121 | 352 | `0x479140` | 8 |
| $T28121 | $T28122 | 360 | `0x479128` | 8 |
| $T28150 | $T28151 | 368 | `0x4791E0` | 8 |
| $T28157 | $T28158 | 376 | `0x479200` | 8 |
| $T28239 | $T28240 | 384 | `0x4793A8` | 8 |
| $T28240 | $T28241 | 392 | `0x4793C0` | 8 |
| $T28291 | $T28292 | 400 | `0x479278` | 8 |
| $T28293 | $T28294 | 408 | `0x479280` | 8 |
| $T28522 | $T28523 | 416 | `0x479270` | 8 |
| $T28555 | $T28556 | 424 | `0x4791C8` | 8 |
| $T28556 | $T28557 | 432 | `0x4791D0` | 8 |
| $T28558 | $T28559 | 440 | `0x4791D8` | 8 |
| $T28560 | $T28561 | 456 | `0x4791F0` | 8 |
| $T28561 | $T28562 | 464 | `0x4791F8` | 8 |
| $T28564 | $T28565 | 472 | `0x479218` | 8 |
| $T28565 | $T28566 | 480 | `0x479220` | 8 |
| $T28566 | $T28567 | 488 | `0x479228` | 8 |
| $T28567 | $T28568 | 496 | `0x479230` | 8 |
| $T28568 | $T28569 | 504 | `0x479258` | 8 |
| $T28569 | $T28570 | 512 | `0x479260` | 8 |
| $T28572 | $T28573 | 520 | `0x479238` | 8 |
| $T28573 | $T28574 | 528 | `0x479240` | 8 |
| $T28574 | $T28575 | 536 | `0x479248` | 8 |

The authoritative per-access addends, bytes, source section hashes and independent
native anchors are retained in the batch's reference-native-correction receipt.
The earlier naive offset reads for unmatched functions are explicitly corrected
there and are not address evidence.

## Acceptance

The slim native/compiled/linked guard checks the complete window, actual global
owners and offsets, file backing and absence of stored relocations. The existing
twelve renderer regions and bundle schema remain unchanged. Complete comparison,
source-form preservation, all data guards, full tests, calibration, normal source
link and a fresh actual-index hook remain mandatory. The batch records actual
image hashes and placement deltas; internal field recovery does not certify global
original ordering, literal image equality or native whole-game acceptance.
