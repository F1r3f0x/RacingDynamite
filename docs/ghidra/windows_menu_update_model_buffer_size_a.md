# Menu_UpdateModelBufferSizeA

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x004101F0`
- RVA: `0x000101F0`
- Size: 28 bytes (`0x1C`)
- SHA-256: `70f61a5d32b8ce17c2ae0efeafa6ad52d8d992fb18c0230d8309db999b136873`
- Calling Convention: `__cdecl`
- Parameters: `const void *chunk`
- Return Value: `void`
- FPO: `(28, 0, 1, 0)` (28 bytes, 0 locals, 1 parameter, 0 flags)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Relocations
- `0x004101F6`: `0x004C4CA8` (`g_menuModelBufferSizeA`)
- `0x00410207`: `0x004C4CA8` (`g_menuModelBufferSizeA`)

## Assembly Implementation
```x86asm
0x004101F0: mov        eax, dword ptr [esp + 4]
0x004101F4: mov        edx, dword ptr [0x4c4ca8]
0x004101FA: mov        ecx, dword ptr [eax + 4]
0x004101FD: lea        eax, [ecx + ecx*2]
0x00410200: add        eax, eax
0x00410202: cmp        edx, eax
0x00410204: jge        0x41020b
0x00410206: mov        dword ptr [0x4c4ca8], eax
0x0041020B: ret
```

## Behavior and Semantics
1. Reads `chunk` pointer from `[esp + 4]`.
2. Reads `count` from `chunk + 4`.
3. Computes `required = count * 6` via `lea eax, [ecx + ecx*2]` and `add eax, eax`.
4. Compares current `g_menuModelBufferSizeA` (`0x004C4CA8`) against `required`:
   - If current is greater than or equal, returns without modifying state.
   - If current is less, updates `g_menuModelBufferSizeA = required`.

## Callers and Integration
- `Menu_LoadModelChunks` at `0x00410074` invokes this routine when processing 3D mesh chunks to dynamically scale buffer capacity.

## Validation
- Tested via differential Unicorn emulation in `tools/verify_menu.py` (Test 46).
- Evaluates 25 cases covering initial values, matching counts, smaller/larger values, and randomized dimensions.
- Verifies register preservation (`ebx`, `esi`, `edi`, `ebp`, stack pointer) and memory state parity.
- Validated via `tools/verify_matching.py` and `tools/verify_fidelity.py`.
