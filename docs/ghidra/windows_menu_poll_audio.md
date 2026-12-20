# Menu_PollAudio

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x00411630`
- RVA: `0x00011630`
- Size: 15 bytes (`0x0F`)
- SHA-256: `4a8135675028c7c83bb15cd7716480551658d179b55636c56411dd0b5ec53a67`
- Calling Convention: `__cdecl`
- Parameters: `void`
- Return Value: `int32_t`
- FPO: `(15, 0, 0, 0)` (15 bytes, 0 locals, 0 parameters, 0 flags)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Relocations
- `0x00411631`: `0x004C50F4` (`g_menuAudioActive`)

## Helper Calls
- `0x00411639`: `0x00457890` (`Audio_MixCallback`)

## Assembly Implementation
```x86asm
0x00411630: mov        eax, dword ptr [0x4c50f4]
0x00411635: test       eax, eax
0x00411637: je         0x41163e
0x00411639: jmp        0x457890
0x0041163E: ret
```

## Behavior and Semantics
1. Reads `g_menuAudioActive` (`0x004C50F4`) into `eax`.
2. Tests if `eax` is zero:
   - If zero, jumps to `ret` and returns `0` (since `eax` is zero).
   - If non-zero, jumps directly to `Audio_MixCallback` (`0x00457890`), returning its mixer result.

## Callers and Integration
- `Menu_UpdateVehiclePreview` at `0x00410ABD` polls audio during menu presentations and UI cycles.

## Validation
- Tested via differential Unicorn emulation in `tools/verify_menu.py` (Test 45).
- Evaluates disabled and enabled audio states with multiple mixer return values.
- Verifies register preservation (`ebx`, `esi`, `edi`, `ebp`, stack pointer) and return value `eax` fidelity.
- Validated via `tools/verify_matching.py` and `tools/verify_fidelity.py`.
