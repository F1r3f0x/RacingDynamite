# Ignition (1997) Engine Architecture & Subsystems

## 1. Subsystem Architecture Overview

**Racing Dynamite** is a **pure C port of the Windows executable `IGN_WIN.EXE`** (image base `0x00400000`, compiled with pinned VC4.2 `/TC /O2`). The active build comprises **69 C modules** declared in [`decomp/modules.json`](../../decomp/modules.json), preserving original Windows DirectX 3/5 and Win32/MCI interfaces. (Five unlinked DOS reference files — `fx.c`, `geputget.c`, `getsurf.c`, `globals.c`, and `main.c` — remain outside `decomp/modules.json`.)

```text
+-----------------------------------------------------------------------------------+
|                        Racing Dynamite (IGN_WIN.EXE Port)                         |
+-----------------------------------------------------------------------------------+
|  [Platform, Win32 & DirectDraw Layer (platform.c, surface.c, screenshot.c)]       |
|  - Win32 window procedure, message loop, display-mode transitions                 |
|  - DirectDraw 8-bit paletted surfaces (primary + type-1 + type-2 banks)           |
|  - QueryPerformanceCounter / timeGetTime frame delta timer                        |
|  - DirectInput keyboard, joystick (joystick.c), DirectPlay 2a (network*.c)        |
+-----------------------------------------------------------------------------------+
|  [Core State Machine & Menu Frontend (game_state.c, menu.c)]                      |
|  - App_FrameTick (0x00412230) / Game_StateDispatcher (0x004172B0)                 |
|  - CD prompt -> Menu (145 pages, 6 languages, .CDP, .PFM/.PSQ) -> Load -> Race    |
|  - Persistent 1,431-byte ign_win.btz settings & track records                     |
+-----------------------------------------------------------------------------------+
|  [Race Simulation & Vehicle Physics (race*.c, menu.c)]                            |
|  - Precomputed .SRF spatial raycasting (Menu_LoadSpatialGrid / Menu_Raycast*)     |
|  - 4-wheel suspension, powertrain/torque, collision coordinator, wreck & ghost      |
|  - AI spline pursuit (race_ai_setup.c, race_ai_control.c, track_spline_load.c)    |
+-----------------------------------------------------------------------------------+
|  [Lisa3D Software Rasterizer (lisa3d.c, renderer.c, color.c)]                     |
|  - 6,000-entry painter's depth-bucket command sorter (no per-pixel Z-buffer)      |
|  - Sequential 64 KB 256×256 .TEX pages, 64 KB .TAB shading, 64 KB .SHD blending   |
|  - Scenery animation (.POS) and 256×256 cylindrical horizon panorama (.PAN)       |
+-----------------------------------------------------------------------------------+
|  [Audio & Red Book CD-DA (audio.c, audio_voice_mixer.c, race_sound_init.c)]        |
|  - DirectSound output + 256-slot SoundVoicePool fixed-point software mixer        |
|  - ENGINE.INF dual-sample pitch/volume crossfade (Race_UpdateEngineVoice)         |
|  - .WAV / .PAT / .XI / .RW8 banks + MCI Red Book CD-DA tracks                     |
+-----------------------------------------------------------------------------------+
|  [Memory, Logging & Graphics Resource Library (mem.c, log.c, graphics_*.c)]       |
|  - 256-pool MemPool arena allocator (64 pages × 64 blocks × 16 records)           |
|  - Default.fil / stdout logger (Log_Printf) + debug coordinate overlay            |
|  - Sprite storage, .LFT v100 fonts, text / binary Format 3 / .3DS mesh importers  |
+-----------------------------------------------------------------------------------+
```

---

## 2. Coordinate System Conventions

* **Right-handed Cartesian world space:**
  * **X (East / West):** Horizontal axis across the track terrain.
  * **Y (Elevation):** Vertical axis (note some internal mesh vertices use inverted Y relative to world-up).
  * **Z (North / South):** Horizontal depth axis.
* **Spatial grid centering (`+25,600` / `0x6400`):** When placing `.PLC` objects, building `.TRI` splines, and querying `.SRF` cells (`512`-unit cells across a `101 × 101` stride), the engine adds **`+25,600` (`50 × 512`)** to X and Z to place coordinates inside `[0, 51200]`.
* **Angles:** Runtime vehicle physics stores radians (`yaw`, `pitch`, `roll`); `.POS` keyframes and `LisaObjectDescriptor` rotations store signed integers in **tenths of a degree** (`0..3599`).

---

## 3. Memory Model & Arena Allocation (`decomp/src/mem.c`)

`mem.c` manages up to **256 named pools** (`g_memPools[256]`, each a 320-byte `MemPool` holding up to 64 pages × 64 blocks × 16 records):

1. **System & Graphics Resources:** Created during `Mem_InitSystem` / `Platform_InitResources` (`SYS.COL`, `N_SYSGFX.PIC`, `N_SYSG_2.PIC`, system fonts).
2. **Menu / `"Script Player"` Pool:** Holds `.PFM`/`.PSQ` expanded templates, `MENUBKG.DAT`, `MENUCAR.*`, and `.CDP` buffers.
3. **Race Memory Pool (`g_raceMemoryPool`, VA `0x0055307C`):** Allocated fresh per race and destroyed on teardown (`race_teardown.c`). Holds `.COL`, `.PAN` (64 KB aligned), `.SHD` (64 KB aligned), `.TAB` (256 B aligned), `.PLC`, `.MSH`, `.TEX` (rounded 64 KB pages), `.POS`, racer/camera/player arrays, and checkpoint/scenery records.
4. **Lisa3D Buffers:** 6,000 depth-bucket pointers (`g_lisaDepthBuckets` at `0x0063B5E8`), 42-byte `LisaSpatialObject` array (`g_lisaSpatialObjects`), and draw command queue (`g_lisaDrawCommands`).

---

## 4. Frame Timing & Simulation Loop

* **Windows frame timer (`QueryPerformanceCounter` / `timeGetTime`):** Independent tick reads drive frame delta and elapsed race clock, with x87 threshold/cap logic verified in [windows_timer_get_delta_time.md](../ghidra/windows_timer_get_delta_time.md).
* **Race simulation:** `Game_StateDispatcher` (`0x004172B0`) polls input, updates race physics (`race_physics_tick.c`), AI (`race_ai_control.c`), scenery animations (`pos_animation.c`), engine/surface audio (`race.c`), cameras, and Lisa3D scene/HUD rendering, then presents the 8-bit framebuffer via DirectDraw (`surface.c`).
