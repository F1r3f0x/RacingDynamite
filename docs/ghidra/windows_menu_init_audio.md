# Analysis Evidence: Menu_InitAudio (IGN_WIN.EXE @ 0x00403BC0)

## Overview
- **RVA**: `0x3bc0` (Virtual Address `0x00403BC0`)
- **Symbol**: `Menu_InitAudio`
- **Module**: `menu`
- **Source**: `decomp/src/menu.c`, `decomp/include/menu.h`
- **Byte Size**: 382 bytes (`0x17E`)
- **FPO / Stack**: Local stack allocation of 100 bytes (`0x64`), `edi` preserved.
- **Calling Convention**: `__cdecl void Menu_InitAudio(void)`
- **Fidelity**: `EXACT`

## Disassembly Analysis
The routine initializes menu audio parameters and invokes `Audio_InitSoundSystem(&g_menuSoundConfig)`:
1. Configures `g_menuSoundConfig` (`0x004BE808`):
   - `latency_ticks = 5` (`0x004BE808`)
   - `channels = 100` (`0x004BE80C`)
   - `max_voices = 2` (`0x004BE810`)
2. Calls `Audio_InitSoundSystem(&g_menuSoundConfig)` (`0x004577A0`).
3. Evaluates return code `result`:
   - If `result == 2` (No soundcard / DirectSound unavailable):
     - Checks `g_menuNoSoundcardAcknowledged` (`0x0047DC4C`).
     - If not yet acknowledged:
       - Clears 64000-byte (320x200) frame buffer via `memset(g_menuFrameBuffer, 0, 64000)` (`rep stosd`).
       - Centers font alignment: `g_fonts[g_SystemFonts[6]].alignment = 1`.
       - Formats and displays `"NO SOUNDCARD FOUND, PLEASE REFER TO THE MANUAL"` via `Font_DrawText(buf, g_SystemFonts[6], 160, 90)`.
       - Formats and displays `"PRESS RETURN TO CONTINUE"` via `Font_DrawText(buf, g_SystemFonts[6], 160, 110)`.
       - Restores left alignment: `g_fonts[g_SystemFonts[6]].alignment = 0`.
       - Flips display buffer: `Menu_FlipScreen()` (`0x00403DA0`).
       - Polls input three times: `Input_PollNative()` (`0x00455EF0`).
       - Enters polling loop waiting for Return key (`0x1C` = `DIK_RETURN`):
         `while (Input_ReadHeldNative(0x1C) != 1) { Input_PollNative(); }`
       - Sets `g_menuNoSoundcardAcknowledged = 1`.
   - If `result == 0` (Sound initialization failure):
     - Disables menu audio: `g_menuAudioInitialized = 0` (`0x004BE5F0`), `g_menuAudioEnabled = 0` (`0x004BE874`).
   - If `result == 1` (Sound initialization success):
     - Enables menu audio: `g_menuAudioInitialized = 1` (`0x004BE5F0`), `g_menuAudioEnabled = 1` (`0x004BE874`).
     - Loads menu sound bank: `Audio_LoadSampleBank("baltazar\\data\\sound\\", 0)` (`0x00459140`).
     - Sets maximum menu volume: `g_menuMasterVolume = 0xFFFF` (`0x004BE590`).
     - Applies master volume: `Audio_SetMasterVolume(0xFFFF)` (`0x00457AE0`).

## Global Variable Mappings
- `0x004BE808`: `g_menuSoundConfig` (`SoundInitConfig`)
- `0x0047DC4C`: `g_menuNoSoundcardAcknowledged` (`volatile int32_t`)
- `0x004BE840`: `g_menuFrameBuffer` (`uint8_t *`)
- `0x00552FE8`: `g_SystemFonts[6]` (`volatile int`)
- `0x0063F2E0`: `g_fonts` (`FontSlot[30]`)
- `0x004BE5F0`: `g_menuAudioInitialized` (`volatile int32_t`)
- `0x004BE874`: `g_menuAudioEnabled` (`volatile int32_t`)
- `0x004BE590`: `g_menuMasterVolume` (`volatile int32_t`)
- `0x0047E998`: `"NO SOUNDCARD FOUND, PLEASE REFER TO THE MANUAL"`
- `0x0047E97C`: `"PRESS RETURN TO CONTINUE"`
- `0x0047E964`: `"baltazar\\data\\sound\\"`

## Complete source and writable storage

The branches at VA 0x403BF1 and 0x403BFF both reach 0x403CE7. Only result 2
with a clear acknowledgement flag enters the prompt. Combining the two tests
preserves EAX for the zero/success checks. The former nested C form lost the
live result on the acknowledged path and emitted 381 bytes. The complete
menu owner now emits the original 382-byte schedule.

The three text operands point to one contiguous writable 100-byte span.
The bank directory starts at 0x47E964, the return prompt at 0x47E97C, and the
missing-card message at 0x47E998. The last byte of the span is 0x47E9C7.
The initializer includes the original zero alignment. The race results table
has its own return prompt at 0x495860. The acknowledgement flag is a separate,
file-backed zero word at 0x47DC4C. The original .data virtual tail supplies
the configuration (0x4BE808), initialized flag (0x4BE5F0) and master volume
(0x4BE590). The compiler's configuration references use addends 0, 4 and 8
for the two DWORDs and one WORD; the reserved WORD is untouched.

Five private compiler labels changed in otherwise unchanged menu code. The
old and new COFF records have the same consuming instructions, relocation
offsets and types, and the same eight readonly payload bytes per cell. The
original notification comparison and lap-time operands bind 0x479140, 0x479278
and 0x479280. FADD at VA 0x40ABBF and FCOMP at VA 0x403E40 bind 0x479200
and 0x479128. No other complete production owner uses the five renamed labels.
The CDP check retains its original addresses, values and instruction checks.
