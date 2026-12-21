# Ignition Game Loop & State Machine (`IGN_WIN.EXE`)

## 1. Top-Level Entry & Execution Flow

The Windows executable initializes CRT startup and enters `WinMain` (`0x004120A0`) in [`decomp/src/platform.c`](../../decomp/src/platform.c) and [`decomp/src/game_state.c`](../../decomp/src/game_state.c):

```text
+-------------------------------------------------------------+
|                     WinMain (0x004120A0)                    |
| - Registers window class and creates main Win32 window      |
| - Queries performance timer (QueryPerformanceFrequency)     |
| - Initializes DirectDraw, DirectInput, sound & resources    |
+-------------------------------------------------------------+
                               |
                               v
               +-------------------------------+
               |     Win32 Message / Tick      |
               |   PeekMessage / Dispatch      |
               +-------------------------------+
                               |
                               v
+-------------------------------------------------------------+
|                App_FrameTick (0x00412230)                   |
| - g_nativeStage == 0: Game_Init (0x00417270) -> stage 1     |
| - g_nativeStage == 1: Game_StateDispatcher (0x004172B0)     |
| - g_nativeStage == 2: Game_CleanupResources (0x00417E90)    |
+-------------------------------------------------------------+
```

Verified Windows behaviors:

* During Game Init, Windows builds the shared color lookup and tries 640×480×8 followed by 320×200×8 before creating the system sprites. Either failed rebuild sets `g_gameGraphicsInitErrorFlag` and exits with status zero. [Startup resource order](../ghidra/windows_platform_init_resources.md#reviewed-c-behavior)
* In the CD prompt state, the dispatcher draws the localized prompt before polling the keyboard. Return rechecks the disc, and Escape can cancel that transition in the same frame. [CD prompt order](../ghidra/windows_game_process_cd_prompt.md#reviewed-windows-behavior)
* During a race, the dispatcher samples the frame timer before polling input. The timer uses separate tick reads for the frame delta and race clock. [Frame timer behavior](../ghidra/windows_timer_get_delta_time.md#reviewed-c-behavior)
* The race dispatcher checks for multiplayer host/player events before and after exchanging race state. [Multiplayer notification order](../ghidra/windows_game_network_events.md#reviewed-c-behavior)

---

## 2. Primary State Flags (`Game_StateDispatcher`, VA `0x004172B0`)

| Variable | VA | Description |
| :--- | :--- | :--- |
| `g_nativeStage` | `0x00493734` | Master app stage (`0` = Init, `1` = Active, `2` = Exit/Shutdown). |
| `g_gameMainState` | `0x00639394` | Startup dispatch (`2` = CD prompt, `1` = init menus, `0` = normal dispatch). |
| `g_gameMenuState` | `0x00563C3C` | `1` when interactive menu loop (`Menu_Tick`, `0x00402C00`) runs. |
| `g_gameMenuSelected` | `0x00563D9C` | `1` when a menu transition/selection callback fires. |
| `g_gameRaceLoadStage` | `0x00553290` | Race loading sequence (`1` → `2` → `3` → `0`). |
| `g_gameInRace` | `0x00525E5C` | `1` during active race simulation and 3D rendering. |
| `g_raceNetworkState[3]` | `0x00552F10` | `[0]` = `g_MultiplayerMode`, `[2]` = `g_raceActivePhase` (barrier transitions `1..4`; see [menu-ready.md](../ports/menu-ready.md)). |

---

## 3. State Machine Transitions

```text
[Start Engine]
      |
      v
g_nativeStage = 0       --> Game_Init (0x00417270) sets g_gameMainState = 2
      |
      v
g_gameMainState = 2     --> Game_ProcessCDPrompt() checks CD presence
      |
      v
g_gameMainState = 1     --> Menu_InitMenuData (0x004029A0) sets g_gameMenuState = 1
      |
      v
g_gameMenuState = 1     --> Menu_Tick (0x00402C00): intro .CDP clips, 3D preview, UI
      |
      |-- (Start race / multiplayer barrier phase 2 -> 3 -> 4)
      v
g_gameRaceLoadStage = 1 --> Race_LoadStage1 (0x00418B70): ign_win.btz, pool, track assets
      |
      v
g_gameRaceLoadStage = 2 --> Race_LoadStage2 (0x00418BE0): segment flags, scene, sound init
      |
      v
g_gameRaceLoadStage = 3 --> Race_LoadStage3 (0x00418C40): .SRF grid, .POS prep, state reset
      |
      v
g_gameInRace = 1        --> Active race frame:
                            1. Timer delta + keyboard/joystick/network poll
                            2. Physics tick, wheel raycast, collisions, AI
                            3. Pos animations, camera update, engine/surface audio
                            4. Lisa3D scene + HUD + DirectDraw present
```

---

## 4. Data-Driven Menu Architecture (`Menu_InitConfiguration`, VA `0x00404A60`)

Rather than a hardcoded C enum, the Windows frontend populates typed configuration pools across **6 languages** (`EN`, `DE`, `IT`, `ES`, `SE`, `FR`, selected by `g_gameLanguageId` at `ign_win.btz` `+0x593`):

* **145** unique pages (24 B each), **505** selection items (28 B), **108** key/name editors (22 B), and **2,052** visual records (24 B).
* **6 × 128** page pointer tables, **6 × 25** localized item lists, and **25 × 16** signed-word route pairs.
* Runtime navigation uses paired history writes and route callbacks (see [windows_menu_page_transitions.md](../ghidra/windows_menu_page_transitions.md), [windows_menu_configuration.md](../ghidra/windows_menu_configuration.md), and [windows_menu_restore_settings.md](../ghidra/windows_menu_restore_settings.md)).
* Multiplayer sessions step through `Menu_NetworkLobbyTick` (`0x0040CEC0`), `Menu_SyncMultiplayerTransition` (`0x0040D200`), `Menu_WaitForLoadReady` (`0x0040D3D0`), and `Menu_WaitForStartReady` (`0x0040D5C0`).
