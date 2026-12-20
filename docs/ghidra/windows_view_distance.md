# Windows Renderer: Gfx_SetViewDistance (0x00410D70)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00410D70`
- **Relative Virtual Address (RVA)**: `0x10D70`
- **Byte Size**: `15` bytes
- **FPO Record**: `(15, 0, 1, 0)` -> 15 bytes, 0 locals, 1 parameter (4 bytes), standard frame (cdecl, caller pops 4 bytes)
- **SHA-256 Digest**: `6b5293c4cbc3bf4f871dd5f82b0505480098c145487267523b162e6bc471bd79`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Gfx_SetViewDistance` (`0x00410D70`) configures the maximum rendering distance for 3D scenery, tracks, and objects in the software renderer pipeline. It stores the input distance integer into `g_viewDistance` (`0x004C4E5C`) and returns `1`.

### Disassembly

```x86asm
00410D70  mov  eax, dword ptr [esp+4] ; dist
00410D74  mov  dword ptr [0x004C4E5C], eax ; g_viewDistance = dist
00410D79  mov  eax, 1
00410D7E  ret
```

### Callers in IGN_WIN.EXE

1. **`Menu_Tick` (Menu Main Loop @ `0x00402EFB`)**: Sets initial view distance during menu state initialization.
2. **`Menu_SetViewDistanceA` (`0x004045B0`)**: Menu item callback; sets view distance to 800 (`push 0x320; call Gfx_SetViewDistance`).
3. **`Menu_SetViewDistanceB` (`0x004045E0`)**: Menu item callback; sets view distance to 800 (`push 0x320; call Gfx_SetViewDistance`).
4. **`Menu_ProcessPageKey` (Menu Options/Settings @ `0x00409D09`, `0x00409D43`, `0x00409E2A`, `0x00409E5D`, `0x00409E97`)**: View distance option selection (presets: 400 (`0x190`), 800 (`0x320`), 1100 (`0x44c`)).
