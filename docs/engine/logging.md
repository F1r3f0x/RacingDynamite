# Ignition (`IGN_WIN.EXE`) Diagnostic Logging & Debug Output

## 1. Centralized Logger (`decomp/src/log.c`)

The authentic Windows executable includes a minimal synchronous logger writing optionally to `stdout` and a disk file (default `"Default.fil"`):

* **Globals:**
  * `g_logFileName[32]` (VA `0x004BAB88`): Active filename, initialized to `"Default.fil"`.
  * `g_logActive` (VA `0x004BAC88`): Master enable flag (`1` after `Log_Init`).
  * `g_logEchoToStdout` (VA `0x004BAC89`): Echoes formatted output via `printf("%s", buf)` + `fflush(stdout)`.
  * `g_logWriteToFile` (VA `0x004BAC8A`): Writes to `g_logFileHandle` (VA `0x0063C688`) + `fflush`.
  * `g_logStringFormat` (VA `0x004920E8`): `"%s"`.
* **Functions:**
  * `Log_SetFileName(const char *filename)` (VA `0x0045B520`): `strcpy` into `g_logFileName`.
  * `Log_Init(void)` (VA `0x0045B550`): Enables `g_logActive = 1`; opens `g_logFileName` in write mode if `g_logWriteToFile == 1`.
  * `Log_Shutdown(void)` (VA `0x0045B590`): Clears `g_logActive = 0` and closes `g_logFileHandle` if open.
  * `Log_Printf(const char *format, ...)` (VA `0x0045B5C0`): Formats into a 200-byte stack buffer via `vsprintf`, echoes to `stdout` if enabled, lazily opens `g_logFileName` if needed, writes, and immediately calls `fflush()`.

Asset loaders (`Race_LoadTrackAssets`, `Race_LoadTrackPlacements`, `Race_LoadMeshFiles`, `Race_LoadTexturePages`, `Race_InitSoundSystem`, `Race_SaveGhostAndStandings`) emit plain-text error messages through `Log_Printf` immediately before calling `exit(1)`.

---

## 2. In-Race Debug Coordinate Overlay (`Race_DrawDebugCoords`, VA `0x0043EC70`)

When `g_ShowDebugCoords` (VA `0x004949BC`) is enabled during a race, `Race_DrawDebugCoords` ([`decomp/src/race.c`](../../decomp/src/race.c)) renders live camera position, angles, speed, and vehicle state directly into the 8-bit framebuffer using `Menu_DrawHUDText` (VA `0x004133D0`) and the loaded `FONTS/IGNITION.FNT` bitmap font (`g_pHudFontData`, VA `0x00525E58`). See [lft.md](../formats/lft.md#2-windows-ignitionfnt-layout) and [windows_menu_debug_and_hud.md](../ghidra/windows_menu_debug_and_hud.md).

---

## 3. AI Spline Dump (`Menu_DumpAISplineLists`, VA `0x004161C0`)

[`decomp/src/menu.c`](../../decomp/src/menu.c#L4353) retains a diagnostic helper that writes `ailists.txt` listing every road section's `g_pTrackSplinePointers[i]` chain and node types. See [misc_formats.md](../formats/misc_formats.md).
