# Windows collision impulse body

Owner race, complete decomp/src/race.c. RVA292C0 has791 complete authenticated
Windows bytes; sole call429E2D. Identity-first read-only evidence is retained in
build/race-impulse-body-ghidra.json. Authentic Windows SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Raw-bit sign29A10 and compiler-private FTOL46950C are real production callees.
No DOS signatures/source, replacement services or guessed backing are admitted.

The borrowed consumed52-byte packet view has two position doubles at0/8, velocity
at16/24, angular velocity32 and floats mass40/inertia44/impact48. Packing4 expresses
this consumed layout, not an inferred original packing option/allocation size.
Contact center563C0C/601690 and angle54F90C retain the existing canonical race owner.
Consumed readonly binary64 coefficients479E58/60 are1.0/-1.5; complete operands and
xrefs establish ownership. Their16 semantic initializer bytes are new source data,
not copied code or substitute mutable state.

The routine computes each contact radius/angle and rounded contact velocities,
uses raw float-bit signs as its collision gate, then computes impulses and angular
and linear velocity transfers. Selected binary32/binary64 spills, extended live
values, hardware FPATAN/FSQRT/FSIN/FCOS, FTOL live-stack effects and wrapped integer
absolute value are significant. INT_MIN is not repaired. The impact is published
to A then B, followed by A angular/X/Z and B angular/X/Z velocity updates.
## Reproducible C failure and documented exception

The first complete C formulation uses the actual bit-sign and FTOL production
callees and hardware trig operations. It changes read order and physical x87 state
on the first no-impulse case. An active finite collision with both unit masses and
zero angular velocities also changes B angular velocity by one ULP: the native
value is-1.5, while the C result is-1.4999999999999998. The native retains extended
values through FTOL and both denominator calculations; ordinary double locals
round those values. Logs: build/race-impulse-body-c-paired.log and -c-positive.log.
The complete rejected C candidate is retained as build/race-impulse-body-c-candidate.c;
its source hash is checked against the fresh complete-TU build manifest.
This is a reproduced failure of the tested formulation, not a claim that every
possible C formulation is impossible or that historical source used assembly.

The retained source is a documented hardware x87/ABI exception. A named88-byte
frame and union spill roles preserve binary32/binary64 boundaries and extended
live values without introducing80-bit spill traffic. Layout assertions bind every
consumed packet/frame view. The initial shared-center loads precede frame allocation;
EBX/ESI/EDI are saved/restored and EBP remains untouched. Readable phases cover A
geometry/sign, B geometry/contact velocities/gate, impact/mass denominators, and
ordered transfer. The full ordinary cdecl entry and early return preserve fault
register/ESP and x87 effects. No original instruction-byte payload, padding, code
patch, guessed backing or comparator change is used.

## Fresh comparison and bounded component

The whole791-byte COMDAT is a strict relocation_match with all consumed callee and
global operands resolved. Both full extents are retained; no range split, prefix
comparison or alternate equality rule is introduced. The two readonly numeric
initializers reproduce16 consumed data bytes and all prior runtime data is audited.

The fresh450-case component executes three actual functions across two complete
race/crt_float_to_integer TUs: impulse, raw-bit sign and private FTOL. There are
no service models or original-code fallback. All ordered packet/shared-state reads
and writes, sign argument bits, FTOL extended input, full64KiB packet fixture,
integer registers/flags/ESP and eight physical x87/control/status/tag states agree.
There are38 memory faults,223 positive returns,189 zero returns and37 independent
finite zero-angle impact-magnitude oracles. Fixtures include skipped/applied
impulses, zero/negative/NaN/Inf masses and inertias, extreme coordinates/velocities,
random packets, unaligned packets, alias/overlap, six FP controls, nonempty FP
stacks, missing/partial packets, protected/split publications, inaccessible shared
state, argument slots and frame faults. Zero-return cases retain all packet data.

No EIP/FIP/FDP/full CPU/OS exception delivery, parent29A40 behavior, native game,
linked executable layout or whole-file equality is certified. Fresh full/index
checks must preserve505 established matches,85 prior race bodies and98 other
runtime units. The new consumed view is not an allocation recipe. Linking and
parent reconstruction remain unfinished even though this function now matches.
