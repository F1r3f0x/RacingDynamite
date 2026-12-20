# Menu_UpdateModelBufferSizeB

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x00410210`
- RVA: `0x00010210`
- Size: 25 bytes (`0x19`)
- SHA-256: `e4862559774b42bbe7f4f93f47aa853d1a11736fad6555367ac3d53e2afa5a7a`
- Calling Convention: `__cdecl`
- Parameters: `const void *chunk`
- Return Value: `void`
- FPO: `(25, 0, 1, 0)` (25 bytes, 0 locals, 1 parameter, 0 flags)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Relocations
- `0x00410216`: `0x004C4C54` (`g_menuModelBufferSizeB`)
- `0x00410224`: `0x004C4C54` (`g_menuModelBufferSizeB`)

## Assembly Implementation
```x86asm
0x00410210: mov        eax, dword ptr [esp + 4]
0x00410214: mov        ecx, dword ptr [0x4c4c54]
0x0041021A: mov        eax, dword ptr [eax + 4]
0x0041021D: add        eax, eax
0x0041021F: cmp        ecx, eax
0x00410221: jge        0x410228
0x00410223: mov        dword ptr [0x4c4c54], eax
0x00410228: ret
```

## Behavior and Semantics
1. Reads `chunk` pointer from `[esp + 4]`.
2. Reads `count` from `chunk + 4`.
3. Computes `required = count * 2` via `add eax, eax`.
4. Compares current `g_menuModelBufferSizeB` (`0x004C4C54`) against `required`:
   - If current is greater than or equal, returns without modifying state.
   - If current is less, updates `g_menuModelBufferSizeB = required`.

## Callers and Integration
- `Menu_LoadModelChunks` at `0x0041007F` invokes this routine when processing 3D mesh chunks to dynamically scale buffer capacity.

## Validation
- Tested via differential Unicorn emulation in `tools/verify_menu.py` (Test 47).
- Evaluates 25 cases covering initial values, matching counts, smaller/larger values, and randomized dimensions.
- Verifies register preservation (`ebx`, `esi`, `edi`, `ebp`, stack pointer) and memory state parity.
- Validated via `tools/verify_matching.py` and `tools/verify_fidelity.py`.
