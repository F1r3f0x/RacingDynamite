# Windows frame-delta timer: `Timer_GetDeltaTime`

## Provenance and ABI

- Target: `Ignition/Ignition/IGN_WIN.EXE`, SHA-256
  `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
- VA `0x00420C00`, RVA `0x20C00`; complete FPO extent 263 bytes,
  digest `89fae4ec6985053b56038b7ca074dacf918202ef9a7ebeb41f77e83295735527`.
- FPO record `(263, 4, 0, 272)`. Ghidra reports a no-argument x86 routine
  returning its value in x87 `ST(0)`. With no parameters, caller versus callee
  stack cleanup is not independently distinguishable. The C reconstruction
  uses `double Timer_GetDeltaTime(void)`.
- The validation translation unit is compiled as 32-bit C89 with the existing
  provisional GCC toolchain. The original compiler and exact linked code
  generation remain unknown.

## Recovered state and behavior

The routine scales the signed 32-bit frame tick at VA `0x0049373C` by the
binary64 constant `0.036`, then subtracts the accumulator at VA `0x00603AD0`.
When the delta is at least one time unit, it advances that accumulator, updates
the instantaneous frame-rate estimate at VA `0x00494984`, its sum at
`0x00494988`, and sample count at `0x0049498C`. If the pause flag at
`0x00494990` is one and multiplayer mode at `0x00552F10` is two, the routine
adds the scaled delta to the pause-elapsed-milliseconds value at
`0x00525E48`. It then stores `(signed_tick - pause_elapsed_ms) * 0.001` as a
binary64 race time at VA `0x00553090`.

The resulting delta is returned through x87. The original cap constant at
`0x00479128` has bits `0x4025999999999999`, one representable binary64 value
below the nearest representation of decimal `10.8`; the C source retains that
value. The zero fallback is inside the `delta >= 1.0` branch and is therefore
unreachable for a zero delta in the observed control flow. The implementation
preserves that branch placement.

The Windows `Timer_` routines and frame accounting state belong to the existing
`platform` module. Pause and multiplayer state stay owned by the `race` module;
the platform routine accesses those declarations through the explicit module
boundary.

## Validation and limitations

`uv run tools/verify_platform.py` builds a focused validation DLL from the
production platform source and compares the authentic PE routine against C in
Unicorn. The full platform suite passed 2,291 differential trials with
byte-for-byte tracked state and event parity. The timer-specific contract
checks the x87 double return, accumulator, frame-rate state, pause accounting,
race time, signed tick behavior, threshold and upper clamp.

This is emulated component evidence. It does not include a paired native timer
probe or execution in a rebuilt complete game. Startup, menu flow, rendering,
input, audio and representative races remain unvalidated as a whole-game
runtime. Original compiler identity and linked instruction equality remain
unknown.

## Pinned VC++ 4.2 reconstruction

The load at VA 0x420C00 converts the first signed tick sample on the x87
stack before allocating the local frame. The MOV at 0x420C10 samples the
tick again for the eventual race-time update. The timer spills the scaled
time to binary64, keeps its extended result for the subtraction, compares
the extended delta with one, then spills the delta before testing the x87
status word. On the update path the divide starts before the accumulator
stores. These publish the high DWORD first, then the low DWORD, before
the first call to the real CRT conversion routine at VA 0x46950C.

The five binary64 operands from VA 0x4799B8 through 0x4799DF supply the
tick scale, sample threshold, units per second, pause conversion and
seconds per tick. The cap load at VA 0x420CE1 references 0x4799F0. The
zero check masks the sign bit and tests the two words of the spilled
delta. Its fallback and the cap assignment write binary64 words directly
into the stack slot.

The prior complete VC++ 4.2 C producer emitted 267 bytes. The ordinary C
trials did not reproduce the two tick samples, x87 stack schedule and
ordered publications together. The local assembly exception retains
these observable operations, including unordered comparisons and the
callee's control-word behavior. The complete timer occupies 263 bytes.
