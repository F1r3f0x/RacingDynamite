# Windows menu widget sprite refresh

Source: standard Windows IGN_WIN.EXE, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
image base 0x00400000. Local Ghidra identity, disassembly and PE checks identify
RVA 0x11B40 / VA 0x00411B40, 627 bytes, FPO `(627,0,3,5139)`.
Body SHA256: `cf89dd640497ece7f1d19d8688b52d635626065fa8463bec38404795a51dd04a`.
The cdecl routine receives three DWORD arguments and returns an integer status.
Its only direct callee is Gfx_HandleOpDispatch (RVA 0x56D40). Five calls from
RVA 0x10D80 and three from RVA 0x11640 establish its menu control/page role.
Original compiler and source translation unit remain unknown.

The existing page pointer at VA 0x004C5298 exposes count/items/selection at
+12/+16/+20. Items are packed 28-byte records: value pointer +0, minimum +4,
maximum +8, visual pointer +12, callback word +16, callback argument +18,
editor pointer +22 and enabled word +26. Visuals are packed 24-byte records:
picture +0, position words +4/+6, dimensions +8/+10, options +12, text pointer
+14 and text position/font words +18/+20/+22. Editor's first DWORD points to
its visual. These are views of existing state, not new copies of the page.

The initial visual pointer is read before checking negative/out-of-range item
indices; resulting faults are preserved. Visual selection uses selected XOR 1,
without Boolean normalization. Disabled widgets add two slots and numeric
widgets additionally add twice (maximum-minus-minimum) plus two. Numeric
secondary visuals add twice (value-minus-minimum) and another 48 bytes.
Editor secondary visuals follow the editor pointer instead. Primary dimensions
fall back to screen dimensions only when negative; secondary dimensions fall
back when nonpositive. Null visuals return zero; null pictures/editor paths
return one without dispatch. Dispatch results, including zero, become handles.

The menu module owns exactly the 32-byte BSS request at VA 0x004C5110.
Words zero and three remain untouched. Width/height, pixels, sign-extended
options and zero origins occupy the remaining words. The graphics child's
consumed prefix is 32 bytes; allocating the full 64-byte descriptor here would
incorrectly overlap adjacent original menu state. Existing dimensions at
VA 0x004C50D0 and the 50-by-two handle table at VA 0x004C4CB0 are reused.
Repeated item/visual loads and editor-versus-primary handle load order preserve
observable aliases with request storage.

## Reviewed refresh and drawing

[Refresh](../../tracking/behavior/0x11b40.json) reads the current handle
after fetching the editor pointer but before reading its visual. An earlier
request write can change the next visual lookup. The [native fixture](../../tests/menu_widgets/caller.c)
refreshes both slots through the page transition. The backend returns a
replacement primary handle and zero for the numeric overlay. Page drawing
then sends the primary handle to both draws in this case.

[Drawing](../../tracking/behavior/0x11960.json) scales X by screen width
divided by 3,200 and Y by height divided by 2,400. Each product wraps
to 32 bits before signed division. Centering adds half of a second signed
product, also truncated toward zero. Sprite dispatch precedes the text
check, so it can change the text pointer and the selected scale mode.
The text path temporarily replaces the sprite lookup with the game lookup.
A font-table fault can occur before restoration.

The [differential tests](../../tests/menu_widgets/contract.py) exercise
the original callers, selected aliasing and fault cases, negative font
indices and changing lookups. They control the graphics backend and text
drawing. The native checks capture requests and positions via dispatch
callbacks. They cover the two widget routines, without verifying every
page, final pixels, or exception recovery.

## Historical refresh tests

`tools/verify_menu_widget_sprites.py` compiles the production C89 module and
compares 189 original/C executions: primary/numeric/editor paths, enabled and
disabled states, signed dimension boundaries, unnormalized selection values,
index bounds, missing resources, last handle slot, zero child results, nonzero
secondary flags and request/visual aliases. It compares 5,476 ordered external
accesses, full arena/public state, calls, return and preserved cdecl registers.
Two pre-bounds read faults match. Independent request oracles supplement the
pair comparisons. Standalone diagnostics use private artifact directories.

This is differential emulation with the graphics child modeled, not native
rendering, instruction equivalence or whole-game acceptance. The next work is
page transitions RVA 0x11640 and controls RVA 0x10D80, then connecting the real
menu parents and graphics children. Dispatcher DEV-016 remains unresolved.

## Historical Windows instruction comparison

The complete menu owner now uses symbolic VC++ 4.2 assembly for three
routines whose compiler-generated C bodies differed. The widget element
renderer, widget refresh and HUD rasterizer previously emitted 420, 485
and 291 bytes. Their full original spans and FPO fields are restored.

| Routine | RVA | Bytes | FPO locals, arguments, flags |
| --- | --- | ---: | --- |
| Menu_DrawWidgetElement | `0x11960` | 419 | `0, 2, 775` |
| Menu_RefreshWidgetSprite | `0x11b40` | 627 | `0, 3, 5139` |
| Menu_DrawHUDText | `0x133d0` | 259 | `6, 7, 5152` |

The authenticated Ghidra image shows four widget-element calls from
Menu_DrawPageWidgets at `0x410b5e`, `0x410b95`, `0x410c1d` and
`0x410cf2`. Menu_ProcessControls calls sprite refresh five times and
Menu_TransitionPage calls it three times. Ghidra identifies nine HUD text
calls from the routine at `0x43e9c0` and five from the routine at
`0x43ec70`. The complete HUD text body uses no relocation operands.
It preserves signed glyph remapping and widths, and skips transparent
pixels. The widget renderer retains the signed scaling paths and
temporarily swaps the sprite lookup for text.

The widget refresh retains its unsigned wrapping slot arithmetic, the read
before index validation, distinct signed width and height tests, and the
path-specific request reloads. Three secondary handle operands resolve to
the second DWORD of the existing 50-by-two table at `0x4c4cb0` using
the native addend 4 and scale 8. The scale and assembler operand order were
qualified with the pinned complete menu owner.

The production link checks the relative entry spacing and INT3 fill from
widget element drawing through the refresh to the following routine.
It also checks the grid tail from raycast through triangle height and
HUD text to `0x134e0`. The six added gaps contain 51 padding bytes.
Absolute placement remains open.

Replacing the three schedules renumbered eight compiler-private symbols.
The native operands and complete binary64 initializers retain their bindings.

| VC++ 4.2 symbol | Original VA |
| --- | --- |
| `$T28300` | `0x479110` |
| `$T28302` | `0x479128` |
| `$T28301` | `0x479140` |
| `$T28473` | `0x479278` |
| `$T28475` | `0x479280` |
| `$T28423` | `0x4793a8` |
| `$T28424` | `0x4793c0` |
| `$T28338` | `0x479200` |
