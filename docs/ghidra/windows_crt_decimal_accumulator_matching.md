# Decoded decimal accumulator and normalization schedule

Owner: crt_extended_arithmetic, complete decomp/src/crt_extended_arithmetic.c.
Declared scope: Crt_DecimalDigitsToExtended RVA73F40, complete232-byte region.
Protect the matched102-byte add,62-byte left shift and54-byte right shift.
Original source filenames/TU boundaries remain unknown. Authenticated image SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first readonly evidence is retained in
build/crt-decimal-accumulator-ghidra.json. Independent complete instruction/caller
metadata is in build/crt-decimal-accumulator-original.json. The sole inventoried
caller is StringToExtended74030/1867; call47454E passes the decoded stack byte
buffer, signed count and12-byte output. The audit reauthenticates all232 bytes,
80 instruction starts, the56-byte caller window and complete call target.

The previous C also emitted232 bytes with46 differing bytes. It used EBP for
count/EBX for input, hoisted counter/pointer updates before the first shift call,
scheduled the96-bit snapshot differently and allocated/reordered normalization
reads/stores differently. Original count is EBX, digit cursor EBP, output ESI,
16-bit exponent DI. After saves, the saved96-bit value is+16, input argument+32,
count+36, output+40. The first helper call precedes count decrement and cursor
advance. Original normalization reads/stores and test flags remain explicit.

Complete production-TU C experiments are in
build/crt-decimal-accumulator-candidates (128) and
build/crt-decimal-accumulator-refine-candidates (32). In total144 C trials and16
C trials with an empty inline-assembly compiler barrier vary cursor/counter
locals, snapshot spellings, normalization/declaration order, loop predicates,
local integer ranks and register hints. Every trial differs; no equal-length
candidate is accepted on length. Exact sources, commands, objects and comparisons
are retained. No trial changes production headers, flags, original ranges or maps.

The selected documented exception uses named semantic x86 instructions and real
helper symbols. It retains all existing local types without runtime initializers.
No byte arrays/directives, padding/truncation, helper replacement, guessed address,
new flags or relaxed comparison is used. All three other owner function tuples
and the carry dependency remain unchanged; no owned storage/data is introduced.

Each decoded signed byte becomes a sign-extended32-bit low-word addend, with the
other two addend words zero. It is not a signed96-bit subtraction or ASCII digit.
Accumulation is modulo96 bits; normalization ultimately keeps the low80 bits and
stores a16-bit exponent. Nonzero low80 values normalize around bit79; unchecked
25..64-byte inputs can wrap/discard upper accumulator bits. Zero low80 magnitude
never returns. With upper16 bits set, bit normalization first shifts them away,
then zero stays zero while the tested normalization bit remains clear. With full
zero, the coarse16-bit normalization loop likewise stays zero forever. These are
preserved original behaviors, not repaired overflow/zero checks. The normal parser
supplies its own bounded digits; oversized/malformed cases test this helper's
unchecked native interface and do not certify the parser's whole behavior.

Fresh /tmp/probe-crt-decimal-accumulator.py compares734 paired original/source
states:712 returns,16 faults and6 bounded zero-invariant cases. All80 root
instruction starts are reached. Independent mutable-buffer wide-integer oracles
check712 complete results and all surrounding bytes, including482 aliases and
378 overlength cases in the full case matrix. The source lane loads four actual
complete source functions from two units: accumulator, left shift, ordered96-bit
add and35-byte carry. No service model, stub or original-code fallback executes.
Ordered accesses/read values, fault states, GPR/EIP/EFLAGS, physical x87/control/
status/tag, full stack and surrounding memory agree. Cases include every length
1..64, decoded signed/malformed bytes, output/input overlaps, unaligned input,
negative counts with guarded reads, partial initialization writes, revoked snapshot
reads and protected arguments/call stack. Six zero cases are checked after a40000
instruction budget; this bounded observation supplements the static invariant
rather than pretending to prove eternal execution by timeout. The prior C has23
binary-state differences including12 faults, with no normal output differences;
these are not claims of23 numerical bugs.

Fresh /tmp/native-crt-decimal-accumulator.py builds a new pinned CL/LINK observer
with /NODEFAULTLIB and only KERNEL32, linking both complete actual arithmetic and
conversion objects. Independent integer arithmetic and ordered overlap models pass
16684 addition vectors,8392 shifts and5322 decoded-digit vectors, totaling177070
checks. Digit vectors include signed bytes, lengths25..64,96-bit wrapping and
low80 truncation. Every output word and surrounding canaries is checked. Four
100ms native nonreturn observations cover count0, two zero digits,2^80 and2^96;
the probe terminates and joins its own test threads afterward. These supplement
static loop evidence and do not claim exhaustive liveness certification.

The five actual linked functions used by this fixture (four owner functions and
the carry dependency,485 bytes total) are resolved with actual linker-map public
addresses and compared in executable sections. Unused conversion functions are
not present in this fixture and receive no linked-body claim here; the complete
conversion object hash and all prior matching claims remain protected. The unique
native receipt binds both full object hashes, current manifest, observer, integer/
digit vectors, map, counts and executable. This is source-component execution
under Wine, not original-binary execution, native exception delivery, complete
parser/game acceptance or exact executable equality.

Full and actual-index gates preserve all549 previous matches and add only73F40:
550 relocation-aware matches/478 differences/one blocker among1029 reconstructed,
1130 inventory/101 unreviewed. This adds232 matched bytes for53080. All99 complete
units compile. The98 unrelated runtime objects, three previous owner helper tuples,
all data/common extents, every header/assertion, profile/map and original range
are audited. Actual staged objects receive fresh comparisons, paired/native tests
and audit; all99 runtime section records must equal the final tested full build.
DB and both dashboards are exported. No compilation/mapping blocker is resolved.
Production linking remains12 unresolved definitions with no duplicate definitions;
original executable layout, non-code metadata and byte-for-byte equality remain
unfinished.
