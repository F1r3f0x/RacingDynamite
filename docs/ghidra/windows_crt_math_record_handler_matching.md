# CRT math error record handler

Owner crt_math_error; complete production decomp/src/crt_math_error.c.
Primary RVA75410/174 bytes, __umatherr. Baseline af46ac0 has536 relocation-aware
matches,492 differences,one mapping blocker among1029 reconstructed functions;
all99 complete production units compile. Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first readonly Ghidra evidence is retained in
build/crt-math-record-handler-ghidra.json/log, including all174 handler bytes and
complete raw-control, name-lookup, default-callback and errno callees. Independent
full decoding and four direct caller windows are in -original.json: quiet-NaN
unary/binary wrappers and __except1/__except2. Existing addresses, extents and
fingerprints remain. The original queries the real mutable name table, constructs
its32-byte record only for a nonnull name, restores low16 control bits through
_ctrlfp, invokes the actual default callback, applies errno when it returns zero
and loads the result through x87. A null name skips the record/callback, restores
control, applies errno and loads the supplied result. Stored names are not read.

The prior174-byte C output differs in11 scheduling/operand bytes while copying
argument2 and result words. Eight fresh C copy/volatile variants include one
complete C match; sixteen further word-order/local/view variants include four
more. Retain the smallest ordinary C form: split only argument2's struct copy
into explicit low/high word assignments. Existing argument1/result copying and
actual callees remain. This preserves signaling-NaN argument bits until the
original FP operations, with the original record-write schedule. There is no
new assembly, qualifier, global, type, header, profile, address map, layout
assertion or comparison change. An uninstalled symbolic typed-frame assembly
experiment also matches, but is unnecessary for the selected C implementation.
All25 complete-unit candidates, compiler logs and actual object hashes are retained
under build/crt-math-record-handler-candidates. Other six function bodies and
references and all noncode/COMMON storage remain unchanged. All seven math-error
functions now match497 complete original bytes; this is relocation-aware scope.

A fresh646-case original/source/prior component executes eight complete real
functions from two code units, with source-owned data from three complete units:
all seven math-error functions and the matched50-byte raw _ctrlfp helper, plus the
actual stdio errno cell. No successful helper/service model or original-code
fallback is used in the source lane. Full GPR/EIP/flags, all physical x87 registers,
control/status/tags, stack/global pages and ordered accesses/faults agree for614
returns and32 memory faults. Coverage includes nominal/missing/mutated operation
IDs and name pointers, both policy routes, signed zero/subnormal/infinity/NaN and
random binary64 words,12 masked precision/rounding controls and64 initial sticky
patterns. Input/table/record-copy/control-stack/errno/return guards fault through
actual instructions. The default callback is the real zero-return body; no invented
nonzero callback path is modeled. Prior C differs in216 complete states, with no
observed errno difference.

Independent checks cover614 integer/errno outcomes,384 restored control words,
181 complete32-byte records and19 binary-wrapper argument records. The binary
wrapper's arithmetic result and arbitrary FP payloads use paired instruction/state
comparison; no emulator-independent arbitrary-FP result oracle or native unmasked
trap claim is made. All354 semantic math data bytes (216 mutable table bytes with
27 actual pointer relocations,27 complete NUL strings and9876 policy word) and the
four-byte source errno initializer are authenticated against original file bytes.

Full workflow completion, required tests, audits/exports, fresh production linking
and actual-index rebuilding remain required. No fresh native execution claim is
made. Whole-CRT application-entry linkage,12 unresolved game-link definitions,
LISA's disjoint object mapping, original layout, two clean linked builds and native
game acceptance remain unfinished. Function matching does not establish exact
executable equality.
