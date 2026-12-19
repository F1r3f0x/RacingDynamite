# Windows menu page widget drawing

Target is the standard `IGN_WIN.EXE`, 915968 bytes, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Image base VA is `0x00400000`; addresses below distinguish VA from RVA.

## Provenance and integration

`Menu_DrawPageWidgets`, RVA `0x10AF0` / VA `0x00410AF0`, has authentic
FPO extent 556 bytes, eight local DWORDs, no argument DWORDs, flags 5137.
Routine SHA-256 is
`8cd04e197c8afb5a1a6c3d5d5ab04f14fb4b435da914faf6ebe948335c680d81`.
It is cdecl, returns int32 1 and preserves EBX/ESI/EDI/EBP and stack balance.
The reconstructed routine belongs in existing `menu.c`, reusing its shared
runtime, page/item/visual layouts and two sprite handles per item.

The original live parent RVA `0xB820` calls it at VA `0x0040BBE5`.
All six localized page-table variants use frame callback RVA `0x9FB0`, which
calls that parent. These six tables are not six display resolutions. The
background caller is exercised in the behavioral review below.

The existing child `Menu_DrawWidgetElement`, RVA `0x11960` / VA `0x00411960`,
is 419 bytes, SHA-256
`9e4645a1d5447aef588d80f7b27250287d69ae48a7149a9ffef8b4c4c4c0549e`.
Its final-output implementation previously passed bounded tests. Real-child
ordered-access comparison exposed earlier loads than the original. It now
preserves the original scale/coordinate/font/lookup load and store order and
explicit modulo-32-bit multiplication/addition before signed division.
It calls actual `Menu_DrawSpriteAlt` (RVA `0x11B10`) and `Font_DrawText`.
No handwritten assembly or replacement menu interface is introduced.

## Recovered behavior

Each 28-byte item selects visual slot 0/1 for selected/unselected, adding 2
when disabled. Disabled numeric items add twice the wrapping maximum/minimum
difference plus 2. A nonnull visual draws the primary sprite. Numeric drawing
then reloads the current page/item, reads value and minimum before testing its
visual, and draws the value-dependent visual using the **primary** handle again.
The editor visual instead uses the secondary handle. This asymmetry is retained.

The packed editor has visual/text pointers at 0/4, text x/y WORDs at 8/10,
selected/unselected font WORDs at 12/14, maximum-length/cursor bytes at 16/17,
signed cursor-period WORD at 18 and mode WORD at 20. Mode 3 displays the key
name selected by the first text byte unless that selected item is being edited.
An active selected editor draws its visual and uses the shared edit buffer.
Selected editors update the cursor buffer even when editing is inactive.
Period zero appends cursor and terminator; otherwise signed frame remainder
is compared with period/2. `INT_MIN % -1` retains the original division fault.
No bounds guard is invented for editor length or item/visual indices.

The routine preserves page/item reloads around drawing calls, the cached items
cell during editor selection, and final text-position/font read order. Temporary
text visuals set only fields consumed by the child. Both scaling branches use
signed division after 32-bit wrapping arithmetic, including negative dimensions.

Key-name table VA `0x00493320` contains 256 pointers into writable pools at
VA `0x00492B00` (1732 bytes) and VA `0x00491F8C` (40 bytes). Production initializers
preserve all original bytes, padding, duplicate pointers and unusual labels.
The verifier checks both complete pools and all 256 relocated pointer offsets.
These are menu-owned data, not pointers into the original executable at runtime.

## Behavioral review

The [page tests](../../tests/menu_page_draw/contract.py) compare the ordered
shared reads, writes and draw arguments with the Windows routine. Replacing
the primary handle during a draw changes the following numeric overlay.
Selecting an item during that draw can activate its editor immediately,
while the label still uses the unselected font. At length 255 the visible
cursor fills the last editor byte and the terminator overwrites the next
byte. The comparison also checks the signed division fault described above.

The [native background caller](../../tests/menu_page_draw/caller.c) draws a
numeric item through the real element routine with observed sprite callbacks.
Changing the overlay offset from two slots to one loses the second draw.
The [review record](../../tracking/behavior/0x10af0.json) covers this path
and controlled editor cases. It does not establish full font rendering,
interactive editing or recovery from invalid indices.

## Historical validation and limits

`uv run python tools/verify_menu_page_drawing.py --record` compiles the complete
production menu and CRT-policy modules with C89 checks. It executes actual
page drawing, widget helper and sprite-position child bodies against original
code. The only drawing boundaries modeled are `Gfx_DrawDispatch` and
`Font_DrawText`; the verifier records their arguments and text contents.

1148 synthetic differential pairs cover numeric/editor items, selection,
disabled states, editor-active modes, signed frame/period cases and seven
scaled/unscaled dimension/centering configurations, including arithmetic
wraparound. They compare exact ordered external reads/writes, all 882 runtime
bytes, child arguments, outputs, division faults, return, stack and preserved
registers. Independent slot/cursor oracles supplement the comparison.

494 further pairs exercise first/last selections and inactive/active editors
across all 145 unique pages initialized by original RVA `0x4A60`, producing
2712 font/sprite outputs. Original initialization uses absent-settings-file and
modeled raw-heap/graphics boundaries. Its resulting image is a **data fixture**;
compiled drawing rejects any execution of original code. This does not validate
a reconstructed initializer at RVA `0x4A60`.

