# Frame rotation numeric cells and x87 products

Owner: `menu`, complete `decomp/src/menu.c`. Root Menu_DrawPageFrame is RVA
`0x9FB0`, original extent6127. Contextual numeric and local-label spellings
also change in the instruction-identical siblings at RVAs3DF0,4380,9610,B820,
C520,10440,10D80,115B0. Conversion callee `_ftol`, RVA6950C, belongs to the
unchanged complete `crt_float_to_integer` owner and retains its39-byte match.
The frame remains different; neither a function match nor image equality is
claimed by this batch.

## Authenticated instructions and callers

The identity-first discard-only Ghidra session in
`/tmp/ignition-menu-rotation-evidence.json` reads all nine complete original
roots, available direct caller contexts, the numeric cells and the conversion
callee. Every read is independently checked against the authenticated original
SHA-2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The frame's complete6127-byte hash is
0d09bece523009cde67c9e57367a23a615430b0853e7f2cba72b64715402934f.
Ghidra's missing frame function metadata never shortens the original FPO extent.

| Original VA | Value | Native m64 FMUL reads | Current source reads |
| --- | --- | ---: | ---: |
| `0x479208` | 27.777777777777775 | 10 | 9 |
| `0x479210` | 1.0588235294117647 | 8 | 7 |
| `0x479250` | 1.894736842105263 | 2 | 2 |

The first two cells form one readonly16-byte pair. The center factor is a
separate readonly eight-byte cell, not adjacent to that pair in the original.
There are no pointer relocations in either region. These exact binary64
values come from the original instructions and data, not rounded substitutes.
The delta is the existing volatile double at4BEB40. Every native base multiply
immediately follows FLDm64 of that delta; its live x87 result reaches the
secondary multiply without an intermediate memory store. The matched helper
consumes ST(0) and supplies the low DWORD through EAX, retaining hardware
control-word and exception behavior as described in the existing helper evidence.

The original has ten base/secondary pairs and fifteen static `_ftol` calls.
The source currently shares the final center/rotation branch and has nine pairs
and thirteen calls. Those count and control-flow differences remain unfinished.
Some original secondary multiplies precede unrelated wave arithmetic that the
source schedules earlier. The dependency proof does not certify that broader
exception timing, unrelated x87 values, stack capacity or full function behavior.

## Ordinary data and compiler limitation

`MenuFrameRotationFactors` contains units/side doubles, with explicit size16
and offset8 assertions. A const volatile instance supplies its native fields.
The center is a separate const volatile double. There is no extra runtime
helper or metadata producer. Their source contributions are adjacent in this
build; the original separation and complete frame numeric layout remain open.

Previously, five source products folded both factors into binary64 constants
29.41176470588235 or52.63157894736841. The original instead rounds two runtime
x87 multiply operations according to its active precision. Removing that
folding recovers the original arithmetic dependency rather than a combined
rounded multiplier. It also recovers the center factor's previously missing
actual data correspondence.

Complete translation-unit trials under pinned CL10.20.6166/current flags are
retained in `build/menu-rotation-trials/` and their `/tmp/ignition-menu-rotation-`
logs/scripts. Named fields alone produce5882 bytes and load the secondary first.
Two-expression C produces5907 bytes but still loads a base factor before delta.
Strict sequential C produces5924 bytes but the final path copies delta through
two DWORD loads and stores a product. A corrected macro C trial produces5901
bytes and retains that limitation. The first macro generator had a line-escape
syntax error; it produced no candidate object and is not evidence of a compiler
limitation. Its failed source/log remain separate from the corrected trial.

Only those five formerly folded conversions use the documented assembly
exception. `FRAME_ROTATE` emits semantic FLDm64 delta, FMULm64 units,
FMULm64 secondary, a real call to the existing `_ftol`, and a low-DWORD move to
the C destination. The four already interleaved rotation paths stay in C,
with a separate delta read and base multiply statement. All nine base products
now use the original memory widths and ordered multiply dependency without
being stored before the secondary multiply. This is a limitation of the tested
C forms, not a claim that every C formulation is impossible.

