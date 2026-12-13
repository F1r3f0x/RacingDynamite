# Windows Authentic Race: Screen Buffer Copy and Presentation Dispatch

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains the in-race frame presentation entry points in `.text`:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Race_PresentScreen` | `0x46410` / `0x00446410` | 99 bytes | `(99, 0, 0, 0)` | `c082c75f6884e0f48cead6dba69d532eeaacaf618ea53c56b891015742f529d5` |
| `Race_PresentScreenThunk` | `0x3E6C0` / `0x0043E6C0` | 5 bytes | `(5, 0, 0, 0)` | `fdcd62ea9be30682a19035d11b4b5e4cd1b31dc995ccc177544571f55619fa34` |

Both routines omit frame pointers (`fUseBP = 0`) and have zero parameters on stack (`cdecl void(void)`).

## 2. Disassembly & Algorithmic Breakdown

### 2.1 `Race_PresentScreen` (`0x00446410`)

Signature:
```c
void Race_PresentScreen(void);
```

Disassembly:
```x86
0x00446410:  mov      eax, dword ptr [0x4949c4]     ; g_raceViewportMode4949C4
0x00446415:  push     0
0x00446417:  push     0
0x00446419:  cmp      eax, 1
0x0044641C:  jne      0x446442
0x0044641E:  push     0x50e778                      ; &g_nativePrimarySurface
0x00446423:  mov      eax, dword ptr [0x563c10]     ; g_gameHeight563C10
0x00446428:  push     eax
0x00446429:  mov      eax, dword ptr [0x553000]     ; g_gameWidth553000
0x0044642E:  push     eax
0x0044642F:  push     0
0x00446431:  push     0
0x00446433:  push     eax
0x00446434:  push     0x563db0                      ; g_gameSurfaceBuffer563DB0
0x00446439:  call     0x456b70                      ; Gfx_SurfaceCopyPixelsDispatch
0x0044643E:  add      esp, 0x24
0x00446441:  ret
0x00446442:  push     0x50e688                      ; &g_nativeType1Surfaces[0]
0x00446447:  mov      eax, dword ptr [0x563c10]     ; g_gameHeight563C10
0x0044644C:  push     eax
0x0044644D:  mov      eax, dword ptr [0x553000]     ; g_gameWidth553000
0x00446452:  push     eax
0x00446453:  push     0
0x00446455:  push     0
0x00446457:  push     eax
0x00446458:  push     0x563db0                      ; g_gameSurfaceBuffer563DB0
0x0044645D:  call     0x456b70                      ; Gfx_SurfaceCopyPixelsDispatch
0x00446462:  add      esp, 0x24
0x00446465:  push     0x50e688                      ; &g_nativeType1Surfaces[0]
0x0044646A:  call     0x456c90                      ; Gfx_PresentSurfaceNative
0x0044646F:  add      esp, 4
0x00446472:  ret
```

When `g_raceViewportMode4949C4 == 1` (direct primary surface rendering mode):
- Copies 64000-byte software buffer `g_gameSurfaceBuffer563DB0` directly to `g_nativePrimarySurface` without an explicit flip.
Otherwise (default windowed/backbuffered rendering):
- Copies `g_gameSurfaceBuffer563DB0` to `g_nativeType1Surfaces[0]` (the primary backbuffer).
- Flips/presents the backbuffer via `Gfx_PresentSurfaceNative`.

### 2.2 `Race_PresentScreenThunk` (`0x0043E6C0`)

Signature:
```c
void Race_PresentScreenThunk(void);
```

Disassembly:
```x86
0x0043E6C0:  jmp      0x446410
```

Unconditional direct jump to `Race_PresentScreen`.

## 3. Callers & Usage

- `Race_PresentScreenThunk` (`0x0043E6C0`): Invoked at 6 call sites in race frame rendering loops:
  - `0x004177F3`, `0x00417B6D`, `0x00417C27`, `0x00417C79`
  - `0x0042088C`, `0x0042096C`
- `Race_PresentScreen` (`0x00446410`): Invoked at 4 call sites in frame composition loops:
  - `0x004183C2`, `0x004184B6`, `0x00418A47`, `0x00418B55`

## 4. Verification Plan

1. Integrate declarations into `decomp/include/race.h`.
2. Implement readable C89 bodies in `decomp/src/race.c`.
3. Export symbols in `tools/build_decomp.py` (`RACE_EXPORTS`) and `tools/verify_matching.py`.
4. Extend `tools/verify_race.py` with 50+ differential Unicorn emulation trials per routine against authentic `IGN_WIN.EXE`:
   - Viewport mode 0 (backbuffered flip) and mode 1 (direct copy)
   - Width and height configurations (`320x200`, `640x480`, `320x240`)
   - Verify argument passing, call order, and surface pointer addresses
   - Verify thunk dispatch transparently produces identical call traces
5. Synchronize `database/decomp.db` and commit.
