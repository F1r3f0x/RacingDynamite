# Native remove, unlink alias and rename

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline75047b6:257 relocation-aware matches,418 different,1 blocked among676
reconstructed functions and1084 candidates. Owner crt_stdio; complete production
decomp/src/crt_stdio.c. Preflight covers remove RVA69f90/48 bytes, unlink-style
alias69fc0/14 and rename69fd0/53. Original extents/hashes are unchanged.

Fresh read-only Ghidra get_program_info precedes disassembly/xrefs for remove/
rename in build/crt-remove-rename-ghidra.json and alias in crt-unlink-ghidra.json.
Independent original instructions and caller contexts are retained in
build/crt-remove-rename-original.txt and -callers.json. File_Delete457665 calls
remove, File_Rename45768a calls rename, and alias469fc5 calls remove. _unlink is
a semantic SDK-compatible alias name, not a recovered debug-symbol spelling;
the pinned IO.H declares the same one-path cdecl signature. Pinned STDIO.H
provides remove/rename signatures. No wrappers or dependency addresses are guessed.

remove passes the original pathname directly to DeleteFileA IAT64c33c. rename
passes old/new pointers directly and in original order to MoveFileA IAT64c340.
The authenticated import recipe identifies both DLL functions at those slots;
pinned Windows declarations supply their real stdcall import names. GetLastError
at existing64c338 is called only for API0. The operation's effective error is0
for API success or that returned last-error for failure. If nonzero, forward the
full error DWORD to source-built Crt_MapSystemError46f8e0 and return-1. If zero,
return0 without changing errno/doserrno via the mapper. This deliberately includes
API failure followed by last-error0. No argument validation, preclearing last-error,
mode normalization, transaction handling or modern error translation is added.

The14-byte alias forwards its pathname to remove and returns its result unchanged,
with caller stack cleanup. No additional Win32 call or error remapping. All original
callers remain valid when explicit _remove/_rename external bindings are replaced
by actual source definitions at their same verified VAs. No new mutable state.

Whole COMDAT comparison, all established matches and named layout assertions remain
strict. No copied instructions, assembly, padding, trimmed extents or comparator
exceptions. The map helper's remaining instruction differences, other unfinished
functions, Lisa mapping, production link/layout and exact EXE equality stay open.

## Current full-extent comparison

Complete production build/matching/d7cf843565d740b580a89009cfb92c49/comparison.json
records all three new matches on the first build:48,14 and53 bytes, totaling115.
Its full stdio selection preserves all39 HEAD matches in the same unit. Conditional
C error capture reproduces native TEST/MOV0/branch behavior, including API failure
with last-error0. Real import-recipe validation passes all80 configured IAT slots
after adding DeleteFileA/MoveFileA; the recipe itself remains8 DLLs/114 imports.

Initial Ghidra remove inspection succeeds. Rename and alias have no function
objects in the saved project, so their four disassembly/function-xref requests
report FUNCTION_NOT_FOUND. This is a documented analysis gap, not byte evidence.
Separate read-only get_program_info/read_memory/get_xrefs_to requests in
build/crt-remove-rename-raw-ghidra.json inspect their complete14/53-byte regions
and direct address references without creating functions or mutating the project.
Independent original decoding/caller context and all whole-function comparisons
remain authoritative. No filesystem operation is executed against original assets.

Full completion and staged gates must preserve all257 HEAD matches, record these
actual new results and refresh authoritative DB/SQL/inventory and both dashboards.
The existing Lisa mapping blocker and other different reconstructions remain open.
