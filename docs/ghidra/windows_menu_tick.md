# Authentic Windows Menu Tick & Multiplayer Transition

Target Binary: `Ignition/Ignition/IGN_WIN.EXE`
Target SHA-256: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`

## Subsystem Overview

The authentic Windows release handles top-level interactive menu navigation, UI page state transitions, input response, and multiplayer handshake transitions within `menu.c`.

### Key Functions

1. `Menu_SyncMultiplayerTransition` (RVA `0x0000D200`, VA `0x0040D200`)
   - Synchronizes multiplayer session transitions between host and remote peers.
   - Manages network packet receipt, timeout tracking (30s), transition packet broadcasting, and session state promotion.
   - Preserves authentic game bug at `0x0040D212` where `Network_Receive` arguments are passed in inverted order (`buffer` vs `max_length`).

2. `Menu_Tick` (RVA `0x00002C00`, VA `0x00402C00`)
   - Main per-frame update routine for the interactive menu system.
   - Computes elapsed menu delta time (`g_menuStepDeltaTime`) and updates animated menu elements, timers, and transitions.
   - Processes input events (`Input_PollMenu`), menu cursor navigation, sound triggers, and page switches.
   - Dispatches background rendering, sprite compositing, text rendering, and scene updates.

---

## 1. Menu_SyncMultiplayerTransition

- **RVA**: `0x0000D200` (VA: `0x0040D200`)
- **Size**: 456 bytes
- **SHA-256**: `85f0af1eb82c6adb20c268e8ed373805b1edfb95162cec38f66ac98a1a041e9c`
- **ABI**: `__cdecl`, `void Menu_SyncMultiplayerTransition(uint32_t *state, volatile MenuPersistentSettings *settings)`.
- **Behavior**: One update, not a blocking wait or timeout. Mode 3 receives
  once, sends marker 8 to each slot, then stores 2 in state word 2. The
  independent mode 4 test permits polling and a filtered receive on the
  same call. Marker 6 updates the remapped settings; marker 8 marks ready.
  See the [poll and lobby review](../ports/network-menu.md) for evidence
  and coverage limits.

---

## 2. Menu_Tick

- **RVA**: `0x00002C00` (VA: `0x00402C00`)
- **Size**: 3307 bytes
- **SHA-256**: `c29db725ca57cfbf02a44801ac7313c6af0b9dec036b8b966a583f0520f9115e`
- **ABI**: `__cdecl`, `int32_t Menu_Tick(void)`
- **Behavior**:
  - Reads high-resolution timer via `Timer_GetDeltaTime` / frame timestamps to calculate frame step delta.
  - Updates menu animation clocks (`g_menuStepDeltaTime`, vehicle preview angles, background effects).
  - Handles active transitions (fade-in, fade-out, wave transitions).
  - Queries user input through `Input_PollMenu` to update cursor selections, tab cycling, slider values, and button presses.
  - Plays authentic audio cues on navigation and confirmation events.
  - Handles exit and transition requests by returning state codes to the outer game loop.

## Shared storage used by Menu_Tick

The following 30 labels occupy 190 bytes of the
original loader-zeroed data region. Their VA order, field widths and consumer
operands come from the authenticated PE. Across the original image, 280
HIGHLOW operands point inside these extents. In the pinned build, 286 menu
operands refer to these symbols, including two indexed or boundary operands
outside the six-pointer buffer table. The eight consuming source functions
still have instruction differences. Each instruction RVA below identifies an
original access for which the compiled consumer uses the same instruction mnemonic,
operand widths, access direction and field addend.

| Original VA | Menu symbol | Bytes | Original access (RVA) |
|---|---|---:|---|
| 0x004BE560 | `g_menuTimer560` | 8 | `fld` at 0x2e20 |
| 0x004BE56C | `g_menuCdpClipIndex` | 4 | `mov` at 0x2e8f |
| 0x004BE578 | `g_menuStepDeltaTime` | 8 | `fstp` at 0x2c67 |
| 0x004BE580 | `g_menuPaletteBufferPrimary` | 4 | `mov` at 0x3432 |
| 0x004BE584 | `g_menuAudioVoiceHandle` | 4 | `mov` at 0x2f3e |
| 0x004BE588 | `g_menuTwoPlayerPageTimer` | 4 | `mov` at 0x321a |
| 0x004BE594 | `g_menuSinglePlayerPageTimer` | 4 | `mov` at 0x31f7 |
| 0x004BE598 | `g_menuTimer598` | 8 | `mov` at 0x2f72 |
| 0x004BE5A0 | `g_menuTickResult` | 4 | `mov` at 0x30c4 |
| 0x004BE5A8 | `g_menuTimer5a8` | 8 | `mov` at 0x302f |
| 0x004BE5B8 | `g_menuCdpStream` | 34 | `push` at 0x2e7e |
| 0x004BE5FC | `g_menuCarSlideDirection` | 4 | `mov` at 0x31f1 |
| 0x004BE600 | `g_menuSubState` | 4 | `mov` at 0x29b0 |
| 0x004BE608 | `g_menuCdPollTimer` | 4 | `mov` at 0x32ea |
| 0x004BE62C | `g_menuAppliedCdTrackMode` | 4 | `mov` at 0x3626 |
| 0x004BE720 | `g_menuPaletteBufferSecondary` | 4 | `mov` at 0x342d |
| 0x004BE724 | `g_menuTrackPreviewAnimTimer` | 4 | `mov` at 0x323d |
| 0x004BE72C | `g_menuPresentedFrameCount` | 4 | `mov` at 0x38d3 |
| 0x004BE828 | `g_menuExitRequested` | 4 | `mov` at 0x30ba |
| 0x004BE850 | `g_menuTimer850` | 8 | `mov` at 0x2dce |
| 0x004BE878 | `g_menuTickStepIndex` | 4 | `mov` at 0x2c31 |
| 0x004BE87C | `g_menuCarSelectAnimTimer` | 4 | `mov` at 0x3181 |
| 0x004BE880 | `g_menuCdpFileBuffers` | 24 | `mov` at 0x2ebb |
| 0x004BE8B0 | `g_menuIntroVoiceHandleA` | 4 | `mov` at 0x2f30 |
| 0x004BE8B4 | `g_menuIntroVoiceHandleB` | 4 | `mov` at 0x2f4a |
| 0x004BE8B8 | `g_menuPageBackgroundBuffer` | 4 | `mov` at 0x3555 |
| 0x004BE8BC | `g_menuAppliedCdMusicLevel` | 4 | `mov` at 0x35b5 |
| 0x004BF550 | `g_menuPendingSceneInit` | 4 | `mov` at 0x3728 |
| 0x004BF554 | `g_menuCarBannerDirty` | 4 | `mov` at 0x31d3 |
| 0x004BF564 | `g_menuKeyConflictTimer` | 4 | `mov` at 0x3366 |

Menu_InitAssets clears the individual DWORDs of the timer cells. Menu_Tick
also accesses the same cells as x87 qwords. The packed animation stream
at 0x4BE5B8 spans 34 bytes. Its file pointer, pixel pointer, palette and
current frame are accessed at offsets 0, 4, 16 and 20 in the menu owner.
The six animation buffer pointers begin at 0x4BE880. Menu_Tick loads a
pointer using the scaled index at 0x402EBB and compares the traversal
cursor with the end address 0x4BE898 at 0x40374E. Menu_ProcessPageKey
uses a displacement of 0x4BE87C at 0x409B22 with the index already
advanced by one slot. This is a minus-four addend against the same table.
The DWORD at that displacement also has its own direct accesses, including
the store of one at 0x409E1B. The shared backing retains both addresses.

## Native tick body and coefficient storage

The authenticated Ghidra read covers 833 instructions and the call from
Game_StateDispatcher at 0x41730B. Independent PE decoding covers the full
3,307 bytes. All 34 direct external targets have existing source bindings.
The original branches use the x87 status flags, including comparisons
before a binary64 spill. The input loop walks two joystick records by the
axis-field address. The CDP cleanup uses Crt_Delete for the six file buffers
and ends at the next adjacent state cell. The drawing return updates the
frame counter between saved-register restores.

Complete-owner VC++ 4.2 C trials produced 3,493, 3,527 and 3,520 bytes using
the prior implementation, explicit binary64 coefficient storage, and a
pointer-based controller scan respectively. The symbolic inline body
retains the original x87 and state-update schedule. Its full extent
matches after verified relocations. The original FPO record describes a
16-byte prologue, two local words and four saved registers. The verifier
checks both return paths and the original five linked INT3 bytes
between the tick and Menu_Shutdown.

The tick references 20 of the 21 binary64 cells spanning 0x479060 through
0x479107. A scan of the authenticated HIGHLOW operands finds no references
to these cells from outside the tick. The unreferenced 1079.9 cell at
0x479090 remains in the coefficient span. All 168 bytes are reproduced by
numeric C initializers. The frame and linker checks verify the read-only
storage, full constant bytes and original operand correspondence.

The owner re-emits private labels for eight adjacent menu constants.
Their unchanged binary64 values are identified by complete matching
consumer bytes and original operand sites. The page-frame centisecond
cell follows the original FADD sites documented in the item group
evidence. The new readonly span shifts the compiler section offsets.

| Consumer RVA | Revised labels | Original VAs |
|---|---|---|
| 0x3DF0 | `$T28442`, `$T28444` | 0x479110, 0x479128 |
| 0x4380 | `$T28443` | 0x479140 |
| 0x9FB0 | `$T28490` | 0x479200 |
| 0xC520 | `$T28629`, `$T28630` | 0x479278, 0x479280 |
| 0x115B0 | `$T28579`, `$T28580` | 0x4793A8, 0x4793C0 |
