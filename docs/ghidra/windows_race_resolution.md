# Windows Authentic Race: In-Race Screen Resolution Configuration

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains the in-race resolution configuration routine in `.text`:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Race_ConfigureScreenResolution` | `0x3DEA0` / `0x0043DEA0` | 1021 bytes | `(1021, 1, 0, 5135)` | `f25471b9ac8afed02e38c8a081182f3b0f3aa2b3e5f55672fa25ff17e2ebbc48` |

The routine has 1 local dword allocated on stack (`sub esp, 4`), omits frame pointer (`fUseBP = 0`), preserves registers `ebx`, `esi`, `edi`, `ebp`, takes zero parameters on stack (`__cdecl int32_t(void)`), and returns 0.

## 2. Disassembly & Algorithmic Breakdown

### 2.1 Mode Branching & DirectDraw Surface Rebuild

The function switches on `g_gameResolutionMode` (`0x00552FC0`):

1. **Mode 0: 320x200 (Preset 0)**:
   - Sets DirectDraw surface descriptors:
     - `g_nativeSurfaceWidth  = 320` (`0x004BA6E0`)
     - `g_nativeSurfaceHeight = 200` (`0x004BA6E4`)
     - `g_nativeSurfaceBitDepth = 8` (`0x004BA6E8`)
     - `g_nativeBackbufferCount = 1` (`0x004BA6EC`)
   - Dispatches `Gfx_Rebuild()` (`0x00456BE0`).
   - If rebuilding fails (returns 0):
     - Formats error: `sprintf(g_gameErrorMessage, "Cannot use this graphics mode.\n")`
     - Sets failure flag: `g_gameGraphicsInitErrorFlag = 1` (`0x0054F970`)
     - Returns 0.
   - If rebuilding succeeds:
     - Updates internal raster dimensions:
       - `g_gameWidth553000  = 320`
       - `g_gameHeight563C10 = 200`
     - Iterates through active racers `i` from `0` to `g_NumRacers - 1`:
       - `config = g_pVehicleConfigs + i * 200`
       - `*(int32_t *)(config + 0x58) = 200`
       - `*(int32_t *)(config + 0x5C) = 164`
       - `*(int32_t *)(config + 0x60) = 0`
       - `*(float *)(config + 0x64) = 25.0f` (`0x40390000`)
     - Invokes `Race_RestorePalette()` (`0x00441360`).
     - Checks active weather conditions:
       - If `g_WeatherActive[0] == 1 && !g_IsSplitScreen && g_WeatherViewportCount == 1 && g_WeatherType == 1`:
         - `val = ((const int32_t *)g_pRainMesh_P2)[1]`
         - `factor = (double)(val / 2) * 0.02 * 0.5`
         - `faded = Race_FadePalette(g_pTrackCOL + 8, 34, 34, 49, factor, NULL)`
         - `Gfx_SetPaletteNative(faded)`

2. **Mode 1: 640x480 (Preset 1)**:
   - Sets DirectDraw surface descriptors:
     - `g_nativeSurfaceWidth  = 640`
     - `g_nativeSurfaceHeight = 480`
     - `g_nativeSurfaceBitDepth = 8`
     - `g_nativeBackbufferCount = 1`
   - Dispatches `Gfx_Rebuild()`.
   - If rebuilding fails:
     - `sprintf(g_gameErrorMessage, "Cannot use this graphics mode.\n")`
     - `g_gameGraphicsInitErrorFlag = 1`
     - Returns 0.
   - If rebuilding succeeds:
     - Updates internal raster dimensions:
       - `g_gameWidth553000  = 640`
       - `g_gameHeight563C10 = 480`
     - Iterates through active racers `i` from `0` to `g_NumRacers - 1`:
       - `config = g_pVehicleConfigs + i * 200`
       - `*(int32_t *)(config + 0x58) = 425`
       - `*(int32_t *)(config + 0x5C) = 425`
       - `*(int32_t *)(config + 0x60) = 0`
       - `*(float *)(config + 0x64) = 10.0f` (`0x40240000`)
     - Invokes `Race_RestorePalette()`.
     - Executes identical weather palette fade evaluation.

3. **Mode 2: 800x600 (Preset 2)**:
   - Sets DirectDraw surface descriptors:
     - `g_nativeSurfaceWidth  = 800`
     - `g_nativeSurfaceHeight = 600`
     - `g_nativeSurfaceBitDepth = 8`
     - `g_nativeBackbufferCount = 1`
   - Dispatches `Gfx_Rebuild()`.
   - If rebuilding fails:
     - `sprintf(g_gameErrorMessage, "Cannot use this graphics mode.\n")`
     - `g_gameGraphicsInitErrorFlag = 1`
     - Returns 0.
   - If rebuilding succeeds:
     - Updates internal raster dimensions:
       - `g_gameWidth553000  = 800`
       - `g_gameHeight563C10 = 600`
     - Iterates through active racers `i` from `0` to `g_NumRacers - 1`:
       - `config = g_pVehicleConfigs + i * 200`
       - `*(int32_t *)(config + 0x58) = 550`
       - `*(int32_t *)(config + 0x5C) = 550`
       - `*(int32_t *)(config + 0x60) = 0`
       - `*(float *)(config + 0x64) = 10.0f` (`0x40240000`)
     - Invokes `Race_RestorePalette()`.
     - Executes identical weather palette fade evaluation.

### 2.2 Surface Pipeline Configuration & Reinitialization

Following the mode branch (or if `g_gameResolutionMode` was invalid / unhandled):
1. Configures the rendering target surface:
   - `Gfx_ConfigureDispatch(g_gameSurfaceBuffer563DB0, g_gameWidth553000, g_gameWidth553000, g_gameHeight563C10, 8)`
2. Zero-initializes the software backbuffer:
   - `total_pixels = g_gameWidth553000 * g_gameHeight563C10`
   - If `total_pixels > 0`: `memset(g_gameSurfaceBuffer563DB0, 0, total_pixels)`
3. Re-initializes 3D viewports and rasterizer context:
   - `Race_InitGraphicsScene()` (`0x0043E2A0`)
4. Samples timer delta:
   - `Timer_GetDeltaTime()` (`0x00420C00`), discarding the return value.
5. Returns 0.

## 3. Callers & Usage

- `0x00418CF8`: During overall graphics system initialization.
- `0x00420E1E`: During race session startup.
- `0x00420FC7` & `0x00421012`: In `Input_ProcessRaceHotkeys` when player presses resolution switch hotkeys.
- `0x00438A7E`: In race loop update handler.

## 4. Verification Plan

1. Declare `Race_ConfigureScreenResolution(void)` and weather globals in `decomp/include/race.h`.
2. Implement exact C89 logic in `decomp/src/race.c`.
3. Export `Race_ConfigureScreenResolution` and new globals in `tools/build_decomp.py` and `tools/verify_matching.py`.
4. Extend `tools/verify_race.py` with 50+ differential Unicorn emulation trials against authentic `IGN_WIN.EXE`:
   - Modes 0, 1, 2, and invalid modes.
   - Rebuild success and failure branches.
   - Weather active and inactive branches.
   - Racer count variations (0, 1, 2, 6, 8).
   - Full surface dimensions, camera parameters, and register preservation verification.
5. Update `database/decomp.db` and synchronize outputs.
