# Menu data identities and remaining source-only operands

Owner: `menu`, complete production `decomp/src/menu.c`. This batch qualifies
21 previously unresolved data names and moves two existing zero-state views
into the authenticated shared backing. It changes no function instructions or
relocation references. No function match or executable equality is claimed.

| Root | RVA | Original bytes | Current compiled bytes |
| --- | --- | ---: | ---: |
| Menu_InitConfiguration | `0x4A60` | 19362 | 19219 |
| Menu_ProcessPageKey | `0x9610` | 2272 | 1963 |
| Menu_DrawPageFrame | `0x9FB0` | 6127 | 6410 |
| Menu_DrawPageBackground | `0xB820` | 2481 | 2001 |

## Complete original evidence

The identity-first Ghidra session reads all four complete extents in chunks of
at most 4096 bytes, together with caller sites. All 30,370 code/caller bytes
in `/tmp/ignition-menu-remaining-chunked-evidence.json` agree independently with
the authenticated original. A second identity-first session reads 865 data
bytes and data xrefs in `/tmp/ignition-menu-remaining-data-evidence.json`.
Virtual-zero reads are checked against the original writable PE zero region;
file-backed reads agree byte-for-byte. Sessions discard analysis changes.

Ghidra's function manager currently lacks a function at `0x409FB0`, so its
get_function_calls request reports FUNCTION_NOT_FOUND. The full authenticated
6127-byte FPO extent is nevertheless read and independently disassembled,
including its actual direct calls. No region is shortened, excluded or invented
to fit that analysis limitation. Other roots' call metadata and actual caller
instructions remain available. The first unchunked inspection's rejected
oversize reads are not used as evidence.

## Seventeen private numeric identities

Every row matches an actual current m64 operand and its complete eight-byte
source definition to a unique native numeric cell in the same frame routine.
The original cells and source contribution are readonly, initialized non-code
data without pointer relocations at these cells. Different source/native use
counts remain explicit evidence of unfinished code.

| Current COFF name | Original VA | Value | Source/native static references |
| --- | --- | ---: | ---: |
| `$T28541` | `0x4791C8` | 2.1176470588235294 | 4/4 |
| `$T28542` | `0x4791D0` | 1306.8 | 3/3 |
| `$T28544` | `0x4791D8` | -0.00625 | 1/1 |
| `$T28112` | `0x4791E0` | 1.0 | 2/2 |
| `$T28546` | `0x4791F0` | -0.005 | 1/1 |
| `$T28551` | `0x479208` | 27.777777777777775 | 4/10 |
| `$T28553` | `0x479210` | 1.0588235294117647 | 4/8 |
| `$T28552` | `0x4791F8` | 0.00392699081698725 | 6/8 |
| `$T28548` | `0x479218` | 1.01 | 4/4 |
| `$T28556` | `0x479220` | 81.0 | 2/2 |
| `$T28557` | `0x479228` | 78.0 | 1/1 |
| `$T28558` | `0x479230` | 0.6000000000000001 | 2/2 |
| `$T28559` | `0x479258` | -81.0 | 2/2 |
| `$T28560` | `0x479260` | 240.0 | 1/1 |
| `$T28563` | `0x479238` | 159.0 | 1/2 |
| `$T28564` | `0x479240` | -0.6000000000000001 | 1/2 |
| `$T28550` | `0x479248` | 1.61 | 1/2 |

These are 136 initialized bytes, forty source references and fifty-five native
references. Exact binary64 payloads are checked, including the values adjacent
to 0.6; rounded replacements are not introduced. The six names discussed below
are deliberately not assigned speculative addresses. No source data is pooled,
reordered or resized to manufacture a match.

## Localized pages and network frame state

`g_menuLocalizedPages` begins at VA `0x4BE8C8`. The existing named type has six
rows of 25 DWORD item pointers (600 bytes), followed by six DWORD table pointers
(24 bytes). The existing 624-byte layout assertion is retained. Original
constructor references and the page-key consumer independently identify the
item base and table base `0x4BEB20`. The complete original 624-byte view is
initially virtual zero data. This does not infer a larger original capacity.

