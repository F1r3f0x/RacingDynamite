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
4. It marks the menu settings as modified by writing `1` to byte 1 of the buffer pointed to by `g_menuSettingsControl`. It loads that pointer from `0x004C50E0` after the defaults call and before restoring the three words.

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


## Historical matching follow-up

The [event/read schedule](windows_menu_settings_event_schedule.md) supersedes the
earlier full-DWORD event interpretation. Only the low byte is compared with 6; high bits are
ignored. The former assembly body relocation-matched with its real callee and
canonical settings backing. Source-native/current-index scope and remaining
whole-game/layout limitations are documented there.

## Behavioral acceptance in C

`Menu_RestoreSettingsCallback` is ordinary C in the production menu owner. The
Windows route handler `Menu_TransitionPage` interprets destination `-4` as
callback slot 3. The forward route supplies event `6`; a negative event such as
`-6` has a different low byte and does not activate the callback. The callback
does not read the item argument or consume its own incoming scratch registers.
The caller does not use a return value.

The callback saves three packed DWORDs, calls the existing
`Menu_InitDefaultSettings`, captures the live control pointer, then restores the
three words before storing the changed byte. Defaults update specific fields
and leave other settings bytes intact. If the control buffer aliases a restored
word, the final byte store overwrites part of that word. A fault reading the
control pointer occurs before any restore; a fault writing the changed byte
occurs after all three restores.

The [behavioral verdict](../../tracking/behavior/0x4740.json) binds the
[differential fixture](../../tests/menu_settings_restore/contract.py) and
[native caller](../../tests/menu_settings_restore/caller.c). Both differential
variants execute the original defaults child; the Wine fixture exercises the
production route, callback table and defaults child with an in-memory menu page.
The tests compare whole settings snapshots, ordered shared accesses, alias
effects, fault prefixes and x86 cdecl preservation. A mutation that writes zero
instead of one fails both controls. These observations do not cover fault
resumption, non-ABI entry flags, UI navigation, or saving settings to disk.
