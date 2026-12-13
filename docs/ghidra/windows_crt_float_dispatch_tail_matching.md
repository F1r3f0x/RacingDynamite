# Remaining floating dispatch callbacks and parse adapters

Authenticated IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline3bdf568:279 relocation-aware matches,419 different,1 blocked among699
reconstructed functions and1084 candidates. Existing crt_float_format owns complete
decomp/src/crt_float_format.c, with crt_float_input.h; crt_startup owns typed
declarations and pointer storage in its complete TU. Affected RVAs6bd40/23 bytes,
6bd60/76,71b70/53,71bf0/53 and protected dispatch initializer69570/56.
All original extents, layout assertions and previous matches remain requirements.

Fresh get_program_info precedes read-only Ghidra callback/initializer inspection in
build/crt-float-dispatch-tail-ghidra.json, and the two adapters plus original callees
in crt-float-input-dependencies-ghidra.json. Full independent original instructions
and direct caller contexts are retained with each prefix's -original.txt and
-callers.json. Source names are semantic, not recovered debug spellings.
Indirect references to callback cells4bbc30/4bbc38, including _input470069, are
retained in crt-float-dispatch-tail-indirect-callers.json. No project mutations.

BD40 reads one binary64 pointer and returns int1 for nonnegative or unordered input,
int0 for ordered negatives. Both zero signs return1. Native FLDZ/FCOMP/TEST41h
control flow must be preserved; modern ordered >= semantics cannot be assumed.
BD60 takes (int mode,void *destination,const char *number). Any nonzero mode parses
double, zero parses single. It ignores parser status and copies the raw8/4-byte
payload by DWORD moves without x87 load/store or a second rounding/NaN conversion.
The existing asserted8-byte CrtFloatingBits aggregate and4-byte integer carrier
model those copies. It does not validate pointers, mode values or parse failures.

The two53-byte adapters allocate a12-byte extended payload and a4-byte end pointer,
call the original string-to-extended parser474030 with four zero options, ignore
that result and forward the corresponding converter's result unchanged. The
12-byte payload is opaque here, not a native C long double. Callees are authenticated
full24-byte extended-to-double471aa0 and extended-to-single471ac0 wrappers; they
select their own format records then call the shared conversion core4718d0.
No input sanitization, host parsing or invented parse-status propagation.

Startup stores generic void(void) pointers without calling them; declarations now
use actual callback signatures and explicit casts at storage, matching existing
typed callback practice. Its existing scope/literal initializer correspondences
must be rechecked against actual complete COFF data if compiler-private names move.
Old external BD40/BD60 bindings are replaced only by their same-VA source definitions.
No sliced compilation, padding, assembly, guessed addresses or relaxed comparison.
Unreconstructed parser/conversion cores, complete linking/layout, LISA mapping and
exact executable equality remain independent unfinished work.

The initial complete-TU comparison9c0087b043014a948052684cb45c90c4 matches all four
new routines immediately (205 bytes), plus the unchanged56-byte dispatch initializer.
BD40 is an unrelocated23-byte raw match. The typed startup declarations rename the
scope object from $T25602 to $T25606, initially producing an honest unresolved
correspondence for the protected entry. Its complete12-byte record is independently
relocated and checked as ffffffff/469aa3/469abe at original47afe0 before rebinding.
The old proof artifact is preserved; new record is
build/crt-float-dispatch-tail-seh-binding.json. No instruction or original handler
target changes, and __except_list remains the verified FS offset0 external.

Comparison75e55cde9dfe4e0b924570a8ea76b55f selects all reconstructed functions in
both complete units:18 matches,4 preexisting differences, no blockers, preserving
all14 HEAD matches. Independent initializer audit checks all64 bytes in14 records,
including six floating cells and the whole scope row, in
build/crt-float-dispatch-tail-entry-initializers.json. This does not establish
complete .data/.rdata section placement or full code/callee closure.

The saved Ghidra project lacks both callback functions: four function-inspection
requests fail. Successful read-only get_program_info/read_memory/get_xrefs_to
fallback for both full23/76-byte ranges is in
build/crt-float-dispatch-tail-raw-ghidra.json. The initializer and all five inspected
parse/conversion dependencies succeed through their function objects. No analysis
functions are created or changed.

The new assignment/parse adapters still depend on unreconstructed string/extended
conversion bodies. No substitute parser, sliced-object runtime driver or native
parse-output pass is claimed. A combined production-link diagnostic using the
fresh complete object manifest and available pinned original-DLL import libraries
is retained separately in build/production-link-dispatch-tail/result.json and
link.log. Its actual result is diagnostic only: no default CRT, substitute helpers,
original code patches, executable launch or image/layout certification is inferred.
Full completion,109 tests, audits, exports and independently rebuilt staged claims
remain required even when a link diagnostic is incomplete.
