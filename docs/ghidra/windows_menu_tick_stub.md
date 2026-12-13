# Windows Menu: Menu_TickStub (0x00403B00)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00403B00`
- **Relative Virtual Address (RVA)**: `0x3B00`
- **Byte Size**: `1` byte
- **FPO Record**: `(1, 0, 0, 0)` -> 1 byte, 0 locals, 0 parameters, flags 0
- **SHA-256 Digest**: `ae3f4619b0413d70d3004b9131c3752153074e45725be13b9a148978895e359e`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_TickStub` (`0x00403B00`) is a 1-byte periodic hook/stub function invoked by the menu tick loop (`Menu_Tick` at `0x00402C00` via call instruction at `0x00402DC9`).
In the authentic Windows binary, it executes an immediate `ret` (`0xC3`), preserving all caller registers and returning control to `Menu_Tick`.
Following this routine in the authentic binary is 15 bytes of `0xCC` padding aligning `Menu_SetVideoMode` (`0x00403B10`) to a 16-byte boundary.

### Behavior

Performs no operations and returns immediately to the caller (`Menu_Tick`).

### Signature

```c
void Menu_TickStub(void);
```

### Parameters & Calling Convention

- Calling convention: `__cdecl`
- Parameters: none (`void`)
- Return value: none (`void`)