The nine current constructor references retain actual addends -4, 0, -40,
604, 608, 600, 612, 616 and 620. The key handler retains addends 600 and zero.
The compiler's prebiased loop addresses are preserved; addends are neither
removed nor normalized to a different symbol. Original constructor accesses
include item targets `0x4BE8C8` and `0x4BE8A0` and the six table-pointer cells
`0x4BEB20` through `0x4BEB34`. The key handler uses the table base and item base.
The differing loop/address forms remain in complete function comparison.

`g_menuNetworkPageFrames` is the DWORD at VA `0x4BE568`. The native frame root
reads it at `0x40AF54`, stores the increment at `0x40AF66`, rereads it at
`0x40AF6B` before the actual Menu_ApplySettings call, and resets it at
`0x40B6C5`. These four references agree with Ghidra and the relocation census.
Its initial value is virtual zero. The source's existing volatile int32 view,
wrapping increment and four operand references are retained.

Both definitions become exact typed extern declarations. The existing shared
zero producer supplies their original-relative positions, with no duplicate
storage or new runtime object. The two views cover 628 initially zero bytes;
all known type/layout assertions and unchecked indexing are preserved.

## Two exact text payloads; caption placement remains unfinished

`g_menuEditorWidthText[8]` has the exact original bytes `WWW|` followed by four
zeros at VA `0x492104`; the native background PUSH is at `0x40BA43`. The source
and original are writable initialized data. The existing eight-byte view is
retained without inferring any larger original buffer.

`g_menuSelectLanguageText` identifies the exact 21 bytes `SELECT YOUR LANGUAGE`
plus NUL at VA `0x4920EC`. Frame PUSH instructions at `0x40A8C9` and `0x40A8E4`
identify that payload. Its current const C definition is readonly, whereas the
original PE cell is writable. This batch qualifies the address and bytes only;
the physical-permission difference is an explicit remaining layout limitation.
It is not called a complete initialized-data match.

Complete-owner storage trials are retained in `build/menu-caption-section-trials/`.
VC4.2 rejects const_seg as an unknown pragma. An accepted data_seg form emits
writable caption backing, but changes the unmatched frame body from 6410 to
6437 bytes and renames private numeric references in other consumers. Those
changes require their own qualification and are not adopted here. The const
source interface, caption storage and every existing instruction remain intact.

## Six concrete correspondence limitations

- `$T28416` pools source 1080.0 across three consumers. Native page-key code
  uses `0x479190`, frame code uses `0x4791B0`, and background code uses
  `0x479270`. A single flat correspondence cannot represent all three.
- `$T28417` pools source 1278.0 across key and frame code. The native cells
  are `0x479198` and `0x4791C0`, respectively. Neither is guessed as universal.
- `$T28482` and `$T28483` contain -2^63 and +2^63 for the source's explicit
  conversion guards. The complete native roots have no corresponding numeric
  reads. Their extra comparisons require source reconstruction, not an address.
- `$T28547` and `$T28549` contain folded compound factors 29.41176470588235
  and 52.63157894736841. Those cells are absent from the native frame operands;
  native geometry reads separate coefficients. The original arithmetic must
  be recovered before a correspondence can be established.

These unresolved identities are not silently assigned same-valued cells from
other functions. The affected functions remain different. Zero reported
function blockers does not mean all correspondence work is complete: an extent
mismatch is reported before the comparator resolves every operand.

## Production proof boundary

The two extern substitutions retain all 114 complete menu code bodies and every
relocation reference. All other owners are unchanged. Full completion, required
tests, audits, exports, production linking and the staged rebuild protect every
established relocation-aware match. The ordinary 560-byte source readonly
contribution is located from two independent public numeric anchors; its actual
linked bytes and all newly qualified numeric/text/state operands are checked.
The original absolute layout, caption writability, differing code, native game
acceptance and exact executable equality remain unfinished.
