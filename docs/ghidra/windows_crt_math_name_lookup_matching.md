# CRT math operation-name lookup

Owner crt_math_error, complete production decomp/src/crt_math_error.c.
Primary RVA754F0/38 bytes, __get_fname; original source filename unknown.
Baseline b1d97f3:535 relocation-aware matches,493 differences,one mapping blocker
among1029 reconstructed functions,99 complete production units compiling.
Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first readonly Ghidra bytes/xrefs/table evidence is retained in
build/crt-math-name-lookup-ghidra.json/log. Independent full decoding and the
inventoried direct __umatherr caller are in -original.json. The original starts
index EAX at zero, advances EDX from4BC840 to excluded endpoint4BC918, compares
each operation word to cached ECX and returns the first indexed name word.
There are exactly27 existing eight-byte records. It returns zero on a miss;
a matching null/unmapped name pointer is returned as stored, never dereferenced.
The existing mutable table, readonly semantic strings and9876 policy cell remain.

The prior C output has the complete38-byte extent but five register-operand
differences. Fresh complete-unit C experiments retaining a register index still
have those five differences; reversed declarations have13. The retained small
symbolic naked assembly exception preserves the original index/operation register
schedule and fault-time states. The two return instructions are actual control
flow, with no padding, byte encoding, instruction blob, comparator change or
profile/header/address-map adjustment. Existing record size/offset assertions
remain. Six other math-error function bodies and references are byte-identical;
all noncode data and COMMON extents remain unchanged. Initializing C autos at
naked-function scope correctly fails VC4.2 C2489 and is not installed.

A fresh295-case original/source/prior component checks full GPR/EIP/flags,
physical x87 state, complete stack/global pages and ordered accesses/faults:
255 returns and40 guarded faults agree between original and source. There are
255 independent return, first-hit and no-name-dereference oracles. Nominal27 IDs,
misses, random/mutated tables, duplicate IDs, arbitrary pointer values and input,
table, mid-scan, name-field and return-stack protection failures are covered.
Prior C differs in281 complete states while its observed return values agree.
No helper/service model or source original-code fallback is used. All354 source
data bytes are authenticated independently:216 table bytes with27 actual pointer
relocations,27 complete NUL-terminated strings and the four-byte policy cell.
The bounded component is emulator execution, not native game acceptance.

Full workflow completion, required tests, audits, exports, fresh production
linking and the actual-index gate remain required. No fresh native execution
claim is made. The previously observed whole-CRT application-entry link constraint,
12 production-link definitions, LISA's disjoint object mapping, original layout,
two clean linked builds and executable equality remain unfinished reconstruction.
