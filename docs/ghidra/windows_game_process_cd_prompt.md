# Game_ProcessCDPrompt (0x004182D0)

## Provenance and extent

- Target: `Ignition/Ignition/IGN_WIN.EXE`, local SHA-256
  `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
- Ghidra function: `sub_004182D0` / `Game_ProcessCDPrompt` at VA `0x004182D0`, RVA `0x182D0`.
- Complete FPO body: 496 bytes, VA interval `0x004182D0` through
  `0x004184BF` inclusive; FPO record `(496, 14, 0, 276)`.
- SHA-256 of the complete locally extracted extent:
  `cd2480c7806d2e4690462a0728210267791d06a8d01446acb90a737d3300e389`.
- ABI signature: `void __cdecl Game_ProcessCDPrompt(void)`.
- Module ownership: `platform` (`decomp/src/platform.c`, `decomp/include/platform.h`).

## Behavioral analysis and call sites

`Game_ProcessCDPrompt` is called by `Game_StateDispatcher` (VA `0x004172B0`)
when `g_gameMainState == 2` (initial CD check stage).

The routine performs:
1. Copies `g_pGameColorLookup` (`0x00525E64`) into `g_spriteRenderLookup` (`0x0063F2D8`).
2. Configures font center alignment (`g_fonts[g_SystemFonts[6]].alignment = 1`).
3. Formats and renders the two-line localized CD insertion prompt strings
   at `0x00495990` (`50` bytes per line, indexed by `g_gameLanguageId` `0..5`):
   - Line 1 centered at `(x = 0.5 * width, y = 0.45 * height)`
   - Line 2 centered at `(x = 0.5 * width, y = 0.55 * height)`
4. Restores font alignment (`alignment = 0`).
5. Calls `Race_PresentScreen` (`0x00446410`) and `Input_PollNative` (`0x00455EF0`).
6. Polls keyboard:
   - If Return key (`0x1C`) is held (`Input_ReadHeldNative(0x1C) == 1`), calls
     `Game_InitState` (`0x004184C0`) to recheck CD media.
   - If Escape key (`0x01`) is held (`Input_ReadHeldNative(0x01) == 1`), triggers
     application shutdown by setting `g_nativeStage = 2` (`0x00493734`) and
     `g_gameMainState = 0` (`0x00639394`).
7. Checks `g_gameStateFlag5530DC`:
   If set (`1`), clears the framebuffer `g_gameSurfaceBuffer563DB0` (`0x00563DB0`),
   draws `"LOADING"` centered at `(0.5 * width, 0.5 * height)`, and presents
   the screen via `Race_PresentScreen`.

## Verification and parity

The candidate is reconstructed at RVA `0x182D0` in module `platform`
(`decomp/src/platform.c`, header `decomp/include/platform.h`) with fidelity `EXACT`.
Validated differentially against authentic `IGN_WIN.EXE` in Unicorn emulation via
`tools/verify_platform.py`.
