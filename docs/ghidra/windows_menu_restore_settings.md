# Windows Menu: Menu_RestoreSettingsCallback (0x00404740)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00404740`
- **Relative Virtual Address (RVA)**: `0x4740`
- **Byte Size**: `65` bytes
- **FPO Record**: `(65, 0, 2, 777)` -> 65 bytes, 0 locals, 2 parameters (8 bytes: `item`, `event`), frame pointer omitted (`cb_type = 777`)
- **SHA-256 Digest**: `c26e3226208bd1c576b32745044eac7653781f8734419c859223970292f60efe`
- **Relocations**: 7 base relocations (`0x474d`, `0x4753`, `0x4759`, `0x4763`, `0x4769`, `0x476f`, `0x4775`)
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_RestoreSettingsCallback` (`0x00404740`) is the menu action callback registered at slot 3 of the menu callback table (`0x0047DF7C`). It corresponds to the "Restore Settings" / "Reset Options" menu action item (`RESTORE SETTINGS` at `0x00491DE4`).

When activated with event `6` (`event == 6`):
1. It preserves three user configuration fields across the reset:
   - `g_menuSettingPlayerCount` (`0x004BFB07`)
   - `g_menuSettingPlayerMode` (`0x004BFB0B`)
   - `g_menuSettingDifficulty` (`0x004BFB13`)
2. It calls `Menu_InitDefaultSettings` (`0x0040C810`) to reinitialize the default game settings block.
3. It restores the three preserved configuration fields back to their original locations.
4. It marks the menu settings as modified by writing `1` to `g_menuSettingsControl[1]` (`0x004C50E0` + 1).

If `event != 6`, the function preserves registers and returns immediately without modifying state.

### Disassembly

```x86asm
00404740  mov  al, byte ptr [esp+8]   ; event
00404744  push ebx
00404745  push esi
00404746  cmp  al, 6
00404748  push edi
00404749  jne  0x0040477D
0040474B  mov  ebx, dword ptr [0x004BFB07] ; preserve player count setting
00404751  mov  edi, dword ptr [0x004BFB0B] ; preserve player mode setting
00404757  mov  esi, dword ptr [0x004BFB13] ; preserve difficulty setting
0040475D  call 0x0040C810             ; Menu_InitDefaultSettings
00404762  mov  eax, dword ptr [0x004C50E0] ; g_menuSettingsControl
00404767  mov  dword ptr [0x004BFB07], ebx ; restore player count setting
0040476D  mov  dword ptr [0x004BFB0B], edi ; restore player mode setting
00404773  mov  dword ptr [0x004BFB13], esi ; restore difficulty setting
00404779  mov  byte ptr [eax+1], 1
0040477D  pop  edi
0040477E  pop  esi
0040477F  pop  ebx
00404780  ret
```


## Current matching follow-up

The [event/read schedule](windows_menu_settings_event_schedule.md) supersedes the
full-DWORD event wording above. Only the low byte is compared with6;high bits are
ignored. The complete callback now relocation-matches with its real callee and
canonical settings backing. Source-native/current-index scope and remaining
whole-game/layout limitations are documented there.
