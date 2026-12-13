# Menu_DestroyPool

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x00410920`
- RVA: `0x00010920`
- Size: 15 bytes (`0x0F`)
- SHA-256: `3fab2d601faf4562d00ec658f09122a61b13b425a7bd6d98d230628d056a5306`
- Calling Convention: `__cdecl`
- Parameters: `void`
- Return Value: `void`
- FPO: `(15, 0, 0, 0)` (15 bytes, 0 locals, 0 parameters, 0 flags)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Relocations
- `0x00410921`: `0x0063A300` (`g_menuMemoryPool`)

## Helper Calls
- `0x00410926`: `0x0045B080` (`Mem_DestroyPool`)

## Assembly Implementation
```x86asm
0x00410920: mov        eax, dword ptr [0x63a300]
0x00410925: push       eax
0x00410926: call       0x45b080
0x0041092B: add        esp, 4
0x0041092E: ret
```

## Behavior and Semantics
1. Reads `g_menuMemoryPool` (`0x0063A300`) into `eax`.
2. Pushes `eax` as the pool ID parameter.
3. Calls `Mem_DestroyPool` (`0x0045B080`).
4. Cleans stack (`add esp, 4`) and returns.

## Callers and Integration
- `Menu_Shutdown` (`0x004038F0`, RVA `0x038F0`) calls `Menu_DestroyPool()` at `0x00403A70` between `Audio_ShutdownSoundSystem()` and `Lisa_FreeEngineMemory()` to release the dedicated menu memory pool.

## Validation
- Tested via differential Unicorn emulation in `tools/verify_menu.py` (Test 44 and integrated Test 39).
- Evaluates 20 direct pool trials with various pool IDs and asserts exact `Mem_DestroyPool` forwarding and register preservation (`ebx`, `esi`, `edi`, `ebp`, stack pointer).
- Validated via `tools/verify_matching.py` and `tools/verify_fidelity.py`.
