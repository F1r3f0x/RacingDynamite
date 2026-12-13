# CRT exception dispatch and action lookup

Authenticated IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baselineecfb3c5:277 relocation-aware matches,419 different,1 blocked among697
reconstructed functions and1084 candidates. New crt_exception owner; complete
production decomp/src/crt_exception.c and typed crt_exception.h. Target RVAs6e1f0/
351 bytes (Crt_FilterStartupException) and6e350/47 (Crt_FindExceptionAction).
Established original extents/fingerprints and all assertions remain intact.

Read-only get_program_info precedes function disassembly/xrefs in
build/crt-exception-ghidra.json. Complete original instructions and three
inventoried direct caller contexts are in -original.txt and -callers.json.
Existing startup filter prototype/correspondence establishes int cdecl
(DWORD,EXCEPTION_POINTERS*); helper returns the actual action pointer. Names and
module grouping are semantic reconstruction; original source/debug names unknown.

The136 initialized writable bytes4bbec0..4bbf47 comprise ten12-byte action records
then first-floating index3, floating count7, action count10 and FPE code8ch. Each
record has DWORD exception0, signed signal4 and cdecl action-pointer8. The existing
shared exception-information pointer4bbf48 follows and is reused, never duplicated.
Record codes/signals and seven floating mappings agree with authenticated bytes
and pinned Windows/SIGNAL.H/FLOAT.H constants; all initial actions are zero.

Native lookup tests the first record before its count and reads the terminal
record after incrementing to the nominal end. With count10 it therefore compares
the adjacent first-floating scalar3 as an exception code. Code3 can return that
metadata address as an action record. An explicitly asserted overlapping136-byte
union view provides the eleven readable probe records without inventing an extra
initialized action, padding, dropping the read or silently returning null. The
normal named view retains exactly ten actions and the four scalar cells. Only
the storage layout is modeled; original declaration/TU boundaries are unknown.

Missing/default actions delegate to original UnhandledExceptionFilter IAT64c378,
validated by the semantic import recipe. Tag5 resets only the selected action and
returns EXECUTE_HANDLER1; tag1 returns CONTINUE_EXECUTION-1 without changing it.
Other actions save/install the existing shared information pointer. Non-FPE resets
only its action before the one-argument callback. FPE first resets all seven FPE
actions, saves the old FPE code, selects the original code-specific81h..8ah value,
calls the two-argument cdecl callback and restores the old code. The information
pointer is restored only after normal callback return; no invented exception-safe
cleanup, callback validation or modern signal normalization is added.

All behavior is ordinary C with actual typed storage and original callback ABI.
No opcode copying, assembly, function slicing, address guesses, masks or extent
changes. The old explicit startup-filter binding is replaced only by its same-VA
source definition. Function relocation matches do not establish full linking,
original executable layout, native startup smokes or exact executable equality.

The saved pointer definition moves from its former x87 consumer to this producer
module. The same typed extern and original VA remain; no function is extracted,
no duplicate backing is introduced, and all eleven x87 functions preserve their
complete bytes/relocations in the ownership comparison22c4b04359be4e1bb337c0eb3253710a.
This lets the complete exception unit link independently against kernel32 for
testing, with the real shared cell rather than a replacement helper/global.

The first lookup matches47 bytes. The initial filter is356 versus351: the indexed
clearing loop reloads aliased bounds and needs EBX. A counted record-pointer loop
is355 bytes and still allocates a zero register. The retained C follows the native
signed sum guard, captures the remaining count and walks the action fields by
their asserted record stride/offset through the complete state object's byte view.
This removes the extra register and yields the full351-byte match without assembly
or extra data. Report4cb2fdbc9be94b5d92c647f22b0d6c88 matches both functions (398
bytes). The entire initialized136-byte state plus4-byte pointer also matches the
original140 bytes, with actual writable COFF flags and contiguous nonoverlap checked
in build/crt-exception-data.json. Original linked layout outside this fragment is
not established. The semantic import recipe validates the81st IAT correspondence.

The saved Ghidra project has neither function object: its four disassembly/xref
requests report errors. Successful get_program_info/read_memory/get_xrefs_to fallback
for the complete351/47-byte code and140-byte data is retained separately in
build/crt-exception-raw-ghidra.json. No function creation or project mutation.

Fresh pinned-compiler Wine integration in build/crt-exception-native links the
complete production exception object and a kernel32-only driver, no default CRT,
substitute helper or original instruction bytes. It passes all ten lookup hits,
misses, the terminal scalar alias and the count-zero postincrement case; all ten
die/ignore tags; three one-argument and seven FPE callbacks; reset-before-call,
handler reinstall and old pointer/FPE-code restoration after callback mutation;
an unknown FPE code; zero/negative/overflowing group-count guards; and two actual
UnhandledExceptionFilter calls through the installed process fallback. Callback
handlers are ordinary test clients of the real interface, not replacements for
production callees. Nonlocal callback exit/unwind and native Windows game smokes
remain outside this integration check. Result/source/object/executable hashes and
logs are retained. All prior matching claims still require full completion and
the independently rebuilt staged gate.
