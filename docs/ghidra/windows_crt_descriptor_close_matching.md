# Native descriptor closing and native-handle release

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline b06a226:231 relocation-aware matches,404 differences,1 blocker among636
reconstructed functions;30 complete production translation units compile.

Owner crt_stdio, complete decomp/src/crt_stdio.c with all named FILE/low-IO
layout assertions retained. Preflight covers _close RVA6a9d0/199 bytes and
_free_osfhnd70cb0/144 bytes. Original code ranges and routine hashes are retained.
Read-only Ghidra get_program_info precedes instructions/xrefs, retained in
build/crt-descriptor-close-ghidra.json. Independent original disassembly and
caller scan are in build/crt-descriptor-close-original.txt and -callers.json.
fclose calls close46913a; _sopen4711d8/47121d/471245 are error cleanup sites;
mesh and raw-sample readers also call it. Close calls release at46aa4c.

Both functions validate unsigned descriptor index against original capacity,
then use the established8-byte low-IO descriptor layout and block table64ae60.
Release requires active bit1 and native handle other than minusone. Application
kind4bb160==1 updates standard descriptors0/1/2 via SetStdHandle to null, ignoring
API status; other indices/application kinds skip it. The block pointer reloads
before storing native handle minusone. Flags remain unchanged. Failure returns
minusone with errno9 and doserrno0. Existing application-kind data and IAT bindings
are reused; source-derived C decoration replaces the redundant explicit close
binding after confirming the same authenticated VA46a9d0.

Close requires active bit1, then for descriptor1 or2 fetches handle2 before1.
Equal handles skip CloseHandle, including equality at minusone; no extra validity
check is added. Otherwise call CloseHandle on _get_osfhandle(file). API failure
captures GetLastError; success or shared-handle skip sets error0. Release is called
unconditionally after those paths and its status ignored. A nonzero captured
error is mapped and returns-1 without clearing active flags, even though release
may already have invalidated the handle. Zero captured error clears all flags
and returns0, including a failed CloseHandle with GetLastError0. No recovery,
rollback or error normalization is added. Invalid descriptors fail errno9/dos0.

The entire199/144-byte functions are compared, with no copied instructions,
assembly, padding, trimmed ranges or comparison exceptions. Full production
linking/layout and exact executable equality remain unfinished.

## Current comparison result

Focused build/matching/b69e9c61445840cdb3ee1b7e322ddd6b/comparison.json records
_free_osfhnd relocation_match across144 bytes. _close is complete199 bytes but
DIFFERENT at two bounds comparison bytes: original CMP capacity,descriptor/JBE
versus rebuilt CMP descriptor,capacity/JAE. The unsigned relation and all other
197 bytes, including direct call targets and subsequent instructions, agree.
This remains unfinished reconstruction; equivalence does not establish equality.

The short-circuit shared-handle/CloseHandle condition produces native call order:
handle2 before handle1, then optional handle(file)/CloseHandle. Explicit separate
success/goto temporaries produced an additional handle-CMP operand byte difference;
the original nested success paths also compiled204 bytes. Reversing the unsigned
source relation and moving close ahead of release did not repair the remaining
bounds-CMP pair; those probes were discarded. No instructions or comparison masks
were introduced to hide it. Full-queue workflow records this honest difference,
protects every existing match, and refreshes the database and both dashboards.

## Superseding close/length schedule evidence

windows_crt_close_length_matching.md records the accepted complete-unit close/mode
schedules, unchanged C length recovery, protected prior matches and fresh evidence.
The historical rejected candidates above remain retained with their limitations.