The production comparisons passed. Full-suite completion and staged gates are
required before commit; their immutable reports and snapshot are recorded by
the normal workflow. These are compilation and bounded differential-emulation
claims, not instruction equivalence, native presentation or playable acceptance.

Local Ghidra evidence was obtained through the documented separate working
project, verified with `get_program_info`, `decompile_function_by_address` and
`disassemble_function`. Ignored raw records include
`build/workflow/resume-20261102-widget-draw-disassembly.json`,
`resume-20261102-menu-background-widget-parent.json`,
`resume-20261102-menu-draw-parent-xrefs.json`,
`resume-20261102-draw-keynames.json` and its xrefs. Production comparison log is
`resume-20261102-drawing-production.log`; the continuation record is
`build/workflow/resume-20261102-continuation.json`.

Next reconstruct the live background/frame parents and configuration, and
resolve the actual control-handler RVA `0x10D80` uninitialized numeric cache
without silently zeroing it. Dispatcher DEV-016 and native whole-game startup,
menus, controls, audio/music and representative races remain open.

## Source-built instruction matching

The pinned VC++ 4.2 build of the complete menu owner previously emitted
565 bytes for drawing and 810 bytes for page transition. The symbolic
schedules reproduce all 556 and 792 original bytes after relocation.
The drawing entry at RVA `0x10af0` has eight local DWORDs and no stack
arguments. The transition entry at RVA `0x11640` has three local DWORDs
and one stack argument. Original FPO flags are 5137 and 5133.
Authenticated Ghidra records the draw call at `0x40bbe5` and transition
calls at `0x4109a8` and `0x4113d7`.

Drawing reads the key-name table at `0x493320`. Transition installs the
default key map at `0x4931c8` before the optional page override. The
complete-owner check authenticates the map's 256 bytes, both complete
text pools, and all 256 table relocations and addends. Production
verifies the same bytes and pointer destinations using linked symbols
and PE fixups.

Linked relative-entry checks now cover drawing through the controls
entry and audio polling through widget drawing. Five added gaps
preserve 21 INT3 bytes. The 1,940-byte control handler remains different.
Its thirteen-entry inline jump table requires a compiler-supported
encoding that preserves all local relocations and the full extent.

The complete owner renumbers eight binary64 references. The original
operands and source initializers retain their established VAs.

| VC++ 4.2 symbol | Original VA |
| --- | --- |
| `$T28240` | `0x479110` |
| `$T28242` | `0x479128` |
| `$T28241` | `0x479140` |
| `$T28413` | `0x479278` |
| `$T28415` | `0x479280` |
| `$T28363` | `0x4793a8` |
| `$T28364` | `0x4793c0` |
| `$T28278` | `0x479200` |


## Writable page key layout

The original 3,104-byte span at VA `0x492b00` holds the 1,732-byte
key-name pool, a 256-byte default map, the 84-byte scan-code text map
and the 256-entry key-name pointer table. Their respective offsets are
`0x0`, `0x6c8`, `0x7c8` and `0x820`. Two four-byte alignment gaps
are zero and contain no fixups. The ten digit strings retain their
existing external backing at `0x491f8c`.

Decoded HIGHLOW operands identify the default map in Menu_TransitionPage
at VA `0x411878`, the scan map in Menu_ProcessControls at `0x410e35`,
and the pointer table in Menu_DrawPageBackground and Menu_DrawPageWidgets
at `0x40b9e2` and `0x410be5`. The text pools are addressed by the
table's 256 data pointers.

All four objects retain their source names and initializers. Declaring
the default map writable and ordering the definitions puts them in the
same initialized contribution with native alignment. This replaces the
prior read-only placement of the default map. Verification checks all
four source and linked offsets, both gaps, the file-backed writable
span and every pointer relocation. Original absolute placement remains
open.


## Car model drawing in the frame

The complete C behavioral port of `Menu_DrawCarModel` at RVA `0xC5A0` is
reviewed in [menu car drawing](../ports/menu-car-draw.md). Its native control
executes a real CALL/cleanup boundary in the frame callback `0x9FB0` with the
actual spatial, scene and raster-wrapper children. Earlier routing and argument
construction remain outside that control; the full frame callback remains
open. This is separate from the vehicle-preview update/control cache boundary.

## Page background and preview timing

The frame calls `Menu_DrawPageBackground` at VA `0x0040A3A8` after clearing
the redraw flag. The routine updates audio and clears 16,000 DWORDs even
when the preview timer suppresses drawing. Both signs of zero allow drawing.
On that path the game switches dispatch to the background buffer, installs
the game color lookup and finally restores the menu lookup and frame buffer.

At 1080 the credit timer switches from widget labels to credits. Each block
lasts 168 units. Names use slots 3, 2, 1 in that order, skipping negative
indices. Ordinary pages 17–18 add four lines and pages 19–20 add five.
The [review](../../tracking/behavior/0xb820.json) compares ordered calls
and writes with [scripted children](../../tests/menu_background/run.py).
The [native frame](../../tests/menu_background/caller.c) checks the guarded
clear on a nonzero preview timer. Neither check establishes rendered pixels
or behavior with uninitialized credit pointers after a mid-frame timer change.
