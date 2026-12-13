# Windows handle secondary registration, slot release, slot close, and ID close (2026-10-16)

Bounded reconstruction of the remaining four handle-table routines in
`decomp/src/mem.c` and `decomp/include/mem.h`:

- `Mem_RegisterSecondaryHandle` (VA `0x0045B2E0`, RVA `0x0005B2E0`, 120 bytes)
- `Mem_ReleaseHandleSlot` (VA `0x0045B3E0`, RVA `0x0005B3E0`, 33 bytes)
- `Mem_CloseHandleSlot` (VA `0x0045B450`, RVA `0x0005B450`, 51 bytes)
- `Mem_CloseHandleId` (VA `0x0045B490`, RVA `0x0005B490`, 84 bytes)

All evidence is recovered from authentic `Ignition/Ignition/IGN_WIN.EXE`
(915,968 bytes, SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
PE32 x86 image base `0x00400000`). Semantic symbol names and module placement
(`mem.c`) follow the surrounding Lisa 2 handle-table block (`0x0045B1B0` through
`0x0045B4E3`).

## Independently recovered contracts

### 1. `Mem_RegisterSecondaryHandle` (`0x0045B2E0`, RVA `0x5b2e0`, 120 bytes)

- **Extent & FPO**: `[0x0045B2E0, 0x0045B358)`, 120 bytes / 27 instructions,
  followed by 8 `0xCC` (`INT3`) padding bytes. Embedded FPO entry `(120, 0, 1, 0)`.
- **Routine SHA-256**: `dd44aac588a75bf9312aebfec00da92affc293a37793660c56386e31f09b8100`.
- **ABI**: Standard x86 caller-cleanup (`cdecl`), 1 stack dword (`handle_id` at `ESP+4`),
  signed 32-bit `EAX` return, `ECX`/`EDX` scratch, nonvolatile registers untouched.
- **Behavior**:
  - Reads `g_memHandlesInitialized` (`0x004BAB38`). If `0`, returns `0` without
    reading or writing any slot array.
  - Scans `g_memHandleStatus[0..199]` (`0x005116E0 + index * 4`) in ascending order
    for the first `0` entry. If all 200 slots are nonzero, returns `-1` (`0xFFFFFFFF`).
  - On the first free slot `index`:
    1. Reads `context = g_memPendingContext` (`0x0063C690`).
    2. Writes `g_memHandleStatus[index] = 1U` (`0x005116E0 + index * 4`).
    3. Writes `g_memHandleFlags[index] = 0x20000U` (`0x00511D20 + index * 4`),
       marking the handle for pass 1 of `Mem_ShutdownHandles` (`0x0045B240`).
    4. Writes `g_memHandleContexts[index] = context` (`0x00510BF0 + index * 4`).
    5. Writes `g_memRegisteredHandleIds[index] = handle_id` (`0x005113C0 + index * 4`).
    6. Reads `g_memPendingParameter` (`0x0063C698`) and writes
       `g_memHandleParameters[index]` (`0x00510F10 + index * 4`).
    7. Reads `g_memPendingCallback` (`0x0063C694`) and writes
       `g_memHandleCallbacks[index]` (`0x00511A00 + index * 4`).
    8. Returns `index` in `EAX`.

### 2. `Mem_ReleaseHandleSlot` (`0x0045B3E0`, RVA `0x5b3e0`, 33 bytes)

- **Extent & FPO**: `[0x0045B3E0, 0x0045B401)`, 33 bytes / 8 instructions,
  followed by 15 `0xCC` (`INT3`) padding bytes. Embedded FPO entry `(33, 0, 1, 0)`.
- **Routine SHA-256**: `d15d33f0231df57ee5bb9a14e348263301c9d338cf73d1f5ca77da67d7265789`.
- **ABI**: Standard x86 caller-cleanup (`cdecl`), 1 stack dword (`slot_index` at `ESP+4`),
  `EAX` return (`0` disabled, `1` enabled), nonvolatile registers untouched.
