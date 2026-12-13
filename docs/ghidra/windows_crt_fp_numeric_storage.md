# Shared writable CRT floating-point numeric storage

Authenticated standard IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline b481cec has753 relocation-aware matches,331 differences and zero blockers.
Scope: existing crt_fp_status_raise,crt_fp_exception,crt_pow_special owners and
crt_binary_neighbors/crt_binary_scale consumers; all13 reconstructed functions.
Complete declared RVAs/files and preflight are build/crt-fp-numeric-declared-scope.json
and build/crt-fp-numeric-preflight.log. Historical filenames remain unknown.

Fresh identity-first read-only Ghidra inspection is build/crt-fp-numeric-ghidra.json/log.
Its4453 original code/data/caller bytes are independently authenticated in
build/crt-fp-numeric-ghidra-authentication.json. Complete decoded original consumers
and all33 compiled reference/addend tuples are retained in
build/crt-fp-numeric-original-references.json and
build/crt-fp-numeric-baseline-references.json. No data addresses are inferred from
current linked instruction operands.

The writable original span4BC920..4BC968 contains these semantic fields:

|Offset|Bytes|Value/view|
|---|---|---|
|0|10|canonical80 2^1041; g_crtFpHuge1041|
|10|6|authenticated zero alignment|
|16|10|canonical80 (1+2^-63)*2^-4095; g_crtFpTiny4095|
|26|6|authenticated zero alignment|
|32|8|positive infinity; g_crtFpOverflowInfinity|
|40|8|negative indefinite quiet NaN; g_crtPowIndefinite|
|48|8|maximum finite binary64; g_crtFpOverflowMaximum|
|56|8|minimum normal binary64; no new public correspondence|
|64|8|negative zero; g_crtPowNegativeZero|

The last40 bytes also exactly equal the complete writable numeric contribution
of pinned LIBC.LIB member880456, SHA256
b77e63fe3c33e0594605fbaf33da5a81739af977d9b8ed095630abfe594c3c5a.
The library SHA256 is2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370.
Its public data labels __d_inf/__d_ind/__d_max/__d_min/__d_mzero are at0/8/16/24/32.
The archive is evidence only and never supplies a production object. The cell at56
is live numeric data, not padding. The policy word at4BC918 is outside this span.

Separate original source definitions at the three owners had correct individual
values but did not restore their original relative storage. The six names already
have exact writable extern types in three unchanged headers. Remove only their
separate definitions; retain every function statement, original source definition
order, type, qualifier and old layout assertion. No macro aliases or runtime helper
functions change their references. A packed ordinary C aggregate in the complete
new data producer retains those types and authenticates all field offsets/72-byte
size, including the two explicit extended-value alignment fields. Six additional
compiled size checks bind the old typed extern views. Numeric initializers contain
no instruction payload or pointer initializer.

The recipe/checker authenticates original target/data/decoded operands, current
inventory fingerprints and existing global correspondences. A fresh pinned compiler
build of the complete producer must define only the writable initialized aggregate,
with all72 numeric bytes and no runtime code, pointers or extra storage. Deterministic
code-free COFF emits that exact numeric payload with only section-relative labels;
original addresses are never assigned to the linked image. The original three
objects provide no duplicate definitions/COMMON backing. Every current production
code owner and all33 native reference/addends must remain bound to complete original
instructions. No original range, compiler profile, comparator or instruction bytes
change. Both canonical80 and binary64 values remain writable, preserving original
mutation, alias and fault behavior rather than treating them as immutable literals.

Full workflow completion and the normal actual-index gate compile all120 code
owners and all three complete numeric data producers. The adopted component cannot
disappear from the index, and partial/missing/stale/altered support fails closed.
Production linking requires fresh --crt-fp-numeric support alongside imports, SEH,
zero-fill and renderer support:123 compiled translation units, four code-free
metadata objects, all1087 complete code functions/fragments and114 original imports.
The producer proof is retained but never linked twice. All original code-order,
private-data binding, numeric-data and match-preservation checks remain mandatory.

Focused complete-owner comparisons retain all13 relocation-aware matches and the
new producer compiles all72 numeric bytes exactly. Fresh full completion, staged
gate, production link/layout and native component receipts bind the final objects.
This restores one relative initialized-data layout; different functions, unknown
original placement, other missing code/data/metadata, two clean identical builds,
full native game execution and exact executable equality remain unfinished.
