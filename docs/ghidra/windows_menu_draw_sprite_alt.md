# Menu_DrawSpriteAlt

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x00411B10`
- RVA: `0x00011B10`
- Size: 47 bytes (`0x2F`)
- SHA-256: `a0434b9da2d9c16afc45ccbc65077c0c2f20ff88e8148ce611104d7a2dc068f8`
- Calling Convention: `__cdecl`
- Parameters: `GfxSpriteHandle *handle, int32_t x, int32_t y`
- Return Value: `void`
- FPO: `(47, 3, 3, 7)` (47 bytes, 3 local dwords, 3 parameter dwords, prolog 7, uses FPO frame)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Assembly Implementation
```x86asm
0x00411B10: 8b442408         mov       eax, dword ptr [esp + 8]
0x00411B14: 83ec0c           sub       esp, 0xc
0x00411B17: c1e008           shl       eax, 8
0x00411B1A: 90               nop
0x00411B1B: 8d4c2400         lea       ecx, [esp]
0x00411B1F: 6a00             push      0
0x00411B21: 8b542414         mov       edx, dword ptr [esp + 0x14]
0x00411B25: 51               push      ecx
0x00411B26: 89442408         mov       dword ptr [esp + 8], eax
0x00411B2A: 52               push      edx
0x00411B2B: 8b442424         mov       eax, dword ptr [esp + 0x24]
0x00411B2F: c1e008           shl       eax, 8
0x00411B32: 89442410         mov       dword ptr [esp + 0x10], eax
0x00411B36: e8e5510400       call      0x456d20
0x00411B3B: 83c418           add       esp, 0x18
0x00411B3E: c3               ret
```

## Behavior and Semantics
1. `Menu_DrawSpriteAlt` is an identical duplicate instance of `Menu_DrawSprite` (`0x0040B7A0`) compiled into the executable from the original translation units.
2. Converts integer coordinates `(x, y)` to 24.8 fixed point (`x << 8`, `y << 8`) stored into a local `Point2D pos` structure on the stack.
3. Invokes `Gfx_DrawDispatch(handle, &pos, NULL)` (`0x00456D20`) with no active sprite transformation.
4. Cleans up stack allocations and returns.

## Callers and Integration
- Called at `0x00411A0B` inside `Menu_DrawWidgetElement` during menu graphics presentation.

## Validation
- Reconstructed in readable C89 in `decomp/src/menu.c` and declared in `decomp/include/menu.h`.
- Differential Unicorn emulation in `tools/verify_menu.py` (Test 51):
  - 25 differential trials covering positive, negative, zero, boundary, and arbitrary random coordinates and handles.
  - Verifies exact register preservation (`ebx`, `esi`, `edi`, `ebp`), stack balance, and identical `Gfx_DrawDispatch` call records.
- Validated via `tools/verify_matching.py` and `tools/verify_fidelity.py`.
