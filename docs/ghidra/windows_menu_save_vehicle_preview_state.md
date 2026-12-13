# Menu_SaveVehiclePreviewState

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x00411520`
- RVA: `0x00011520`
- Size: 106 bytes (`0x6A`)
- SHA-256: `c65385e40565ca7b5084efcfdeb5add6dc8ae6daf256871dd397541622b95aeb`
- Calling Convention: `__cdecl`
- Parameters: `void`
- Return Value: `void`
- FPO: `(106, 0, 0, 0)` (106 bytes, 0 locals, 0 parameters, 0 flags)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Relocations
- `0x00411524`: `0x004C5140` (`g_menuVehicleStateA`)
- `0x0041152A`: `0x004C4E88` (`g_menuVehicleStateB`)
- `0x00411530`: `0x004C52A0` (`g_menuSavedVehicleStateA`)
- `0x0041153D`: `0x004C52DC` (`g_menuSavedVehicleStateB - 4`)
- `0x00411544`: `0x004C5298` (`g_menuVehicleState4c5298`)
- `0x0041154A`: `0x004C4E40` (`g_menuVehicleState4c4e40`)
- `0x00411550`: `0x004C529C` (`g_menuVehicleState4c529c`)
- `0x00411555`: `0x004C5320` (`g_menuSavedVehicleState4c5320`)
- `0x0041155A`: `0x004C50CC` (`g_menuVehicleState4c50cc`)
- `0x00411560`: `0x004C5324` (`g_menuSavedVehicleState4c5324`)
- `0x00411566`: `0x004C4E44` (`g_menuVehicleState4c4e44`)
- `0x0041156C`: `0x004C5328` (`g_menuSavedVehicleState4c5328`)
- `0x00411573`: `0x004C4E58` (`g_menuVehicleState4c4e58`)
- `0x00411578`: `0x004C532C` (`g_menuSavedVehicleState4c532c`)
- `0x0041157F`: `0x004C5334` (`g_menuSavedVehicleState4c5334`)
- `0x00411585`: `0x004C5330` (`g_menuSavedVehicleState4c5330`)

## Assembly Implementation
```x86asm
0x00411520: 33c9             xor       ecx, ecx
0x00411522: 8b8140514c00     mov       eax, dword ptr [ecx + 0x4c5140]
0x00411528: 8b91884e4c00     mov       edx, dword ptr [ecx + 0x4c4e88]
0x0041152E: 8981a0524c00     mov       dword ptr [ecx + 0x4c52a0], eax
0x00411534: 83c104           add       ecx, 4
0x00411537: 83f940           cmp       ecx, 0x40
0x0041153A: 90               nop
0x0041153B: 8991dc524c00     mov       dword ptr [ecx + 0x4c52dc], edx
0x00411541: 7cdf             jl        0x411522
0x00411543: a198524c00       mov       eax, dword ptr [0x4c5298]
0x00411548: 8b0d404e4c00     mov       ecx, dword ptr [0x4c4e40]
0x0041154E: 8b159c524c00     mov       edx, dword ptr [0x4c529c]
0x00411554: a320534c00       mov       dword ptr [0x4c5320], eax
0x00411559: a1cc504c00       mov       eax, dword ptr [0x4c50cc]
0x0041155E: 890d24534c00     mov       dword ptr [0x4c5324], ecx
0x00411564: 8b0d444e4c00     mov       ecx, dword ptr [0x4c4e44]
0x0041156A: 891528534c00     mov       dword ptr [0x4c5328], edx
0x00411570: 668b15584e4c00   mov       dx, word ptr [0x4c4e58]
0x00411577: a32c534c00       mov       dword ptr [0x4c532c], eax
0x0041157C: 66891534534c00   mov       word ptr [0x4c5334], dx
0x00411583: 890d30534c00     mov       dword ptr [0x4c5330], ecx
0x00411589: c3               ret
```

## Behavior and Semantics
1. Loops 16 iterations (offset `0x00` through `0x3C`, 64 bytes):
   - Copies 16 dwords from active matrix/buffer A `g_menuVehicleStateA` (`0x004C5140`) to saved buffer A `g_menuSavedVehicleStateA` (`0x004C52A0`).
   - Copies 16 dwords from active matrix/buffer B `g_menuVehicleStateB` (`0x004C4E88`) to saved buffer B `g_menuSavedVehicleStateB` (`0x004C52E0`).
2. Snapshots 5 scalar 32-bit state variables and 1 scalar 16-bit state word into the saved state block:
   - `g_menuSavedVehicleState4c5320 = g_menuVehicleState4c5298`
   - `g_menuSavedVehicleState4c5324 = g_menuVehicleState4c4e40`
   - `g_menuSavedVehicleState4c5328 = g_menuVehicleState4c529c`
   - `g_menuSavedVehicleState4c532c = g_menuVehicleState4c50cc`
   - `g_menuSavedVehicleState4c5330 = g_menuVehicleState4c4e44`
   - `g_menuSavedVehicleState4c5334 = g_menuVehicleState4c4e58` (16-bit)
3. Returns with no caller-saved registers modified other than `eax`, `ecx`, `edx`.

## Callers and Integration
Called across 6 call sites in the vehicle preview subsystem:
- `0x004109B0` in `sub_00410930`
- `0x00410ACD`, `0x00410AD4` in `sub_004109D0`
- `0x00410DCA`, `0x00410EF4` in `sub_00410D80`
- `0x00411791` in `sub_00411640`

## Validation
- Reconstructed in readable C89 in `decomp/src/menu.c` and declared in `decomp/include/menu.h`.
- Differential Unicorn emulation in `tools/verify_menu.py` (Test 52):
  - 30 differential trials evaluating deterministic and randomized values across all 32 matrix dwords and 6 scalar fields.
  - Verifies exact register preservation (`ebx`, `esi`, `edi`, `ebp`), stack balance, and byte-for-byte memory snapshot equality.
- Validated via `tools/verify_matching.py` and `tools/verify_fidelity.py`.

The subsequent [native schedule](windows_menu_preview_snapshot_schedule.md)
recovers the complete106-byte relocation-aware match and records current ordered
load/store,register/flags,partial-fault and relative-layout evidence. The retired
behavioral results above do not establish those stronger claims.
