# Windows CRT special power helper

Owner crt_pow_special, complete original RVA0x73530+584. Baselinece2f8ab has414
relocation-aware matches,462 different,two blocked among878 reconstructed.
Original target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first original inspection is retained in build/crt-math-leaves-inspection-next.json.
Only successful requests for473530 establish helper evidence; undefined-function
queries for unrelated473B80/474780 retain their errors and are not successful proof.

The locked archive member854768 (.file powhlp.c) defines the complete584-byte
helper and existing127-byte integer-parity routine in separate COMDATs. The latter
remains owned by its existing production unit. No existing source is split.
The new helper uses the real parity, classification and rounding callees and the
existing writable infinity cell4BC940. It owns only the two missing eight-byte
writable numeric cells: negative indefinite qNaN4BC948 and negative zero4BC960.
No adjacent bytes, replacement pow implementation, hidden errno update or copied
instruction object is introduced. Complete-byte and behavioral validation and its limits are recorded below.

The original handles infinite powers/bases and otherwise can leave destination
unchanged, returning0. Magnitude is computed before classification, including
original NaN signaling. Infinitude is tested by exact exponent/sign/fraction bits.
For negative infinite base, the genuine parity helper selects negative infinity
or negative zero only for odd exponents. Unordered comparisons follow the original
compiler's x87 condition tests, not a corrected modern pow contract. Layout/FPU,
mutable numeric cells, output aliases and fault behavior remain reconstruction
requirements; different results are unfinished, not a match.

## Authentication and source-built comparison

build/crt-pow-special-library-identity-next.json authenticates all584 helper bytes,
the existing127-byte parity body, all references and the entire original40-byte
writable numeric record. Code member854768 SHA256:
3e86aa5724f8709cf553f00dfda08ac98f116e0afeb364e811d9c4e49f220fc5.
Numeric member880456 SHA256:
b77e63fe3c33e0594605fbaf33da5a81739af977d9b8ed095630abfe594c3c5a.
The library SHA256 is2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370.
Helper original SHA256:
f3f2aceb15a97cab3c29b5a158a9e374b6523fef2d6bc2cfb6b85327a0a5c7ab.
Archive objects are inspected only, never linked or copied into production.

The sole defined Ghidra xref is the call at470B1C. Its following ADD ESP,20,
FRSTOR and result load/call-status branch are independently inspected against
the original bytes. Ghidra does not define the surrounding caller function;
no caller extent or guessed mapping is introduced. This helper does not supply
that private kernel, dispatcher, CPU workaround or descriptor closure.

Focused whole-unit build/matching/ca051bb8d43d44eea5418df5a19f9c22/build.json
matches all584 bytes with verified references and zero differences. Ordinary
C double assignments recover the original register scheduling and bit-copy
choices; explicit pair-field variants were592 bytes. No assembly, forced byte
emission, comparison exception or compiler-profile change is used. The retained
C also reproduces the original unordered comparisons: greater-than tests can
take their branch on NaNs, unlike a modern corrected pow contract.

The compiler additionally emits an unreferenced immutable16-byte1.0/0.0 pool.
It agrees with the first16 bytes of the original24-byte literal record at47B470;
the already authenticated parity half constant at47B480 independently anchors
that record and its offset16 reference. This generated pool is retained and
checked, not deleted or called new writable state. Only16 writable bytes acquire
new global correspondences. Infinity, maximum and minimum cells in the40-byte
record retain their existing ownership; adjacent data/layout remains separate.

## Native and paired evidence

The focused directory's crt-pow-special-native-receipt-next.json identifies20400
native Wine calls from two complete production objects, helper and binary_math,
linked with a pinned-compiler probe and real kernel32 imports under /NODEFAULTLIB.
No default CRT or executable helper/API substitute is used. External infinity
storage(8 bytes) and an unreferenced fltused marker(4 bytes) are explicit native
component data fixtures; their production owners remain unchanged.

Independent integer/Fraction oracles check output bits, return status and all six
sticky x87 flags for every case across12 masked precision/rounding control words.
Inputs include signed zeros, subnormals, normal boundaries, unit magnitudes,
large odd/even and fractional exponents, infinities, signaling/quiet NaNs, random
payloads and mutated infinity/indefinite/negative-zero cells. The oracles include
precision-dependent parity rounding and the original unordered branches. Control,
stack top/tags and two live80-bit values are checked. Probe/object/vector/result/
executable hashes bind the actual native evidence.

crt-pow-special-component-audit-next.json retains20596 paired original/source
executions through the actual helper, parity, fpclass, sptype and frnd bodies.
There are196 alias/guard cases and90 matched memory faults, including unchanged
output on ordinary finite inputs even with an invalid destination, partial stores
at a guard page, readonly/global/caller-argument destinations and writable numeric
cell overlap. Register/stack ABI, destination/global/argument bytes, errno/doserrno,
callee sequence and live x87 state agree. There are no service models, and source
execution into original instructions is rejected.

20388 paired outputs/statuses also agree with the native oracles. Twelve additional
pairs reproduce a known Unicorn limitation: the emulator does not quiet a signaling
NaN loaded from the mutable infinity cell before FCHS, while the independently
verified native code does. Both emulated originals and source still agree exactly;
the discrepant native/emulator values and cases are retained explicitly. No source
or strict function comparison is changed to fit that model. Native results remain
the evidence for those twelve hardware cases.

These are bounded masked-exception component results, not native aliases/faults,
unmasked trap/SEH behavior, a full pow operation, full CRT/game execution or exact
executable equality. Full-queue and actual-index gates must preserve every414
baseline match and all92 prior units' runtime material. Tests, fidelity, database/
export and fresh production-link checks are required before committing. Different
and blocked game/math functions remain unfinished.
