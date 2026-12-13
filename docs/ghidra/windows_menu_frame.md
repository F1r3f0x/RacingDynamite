# Windows menu frame and background integration

Production C89 implements these routines in the existing menu module.
Reconstruction, differential evidence and native integration have separate
scopes below. The workflow completion handoff and staged gate determine whether
the current snapshot is certified; implementation alone is not certification.

The source is the standard `IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
preferred image base VA `0x00400000`. Addresses below are RVAs unless labeled VA.

| Routine | RVA | Original extent | Production owner |
| --- | --- | --- | --- |
| Menu_DrawPageFrame | 0x9FB0 | 6127 bytes | menu.c |
| Menu_DrawPageBackground | 0xB820 | 2481 bytes | menu.c |
| Menu_NetworkLobbyTick | 0xCEC0 | 818 bytes | menu.c |
| Menu_ApplySettings | 0x4800 | 606 bytes | menu.c |

The actual configuration page callbacks now name Menu_DrawPageFrame. It consumes
the existing page, keyboard, editor, settings, preview, sprite and network state;
background composition calls the original menu node and widget pipeline. The
lobby callback retains host/client packet construction and player assignment.
Transport remains network-owned, shading race-owned, and system sprite handles
platform-owned. This is not a replacement interface or an SDL implementation.

The shared message/credits backing preserves the old language-table view at
byte offset 184. Transition timer B has one double/word backing, and the five
flag handles share one array. The settings copy retains DWORD accesses instead
of a byte-at-a-time replacement. The private background cache reuses five words
as indices and pointers; intentionally uninitialized paths remain uninitialized.
Lobby packet name tails also depend on prior stack contents. Their whole native
history is not yet qualified, so defined-field comparisons must not be reported
as equality of every transmitted byte.

The extra text backing preserves the original low pointer bits C6AC..DAD8.
Credits overlap can observe these bits. A dedicated `.mntxt` section begins on a
64-KiB boundary; its zero prefix is layout padding, not extracted game data.
The C89 aggregate replaces explicit zero literals without changing its bytes.
Both the alignment and each referenced text span need verification in the linked
image. LLD's `/align` warning is retained; linking alone is not native acceptance.

## Retained analysis and integration evidence

Local Ghidra identity and parent inspection are preserved under
`build/workflow/resume-20261102-menu-next-parents-identity.json` and the associated
`menu-frame-parent-ghidra.json` / `menu-cec0-parent-ghidra.json` reports. The
identity was checked through the documented local launcher before inspection.
The initial frame decompiler lookup returned FUNCTION_NOT_FOUND; that failure
is retained and is not decompiler evidence. Frame recovery instead used the
authenticated FPO extent, Windows disassembly, original execution and the later
local InspectMenuPageFrame analysis. CEC0 decompilation succeeded separately.

`build/workflow/menu-frame-current13` binds the prior draft to the exact network
commit's menu source/header. Its comparisons include 263 background/configuration
cases and 75 frame/background cases. These are retained draft results, not
fresh results for this source revision. The older background fixture changes the
saved page while retaining the configuration-selected active widget page; its
263 mixed-state cases do not establish coherent widgets for all 25 pages. The
registered verifier preserves them and adds 50 coherent active/saved-page cases.

`build/workflow/menu-frame-render24/expanded8.json` records 30 draft comparisons:
five saved-page selections across six languages, actual font parsing, sprite
packing, font rendering, rasterization and shade-blitting. The same mixed-page
fixture limitation applies. Other graphics and external services
remain modeled. `build/runtime/menu_font_native25` separately demonstrates native
offscreen font parsing/packing/rendering with all 64,000 pixels equal. It does not
execute this menu frame, file-backed startup or interactive presentation.

Production preflight is `build/workflow/menu-frame-production-preflight1.log`.
The first production compilation and full-module diagnostic link passed. The
focused builder initially exposed three missing boundary symbols; its second
build includes explicit platform-state and trapping shade-blit fixtures. The
integration diagnostic instead links actual production race/platform modules.
The existing configuration regression passed 32 comparisons, covering 1,499
static regions and 3,486 relocations. Production diagnostic27 passes the original
263 background cases; diagnostic30 passes 75 frame pairs. Diagnostic29 passes
288 defined lobby cases, 54 child-mutation cases and 168 original-consumer pairs;
96 of the 288 raw packets differ in private tails (DEV-017). Failures28/31 are
retained: the first exposed an over-broad text map, the second missing exports.
The corrected verifier uses disjoint owned text spans and the required exports.
Diagnostic44 subsequently passes all 263 historical and 50 coherent background
cases, then exposes the missing Race_ShadeBlit export before frame comparison.
That failure is retained; the frame build now explicitly exports this boundary.
Diagnostic57 then passes75 frame pairs and288 defined lobby cases. Its mutation
check exposes a CRT-model mismatch: GCC lowers the literal sprintf("%s", source)
to strcpy, so the compiled boundary has two arguments and a pointer result.
The verifier now models both ABIs for that same operation. Diagnostic59 passes
all54 mutation cases,288 defined cases (192 raw-equal) and168 original-consumer
pairs with every access/state/packet assertion retained.

## Registered contract and regression scope

`tools/verify_menu_frame.py` compiles production modules and authenticates all
three routine hashes. Its registered compilation/emulation contract covers the
263 mixed-state background cases, 50 coherent background/widget cases, 75 frame
cases, 288 lobby defined-state cases, 54 mutation cases and original consumers
of the differing packets. The frame fixtures include synthetic zero-widget pages;
public accesses, child calls, registers and stack cleanup are compared. External
font, graphics, network and CRT boundaries remain explicit. Raw packet-tail
mismatches are reported separately, never silently counted as byte equality.
No private background-cache stack-history or universal consumer parity is claimed.

The common DLL direct-call inventory includes the three new owners. Diagnostic45
passes all 1,486 ordered direct calls and the two existing indirect-slot checks.
The menu x87 options inline transition-wave asin/cos as fsqrt/fpatan/fcos and
change static block ordering in audio initialization and page-key handling.
Diagnostic46 runs the unchanged ten transition-wave framebuffer/ABI/audio cases
successfully. These checks do not replace the full registered regression suite.
The frame visual prefix names the signed Y word at offset6, confirmed by original
VA0x0040A7DB; it is not the height field of the full resource visual.

## Bounded native integration

The immutable native diagnostics under `build/runtime/` preserve both failures
and successes. Native37 executes actual pool/handle/lazy-font initialization,
file loading, all eight font parsers, packing and rasterization. Native39 adds
actual menu configuration. Native43 loads all 37,720 MENUBKG.DAT bytes and compares
nonblank 64,000-pixel backgrounds after actual transition/snapshot calls. The
asset comes read-only from the authenticated disc; original files are unchanged.
The previous native42 stall was a nonreturning diagnostic memset boundary;
native43 links the real CRT memset required by Menu_FillSpan.

Native47 adds the actual menu asset initializer and sprite creation. Native48
faults in the original sprite request because the host has not created the game
border handles. Native50 supplies the source-verified Game_InitResources border
prerequisites through actual sprite operations; native51 repeats the same host
with the current production menu object and passes the actual first frame.
Native52 executes three real controller/controls/snapshot/frame iterations:
64,000 indexed pixels match, 7,193 are nonzero, with 46 distinct palette indices.
Native53 adds a queued scanCD event through the configuration's existing control
pointer; the resulting original/rebuilt images match and differ from the no-input
image in 1,304 pixels. The raw frame files, execution records and proof hashes
are retained in each diagnostic directory.

These are offscreen native component tests, not a playable reconstructed game.
The host provides color/destination and border prerequisites; full
Game_InitResources, a game window, OS keyboard input, presentation, music and
races are not demonstrated by these tests. Other native component objects remain
from the approved earlier diagnostic build. No new authoritative native-function
count follows from these diagnostics. DEV-016 dispatcher state and DEV-017 lobby
private tails remain unresolved.

Next integration dependencies are complete native startup/presentation/input,
remaining scene polygon handlers and race loading. Finish the normal full-suite,
audit, export and staged gates for this increment before further integration.

## Multiplayer receive storage

Five menu routines pass distinct writable buffers to Network_Receive.
The authenticated operand relocations identify the following starts.
The buffers begin 4096 bytes apart. Each caller supplies a 1024-byte
receive capacity. The spacing alone does not establish allocation size.

| Routine RVA | Phase | Buffer VA | Original references within the receive view |
|---|---|---|---:|
| 0xCEC0 | Lobby | 0x4BFB50 | 11 |
| 0xD200 | Transition | 0x4C0B50 | 14 |
| 0xD3D0 | Load ready | 0x4C1B50 | 11 |
| 0xD5C0 | Start ready | 0x4C2B50 | 11 |
| 0xD7A0 | Race state | 0x4C3B50 | 14 |

These views now use the shared zero-filled data region. The transition
host still passes its uninitialized slot and a size of 1024. The race
receiver retains its typed packet fields and published packet pointer.
