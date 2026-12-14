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

The function makes three successive comparisons against `g_gameResolutionMode` (`0x00552FC0`):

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
       - A binary64 value of 25.0 at `+0x60`, written as low word zero then high word `0x40390000`.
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
       - A binary64 value of 10.0 at `+0x60`, written as low word zero then high word `0x40240000`.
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
       - A binary64 value of 10.0 at `+0x60`, written as low word zero then high word `0x40240000`.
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

- `0x00418CF8`: From `Race_LoadStage3`.
- `0x00420E1E`: From the split-screen finish path of `sub_00420D10`.
- `0x00420FC7` & `0x00421012`: In `Input_ProcessRaceHotkeys` when player presses resolution switch hotkeys.
- `0x00438A7E`: In race loop update handler.

## 4. Reviewed Windows behavior

The [C loop in race.c](../../decomp/src/race.c) reads the mode afresh
for 320×200, 640×480 and 800×600, in that order. A callback selecting a
later mode can trigger another rebuild immediately. A failure stops the
sequence, sets the error flag and returns zero, just like the success
return value. Success leaves the old error flag alone.

Each racer has a 200-byte configuration. The three destinations use fresh
base reads and the loop reads the count again after each record. The two
words at offsets 96 and 100 form one double. The high word alone is not
a single-precision 25 or 10. The rain factor uses signed division by two
toward zero, then separate multiplications by 0.02 and 0.5 from the
original pair at `0x47a830`. The [palette notes](windows_race_fade_palette.md)
cover the channel conversion. After dispatch, the game rereads the dimensions.
It clears only when the low 32 bits of their product are positive as a
signed integer. It still initializes the scene and samples the timer if
the clear is skipped.

The [differential tests](../../tests/race_palette/contract.py) replace
services at their call boundaries. They check ordered changes, failed
rebuilds, unknown modes, pointer redirection, signed rain inputs, x87
control words, full clears and short tails. The
[native hotkey driver](../../tests/race_palette/caller.c) presses the
decrease key in the keyboard state. It exercises all three modes by
advancing the setting in the rain palette callback, checks two racer
records and both uploads in each mode, then stops at graphics dispatch.
It does not exercise a physical mode switch, hardware failure or the
subsequent rasterizer setup. See the [review](../../tracking/behavior/0x3dea0.json).
