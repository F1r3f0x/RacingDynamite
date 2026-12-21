# Menu_ResetCarPreviewState

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x0040CE90`
- RVA: `0x0000CE90`
- Size: 47 bytes (`0x2F`)
- SHA-256: `19387a1624254b653d35f8066f527b3721c2b672c720cd41a59e791a75682e35`
- Calling Convention: `__cdecl`
- Parameters: `void *arg` (passed by callers such as `Menu_ToggleScreenModeCallback`, unused by routine)
- FPO: `(47, 0, 1, 259)` (47 bytes, 0 locals, 1 parameter, 259 flags: `edi` preserved)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Relocations
- `0x0040CE94`: `0x0063A470` (`g_menuCarModelActiveSlots`)
- `0x0040CEA4`: `0x0063A458` (`g_menuNetworkLobbyTickCounter`)
- `0x0040CEAA`: `0x0063A464` (`g_menuNetworkReadyRetryTicks`)
- `0x0040CEB0`: `0x0063A3DC` (`g_menuNetworkHostPeerSlot`)
- `0x0040CEBA`: `0x0063A45C` (`g_menuSelectedCarPreviewIndex`)

## Assembly Implementation
```x86asm
0x0040CE90: push       edi
0x0040CE91: xor        eax, eax
0x0040CE93: mov        edi, 0x63a470
0x0040CE98: mov        ecx, 0x17
0x0040CE9D: rep stosd  dword ptr es:[edi], eax
0x0040CE9F: xor        ecx, ecx
0x0040CEA1: pop        edi
0x0040CEA2: mov        dword ptr [0x63a458], ecx
0x0040CEA8: mov        dword ptr [0x63a464], ecx
0x0040CEAE: mov        dword ptr [0x63a3dc], 0xffffffff
0x0040CEB8: mov        dword ptr [0x63a45c], ecx
0x0040CEBE: ret
```

## Behavior and Semantics
1. Preserves `edi` on stack.
2. Clears 23 dwords (92 bytes) of `g_menuCarModelActiveSlots` at `0x0063A470` to zero using `rep stosd`.
3. Restores `edi`.
4. Resets `g_menuNetworkLobbyTickCounter` (`0x0063A458`) to `0`.
5. Resets `g_menuNetworkReadyRetryTicks` (`0x0063A464`) to `0`.
6. Sets `g_menuNetworkHostPeerSlot` (`0x0063A3DC`) to `-1` (`0xFFFFFFFF`).
7. Resets `g_menuSelectedCarPreviewIndex` (`0x0063A45C`) to `0`.
8. Returns.

## Callers and Integration
- `Menu_ToggleScreenModeCallback` (`0x00404610`, RVA `0x4610`) invokes `Menu_ResetCarPreviewState(g_menuLobbyState)` when toggling fullscreen/windowed modes to reset the car preview model state.
- Referenced across menu car selection workflows to re-initialize 3D car model slot reservations.

## Validation
- Tested via differential Unicorn emulation in `tools/verify_menu.py` (Test 42).
- Verifies register preservation (`ebx`, `esi`, `edi`, `ebp`, stack pointer) and identical state updates across 20 randomized poisoned trials.
- Validated via `tools/verify_matching.py` and `tools/verify_fidelity.py`.

The [reviewed C behavior](../ports/race-viewport-effects.md#car-preview-reset) checks both direction states, the fault prefix and the authenticated caller with modeled display services.
