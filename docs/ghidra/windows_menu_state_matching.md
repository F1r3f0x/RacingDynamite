# Native menu state and cleanup correspondences

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner is the existing complete menu TU (111 sourced routines); original compiler
and TU boundaries remain unknown. Baseline6ecc8bd:195 relocation-aware function
matches,400 different,24 blocked among619 reconstructed functions.

Affected blocker RVAs:10f0,1190,1840,2980,4380,cd60,10920,11590,127a0,15e90.
Complete authenticated original decoding is in build/menu-state-original.txt;
147 direct call/jump sites are in build/menu-state-callers.json. Read-only
Ghidra get_program_info identity agrees before instruction/xref inspection
(build/menu-state-ghidra.json). No analysis mutation is made.

Clear4010f0 frees the head, sets it null and resets tail to its address.
Init401000 does the same runtime setup. Initial file-backed tail4bcd4c is
actually NULL, so its prior C pointer initializer is corrected; runtime reset
still installs the head address. Add401140 allocates24 bytes and uses next+14h.
Draw401190 stores surface/pitch and traverses next+14h. Free401840 passes the
background allocation to free without clearing it. Fill4016d0 uses remap4bcc48
and mode4bcd58. Model init402980 publishes Crt_New(160h) to4be570.

Notifications404310/404380 establish ten binary64 timeouts47e8d8..47e927,
ten256-byte texts4beb50, delta4beb40 and font IDs552fd0. Texture loader40cd60
aligns allocation4be898 to64KiB, scans eight50-byte paths4921a8, caps each read
at1MiB, and publishes pages4be660; original names and full padded rows are
checked against PE data. Pool destructor410920 consumes63a300. Control consumer
411590 adds signed16 offset to4c50e0 and tests/clears one byte. That cell is
settings_control+118h in the existing packed882-byte MenuPageRuntime backing
4c4fc8 (see windows_menu_page_transitions.md and its retained layout assertions).
No overlapping independent control-pointer definition is introduced.

Spatial cleanup4127a0 frees4937bc through Mem_Free(0,buffer) only if nonnull,
then clears it. Spline cleanup415e90 frees63a018,63a01c,63a144,63a148,63a024 in
that order, leaves cells intact, returns1. The table below records actual
instruction operands and source object extents, never guessed neighboring tails.

| C object | Verified VA | Bytes |
|---|---|---:|
| `g_menuBackgroundNodeHead` | `0x0047c030` | 4 |
| `g_menuBackgroundNodeTail` | `0x004bcd4c` | 4 |
| `g_menuBackgroundBuffer` | `0x004bcd50` | 4 |
| `g_menuDrawSurface` | `0x004bcc44` | 4 |
| `g_menuDrawPitch` | `0x004bcc40` | 4 |
| `g_menuCharRemapTable` | `0x004bcc48` | 256 |
| `g_menuSpanRemapMode` | `0x004bcd58` | 4 |
| `g_menuModelObjects` | `0x004be570` | 4 |
| `g_menuNotificationTexts` | `0x004beb50` | 2560 |
| `g_menuNotificationTimeouts` | `0x0047e8d8` | 80 |
| `g_menuDeltaTime` | `0x004beb40` | 8 |
| `g_SystemFonts` | `0x00552fd0` | 32 |
| `g_menuTexturePagesRawBuffer` | `0x004be898` | 4 |
| `g_menuTexturePages` | `0x004be660` | 128 |
| `g_menuTextureFilePaths` | `0x004921a8` | 400 |
| `g_menuMemoryPool` | `0x0063a300` | 4 |
| `g_menuPageRuntime` | `0x004c4fc8` | 882 |
| `g_menuSpatialGridBuffer` | `0x004937bc` | 4 |
| `g_pRacerStats` | `0x0063a018` | 4 |
| `g_pTrackSplineNodes` | `0x0063a01c` | 4 |
| `g_pTrackSplineBufferA` | `0x0063a144` | 4 |
| `g_pTrackSplineBufferB` | `0x0063a148` | 4 |
| `g_pTrackSplinePointers` | `0x0063a024` | 4 |

