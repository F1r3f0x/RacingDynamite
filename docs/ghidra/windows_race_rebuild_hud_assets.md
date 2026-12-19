# Race_RebuildHudAssets (0x0041F410)

## Provenance and extent

- Target: `Ignition/Ignition/IGN_WIN.EXE`, local SHA-256
  `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
- Ghidra reports `FUN_0041f410` at VA `0x0041F410`, RVA `0x1F410`, with body
  through `0x0041F8E0` inclusive (1233 bytes). The authentic local FPO record is
  `(1233, 8, 0, 5135)`; the local body SHA-256 is
  `8ac842222ac465a4310589c2e028a602c7820b1982ae46a0fbc27a87611bf7f2`.
- Ghidra displays `undefined __stdcall FUN_0041f410(void)`. There are no stack
  arguments and the body exits through plain `RET`; those facts do not establish
  its return type or calling convention. It preserves EBX, ESI, EDI and EBP.
- The user-provided operating assumption is that authentic `IGN_WIN.EXE` is
  open in Ghidra. The bridge reports this function and its callers; this is not
  an automated program-identity check.

## Caller and observed behavior

`Input_ProcessRaceHotkeys` at VA `0x00420EB0` calls the function at four sites:
`0x00420FD1`, `0x0042101C`, `0x0042107A` and `0x004210EB`. The first two
follow an accepted graphics-resolution change; the latter two follow an
accepted screen-size change after `Lisa_Init`. Both paths first call
`Race_SelectHudLayout`. The helper itself makes no calls except to
`Gfx_HandleOpDispatch` at VA `0x00456D40`, RVA `0x56D40`.

The body selects one of three address-backed descriptor layouts according to
the value at VA `0x0054F9D4`. For each layout it updates several base pointers
and dimensions, then submits descriptor/handle pairs through the graphics
dispatcher. There are nine static call instructions; loops expand those into
repeated dispatch requests, including a 4-by-4 descriptor group. Return values
from several groups are written into handle slots in the `0x005285E0` through
`0x005286A0` region. Ghidra cross-references show that
`HUD_RenderPlayerElements` reads these same handle groups. The paired
initializer at VA `0x0041E990` (RVA `0x1E990`) writes the groups, while
`Input_ProcessRaceHotkeys` invokes this routine after accepted display-layout
changes and first calls `Race_SelectHudLayout`. Together, these consumers
support the name `Race_RebuildHudAssets`: it refreshes assets used by the
in-race HUD when the selected layout changes. The exact graphics resource type
remains open.

## Address-backed state and limits

| VA / range | Observed role | Limit |
|---|---|---|
| `0x0054F9D4` | Selects one of three descriptor-layout branches | Wider meaning and initialization remain unresolved; this address has other observed uses. |
| `0x00563D8C` | Pointer to the selected descriptor table | Table ownership, full extent and initialization are not recovered here. |
| `0x00563BDC`, `0x00563BD8` | Selected graphics resource base pointers | Pointed-to object types/lifetimes remain unresolved. |
| `0x00553780`, `0x00563D50` | Selected coordinate or resource pointers consumed in descriptor offsets | Field semantics remain unresolved. |
| `0x005285CC`, `0x00563BF8` | Dimensions placed in submitted descriptors | Exact units/format are not established. |
| `0x005285E0`–`0x005286A0` | Handle inputs and returned-handle slots | Individual slot meanings are not recovered. |
| local descriptor, stack `+0x20` onward | Four integer fields passed with a handle to the dispatcher | No complete Windows structure declaration is asserted. |

`Gfx_HandleOpDispatch` is independently reconstructed as a graphics dispatch
leaf, but this analysis does not infer the operation or resource format for
each call. The selected tables, pointed-to objects, exact relationship to the
initializer and full resource lifetimes remain open. The caller selects the
layout first through `Race_SelectHudLayout`.

## Reconstruction and contract

`Race_RebuildHudAssets` now has a C89 body in `decomp/src/race.c`. It selects
the compact, standard or wide source/table/pitch set and submits the original
37 descriptor/handle requests in order. It preserves the three groups of
returned handle pointers written back to the original slots. Descriptor-table
words used by this body are retained as C data from the authenticated image;
the first 560 bytes of each table are sufficient for its indexed reads:

| Data VA | Size used | SHA-256 | C view |
|---|---:|---|---|
| `0x004974F8` | 560 | `b0db311cef90df21ad737ebe5a35aa86160ba1748b9696651ea39379d1b4d3cb` | compact, 140 DWORDs |
| `0x00497738` | 560 | `94dac53925312ebbc7fe30040f8006f579ce6e86f5b4172e975a8d0a003974ac` | standard, 140 DWORDs |
| `0x00497978` | 560 | `26dc34bde6a69c7014822ed78c615c9d7fb548c0fec21b8c77b236302f14fc8d` | wide, 140 DWORDs |
| `0x00497C28` | 112 | `fa258883136721d1b25cffaefe92fade68949dcab54596637fa25f72834a7d16` | compact coordinate record, 28 DWORDs |
| `0x00497C98` | 112 | `97de146a723ee9859360a4133393e860ab5514bbe14fe9ea17f2b81bab3c1e2c` | standard coordinate record, 28 DWORDs |
| `0x00497D08` | 112 | `bc095396408ce6e365fad0ecdd14b5aa74521e710559134e0ecf7e0cbe5c8453` | wide coordinate record, 28 DWORDs |

`uv run python tools/verify_race.py` passed 590 total race-suite differential
trials, including 12 layout-refresh trials across all three modes. Each refresh
case compared all 37 dispatch requests (width, height, pixel address, pitch,
zeroed trailing fields and handle input), output handle slots, selected source
tables/coordinates, saved registers and stack balance against the authentic
body. Descriptor words 0 and 3 are uninitialized by the original routine and
were excluded from request comparison.

The verifier models `Gfx_HandleOpDispatch` as a request-capture boundary.
For each layout it tests four return patterns: input-handle identity, distinct
returned handles, all-null failures, and mixed identity/null/distinct results.
The expected slot image independently checks both the 23 retained returns
(slots 14-16 and 29-48) and the ignored returns from the first 14 requests;
the untouched slots 17-28 remain seeded. A missing write-back therefore cannot
pass merely because the dependency returned its input pointer. The fixture
body traps if the explicit emulation hook is not reached. It does not execute the native image operation
or verify resource allocation, rendered pixels, initializer RVA `0x1E990`, or
native HUD display. The original compiler, linked instruction equality, and
whole-game behavior remain unknown. The provisional verifier compiler was GCC
16.2.0 with 32-bit C89, `-O2`, no inlining/sibling-call optimization/builtins,
linked to a focused validation DLL; this is not asserted to be the original
toolchain or a playable executable.

The race verifier is registered in `tools/verify_matching.py` so shared
completion executes the real race contract. During integration takeover, the
inherited completion attempt was stopped after discovering this registration
was missing; that interrupted run is not a passing completion result. The
strengthened focused contract passed all 590 trials before the final shared
renewal. Only a successful final workflow/audit/export records feature completion.

## Tracking and next evidence

RVA `0x1F410` is reconstructed in the existing `race` owner because its
refreshed handles are read by `HUD_RenderPlayerElements`. The related
initializer at RVA `0x1E990` is a separate dependency, not part of this
routine's reconstructed body. The initialization review below covers handle creation.
Live resource lifetimes and resolution changes still need gameplay testing.

## Initial handle creation at RVA 0x1E990

Between the 78 and 81 percent progress updates, `Race_LoadStage3` calls
[`Race_InitHudAssets`](../../decomp/src/race.c). The incoming color chooses
the source sheets and pitches before `Race_SelectHudLayout` updates the
color. Other incoming values retain the previous configuration. With no
table, the first rectangle read faults at offset 8 (width).
The first loop trial read the row at offset 4 first. Restoring the
width read fixed that difference, but the shorter owner changed VC4.2
code generation for [tire smoke](../ports/race-elimination-emitter.md#tire-smoke-at-rva-0x33f90).
In [case `rounded-639`](../../tests/race_tire_smoke/run.py) the candidate
consumed four draws instead of one. Retain the existing C initializer.
Revisit consolidation when that boundary and the full owner replay agree.

Slot 4 uses rectangle 26. Only slots 5 through 13 take their pixels from
the second selected base. Slots 17 through 28 stay untouched. A null
handle result is stored and construction continues. Counting from one,
request 92 repeats request 91. Request 93 overwrites the handle from 92
in alternate group 2, slot 0. With distinct successful handles, release
therefore receives 97 of the 98 results.

The [comparison](../../tests/hud_assets/run.py) checks the stage call,
ordered writes and descriptor requests against the Windows image, including
callback changes to the source pointers and tables. The [native fixture](../../tests/hud_assets/caller.c)
calls initialization and release with a recording backend. It checks the
linked stage call separately. The [review](../../tracking/behavior/0x1e990.json)
covers neither pixel copying nor a complete stage run.

## Writable table layout

The compact, standard and wide table starts are each 576 bytes apart. In the
authenticated image, the spans beginning at VAs 0x4974f8, 0x497738 and
0x497978 occupy one contiguous 1,728-byte region in writable .data. Both
selectors publish these addresses to VA 0x563d8c. The MOVs start at RVAs
0x1e9b6, 0x1ea03 and 0x1ea67 in initialization and 0x1f436, 0x1f483 and
0x1f4e7 in refresh. Each instruction has HIGHLOW entries on both operands.

The four words after each previously recovered 140-word prefix are
(127, 0, 20, 18), (127, 0, 20, 18) and (83, 0, 44, 38), respectively.
These complete the three file-backed spans up to the system sprite table at
VA 0x497bb8. The two studied consumers read through index 139. Use of the
last four words remains unknown. The same complete race translation unit now
emits all three tables consecutively into writable .data.
The diagnostic linker checks all 432 scalar words, both section boundaries
and all six original selection sites. Absolute placement remains open.

## Windows C refresh review at RVA 0x1F410

The [hotkey call comparison](../../tests/hud_rebuild/run.py) starts at
0x420FD1 and runs through the real dispatch wrapper to a recording callback.
The first 14 calls ignore the returned handles. Slots 14–16 and 29–48
receive even null returns. Slots 17–28 are skipped. The four requests for
29–32 use the standard sheet at pitch 227 in all three layouts. Changing
the table, sources, pitches and next handle between requests affects the
following request. An out-of-range color retains the previous configuration.
With a null retained table the first width read faults at address 8.

The [native caller](../../tests/hud_rebuild/caller.c) checks all three
layouts against descriptor checksums from the original and verifies the
final slots. The link check covers all four hotkey calls. The
[review](../../tracking/behavior/0x1f410.json) excludes live key handling,
resource allocation, pixel reads and on-screen resolution changes.
