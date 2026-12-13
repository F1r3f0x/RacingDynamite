# Windows Menu: Menu_GetDeltaTime (0x00403DF0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00403DF0`
- **Relative Virtual Address (RVA)**: `0x3DF0`
- **Byte Size**: `117` bytes
- **FPO Record**: `(117, 2, 0, 23)` -> 117 bytes, 2 locals (8 bytes for double), 0 parameters, flags 23
- **SHA-256 Digest**: `8fa37d2cad0f1df25d935bd69234249a36da950bbccc002042b3f23181b3f616`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_GetDeltaTime` (`0x00403DF0`) calculates the frame delta time (elapsed seconds) for the menu loop subsystem. It is called at the beginning of `Menu_Tick` (`0x00402C00` at `0x00402C1B`), where the returned delta time is stored into `g_menuDeltaTime` (`0x004BEB40`) and subsequently used to age on-screen notifications, drive menu animations, and govern vehicle carousel rotations.

### Algorithm & Clamping

1. Loads the 32-bit timestamp `g_nativeLastFrameTime` (`0x0049373C`) as a signed integer.
2. Multiplies by the time conversion scale factor `0.036` (`0x00479110` in `.rdata`), producing the current time `now` in extended precision.
3. Computes `dt = now - g_menuLastTime` (`0x004BF568`) and updates `g_menuLastTime = now`.
4. Checks if `dt == 0.0` (testing 63 bits excluding sign bit). If zero, clamps `dt = 0.01` (`0x3F847AE147AE147B`) to prevent division by zero in downstream physics or rate computations.
5. Compares `dt` against the maximum threshold `10.8` (`0x00479128` in `.rdata`). If `dt > 10.8`, clamps `dt = 10.8` (`0x4025999999999999`).
6. Returns the clamped delta time in `st(0)`.

### Signature

```c
double Menu_GetDeltaTime(void);
```

### Parameters & Calling Convention

- Calling convention: `__cdecl`
- Parameters: none (`void`)
- Return value: `double` (returned via FPU top of stack `st(0)`)
- State accessed/mutated:
  - Read: `g_nativeLastFrameTime` (VA `0x0049373C`, `uint32_t` / `int32_t`)
  - Read/Write: `g_menuLastTime` (VA `0x004BF568`, `double`)
  - Constants: `0.036` (VA `0x00479110`), `10.8` (VA `0x00479128`), `0.01` (immediate)
