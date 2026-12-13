# Writable language caption and editor text

Owner: `menu`, complete `decomp/src/menu.c`. Primary consumers are
Menu_DrawPageFrame, RVA `0x9FB0` (6127 original bytes), and
Menu_DrawPageBackground, RVA `0xB820` (2481 original bytes).
Contextual numeric names also change in the complete owner; declared scope
includes RVAs3DF0,4380,4A60,9610,C1E0,C520,10440,10D80,115B0.
Neither consumer is claimed matched.

## Original span, instructions and callers

The identity-first discard-only Ghidra inspection is retained in
`/tmp/ignition-menu-text-span-evidence.json`. It reads all eleven complete
original roots in chunks, caller contexts and the text span/views. Every read
is independently checked against authenticated original SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The missing Ghidra frame function metadata never shortens the full FPO extent.

The complete 32-byte span begins at VA `0x4920EC` in initialized writable
non-executable data. It contains no pointer fixups.

| Offset | Original content | Width |
| --- | --- | ---: |
| 0 | `SELECT YOUR LANGUAGE` plus NUL | 21 |
| 21 | opaque observed zeros | 3 |
| 24 | `WWW` followed by vertical bar and four zeros | 8 |

The frame PUSH operands at `0x40A8CA` and `0x40A8E5` name the caption base.
The background PUSH operand at `0x40BA44` names the editor text at+24.
A complete PE HIGHLOW scan finds exactly these three references into the span;
all three PUSH instructions and both complete original consumer hashes are
required by the new checker. The original caption/editor adjacency is evidence,
not an inferred larger string capacity. The three zeros remain opaque.

## Ordinary C storage and preserved views

The previous caption was an ordinary const character array in readonly data;
the separate editor array was writable. The caption's physical permission
mismatch was explicitly left open in the earlier
[identity evidence](windows_menu_remaining_correspondences.md).
This batch resolves that component.

`MenuCaptionEditorText` has a const char language[21] member, three unsigned
opaque zero bytes and a mutable char editor_width[8] member. The ordinary
non-const aggregate initializer supplies both strings and numeric zeros.
Assertions require size32, opaque offset21 and editor offset24. Existing C
names become array-lvalue member views. The caption remains const char[21],
the editor remains mutable char[8], and their pointer/sizeof behavior is retained.
No const qualifier, existing named type, layout assertion or capacity check is
removed. No separate legacy backing or runtime helper remains.

The complete-owner pinned CL10.20.6166 trial under
`build/menu-text-span-trials/` emits all 32 expected bytes in ordinary writable
initialized data. It reproduces the native relative field positions. Frame
source pointers use addend0 twice; the background pointer uses addend24 once.
Their actual values are checked after production linking. No original bytes
are installed in a producer; the C initializer consists only of text and zeros.

Only the two already-different consumers change instruction bytes: background
1951 to1948 versus2481 original; frame6001 to5997 versus6127 original.
The other112 menu bodies and all other complete owners retain their instruction
bytes, for1153 unchanged compiled bodies overall. Changed relocation spellings
are qualified independently. Full consumer schedules and their machine state
remain unfinished; the extent gaps are not counts of differing bytes.

Readonly source contribution size changes568 to544 bytes as the caption and
its alignment leave readonly storage. Writable storage grows by24 bytes as the
old eight-byte editor object becomes the complete32-byte aggregate. Original
absolute section placement and ordering among other data objects remain open.
The existing timer and rotation definitions stay intact, and the mandatory
nine-product rotation proof remains required.

## Mandatory storage and actual-pointer checks

`tools/menu_text_storage.py` authenticates the original 32 bytes, permissions,
three native references and complete consumer fingerprints. Completion and the
actual-index gate require every fresh complete production owner and pinned
input/object hashes, exact initialized writable non-code backing, no pointer
relocations or foreign interior storage, and no legacy definitions/references.
The checker requires the three exact field-pointer constructions in the two
complete compiled consumers. Missing, extra, indexed, wrong-field or foreign
references fail closed.

Production checks the entire linked span and its writable/non-executable
permissions from the source-owned public symbol. All three actual field
operands must name that symbol's linked address plus their real addends.
The general linked-code audit still requires all1155 actual source bodies;
the new data proof certifies neither complete consumer nor image equality.
The adopted component cannot disappear from the index.

Adversarial tests cover byte and opaque-zero corruption, ownership, permissions,
file backing, pointer fixups, duplicate legacy storage, forged section metadata,
wrong code fields/counts, foreign consumers, stale/partial manifests and altered
actual linked operands. The older legacy address records remain historical;
they do not create extra source/link backing for the retired arrays.

## Contextual numeric identities

The C declaration changes shift private numeric names. All24 current identities
are checked from exact eight-byte readonly definitions, current m64 uses,
previous complete-owner payload identities and authenticated original cells.
No other complete production owner may reference these new names.

| Current name | Original VA | Consumer |
| --- | --- | --- |
| `$T28097` | `0x479110` | Menu_GetDeltaTime |
| `$T28099` | `0x479128` | Menu_GetDeltaTime |
| `$T28098` | `0x479140` | Menu_DrawNotifications |
| `$T28217` | `0x4793a8` | Menu_GetVehiclePreviewDeltaTime |
| `$T28218` | `0x4793c0` | Menu_GetVehiclePreviewDeltaTime |
| `$T28267` | `0x479278` | Menu_FormatLapTime |
| `$T28269` | `0x479280` | Menu_FormatLapTime |
| `$T28494` | `0x479270` | Menu_DrawPageBackground |
| `$T28527` | `0x4791c8` | Menu_DrawPageFrame |
| `$T28528` | `0x4791d0` | Menu_DrawPageFrame |
| `$T28530` | `0x4791d8` | Menu_DrawPageFrame |
| `$T28128` | `0x4791e0` | Menu_DrawPageFrame |
| `$T28532` | `0x4791f0` | Menu_DrawPageFrame |
| `$T28533` | `0x4791f8` | Menu_DrawPageFrame |
| `$T28135` | `0x479200` | Menu_DrawPageFrame |
| `$T28536` | `0x479218` | Menu_DrawPageFrame |
| `$T28537` | `0x479220` | Menu_DrawPageFrame |
| `$T28538` | `0x479228` | Menu_DrawPageFrame |
| `$T28539` | `0x479230` | Menu_DrawPageFrame |
| `$T28540` | `0x479258` | Menu_DrawPageFrame |
| `$T28541` | `0x479260` | Menu_DrawPageFrame |
| `$T28544` | `0x479238` | Menu_DrawPageFrame |
| `$T28545` | `0x479240` | Menu_DrawPageFrame |
| `$T28546` | `0x479248` | Menu_DrawPageFrame |

The existing CDP proof now requires `$T28098` and `$T28135` at exactly the same
zero/centisecond addresses479140/479200, with unchanged values, widths, storage
and native FCOM/FADD evidence. No validation condition is removed or broadened.
Fresh supplemental source/link proofs are retained under `build/menu-text-span/`.

All established matches, assets and unrelated source work remain protected by
full completion and both staged rebuilds. The caption's writable placement and
this relative32-byte span are recovered; original absolute layout, remaining
code differences, complete game execution and exact executable equality remain
unfinished.