- **Behavior**:
  - Reads `g_memHandlesInitialized` (`0x004BAB38`). If `0`, returns `0`.
  - Otherwise writes `0U` directly to `g_memHandleStatus[slot_index]`
    (`0x005116E0 + slot_index * 4`) without reading the prior status or invoking any
    callback, and returns `1`.

### 3. `Mem_CloseHandleSlot` (`0x0045B450`, RVA `0x5b450`, 51 bytes)

- **Extent & FPO**: `[0x0045B450, 0x0045B483)`, 51 bytes / 13 instructions,
  followed by 13 `0xCC` (`INT3`) padding bytes. Embedded FPO entry `(51, 0, 1, 0)`.
- **Routine SHA-256**: `fce9e73da8adc9d74ad734f39b83f31a0826a7d825410cfbfad20e4877feabbb`.
- **ABI**: Standard x86 caller-cleanup (`cdecl`), 1 stack dword (`slot_index` at `ESP+4`),
  `EAX` return (`0` disabled, `1` enabled), `ECX`/`EDX` scratch, nonvolatile registers untouched.
- **Behavior**:
  - Reads `g_memHandlesInitialized` (`0x004BAB38`). If `0`, returns `0`.
  - Otherwise:
    1. Clears `g_memHandleStatus[slot_index] = 0U` (`0x005116E0 + slot_index * 4`).
    2. Reads `parameter = g_memHandleParameters[slot_index]` (`0x00510F10 + slot_index * 4`).
    3. Reads `callback = g_memHandleCallbacks[slot_index]` (`0x00511A00 + slot_index * 4`)
       and invokes `callback(parameter)` with caller stack cleanup (`add esp, 4`).
    4. Returns `1` in `EAX`.

### 4. `Mem_CloseHandleId` (`0x0045B490`, RVA `0x5b490`, 84 bytes)

- **Extent & FPO**: `[0x0045B490, 0x0045B4E4)`, 84 bytes / 26 instructions,
  followed by 12 `0xCC` (`INT3`) padding bytes. Embedded FPO entry `(84, 0, 1, 0x209)`.
- **Routine SHA-256**: `d5170f9b1e7b6f038caf5c12bcc7693a7bd7be4742fcd6af4e3b739e05d7a4be`.
- **ABI**: Standard x86 caller-cleanup (`cdecl`), 1 stack dword (`handle_id` at `ESP+4`),
  `EAX` return (`0` disabled, `1` enabled), `ESI`/`EDI` saved and restored.
- **Behavior**:
  - Reads `g_memHandlesInitialized` (`0x004BAB38`). If `0`, returns `0`.
  - Otherwise scans `index = 0..199` in ascending order:
    - Reads `g_memHandleStatus[index]` (`0x005116E0 + index * 4`). If not `1U`, continues.
    - Reads `g_memRegisteredHandleIds[index]` (`0x005113C0 + index * 4`). If not equal
      to `handle_id`, continues.
    - On match:
      1. Writes `g_memHandleStatus[index] = 0U`.
      2. Reads `parameter = g_memHandleParameters[index]` (`0x00510F10 + index * 4`).
      3. Reads `callback = g_memHandleCallbacks[index]` (`0x00511A00 + index * 4`)
         and invokes `callback(parameter)` (`add esp, 4`).
  - Returns `1` in `EAX` after completing all 200 slot checks.

## Validation

Differential x86 emulation in `tools/verify_matching.py` validates all four compiled C89
implementations in `decomp/src/mem.c` against authentic `IGN_WIN.EXE` instructions in
Unicorn across all 200 slot indices, disabled/enabled states, duplicate IDs, exact
read/write/callback event ordering, and callback state mutations:

- `Mem_RegisterSecondaryHandle` (`0x5b2e0`): 389 differential cases
- `Mem_ReleaseHandleSlot` (`0x5b3e0`): 325 differential cases
- `Mem_CloseHandleSlot` (`0x5b450`): 325 differential cases
- `Mem_CloseHandleId` (`0x5b490`): 383 differential cases
