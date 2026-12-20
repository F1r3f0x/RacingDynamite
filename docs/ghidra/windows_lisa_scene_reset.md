# Windows Authentic Race: Lisa Scene Command Buffer Reset and Clear Dispatch

## Actual producer-to-clear chain, 2026-10-30

`Race_SceneReset` now has direct execution proof through the actual public race
bridge, complete command hub and viewport-clear renderer. None of those children
is replaced by a successful model in this contract. The original61-byte body,
FPO `(61,0,0,0)`,32-byte bridge and250-byte hub are independently authenticated;
fresh Ghidra entry/caller evidence agrees with the local PE. Active Ghidra
identity remains the user-provided assumption, not an automated certification.
The existing C89 race/menu/Lisa modules compile directly through the provisional
whole-module Clang COMDAT/GCC x87 binding documented in the bridge evidence.
Unrelated nonreturning link boundaries must all disappear from the final map;
that map, generated boundary source/inventory and native binaries are archived.

The earlier C reconstruction cached both global buffer pointers. Two controlled
aliases into the actual pointer cells exposed this defect in differential
execution: it continued writing image state after original code had reloaded
a now-null pointer and faulted. The producer now reads packet storage first,
reloads the live command pointer for each list publication, then reloads packet
storage for each of the three clear-command fields. Explicit volatile DWORD
publications and the existing named12-byte `LisaRasterClearCommand` preserve
store widths/order and partial faults. This corrects the reconstruction, not
an original game bug; no gameplay fix or compatibility toggle is introduced.
Original source filename remains unknown. The routine's interface is void:
incidental EAX after the child return is deliberately not a result claim.

`uv run tools/verify_race_scene_reset_chain.py --record` validates65 root pairs
in emulation and native Windows. Cases cover320x200/640x480 and clipped viewports,
16-pixel/tail widths, unaligned frame starts, all12 canonical masked x87 modes,
packet/list overlap, independent/empty/error command lists, null pointers,
protected partial list/packet publications, palette/frame faults and clear
writes overwriting their own unread list tail. The original zero-block and
zero-row clear bugs retain their guarded overrun faults. Two extra cases call
the root twice on the same native worker without reinitializing shared state
or the arena, proving persistent320x200/640x480 followups.

The65 roots include19 actual faults,407,910 ordered emulated RAM/publication/
chain-entry events,57 bridge entries,57 hub entries and51 clear entries. A
separate scalar metadata/viewport oracle checks the complete successful1MiB
arena, rather than comparing only two implementations. All selected state
also compares. Native probes use actual HIGHLOW original relocation and forced
DLL relocation; three hardware execution breakpoints observe bridge/hub/clear
entry order without patching original instructions. Stack and four nonvolatile
registers, x87 control/empty tags and unchanged independent MXCSR are checked.

The existing globals are reused: command pointer63C5BC, packet pointer63C600
and the32-byte shared context498730. The initial context bytes are checked
against `0,0,0,0,0,0,319,199` before fixture setup. Only exact published module
context pointers, the one deliberately self-referential packet pointer and
the established span/quad pointers undergo symbolic relocation normalization;
arbitrary constants/addresses are not erased. The two controlled pointer-cell
aliases are covered, while arbitrary other image aliases/concurrency remain
unverified. Input image-state read order, private fault GPR/flags/FP-stack/stack,
pending/unmasked traps and full startup/frame/game acceptance remain outside
scope. The modern CRT/UCRT constructor binding and original compiler/Win95/
raw-instruction-linked limitations remain explicit.

The real scene reset is now observable rendering integration, not a playable
game or completed frame loop. The full registry has115 contracts; completion
requires fresh applicable proof, fidelity/export consistency and staged checks.
Next recover the actual script-frame packet producer at RVA10440 and continue
scene/loading/frame orchestration, then native startup/menu/input/audio/races.
Earlier verification-plan text below is historical; producer unit contracts
still expose their modeled-boundary scope separately from this real chain.


Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains the Lisa 3D scene reset routine in `.text`:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Race_SceneReset` | `0x3E6D0` / `0x0043E6D0` | 61 bytes | `(61, 0, 0, 0)` | `63354a4488a84e8ce392ad5e3eddfc4cebe0ed7c1df77771fc72afc6dd7b34ab` |

The routine omits the frame pointer (`fUseBP = 0`) and has zero stack parameters (`__cdecl void(void)`).

Adjacent helper in `.text`:
| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Race_ExecuteRasterCommands` | `0x38030` / `0x00438030` | 32 bytes | None (Standard EBP frame) | `db7a1f97ae4459a820c59c5597621044162e769bd3e5d2e87ab9ef78b6d8f91e` |

## 2. Disassembly & Algorithmic Breakdown

### 2.1 `Race_SceneReset` (`0x0043E6D0`)

Signature:
```c
void Race_SceneReset(void);
```

