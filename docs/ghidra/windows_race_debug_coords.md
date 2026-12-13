# Windows Authentic Race: Camera Coordinates & Heading Angle Debug HUD Overlay

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains the in-race camera coordinates and angle debug HUD text overlay routine in `.text`:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Race_DrawDebugCoords` | `0x3EC70` / `0x0043EC70` | 374 bytes | `(374, 8, 0, 8)` | `6b02fe48b3805744b7cb7ab24a3869aad9eddc757d9fee0b24639671bc07a53c` |

The routine allocates 8 local dwords on stack (`sub esp, 0x20` for a 32-byte string buffer), takes 0 arguments (`void`), preserves caller registers (no callee-saved register pushes), and returns `void`.

## 2. Disassembly & Algorithmic Breakdown

### 2.1 Debug Toggle Check

1. Checks debug overlay toggle:
   - `if (!g_ShowDebugCoords) return;` (`0x004949BC`)
   - When the flag is zero, returns immediately without modifying state or rendering text.

### 2.2 Text Formatting and HUD Blit Sequence

When enabled, formats and renders 5 lines of debug overlay text using `sprintf` and `Menu_DrawHUDText` (`0x004133D0`):

1. **Camera X Position**:
   - `sprintf(buf, "X %.0f", g_CameraPosX)` (format string at `0x00499688`, value at `0x005532C0`)
   - `Menu_DrawHUDText(0, 0, buf, g_gameSurfaceBuffer563DB0, g_gameWidth553000, g_pHudFontData525E58, 20)`
2. **Camera Y Position**:
   - `sprintf(buf, "Y %.0f", g_CameraPosY)` (format string at `0x00499680`, value at `0x005532B8`)
   - `Menu_DrawHUDText(0, 10, buf, g_gameSurfaceBuffer563DB0, g_gameWidth553000, g_pHudFontData525E58, 20)`
3. **Camera Z Position**:
   - `sprintf(buf, "Z %.0f", g_CameraPosZ)` (format string at `0x00499678`, value at `0x00553288`)
   - `Menu_DrawHUDText(0, 20, buf, g_gameSurfaceBuffer563DB0, g_gameWidth553000, g_pHudFontData525E58, 20)`
4. **Camera X Angle (Pitch/Yaw)**:
   - `sprintf(buf, "X VIN %.2f", g_CameraAngleX)` (format string at `0x0049966C`, value at `0x006192F8`)
   - `Menu_DrawHUDText(0, 30, buf, g_gameSurfaceBuffer563DB0, g_gameWidth553000, g_pHudFontData525E58, 20)`
5. **Camera Y Angle (Roll/Yaw)**:
   - `sprintf(buf, "Y VIN %.2f", g_CameraAngleY)` (format string at `0x00499660`, value at `0x00619318`)
   - `Menu_DrawHUDText(0, 40, buf, g_gameSurfaceBuffer563DB0, g_gameWidth553000, g_pHudFontData525E58, 20)`

All five invocations render with:
- X coordinate `0`
- Y coordinates stepped by 10 (`0`, `10`, `20`, `30`, `40`)
- Primary backbuffer `g_gameSurfaceBuffer563DB0` (`0x00563DB0`)
- Pitch `g_gameWidth553000` (`0x00553000`)
- Font buffer `g_pHudFontData525E58` (`0x00525E58`, loaded from `FONTS\IGNITION.FNT`)
- Font palette color offset `20` (`0x14`)

## 3. Verification Plan

1. Declare `Race_DrawDebugCoords` and associated globals in `decomp/include/race.h`.
2. Implement exact C89 logic in `decomp/src/race.c`.
3. Export `Race_DrawDebugCoords` in `tools/build_decomp.py` and `tools/verify_matching.py`.
4. Run 50 differential Unicorn emulation trials in `tools/verify_race.py`:
   - Inactive trials (`g_ShowDebugCoords == 0`): verify zero calls to `sprintf` and `Menu_DrawHUDText`.
   - Active trials (`g_ShowDebugCoords != 0`): verify exact 5-line string formatting, numerical parameters, screen coordinates, font buffer and color offset.
   - Verification of caller registers `ebx`, `esi`, `edi`, `ebp`.
5. Record metadata in `database/decomp.db` and synchronize outputs via `tools/workflow.py complete`.
