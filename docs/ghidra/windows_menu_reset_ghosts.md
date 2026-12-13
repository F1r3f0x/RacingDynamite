# Windows Menu: Menu_ResetGhostsCallback (0x00404790)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00404790`
- **Relative Virtual Address (RVA)**: `0x4790`
- **Byte Size**: `109` bytes
- **FPO Record**: `(109, 0, 2, 0)` -> 109 bytes, 0 locals, 2 parameters (8 bytes: `item`, `event`), standard frame (cdecl, caller pops 8 bytes)
- **SHA-256 Digest**: `cbe5c6db4b971dfe20aaec90d3c5b6bdc2f405ab131e3865f860c1468733c014`
- **Relocations**: 8 base relocations (`0x4799`, `0x47a6`, `0x47b3`, `0x47c0`, `0x47cd`, `0x47da`, `0x47e7`, `0x47f4`)
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_ResetGhostsCallback` (`0x00404790`) is the menu action callback registered at slot 4 of the menu callback table (`0x0047DF80`). It implements the "Reset Ghost Replays" / "Delete All Ghosts" menu option.

When triggered with action event `6` (`event == 6`), it invokes `File_Delete` (`0x00457660`) for all seven track ghost replay files in sequence:
1. `GHOSTS\CAPETHOR.GST` (`0x0047EAC8`) - Cape Somerset
2. `GHOSTS\MOOSEJAW.GST` (`0x0047EAB4`) - Moosejaw Falls
3. `GHOSTS\GOLDRUSH.GST` (`0x0047EAA0`) - Gold Rush Canyon
4. `GHOSTS\SNAKEISL.GST` (`0x0047EA8C`) - Snake Island
5. `GHOSTS\YODELPEA.GST` (`0x0047EA78`) - Yodel Peaks
6. `GHOSTS\TOKYOBUL.GST` (`0x0047EA64`) - Tokyo Bullet
7. `GHOSTS\LOSTRUIN.GST` (`0x0047EA50`) - Lost Ruins

After deleting the files, it flags the menu settings configuration block as dirty by setting `g_menuSettingsControl[1] = 1` (`0x004C50E0` + 1).

If `event != 6`, the function performs no operations and returns immediately.

### Disassembly

```x86asm
00404790  mov  al, byte ptr [esp+8]   ; event
00404794  cmp  al, 6
00404796  jne  0x004047FC
00404798  push 0x0047EAC8             ; "GHOSTS\\CAPETHOR.GST"
0040479D  call 0x00457660             ; File_Delete
004047A2  add  esp, 4
004047A5  push 0x0047EAB4             ; "GHOSTS\\MOOSEJAW.GST"
004047AA  call 0x00457660             ; File_Delete
004047AF  add  esp, 4
004047B2  push 0x0047EAA0             ; "GHOSTS\\GOLDRUSH.GST"
004047B7  call 0x00457660             ; File_Delete
004047BC  add  esp, 4
004047BF  push 0x0047EA8C             ; "GHOSTS\\SNAKEISL.GST"
004047C4  call 0x00457660             ; File_Delete
004047C9  add  esp, 4
004047CC  push 0x0047EA78             ; "GHOSTS\\YODELPEA.GST"
004047D1  call 0x00457660             ; File_Delete
004047D6  add  esp, 4
004047D9  push 0x0047EA64             ; "GHOSTS\\TOKYOBUL.GST"
004047DE  call 0x00457660             ; File_Delete
004047E3  add  esp, 4
004047E6  push 0x0047EA50             ; "GHOSTS\\LOSTRUIN.GST"
004047EB  call 0x00457660             ; File_Delete
004047F0  add  esp, 4
004047F3  mov  eax, dword ptr [0x004C50E0] ; g_menuSettingsControl
004047F8  mov  byte ptr [eax+1], 1
004047FC  ret
```


## Current matching follow-up

The [event/read schedule](windows_menu_settings_event_schedule.md) supersedes the
full-DWORD event wording above. Only the low byte is compared with6;high bits are
ignored. The complete callback now relocation-matches with its real callee and
canonical settings backing. Source-native/current-index scope and remaining
whole-game/layout limitations are documented there.
