# Packed80 input-conversion register and access schedule

Owner: crt_long_double_input, complete production decomp/src/crt_long_double_input.c.
Declared scope: Crt_ConvertExtendedLongDouble RVA71AE0/129. Protect the53-byte
ParseFloatingLongDouble71BB0 and73-byte StringToLongDouble74780. Original filename/
TU boundaries remain unknown. Authenticated target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first readonly evidence is retained in build/crt-packed80-order-ghidra.json.
Independent complete instruction/caller decoding is in
build/crt-packed80-order-original.json:43 instructions/129 bytes, with calls471BDC
and4747B2 from the53/73-byte adapters. The audit reauthenticates every instruction,
both56-byte caller windows and actual call operands against the pinned original.

The previous C emitted129 bytes with62 differing bytes, including register
allocation, prologue/field loading, guard packing, output loads and early restores.
The original zeroes EBX status after three saves, holds exponent in SI and sign
in DI, reads sign WORD/high DWORD/low DWORD/guard WORD, and keeps both output
DWORDs live before writing the sign/exponent. It restores EDI/ESI before the final
low-DWORD store. After saves the local mantissa starts+12, input argument+28,
output+32. The precise read/store/register state matters on faults and aliases.

Complete-TU C trials are retained in build/crt-packed80-order-candidates (128)
and build/crt-packed80-refine-candidates (64). Forms vary status declaration/init
position/rank, sign/exponent order and narrowing, shared field snapshots, explicit
output temporaries, input assignment order and delayed mask/dataflow spelling.
All192 remain different; equal129-byte extents never substitute for comparisons.
Exact source, command, object and result records remain available. No C trial is
installed and no header, flag, original extent or correspondence changes.

The selected documented exception uses named semantic x86 instructions and the
real RoundMantissa reference. Existing local types remain declared without runtime
initializers. No opcode arrays/directives, padding/truncation, replacement helper,
new flag, guessed address or weakened comparison is introduced. The complete129
bytes agree through existing verified relocation resolution; both sibling function
tuples remain unchanged. No owned data/storage is added.

Original RoundMantissa bit64 retains its excluded bit65 sticky test: guard8000
rounds only if low14 guard bits are nonzero; guardC000 alone does not round.
A mantissa carry replaces the high word by80000000 and increments the16-bit
exponent. The return is1 only if that resulting exponent equals7FFF. Carry from
7FFF to8000 returns0 and participates in the original sign OR/wrap; no IEEE NaN/
zero repair, range check, new errno or hardware floating conversion is introduced.
Output remains exactly ten bytes, written exponent WORD, high DWORD, low DWORD.

Fresh /tmp/probe-crt-packed80-order.py compares3676 paired original/source states:
3632 normal returns with independent integer result/status/untouched-byte oracles,
2724 output/input alias cases and44 faults. All43 original root instruction starts
are reached. The source lane loads five actual complete source functions from two
whole units: converter, round, sticky tail, increment and carry. No service model,
callee stub or original-code fallback executes. Ordered accesses/read values,
faults, all GPR/EIP/EFLAGS, physical x87/control/status/tag, complete stack and
surrounding data agree. Cases cover signs, boundary exponents, special/subnormal/
random payloads, guard/sticky/carry combinations, unaligned/aliased pointers, each
staged input/output fault, argument guards, first/third stack-save faults and the
low-store boundary after restores. Six x87 controls and nonempty physical registers
remain unchanged. The prior C has3668 binary-state differences including36 faults,
with no normal output differences; these are not3668 numerical bugs. This is
emulated differential evidence, not native OS fault delivery or game acceptance.

## Native validation prerequisite

A fresh observer /tmp/native-crt-packed80-order.py defines331776 independent
planned packed80 vectors: all65536 sign/exponent words with four significand/guard
patterns, all65536 guards at the overflow boundary,4096 random cases. Its observer
checks ordinary/overlapping buffers, nonvolatile registers/DF and a28-byte live
x87 environment across six controls. These checks have NOT executed in this batch.

The initial two-whole-unit native attempt fails on StringToExtended, because the
same owner contains both real text adapters. Read-only complete-object dependency
analysis is retained in build/crt-packed80-native-closure.json. Following genuine
parser/locale/heap/stdio dependencies reaches35 whole CRT units. Canonical errno
is supplied by actual crt_stdio storage; no test errno cell or substitute parser
is added. Fresh generated SEH metadata authenticates all three complete startup
FS-offset references and contains no runtime bytes. Pinned LINK with /NODEFAULTLIB,
the observer,35 actual CRT objects, code-free metadata and KERNEL32 still reports
_WinMain@16 and _Menu_InitModelDataThunk unresolved, without duplicate definitions.
These application entry/initializer definitions belong to platform/menu. Full
production linking additionally remains12 unresolved game definitions.

Fresh final and actual-index native receipts bind their current manifest, all35
whole object hashes, observer/vector/object/compile/link logs, actual command and
SEH manifest/object. They report blocked, native_calls0 and native_executionfalse;
no planned vector, historical external-errno receipt, missing executable or old
success is counted as a native pass. No /FORCE, fake entry, parser/global provider,
partial source object or production restructuring is used to make this fixture
link. Native converter/text/parser/game acceptance stays unfinished. Independent
comparison, emulated state validation and remaining reconstruction continue.

Full and actual-index gates preserve all550 previous matches and add only71AE0:
551 relocation-aware matches/477 differences/one blocker among1029 reconstructed,
1130 inventory/101 unreviewed. This adds129 matched bytes for53209. All99 complete
units compile. The98 unrelated runtime objects, two sibling tuples, data/common
absence, all headers/assertions/profile/maps/ranges are audited. Actual staged
objects receive fresh comparisons, paired validation, a fresh honestly blocked
native attempt and audit; all99 runtime section records must equal the final tested
build. DB and both dashboards are exported. No compilation/mapping blocker is
resolved. Original executable layout/non-code metadata and byte-for-byte equality
remain unfinished.
