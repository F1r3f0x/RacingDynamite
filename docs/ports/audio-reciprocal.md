# Windows audio sample reciprocal

For a nonzero divisor, `Audio_ComputeReciprocal32` (RVA `0x58240`) returns the low 32 bits of `floor(2^32 / divisor)`. Divisor one returns zero because the quotient wraps at 32 bits. The authenticated original performs an unsigned division of one and then divides its remainder shifted up 32 bits. It takes one x86 cdecl stack argument and returns the word in EAX. It writes no game data. [Original code and direct call site](../ghidra/windows_audio_reciprocal_matching.md)

The C implementation divides `0xFFFFFFFFu` by the divisor and adds one when incrementing the numerator would carry into the quotient. The pinned VC4.2 `/TC` build produces the integer divide error on divisor zero. That fault is specific to the measured Windows x86 build. C does not define division by zero. The original faults on its first division, before any game-data write. [Production audio owner](../../decomp/src/audio.c)

## Sample envelope caller

`Audio_BuildSampleEnvelope` at RVA `0x59580` computes the signed chunk length from `(sample.length - 1) / 64` and passes its 32-bit word to the reciprocal. In the completed 8-bit and 16-bit fixtures, it reads the sample width and stores the reciprocal before reading the PCM. It later publishes the envelope shift and then writes the 64 envelope bytes in increasing order. Lengths 0 through 64 yield a zero divisor. The tested short samples fault after reading the length and before reading the width or PCM or changing any sample field. [Differential fixtures and access traces](../../tests/audio_reciprocal/contract.py)

The 416 differential cases execute the complete authenticated primitive and caller with identical inputs against the C primitive. It checks unsigned results against integer arithmetic, including divisor one, powers of two, neighbors and high-bit values. It also checks the zero-divisor exception, successful cdecl return and preserved register and x87 state. An omitted quotient carry is detected in 52 cases, including the caller's published reciprocal for power-of-two chunk lengths. [Runner and production binding](../../tests/audio_reciprocal/run.py) · [Reviewed verdict and evidence hashes](../../tracking/behavior/0x58240.json)

The native Wine fixture links the actual production envelope caller. Four signed PCM fixtures check the return value, every sample field and all 64 envelope bytes. Two short samples require an integer divide fault with an unchanged sample structure. The mutation fails at the caller's reciprocal check. The envelope builder itself still requires a C port. [Native caller fixture](../../tests/audio_reciprocal/caller.c)

## Limits

The primitive assumes a readable cdecl argument in ordinary RAM. The test compares the exception type and visible effects before the fault. The faulting instruction address and register values in the exception context can differ. The caller fixtures use synthetic buffers. They cover neither file I/O and sample allocation nor arbitrary malformed or aliased sample objects, mixer timing, audible output or whole-game behavior.
