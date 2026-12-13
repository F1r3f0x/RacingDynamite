# Windows Menu: Menu_InitModelDataThunk (0x00402970)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402970`
- **Relative Virtual Address (RVA)**: `0x2970`
- **Byte Size**: `5` bytes
- **FPO Record**: `(5, 0, 0, 0)` -> 5 bytes, 0 locals, 0 parameters, flags 0
- **SHA-256 Digest**: `ec7d2aa54ab353ae3e298f2752ca2bce4eae1ebdb8c1ddeefde03cd044576859`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_InitModelDataThunk` (`0x00402970`) is the dynamic CRT initializer entry for menu 3D model buffer allocation. It is registered in the static initialization table at `0x0047C004` (executed during `_initterm` startup) and performs a tail jump to `Menu_InitModelData` (`0x00402980`).

### Disassembly

```x86asm
00402970  jmp  0x00402980 ; Menu_InitModelData
```

### Signature

```c
void Menu_InitModelDataThunk(void);
```

### Parameters & Calling Convention

- Calling convention: `__cdecl`
- Parameters: none (`void`)
- Return value: `void`
