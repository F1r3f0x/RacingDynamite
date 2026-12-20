# Menu_ConsumeControlFlag

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x00411590`
- RVA: `0x00011590`
- Size: 25 bytes (`0x19`)
- SHA-256: `142ec2a49684014e52f7f9e36e94a707513bd72ac71d35630d38ca82b7a6ce81`
- Calling Convention: `__cdecl`
- Parameters: `int16_t offset`
- Return Value: `uint8_t`
- FPO: `(25, 0, 1, 0)` (25 bytes, 0 locals, 1 parameter, 0 flags)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Relocations
- `0x00411597`: `0x004C50E0` (`g_menuSettingsControl`)

## Assembly Implementation
```x86asm
0x00411590: movsx      eax, word ptr [esp + 4]
0x00411595: add        eax, dword ptr [0x4c50e0]
0x0041159B: cmp        byte ptr [eax], 0
0x0041159E: je         0x4115a6
0x004115A0: mov        byte ptr [eax], 0
0x004115A3: mov        al, 1
0x004115A5: ret
0x004115A6: xor        al, al
0x004115A8: ret
```

## Behavior and Semantics
1. Sign-extends 16-bit `offset` parameter from `[esp + 4]` into `eax`.
2. Adds base address `g_menuSettingsControl` (`0x004C50E0`).
3. Checks if byte at target address is zero:
   - If zero, returns `0` in `al` via `xor al, al`.
   - If non-zero, clears byte to `0` and returns `1` in `al`.

## Callers and Integration
- `Menu_ProcessControls` at `0x00410DAE` consumes menu input control flags.

## Validation
- Tested via differential Unicorn emulation in `tools/verify_menu.py` (Test 48).
- Evaluates 25 cases covering zero and non-zero bytes across various control buffer offsets.
- Verifies register preservation (`ebx`, `esi`, `edi`, `ebp`, stack pointer), return value fidelity in `al`, and byte clearing in memory.
- Validated via `tools/verify_matching.py` and `tools/verify_fidelity.py`.
