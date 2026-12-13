# Dynamic-source volume updater2AA00

Race owns the complete681-byte VA0042AA00..0042ACA8 extent, void cdecl(void).
Sole caller is particle gateway34190 at004342A6. Identity-first read-only Ghidra
instructions, decompilation, xrefs, constants, pointer cell and caller are retained
in build/race-doppler-update-ghidra.json and -data-ghidra.json. Independent full
native decoding is in race-doppler-update-original.asm. Authentic image SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Despite the Doppler label, native writes only voice volume at offset12. Reuse
actual Audio_ResolveVoiceHandle, private FTOL, canonical voice pool/generations,
POS descriptors/positions, cinematic camera table, racer/count and setting state.
The only new mutable cell is the authenticated pointer553078. Its8-byte source
records have descriptor/voice DWORDs at0/4; no source-list allocation or capacity
is inferred. Five distinct consumed doubles at479F30/38/40/58/60 contribute40
readonly bytes, excluding unreferenced neighboring operands.

Preserve signed live count tests,8-byte cursor stride, handle resolution before
the POS/setting gate, cached first-listener base and fresh second-listener Z base.
Absolute coordinate differences use actual FTOL, then integer square/sum wraps
modulo2^32. A zero wrapped sum yields1; a negative nonzero sum reaches masked
FSQRT invalid behavior. First-listener attenuation clamps only negative values;
second listener remains unclamped, and unordered comparison can replace the
first factor. Track4/first two records perform two ordered volume stores. No
frequency update, distance repair, overflow guard or source-size assumption exists.

Scoped x87 arithmetic preserves original integer/float loads, extended subtraction,
FSQRT, status-word comparisons and binary64 spills; no instruction blob, padding
or ordinary integer encoding is prescribed. Fresh full COMDAT comparison,
component checks, preservation audits, required tests, link diagnostic and staged
gate remain mandatory. Different or blocked results remain unfinished; native
whole-game acceptance, original layout and exact executable equality stay open.

## Fresh component and preservation requirements

The pinned compiler emits749 bytes versus681 native, so byte matching is still
unfinished. The321-case paired component executes three actual functions from
three complete units: updater, voice-handle resolver and private FTOL. There are
no service models or source-side original-code fallback; original executable
sections are erased and consumed readonly values come from compiled source.

Ordered voice writes, call/handle arguments, fault addresses, final voice pool and
all eight physical x87 registers plus control/status/tag agree. Six storage faults
and314 differing GPR/flag snapshots remain explicit. Independent checks include
309 gate/handle-resolution/store-count cases, four special track4 ordered-store
cases and12 zero/wrapped-zero distance values. Cases cover signed/zero counts,
seven tracks, null/disabled/uninitialized/stale handles, source and second-listener
positions, finish/split/camera modes, NaNs, overflowed squared sums, six masked
control words, two live x87 depths, and source-list/count/descriptor/racer-base
mutations at actual resolver/conversion entry boundaries.

The fresh race-doppler-update-paired.json binds the probe and actual object hashes.
This is bounded differential emulation, not full CPU/FIP/FDP, unmasked exceptions,
arbitrary asynchronous mutation, native audio/game or executable/layout identity.
Full and actual-index audits must preserve all501 prior matches, all78 prior race
bodies/references and98 other runtime units. Existing mutable/initialized storage,
headers and profile/comparison rules stay unchanged. New named data is a4-byte
pointer cell and40 semantic readonly bytes. VC4.2 also retains an unreferenced
8-byte binary64 1.0 literal for the zero-distance source assignment, with four
compiler alignment bytes before it. This compiler artifact has no guessed
original address and remains a final non-code/layout reconstruction limitation. All new correspondences are grounded
in original operand/data evidence. Required tests, fidelity/provenance, exports,
fresh production link diagnostic and normal staged gate remain mandatory.
Resolving2AA00 removes that genuine missing body without substituting its real
callees or inferring any source-list allocation extent.

The later [native volume/quad/emission evidence](windows_race_native_effects.md)
supersedes the corresponding differing-producer status and earlier private labels.
It also qualifies removal of the unreferenced12-byte compiler tail while preserving
all retained readonly bytes and assertions. Earlier measurements remain historical.

The later [complete Doppler numeric-view evidence](windows_doppler_numeric_view.md)
recovers the original1.0 and opaque zeros in their authenticated56-byte span and
preserves the existing updater match. It supersedes earlier source private offsets;
all old values and the configuration view remain. The unmapped compiler trailer
cannot substitute for the canonical original layout. Earlier results are historical.