No opcode byte array, emit directive, original code patch, fallback assembler,
new compiler flag, padding, region change or comparison relaxation is used.
The complete source body is6001 bytes versus6127 original; an extent gap is
not a count of differing bytes. All other1154 compiled code bodies retain their
instructions. The pointer-free source readonly contribution changes568 to560
bytes as obsolete folded/private factors disappear and ordinary definitions
replace their consumers. The existing frame timer/zero span and its assertions
remain unchanged.

## Mandatory dependency and link checks

`tools/menu_rotation_numeric.py` authenticates the full original frame/helper,
all original references into both numeric regions and all twenty native FMUL
reads. Fresh completion and actual-index gates check every complete production
owner and pinned input/object hash, exact initialized readonly definitions,
ownership, eighteen current FMUL operands and nine delta-to-secondary products.
The checker follows the live product through permitted x87 exchanges and other
wave operations, rejecting intervening stores, arithmetic on that product,
control transfers, wrong operands or a different value at the second multiply.
Each source secondary reaches a real `_ftol` call directly. The callee's complete
39-byte original equality is required independently.

This is a narrow dependency proof. The usual strict complete-function comparison
still rejects the frame. No original extent is filtered, truncated or normalized
to turn it into a match. The adopted recipe cannot disappear from the index.
Production linking checks the complete readonly contribution from four public
anchors, both numeric regions and actual data/delta/conversion operands. All
1155 complete source bodies must still be retained by the general code audit.
Adversarial tests cover storage corruption/ownership, wrong width/addend/kind,
hidden spills, stack-value changes, replacement callees, broken linked operands,
missing or stale gate inputs and false certification.

## Requalified contextual identities

The following23 private names are checked from actual current m64 uses and
complete eight-byte source definitions. Unchanged sibling bytes and relocation
offsets/kinds/addends preserve their evidenced original targets. Remaining
frame literals resolve independently to unique cells read by the original
frame. No other complete code owner uses these private names. Thirteen existing
spellings are reused by the compiler and requalified, preserving history in Git
and append-only matching runs. Local code LABELs retain class6, complete-owner
identity and section-relative positions instead of receiving guessed addresses.

| Current name | Original VA | Consumer |
| --- | --- | --- |
| `$T28088` | `0x479110` | Menu_GetDeltaTime |
| `$T28090` | `0x479128` | Menu_GetDeltaTime |
| `$T28089` | `0x479140` | Menu_DrawNotifications |
| `$T28208` | `0x4793a8` | Menu_GetVehiclePreviewDeltaTime |
| `$T28209` | `0x4793c0` | Menu_GetVehiclePreviewDeltaTime |
| `$T28258` | `0x479278` | Menu_FormatLapTime |
| `$T28260` | `0x479280` | Menu_FormatLapTime |
| `$T28519` | `0x4791c8` | Menu_DrawPageFrame |
| `$T28520` | `0x4791d0` | Menu_DrawPageFrame |
| `$T28522` | `0x4791d8` | Menu_DrawPageFrame |
| `$T28119` | `0x4791e0` | Menu_DrawPageFrame |
| `$T28524` | `0x4791f0` | Menu_DrawPageFrame |
| `$T28525` | `0x4791f8` | Menu_DrawPageFrame |
| `$T28126` | `0x479200` | Menu_DrawPageFrame |
| `$T28528` | `0x479218` | Menu_DrawPageFrame |
| `$T28529` | `0x479220` | Menu_DrawPageFrame |
| `$T28530` | `0x479228` | Menu_DrawPageFrame |
| `$T28531` | `0x479230` | Menu_DrawPageFrame |
| `$T28532` | `0x479258` | Menu_DrawPageFrame |
| `$T28533` | `0x479260` | Menu_DrawPageFrame |
| `$T28536` | `0x479238` | Menu_DrawPageFrame |
| `$T28537` | `0x479240` | Menu_DrawPageFrame |
| `$T28538` | `0x479248` | Menu_DrawPageFrame |

The existing CDP proof requires current zero `$T28089` and centisecond `$T28126`
with exactly the same original addresses479140/479200, values0/.01, storage,
widths and native operands. No condition is removed or broadened. Key/background
1080 pooling is still unresolved. Caption writability, the remaining frame
arithmetic/control schedule, absolute placement, game execution and exact
executable equality remain unfinished.
