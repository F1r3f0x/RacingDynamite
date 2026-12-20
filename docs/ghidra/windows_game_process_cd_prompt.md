# Game_ProcessCDPrompt (0x004182D0)

## Provenance and extent

- Target: `Ignition/Ignition/IGN_WIN.EXE`, local SHA-256
  `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
- Ghidra function: `Game_ProcessCDPrompt` / `Game_ProcessCDPrompt` at VA `0x004182D0`, RVA `0x182D0`.
- Complete FPO body: 496 bytes, VA interval `0x004182D0` through
  `0x004184BF` inclusive; FPO record `(496, 14, 0, 276)`.
- SHA-256 of the complete locally extracted extent:
  `cd2480c7806d2e4690462a0728210267791d06a8d01446acb90a737d3300e389`.
- ABI signature: `void __cdecl Game_ProcessCDPrompt(void)`.
- Module ownership: `platform` (`decomp/src/platform.c`, `decomp/include/platform.h`).

## Reviewed Windows behavior

`Game_StateDispatcher` calls `Game_ProcessCDPrompt` at VA `0x004172C2` when the main state is 2. The prompt reads the color lookup pointer, reads system font slot 6, and then publishes the lookup to the sprite renderer. It enables centering using the captured font ID. When the test replaces the font ID at publication, the original centers the old font and later resets alignment on the new font.

The prompt formats and draws two 50-byte localized lines from the table at VA `0x00495990`. Each draw reloads the display dimensions and font ID. The first line uses half the width and 45% of the height. The second uses half the width and 55% of the height. Each line fetches the current language again. The original x87 conversion truncates the coordinates toward zero using the game's CRT routine. After the two draws it sets the alignment of the current font to zero, presents the framebuffer and polls the keyboard.

Return calls `Game_InitState` to recheck the media. Escape is tested afterward, so it can override that transition, set the native stage to 2 and clear the main state. Only a held-key result of 1 activates either branch. Escape clears the loading flag. Otherwise the prompt reads and republishes the flag and shows `LOADING` only for a value of 1.

For the loading screen, a positive signed 32-bit product of width and height sets the clear length. The original writes DWORDs before the trailing bytes, in the incoming x86 direction. It then centers `LOADING` at half the current width and height, restores left alignment on the current font and presents a second time.

The [differential tests](../../tests/cd_prompt/cd_prompt_contract.py) cover all six locales, changing language, font and dimensions, noncanonical key values, the Return and Escape sequence, signed product wrapping, both clear directions and an invalid font access. They execute the original CRT conversion and model the other call boundaries. The [native dispatcher fixture](../../tests/cd_prompt/cd_prompt_caller.c) uses the production font renderer, input poll, CRT and race presenter with synthetic glyphs and device callbacks. It checks the loading clear and Escape transition. Changing the first line's vertical factor from 0.45 to 0.5 fails both controls. Real CD discovery, DirectDraw output, arbitrary modified format strings and fault recovery are outside this contract. [Reviewed verdict and evidence digests](../../tracking/behavior/0x182d0.json)