The system_resources TU remains owner of g_SystemFonts and is included in
complete-TU regression checks; its32-byte array is proven loader-zero storage.
The notification driver's COFF anonymous binary64 zero `$T28510` is verified
against its complete initialized8-byte object and original FCOM479140.
DrawBackground now snapshots head before publishing surface/pitch, retaining
the original volatile access order. Eight EOF assertions retain observed node
views and table extents without disturbing prior header declarations.

The remap array4bcc48 is file-backed zeros, so its tentative definition is
corrected to an explicit zero initializer. The13 virtual-tail objects use
loader-zero storage; file-backed zeros remain explicit. Texture page slot
selection now precedes page-count rounding, matching the original LEA/ADD order.
Compiler-generated constant names are checked in the final complete TU; no
obsolete correspondence is retained after additional declarations rename them.


## Comparison scope and remaining reconstruction

Complete menu+system_resources focused comparisons preserve all six baseline
matches and add eight: ClearBackgroundNodes35 bytes, FreeBackground15,
InitModelData19, LoadTexturePages145, DestroyPool15, ConsumeControlFlag25,
FreeSpatialGrid31, FreeTrackSplineData76. Those are relocation-aware full
function matches, not linked executable equality. All ten declared blockers
are resolved for comparison: eight match, two remain different.

DrawBackground48 bytes retains17 instruction/scheduling differences; the head
snapshot now precedes volatile surface/pitch publication as observed in the
original. DrawNotifications99 bytes retains18 register/scheduling differences;
its loop uses different ESI/EDI assignment and increment order. Swapping local
declaration order did not alter code generation and is discarded. Neither
routine is claimed reconstructed to instruction equality.

Menu_ToggleScreenModeCallback4610 remains blocked on native platform/window,
multiplayer and menu callback state correspondences; it is outside this batch's
binding set. Its authenticated instructions are retained for the next dependency
pass. Other differing menu functions remain unfinished. No function extents,
comparison rules or existing assertions are weakened. No assembly or copied
instruction bytes are introduced.

## Linked texture filenames and shade path

The original writable data at VA `0x4921a8` contains eight 50-byte
texture filenames. The exclusive end pointer at `0x492338` is also the
start of the 25-byte Canada shade filename. All three HIGHLOW operands
are accounted for: texture loader RVA `0xcd79` loads the first path,
RVA `0xcdcf` compares against its exclusive end, and shade loader RVA
`0xce23` passes that same address to the file reader.

The previous link placed the texture paths in read-only data and the
shade string in a separate contribution. The menu owner now emits both
arrays consecutively in writable data. The production link checks the
425 file-backed bytes, section characteristics, both symbol owners and
the complete set of incoming pointers. Absolute section placement is
still unresolved. The preceding scene path record also remains four
bytes closer to the texture paths in the compiled object than in the
original image.

## Two-player joystick latches

The original menu tick indexes four pairs of DWORDs with EDI equal to
zero or four. The pairs beginning at VA `0x4be830` and `0x4be838`
hold the first and second button latches. Those at `0x4be5e0` and
`0x4be5e8` hold the two axis latches. The original branches compare
the signed axis magnitude with 25. The asset initializer separately
clears each of the eight addresses, including the second player's
fields at base plus four. Its eight absolute operands and the tick's
fourteen indexed operands account for every original HIGHLOW reference
to these cells.

All eight DWORDs lie in the virtual zero tail of the original data
section. They now use typed labels on the canonical zero region. The
four pair bases also provide two-element C views. The original per-cell
names remain available. The tick still differs in its complete extent,
but the button and axis paths again perform the fourteen accesses through
the four pair bases in the original order.

This complete menu unit changes four private double labels in the
otherwise unchanged lap formatter and vehicle preview timer. The
formatting operands at RVA `0xc526` and `0xc566` address original
VA `0x479278` and `0x479280`. The timer operands at RVA `0x115c0`
and `0x11602` address VA `0x4793a8` and `0x4793c0`. The complete
raw instructions and eight-byte initializers for the old and new names
were checked before binding the new COFF references.
