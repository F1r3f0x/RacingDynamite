# Game/race lifecycle state and shared CD view

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline6d95331:205 relocation-aware matches,404 different,10 blocked among619
reconstructed functions. All29 production TUs compile; existing matches/layout
assertions must remain. Module owners are platform, race, lisa, audio and menu;
original TU boundaries are unknown. Complete TUs are compared, never extracts.

Affected blockers:17270,184c0,18610,20b70 (platform),1b400,20090,3e6d0,41360
(race). Complete authenticated decoding covers19 platform/46 race routines,
with28/185 direct caller sites (build/game-state-original.txt,
build/race-state-original.txt and corresponding callers.json). Read-only Ghidra
identity precedes disassembly/xrefs at those eight VAs
(build/game-race-state-ghidra.json). No Ghidra mutation is performed.

Init417270 sets639394=2, clears six separate state cells and calls417ea0 then
4184c0. Low-resolution418610 writes320/200, passes buffer base563db0 with
pitch320,width320,height200,bpp8 to456cc0. Existing64000-byte framebuffer view
covers that320x200 mode; it does not claim the complete unknown backing extent.
Cleanup420b70 closes CD/joystick/background, traverses four handles54f960..6f,
frees cursor552d84, normalizes zero FPS sample count49498c to1, signed-divides
sum494988, logs, and destroys pool5530e8. Division overflow and nonzero negative
counts are not guarded.

## One CD table backing

Init4184c0 conditionally refreshes CD tracks, then loads DWORDs50f2d4 and50f2d8
(offsets8 and12 from50f2cc), storing both to4949e0 in order. It sets5530dc and
639394 to1. The existing Audio_InitCDTracks writes that same address range as
part of its150-entry signed32 length table50f2cc..50f523. The prior independent
16-byte g_gameConfigValues definition at50f2cc is therefore not linkable as a
second object. Its historical configuration classification is superseded here:
platform.h now exposes a four-word volatile array view of audio-owned
`g_cdTrackLengths`, retaining the same unchecked offset arithmetic and loads.
No separate address alias or duplicate overlapping storage is introduced. The
600-byte table is in the authenticated loader-zero PE tail; its C definition is
made tentative. Existing CD source behavior and array-size assertions remain.

## Race resources and raster publication

Transparency41b400 allocates20000h through pool55307c, adds20000h to494980,
publishes raw563cf8, invokes original fatal helper on NULL then reloads,
aligns to64KiB, generates table402940, and publishes63c5b4 plus shade pointer
from5dfe64 to63c5f4. No allocation size, failure or wrap behavior is changed.
Track groups420090 clears menu groups, scans live PLC54f9cc records at20-byte
steps for kind250, and passes MSH525e60 plus model_index*4; it retains the
original header/record addressing and live count reloads.
Scene reset43e6d0 loads command-list cell63c5bc and packet-storage cell63c600,
publishes packet and terminator, reloads packet between three DWORD clears,
and executes438030 with menu raster context498730. Palette441360 passes
trackCOL54f900+8 to456c40, then publishes TAB563be4 to context+12 and current
command list to context+0. One32-byte context retains member addends and the
original file-backed initial bounds319/199. No overlapping context globals.

All new addresses below occur in those authenticated instructions; sizes are
existing typed source views. New virtual-tail definitions use loader-zero
storage; original file-backed zeros and context values remain explicit.

| C object | Verified VA | Bytes in source view | Owner |
|---|---|---:|---|
| `g_gameMainState` | `0x00639394` | 4 | platform |
| `g_gameMenuState` | `0x00563c3c` | 4 | platform |
| `g_gameMenuSelected` | `0x00563d9c` | 4 | platform |
| `g_gameRaceLoadStage` | `0x00553290` | 4 | platform |
| `g_gameInRace` | `0x00525e5c` | 4 | platform |
| `g_gameFlag563BF4` | `0x00563bf4` | 4 | platform |
| `g_gameGraphicsInitErrorFlag` | `0x0054f970` | 4 | platform |
| `g_CameraShakeActive` | `0x004949e0` | 4 | platform |
| `g_gameStateFlag5530DC` | `0x005530dc` | 4 | platform |
| `g_gameSysGfxHandles` | `0x0054f960` | 16 | platform |
| `g_gameMouseCursorHandle` | `0x00552d84` | 4 | platform |
| `g_gameMainPoolId` | `0x005530e8` | 4 | platform |
| `g_gameWidth553000` | `0x00553000` | 4 | platform |
| `g_gameHeight563C10` | `0x00563c10` | 4 | platform |
| `g_gameSurfaceBuffer563DB0` | `0x00563db0` | 64000 | platform |
| `g_frameRateEstimateSum` | `0x00494988` | 4 | platform |
| `g_frameRateSampleCount` | `0x0049498c` | 4 | platform |
| `g_variable55307C` | `0x0055307c` | 4 | race |
| `g_variable563CF8` | `0x00563cf8` | 4 | race |
| `g_variable494980` | `0x00494980` | 4 | platform |
| `g_pLisaTransparencyLUT` | `0x0063c5b4` | 4 | race |
| `g_pLisaShadeTable63C5F4` | `0x0063c5f4` | 4 | race |
| `g_pShadeTable5DFE64` | `0x005dfe64` | 4 | race |
| `g_pActivePLC` | `0x0054f9cc` | 4 | race |
| `g_pActiveMSH` | `0x00525e60` | 4 | race |
| `g_pTrackCOL` | `0x0054f900` | 4 | race |
| `g_pActiveTAB` | `0x00563be4` | 4 | race |
| `g_lisaDrawCommands` | `0x0063c5bc` | 4 | lisa3d |
| `g_lisaRasterPacketStorage` | `0x0063c600` | 4 | lisa3d |
| `g_menuRasterContext` | `0x00498730` | 32 | menu |
| `g_cdTrackLengths` | `0x0050f2cc` | 600 | audio |

