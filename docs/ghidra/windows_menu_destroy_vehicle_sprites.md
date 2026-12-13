# Menu_DestroyVehicleSprites

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x00410D20`
- RVA: `0x00010D20`
- Size: 73 bytes (`0x49`)
- SHA-256: `3030b2678c33d6de07beed4c0523cdf06b978c793389e8a83ed7099930b304a2`
- Calling Convention: `__cdecl`
- Parameters: `void`
- Return Value: `int32_t` (`1` in `eax`)
- FPO: `(73, 0, 0, 0x0106)` (73 bytes, 0 locals, 0 parameters, prolog 6, 1 saved reg `esi`, uses FPO frame)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Relocations
- `0x00410D22`: `0x004C5108` (`g_menuVehicleModelData`)
- `0x00410D28`: `0x004C4CB0` (`g_menuVehicleSpriteTable`)
- `0x00410D5C`: `0x004C4E40` (sentinel end address of `g_menuVehicleSpriteTable`)

## Assembly Implementation
```x86asm
0x00410D20: 56               push      esi
0x00410D21: a108514c00       mov       eax, dword ptr [0x4c5108]
0x00410D26: 50               push      eax
0x00410D27: beb04c4c00       mov       esi, 0x4c4cb0
0x00410D2C: e88f870500       call      0x4694c0
0x00410D31: 83c404           add       esp, 4
0x00410D34: 8b06             mov       eax, dword ptr [esi]
0x00410D36: 85c0             test      eax, eax
0x00410D38: 740b             je        0x410d45
0x00410D3A: 50               push      eax
0x00410D3B: 6a00             push      0
0x00410D3D: e8fe5f0400       call      0x456d40
0x00410D42: 83c408           add       esp, 8
0x00410D45: 8b4604           mov       eax, dword ptr [esi + 4]
0x00410D48: 85c0             test      eax, eax
0x00410D4A: 740b             je        0x410d57
0x00410D4C: 50               push      eax
0x00410D4D: 6a00             push      0
0x00410D4F: e8ec5f0400       call      0x456d40
0x00410D54: 83c408           add       esp, 8
0x00410D57: 83c608           add       esi, 8
0x00410D5A: 81fe404e4c00     cmp       esi, 0x4c4e40
0x00410D60: 72d2             jb        0x410d34
0x00410D62: b801000000       mov       eax, 1
0x00410D67: 5e               pop       esi
0x00410D68: c3               ret
```

## Behavior and Semantics
1. Reads `g_menuVehicleModelData` (`0x004C5108`) and passes it to `free` (`0x004694C0`, standard C/C++ delete/free runtime helper).
2. Initializes pointer `esi` to start of `g_menuVehicleSpriteTable` (`0x004C4CB0`).
3. Iterates over 50 sprite-handle pairs (400 bytes total, from `0x004C4CB0` up to `0x004C4E40`):
   - Inspects `[esi + 0]`; if non-zero, calls `Gfx_HandleOpDispatch(NULL, handle)` to release the primary sprite handle.
   - Inspects `[esi + 4]`; if non-zero, calls `Gfx_HandleOpDispatch(NULL, handle)` to release the secondary sprite handle.
   - Advances `esi` by 8 bytes (`add esi, 8`).
4. Upon completing all 50 entries, loads `1` into `eax`, restores `esi`, and returns.

## Callers and Integration
- Sole caller: `Menu_Shutdown` at `0x00403908` (`IGN_WIN.EXE @ 0x004038F0`), which invokes this routine to tear down vehicle sprite assets and model memory prior to sound system and memory pool release.

## Validation
- Reconstructed in readable C89 in `decomp/src/menu.c` and declared in `decomp/include/menu.h`.
- Differential Unicorn emulation in `tools/verify_menu.py` (Test 50):
  - 30 differential trials across combinations of null/allocated model data pointers and full/partial/sparse sprite handle configurations.
  - Verifies exact register preservation (`ebx`, `esi`, `edi`, `ebp`), return code `1` in `eax`, identical heap `free()` call recording, and identical `Gfx_HandleOpDispatch` release calls.
- Validated via `tools/verify_matching.py` and `tools/verify_fidelity.py`.
