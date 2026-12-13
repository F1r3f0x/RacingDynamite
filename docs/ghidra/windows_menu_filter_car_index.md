# Menu_FilterCarIndex

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x0040E690`
- RVA: `0x0000E690`
- Size: 27 bytes (`0x1B`)
- SHA-256: `bc19ba605213a23de3a83c16b2a87055b0b1a00698903f67b3994e8de82b2e99`
- Calling Convention: `__cdecl`
- Parameters: `int32_t val`
- Return Value: `int32_t`
- FPO: `(27, 0, 1, 0)` (27 bytes, 0 locals, 1 parameter, 0 flags)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Relocations
- `0x0040E699`: `0x0063A45C` (`g_menuSelectedCarPreviewIndex`)
- `0x0040E6A0`: `0x0063A45C` (`g_menuSelectedCarPreviewIndex`)

## Assembly Implementation
```x86asm
0x0040E690: mov        eax, dword ptr [esp + 4]
0x0040E694: test       eax, eax
0x0040E696: jne        0x40e69e
0x0040E698: mov        eax, dword ptr [0x63a45c]
0x0040E69D: ret
0x0040E69E: mov        ecx, dword ptr [0x63a45c]
0x0040E6A4: cmp        ecx, eax
0x0040E6A6: jne        0x40e6aa
0x0040E6A8: xor        eax, eax
0x0040E6AA: ret
```

## Behavior and Semantics
1. Reads `val` from `[esp + 4]`.
2. If `val == 0`, loads `g_menuSelectedCarPreviewIndex` (`0x0063A45C`) into `eax` and returns.
3. If `val != 0`, compares `val` against `g_menuSelectedCarPreviewIndex`:
   - If equal, clears `eax` to `0` (filtering/toggling off selection) and returns.
   - If not equal, preserves `val` in `eax` and returns.

## Callers and Integration
- `0x0040D2FE`, `0x0040D30B`, `0x0040D31F`, `0x0040D336`, `0x0040D359` (in `Menu_SelectCar` / `sub_0040D2B0`).
- `0x0040D8CF`, `0x0040DCC5`, `0x0040DD70`, `0x0040E162`, `0x0040E41D`.
- Consumed by menu car selection/preview interactive cycles.

## Validation
- Tested via differential Unicorn emulation in `tools/verify_menu.py` (Test 43).
- Evaluates 30 trials covering `val == 0`, matching selection index, distinct index, and randomized boundaries.
- Verifies register preservation (`ebx`, `esi`, `edi`, `ebp`, stack pointer) and identical `eax` return values.
- Validated via `tools/verify_matching.py` and `tools/verify_fidelity.py`.