The four-word shared-header view is the named GameCdLengthStateView type.
An unnamed array-cast prototype changed compiler-generated identifiers and
regressed the established32-byte CRT _initterm comparison. The final named
view retains the native array shape, restores _initterm equality and preserves
the existing generated network IID and startup scope-table identifiers.
Menu's final zero remains$T28510; its complete COFF8-byte initializer and
original FCOM479140 remain verified. No obsolete candidate name is retained.
Complete network/startup/menu dependency TUs are checked before the full gate.
Cleanup's complete58-byte NUL-terminated log format at499174 is checked against
the semantic source string, including its original spelling and newline.
The transparency and palette epilogues now load both live source pointers
before publishing either destination, as the original instructions require.


## Bounded compiler-ordering exceptions

The [current cleanup review](windows_game_cleanup_resources.md#reviewed-windows-behavior)
supersedes the two empty assembly boundaries described below.

Original cleanup420bc1..420bcd loads FPS sum, publishes the normalized sample
count, then executes CDQ/IDIV. The previous pure C130-byte body has seven
scheduling differences. Naming the sum plus one empty assembly boundary still
schedules division before publication (ten differences). Two empty boundaries
retain the original three phases and match the complete130-byte routine. These
blocks emit zero instructions and constrain the pinned VC4.2 scheduler; no
runtime helper, ABI change or source-data patch is introduced.

For race epilogues41b44d..41b465 and441371..441389, the original loads both
source DWORDs into ECX/EDX, then publishes both, leaving EAX from the preceding
callee untouched. Typed pointer temporaries and explicit volatile word views
still interleave publication under VC4.2 (ten differing bytes in each complete
function). Empty scheduling boundaries order the loads but allocate EAX,
reducing whole functions to100/40 bytes versus original102/42. The adopted
exception is exactly four symbolic MOV statements in each epilogue. All operands
are verified C object symbols and actual context member addends; no instruction
bytes are embedded. The rest of both routines stays C, their void interfaces
remain, and the exception preserves the original incidental EAX value as well
as live memory order. This is justified by authenticated instructions and the
reproducible complete-TU compiler limitations above. It is not a blanket
assembly replacement for the allocation or palette pipeline.

## Accepted comparison results and limits

Six new complete relocation-aware matches are InitGame58 bytes,
SetDisplayLowRes51, CleanupResources130, InitTransparencyTable102,
SceneReset61 and RestorePalette42. All prior matches in the affected complete
TUs remain. InitState remains60 bytes with30 register/scheduling differences;
a temporary plus empty-boundary experiment produced61 and is discarded.
TrackModelGroups remains78 bytes with32 register/scheduling differences. Those
two routines are unfinished, although their missing addresses are recovered.

Storage checks validate31 objects/64756 bytes, with26 loader-zero views and
five complete file-backed records. Platform has no independent ConfigValues
symbol; audio is the sole owner defining the600-byte CD table. The framebuffer
extent is the existing320x200 view, not proof of a complete original object tail.

The remaining LISA row blocker is concrete: original537dc+1111 and53cc8+2174
are two disjoint code ranges excluding an independent149-byte initializer.
The current complete row emits one2835-byte COMDAT with240 relocations.
No bijective mapping to two complete COFF sections exists in this source.
Assigning the same section twice or truncating it would weaken comparison and
is not done. Recovering that native private-ABI/kernel layout remains required;
its existing ranges and layout assertions are retained. Menu display-mode
callback state also remains a separate address dependency. Exact executable
equality, production linking and final section placement remain unfinished.
