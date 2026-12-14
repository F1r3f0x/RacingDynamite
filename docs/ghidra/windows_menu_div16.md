# Menu_Div16

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x00412640`
- RVA: `0x00012640`
- Size: 35 bytes (`0x23`)
- SHA-256: `dc676d99bd5606962dc1368619090c3aa546f8d46ada4907a30af4b0b6801524`
- Calling Convention: `__cdecl`
- Parameters: `int32_t num, int32_t denom`
- Return Value: `int32_t` (in `eax`)
- FPO: `(35, 1, 2, 260)` (35 bytes, 1 local dword, 2 parameters, prolog 4, uses FPO frame)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Relocations
- None (pure register and stack arithmetic)

## Assembly Implementation
```x86asm
0x00412640: 83ec04           sub       esp, 4
0x00412643: 53               push      ebx
0x00412644: 8b44240c         mov       eax, dword ptr [esp + 0xc]
0x00412648: 8b5c2410         mov       ebx, dword ptr [esp + 0x10]
0x0041264C: 8bd0             mov       edx, eax
0x0041264E: c1e010           shl       eax, 0x10
0x00412651: c1fa10           sar       edx, 0x10
0x00412654: f7fb             idiv      ebx
0x00412656: 89442404         mov       dword ptr [esp + 4], eax
0x0041265A: 8b442404         mov       eax, dword ptr [esp + 4]
0x0041265E: 5b               pop       ebx
0x0041265F: 83c404           add       esp, 4
0x00412662: c3               ret
```

## Behavior and Semantics
1. Allocates 4 bytes of local stack space (`sub esp, 4`) and preserves callee-saved register `ebx` (`push ebx`).
2. Loads parameter `num` from `[esp + 0x0c]` into `eax` and `denom` from `[esp + 0x10]` into `ebx`.
3. Constructs a 64-bit signed integer across `edx:eax` representing `(int64_t)num << 16`:
   - `mov edx, eax` copies `num` to `edx`.
   - `shl eax, 0x10` shifts the low word into the high word of `eax`, zeroing the low 16 bits.
   - `sar edx, 0x10` arithmetic shifts `edx` right by 16 bits, sign-extending the upper 16 bits of `num` across all 32 bits of `edx`.
4. Executes signed 64-bit by 32-bit division `idiv ebx`:
   - Divides `edx:eax` by `ebx`.
   - Quotient is stored in `eax`, remainder in `edx`.
5. Spills and reloads quotient: `mov [esp + 4], eax` followed by `mov eax, [esp + 4]` (standard MSVC 4.x/5.x intermediate stack return temporary).
6. Restores `ebx` (`pop ebx`), frees local stack space (`add esp, 4`), and returns quotient in `eax`.

## Callers and Integration
- Called at `0x00412E36`
- Called at `0x00412E57`
- Called at `0x00412F04`
- Called at `0x00412F25`
All four sites belong to Menu_EmitSpatialTreeNodeTriangles at VA 0x00412D70.

## Behavioral review

The [triangle emitter](../../decomp/src/menu.c) divides X differences by
Z differences to form signed 16.16 edge slopes. Each result truncates
toward zero. A zero divisor or quotient outside the signed 32-bit range
causes a processor divide error. A quotient of −2,147,483,648 is valid.
The [comparison](../../tests/menu_spatial_slope/contract.py) checks
results, argument preservation and interrupt 0 against Windows. The C
implementation builds the fraction from the remainder and deliberately
uses a signed overflow division for the out-of-range path on VC4.2 x86.

The [native emitter test](../../tests/menu_spatial_slope/caller.c) uses
one triangle with three distinct Z values. Its two records store slopes
in opposite sort orders and share the long edge. The
[review](../../tracking/behavior/0x12640.json) excludes private stack and
register state on faults, exception recovery and validation of the whole
grid builder.

## Historical validation
- Reconstructed in readable C89 in `decomp/src/menu.c` and declared in `decomp/include/menu.h`.
- Differential Unicorn emulation in `tools/verify_menu.py` (Test 54):
  - 35 differential trials testing zero numerator, combinations of positive and negative inputs, typical screen projection coordinates (320, 240, 640, 480), and large values.
  - Verifies exact register preservation (`ebx`, `esi`, `edi`, `ebp`) and quotient fidelity in `eax`.
- Validated via `tools/verify_matching.py` and `tools/verify_fidelity.py`.
