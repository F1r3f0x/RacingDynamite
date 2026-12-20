# Menu_GetVehiclePreviewDeltaTime

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x004115B0`
- RVA: `0x000115B0`
- Size: 117 bytes (`0x75`)
- SHA-256: `57c964f9ef6d2a65c53d881cb53f359674a2604718aa67020197e0d95f1f83d1`
- Calling Convention: `__cdecl`
- Parameters: `void`
- Return Value: `double` (in `st(0)`)
- FPO: `(117, 2, 0, 23)` (117 bytes, 2 local dwords, 0 parameters, prolog 7, uses FPO frame)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Relocations
- `0x004115B2`: `0x0049373C` (`g_nativeLastFrameTime`)
- `0x004115B8`: `0x004C5290` (`g_menuVehiclePreviewTime`)
- `0x004115C0`: `0x004793A8` (constant double `0.04`)
- `0x004115CB`: `0x004C5290` (`g_menuVehiclePreviewTime`)
- `0x00411602`: `0x004793C0` (constant double `12.0`)

## Assembly Implementation
```x86asm
0x004115B0: db053c374900     fild      dword ptr [0x49373c]
0x004115B6: dd0590524c00     fld       qword ptr [0x4c5290]
0x004115BC: d9c9             fxch      st(1)
0x004115BE: dc0da8934700     fmul      qword ptr [0x4793a8]
0x004115C4: 83ec08           sub       esp, 8
0x004115C7: dce1             fsubr     st(1), st(0)
0x004115C9: dd1d90524c00     fstp      qword ptr [0x4c5290]
0x004115CF: dd5c2400         fstp      qword ptr [esp]
0x004115D3: 8b442404         mov       eax, dword ptr [esp + 4]
0x004115D7: 8b4c2400         mov       ecx, dword ptr [esp]
0x004115DB: 25ffffff7f       and       eax, 0x7fffffff
0x004115E0: 0bc1             or        eax, ecx
0x004115E2: 7518             jne       0x4115fc
0x004115E4: c74424007b14ae47 mov       dword ptr [esp], 0x47ae147b
0x004115EC: c7442404e17a843f mov       dword ptr [esp + 4], 0x3f847ae1
0x004115F4: dd442400         fld       qword ptr [esp]
0x004115F8: 83c408           add       esp, 8
0x004115FB: c3               ret
0x004115FC: dd442400         fld       qword ptr [esp]
0x00411600: dc1dc0934700     fcomp     qword ptr [0x4793c0]
0x00411606: dfe0             fnstsw    ax
0x00411608: f6c441           test      ah, 0x41
0x0041160B: 7510             jne       0x41161d
0x0041160D: c744240000000000 mov       dword ptr [esp], 0
0x00411615: c744240400002840 mov       dword ptr [esp + 4], 0x40280000
0x0041161D: dd442400         fld       qword ptr [esp]
0x00411621: 83c408           add       esp, 8
0x00411624: c3               ret
```

## Behavior and Semantics
1. Reads `g_nativeLastFrameTime` (`0x0049373C`) as an integer and converts to float/double on the x87 FPU stack.
2. Scales by double constant `0.04` at `0x004793A8`: `now = (double)g_nativeLastFrameTime * 0.04`.
3. Subtracts previous preview timestamp `g_menuVehiclePreviewTime` (`0x004C5290`): `dt = now - g_menuVehiclePreviewTime`.
4. Updates `g_menuVehiclePreviewTime = now`.
5. Checks if `dt == 0.0` or `-0.0` via sign-bit masking: `(high & 0x7FFFFFFF) | low == 0`.
   - If zero, returns constant `0.01` (`0x3f847ae147ae147b`).
6. Otherwise compares `dt` against constant `12.0` (`0x4028000000000000`) at `0x004793C0`:
   - If `dt > 12.0`, clamps to `12.0`.
   - Otherwise returns `dt`.
7. Leaves the resulting delta time in x87 FPU top of stack `st(0)` upon return.

## Callers and Integration
- Called at `0x0041099F` in `Menu_InitVehiclePreview`
- Called at `0x004109E4` in `Menu_UpdateVehiclePreview`

## Validation
- Reconstructed in readable C89 in `decomp/src/menu.c` and declared in `decomp/include/menu.h`.
- Differential Unicorn emulation in `tools/verify_menu.py` (Test 53):
  - 30 differential trials testing progression of timestamp values, zero delta condition returning `0.01`, normal rates, and clamped deltas exceeding `12.0`.
  - Verifies exact register preservation (`ebx`, `esi`, `edi`, `ebp`), return double fidelity in `st(0)`, and state update of `g_menuVehiclePreviewTime`.
- Validated via `tools/verify_matching.py` and `tools/verify_fidelity.py`.
