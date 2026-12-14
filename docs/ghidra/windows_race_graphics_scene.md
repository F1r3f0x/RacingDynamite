# Windows Authentic Race: Graphics Scene & Player Viewports Initialization

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains the race graphics scene and viewport setup routine in `.text`:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Race_InitGraphicsScene` | `0x3E2A0` / `0x0043E2A0` | 1015 bytes | `(1015, 1, 0, 5135)` | `1237104055161942109a122f87c7b33d0251e09753c63dedf30729b2ac664b6f` |

The routine has 1 local dword allocated on stack (`sub esp, 4`), omits frame pointer (`fUseBP = 0`), preserves registers `ebx`, `esi`, `edi`, `ebp`, and takes zero parameters on stack (`__cdecl void(void)`).

## 2. Disassembly & Algorithmic Breakdown

### 2.1 Viewport Scaling & Projection Dimensions

1. Screen size factor resolution:
   - Indexes `g_viewportScreenScaleTable[4]` at `0x004949F0`:
     - Index 0: `{1.0, 1.0}`
     - Index 1: `{0.8, 1.0}`
     - Index 2: `{0.6, 1.0}`
     - Index 3: `{0.5, 0.83}`
   - If `g_IsSplitScreen && g_SplitScreenMode != 1` (side-by-side views):
     - `g_CameraViewportWidth = (int32_t)(g_gameWidth553000 * g_viewportScreenScaleTable[g_ScreenSizeSetting].x * 0.5)`
   - Else:
     - `g_CameraViewportWidth = (int32_t)(g_gameWidth553000 * g_viewportScreenScaleTable[g_ScreenSizeSetting].x)`
   - `g_CameraViewportHeight = (int32_t)(g_gameHeight563C10 * g_viewportScreenScaleTable[g_ScreenSizeSetting].y)`

2. Projection dimensions:
   - `g_raceProjectionWidth552D80 = (int32_t)(g_gameWidth553000 * 204.796875)`
   - `g_raceProjectionHeight552F5C = (int32_t)(g_gameHeight563C10 * 327.675)`

### 2.2 Player Viewport Rectangle Layout

1. Single-player mode (`!g_IsSplitScreen || g_SplitScreenMode == 1`):
   - For each active racer `i` from `0` to `g_NumRacers - 1`:
     - `player = g_pGamePlayers + i * 0x4C`
     - `player.view_left   = (g_gameWidth553000 / 2) - (g_CameraViewportWidth / 2)`
     - `player.view_top    = (g_gameHeight563C10 / 2) - (g_CameraViewportHeight / 2)`
     - `player.view_right  = (g_gameWidth553000 / 2) + (g_CameraViewportWidth / 2)`
     - `player.view_bottom = (g_gameHeight563C10 / 2) + (g_CameraViewportHeight / 2)`

2. Split-screen mode (`g_IsSplitScreen && g_SplitScreenMode != 1`):
   - For each active racer `i` from `0` to `g_NumRacers - 1`:
     - `player = g_pGamePlayers + i * 0x4C`
     - `player.view_left   = ((g_gameWidth553000 / 4) * 3) - (g_CameraViewportWidth / 2) + 1`
     - `player.view_top    = (g_gameHeight563C10 / 2) - (g_CameraViewportHeight / 2)`
     - `player.view_right  = ((g_gameWidth553000 / 4) * 3) + (g_CameraViewportWidth / 2)`
     - `player.view_bottom = (g_gameHeight563C10 / 2) + (g_CameraViewportHeight / 2)`
     - Synchronizes camera/vehicle parameters from vehicle 0 (`g_pVehicleConfigs` stride `0xC8`):
       - `config[i].offset_0x58 = config[0].offset_0x58`
       - `config[i].offset_0x5C = config[0].offset_0x5C`
       - `config[i].offset_0x64 = config[0].offset_0x64`
       - `config[i].offset_0x60 = config[0].offset_0x60`
   - Configures Player 1 (`g_pGamePlayers + 0x4C`):
     - `player1.view_left   = (g_gameWidth553000 / 4) - (g_CameraViewportWidth / 2)`
     - `player1.view_top    = (g_gameHeight563C10 / 2) - (g_CameraViewportHeight / 2)`
     - `player1.view_right  = (g_gameWidth553000 / 4) + (g_CameraViewportWidth / 2) - 1`
     - `player1.view_bottom = (g_gameHeight563C10 / 2) + (g_CameraViewportHeight / 2)`

### 2.3 Camera Viewport & Lisa Rasterizer Setup

1. Calls `Lisa_SetCameraViewport(w, h)` where:
   - `w = (g_IsSplitScreen && g_SplitScreenMode != 1) ? (g_gameWidth553000 / 2) : g_gameWidth553000`
   - `h = g_gameHeight563C10`
2. Populates 32-byte Lisa render packet clipping bounds:
   - `g_menuRenderPacket498740 = 0`
   - `g_menuRenderPacket498744 = 0`
   - `g_menuRenderPacket498748 = g_gameWidth553000 - 1`
   - `g_menuRenderPacket49874c = g_gameHeight563C10 - 1`
3. Primary rasterizer initialization:
   - Dispatches `Lisa_InitRasterizerBridge(g_gameWidth553000, g_gameHeight563C10, 0)`
   - On error (< 0): `Log_Printf("Error while initializing lisaGM\n"); exit(1);`
4. Binds active command and surface buffers to the Lisa context:
   - `g_menuRenderPacket498730 = (int32_t)(uintptr_t)g_lisaDrawCommands`
   - `g_menuRenderPacket49873c = g_pActiveTAB`
   - `g_menuRenderPacket498734 = (int32_t)(uintptr_t)g_gameSurfaceBuffer563DB0`
   - `g_menuRenderPacket498738 = (int32_t)(uintptr_t)g_gameSurfaceBuffer563DB0`
5. Dispatches command reset:
   - `Race_SceneReset()`
6. Secondary rasterizer re-initialization:
   - Dispatches `Lisa_InitRasterizerBridge(g_gameWidth553000, g_gameHeight563C10, 0)`
   - On error (< 0): `Log_Printf("Error while initializing lisaGM\n"); exit(1);`
7. Computes fixed-point projection scale multipliers:
   - `g_raceProjectionScaleX498478 = g_raceProjectionWidth552D80 * 500`
   - `g_raceProjectionScaleY49847C = g_raceProjectionHeight552F5C * 500`

## 3. Callers

The calls at `0x421070` and `0x4210e1` come from the screen size keys in
[Input_ProcessRaceHotkeys](../../decomp/src/input.c). The call at `0x43e287`
comes after surface setup in [Race_ConfigureScreenResolution](windows_race_resolution.md).

## 4. Reviewed Windows behavior

At the 0.6 setting, multiplying a width of 320 by the stored binary64
value gives a product just below 192 when computed with extended x87
precision. Truncating directly gives 191, or 95 for the split width.
Spilling that product to binary64 first changed these results in a C trial.
The [scene comparison](../../tests/race_viewport/scene.py) checks this case
with control word `0x037f`, other rounding modes and all four scale pairs.

Split mode writes the second player slot even for a nonpositive racer
count. Each racer gets a copy of the first configuration's distances and
binary64 parameter. The copy writes the high word before the low word.
The second rasterizer call uses the dimensions after scene reset. The final
projection scales wrap at 32 bits. A negative bridge result would log an
error and exit with status one. The [current bridge](../../decomp/src/lisa3d.c)
returns one unconditionally, so the tests inject the negative responses.

The [C owner](../../decomp/src/race.c) uses the factors at `0x47a848`
and the writable pairs described below. Differential coverage includes
redirected records, resized surfaces, invalid buffers and observable call
order. The [native test](../../tests/race_viewport/caller.c) takes the
existing-dimensions path through resolution setup, calls the real camera
and rasterizer functions, and checks the viewport and clipping bounds.
It does not create a physical display or validate a split-screen race.
See the [scene review](../../tracking/behavior/0x3e2a0.json) and
[camera review](../../tracking/behavior/0x471e0.json).

### Writable viewport scales and adjacent directory records

The original stores the four 16-byte scale pairs in writable .data at VA
4949F0. HIGHLOW operands at RVAs 3E2CC and 3E2E9 address the first X
field, and 3E2FF addresses the first Y field, eight bytes later. The
directory prefixes start at 494A30 and the eleven car names at 494A70.
The production link checks this complete 227-byte span and the twenty
relocated operands in its five consumers.

In the race object the lap formatter at RVA 407C0 uses two binary64
constants. Its operand offsets 06 and 46 refer to original VAs 47A950
and 47A958. Both rebuilt relocations have zero addends and the respective
little-endian values are 11 11 11 11 11 11 91 3F and 00 00 00 00 00 00 59 40.
