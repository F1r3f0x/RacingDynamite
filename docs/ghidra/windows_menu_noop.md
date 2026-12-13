# Windows Menu: Menu_Noop (0x00402250)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402250`
- **Relative Virtual Address (RVA)**: `0x2250`
- **Byte Size**: `1` byte
- **FPO Record**: `(1, 0, 1, 0)` -> 1 byte, 0 locals, 1 parameter (4 bytes), flags 0
- **SHA-256 Digest**: `ae3f4619b0413d70d3004b9131c3752153074e45725be13b9a148978895e359e`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_Noop` (`0x00402250`) is a 1-byte no-op stub function located immediately after `Menu_TestPointInBounds` (`0x00402210`..`0x0040224F`) at the end of the menu item and geometry testing block in `decomp/src/menu.c`.
In the original MSVC compilation unit, it takes a single 32-bit argument and performs an immediate `ret` (`0xC3`), preserving all caller non-volatile registers.
Following this routine in the authentic binary is 15 bytes of `0xCC` padding aligning the subsequent color table initializer (`0x00402260`) to a 16-byte boundary.

### Behavior

Takes a single 32-bit argument, performs no operations, and returns immediately to the caller.

### Signature

```c
void Menu_Noop(int32_t arg);
```

### Parameters & Calling Convention

- Calling convention: `__cdecl`
- Parameters:
  - `arg`: unused 32-bit integer parameter (`cdwParams = 1`)
- Return value: none (`void`)