Disassembly:
```x86
0x0043E6D0:  mov      eax, dword ptr [0x63c600]     ; eax = g_lisaRasterPacketStorage
0x0043E6D5:  mov      ecx, dword ptr [0x63c5bc]     ; ecx = g_lisaDrawCommands
0x0043E6DB:  mov      dword ptr [ecx], eax          ; g_lisaDrawCommands[0] = g_lisaRasterPacketStorage
0x0043E6DD:  xor      ecx, ecx                      ; ecx = 0
0x0043E6DF:  mov      edx, dword ptr [0x63c5bc]     ; edx = g_lisaDrawCommands
0x0043E6E5:  mov      dword ptr [edx + 4], ecx      ; g_lisaDrawCommands[1] = 0 (NULL terminator)
0x0043E6E8:  push     0x498730                      ; push &g_menuRenderPacketWord0
0x0043E6ED:  mov      eax, dword ptr [0x63c600]     ; eax = g_lisaRasterPacketStorage
0x0043E6F2:  mov      dword ptr [eax], ecx          ; packet[0] = 0
0x0043E6F4:  mov      eax, dword ptr [0x63c600]     ; eax = g_lisaRasterPacketStorage
0x0043E6F9:  mov      dword ptr [eax + 4], ecx      ; packet[1] = 0
0x0043E6FC:  mov      eax, dword ptr [0x63c600]     ; eax = g_lisaRasterPacketStorage
0x0043E701:  mov      dword ptr [eax + 8], ecx      ; packet[2] = 0
0x0043E704:  call     0x438030                      ; Race_ExecuteRasterCommands(&g_menuRenderPacketWord0)
0x0043E709:  add      esp, 4                        ; cdecl caller stack cleanup
0x0043E70C:  ret
```

Algorithmic steps:
1. Links the first draw command node:
   `g_lisaDrawCommands[0] = (uint32_t)g_lisaRasterPacketStorage;`
2. Null-terminates the command list:
   `g_lisaDrawCommands[1] = 0;`
3. Zeroes out the initial 12 bytes of packet storage:
   `((uint32_t *)g_lisaRasterPacketStorage)[0] = 0;`
   `((uint32_t *)g_lisaRasterPacketStorage)[1] = 0;`
   `((uint32_t *)g_lisaRasterPacketStorage)[2] = 0;`
4. Dispatches raster commands by calling `Race_ExecuteRasterCommands(&g_menuRenderPacketWord0)`.

### 2.2 `Race_ExecuteRasterCommands` (`0x00438030`)

Signature:
```c
int32_t Race_ExecuteRasterCommands(const volatile MenuRasterContext *context);
```

Disassembly:
```x86
0x00438030:  push     ebp
0x00438031:  mov      ebp, esp
0x00438033:  sub      esp, 4
0x00438036:  push     esi
0x00438037:  push     edi
0x00438038:  push     esi
0x00438039:  push     edi
0x0043803A:  mov      esi, dword ptr [ebp + 8]      ; context pointer
0x0043803D:  call     0x44f0e9                      ; Lisa rasterizer kernel dispatcher
0x00438042:  mov      dword ptr [ebp - 4], eax
0x00438045:  pop      edi
0x00438046:  pop      esi
0x00438047:  mov      eax, dword ptr [ebp - 4]
0x0043804A:  pop      edi
0x0043804B:  pop      esi
0x0043804C:  mov      esp, ebp
0x0043804E:  pop      ebp
0x0043804F:  ret
```

This is the authentic standard cdecl wrapper supplying `ESI = context` to the private 23-way rasterizer dispatcher kernel `0x0044F0E9`.

## 3. Callers & Usage

- `Race_SceneReset` (`0x0043E6D0`): Called at `0x0043E62B` by `Race_InitGraphicsScene` during viewport and scene setup before each race frame render.
- `Race_ExecuteRasterCommands` (`0x00438030`): Called at `0x00437B4B`, `0x00437DBA`, `0x0043E704` (`Race_SceneReset`), `0x0043F8E9`, `0x00440BC6`, `0x00445E9F`, `0x00445F17`.

## 4. Verification Plan

1. Add prototype in `decomp/include/race.h`.
2. Implement readable C89 in `decomp/src/race.c`.
3. Export `Race_SceneReset` and `Race_ExecuteRasterCommands` in `tools/build_decomp.py` and `tools/verify_matching.py`.
4. In `tools/verify_race.py`:
   - Register `Race_SceneReset` in `ROUTINES` and `EXPECTED_FPO`.
   - Add `g_lisaRasterPacketStorage` (`0x0063C600`) to `GLOBALS`.
   - Provide `Race_ExecuteRasterCommands` in `race_fixture.c`.
   - Add 50+ differential Unicorn emulation trials verifying memory stores, pointer transfers, argument checking, and register preservation against authentic `IGN_WIN.EXE`.
5. Update `database/decomp.db` and synchronize outputs.
