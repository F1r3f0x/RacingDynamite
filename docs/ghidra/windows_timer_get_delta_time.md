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

## Reviewed C behavior

The race branch of `Game_StateDispatcher` calls the timer at VA `0x0041740E`. The timer reads the signed 32-bit frame tick at VA `0x0049373C` twice. The first sample is scaled by 0.036 for the delta calculation. The second supplies the race clock. The x87 comparison with one uses the extended delta before rounding it to binary64. A below-threshold or unordered delta returns without updating the accumulator or clocks.

For an accepted sample, the frame-rate conversion divides 36 by the rounded delta. The original publishes the scaled accumulator high DWORD first and low DWORD second, before truncating the rate through the CRT. It reads the pause flag, then writes the rate estimate, its running sum and sample count. The two counters use 32-bit wraparound.

When the pause flag is 1 and multiplayer mode is 2, the timer captures the current pause milliseconds before scaling the delta, adds the scaled delta and truncates the result. It reads the pause milliseconds again for the race clock. Subtraction from the second tick wraps at 32 bits, then the signed result is multiplied by 0.001 and stored in `g_raceTime553090`.

The update path caps the returned delta at the binary64 value `0x4025999999999999` stored at VA `0x004799F0`. This is one representable value below the nearest binary64 representation of 10.8. The zero fallback to 0.01 sits inside the update path, after the earlier threshold test.

The [differential contract](../../tests/timer_delta/timer_delta_contract.py) compares the x87 return and status, ordered reads and writes, threshold cases, NaN and infinity, and changing tick and pause inputs. It runs the locked CRT conversion and models the dispatcher’s surface restoration call. The [native fixture](../../tests/timer_delta/timer_delta_caller.c) takes the production dispatcher through below-threshold and updating frames with controlled keyboard and surface callbacks. Raising the sampling threshold from one to 36 fails both controls. Unmasked x87 traps, asynchronous exceptions and full-race timing are outside the component contract. [Reviewed verdict and evidence digests](../../tracking/behavior/0x20c00.json)

## Original instruction evidence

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
