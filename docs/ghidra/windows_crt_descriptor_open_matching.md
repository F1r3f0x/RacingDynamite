# Native descriptor opening

Target authenticated IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline 82825c7: 227 relocation-aware matches,404 different,1 blocked among
632 reconstructed functions;30 complete production units compile.

Owner crt_stdio, complete decomp/src/crt_stdio.c. Preflight covers RVA70eb0,
existing1045-byte FPO extent/hash23ec69096bca2b80d472f48090c12314ebd9718235adf1993962702e25f7e224.
Read-only Ghidra inspection calls get_program_info first, then disassembly/xrefs
in build/crt-sopen-ghidra.json. Authenticated instructions are independently
saved in build/crt-sopen-original.txt. Direct callers are Crt_OpenFile at46ba9e
and __open at470ea1. The pinned io.h supplies the variadic cdecl declaration.

## Behavior and correspondences

SECURITY_ATTRIBUTES is12 bytes, descriptor null and inheritance disabled only
by80h; named size/offset assertions retain all fields. The80h text flag is set
unless binary8000h is requested, or no explicit text4000h and the default file
mode at4bc834 equals8000h. That DWORD and the permission mask at4bb0b8 are
independently authenticated file-backed zero initializers. Their width is asserted.

Access modes0/1/2 select read/write/both;3 fails errno22,doserrno0. Sharing
10h/20h/30h/40h selects0/read/write/both; other modes fail similarly. Original
share jump table471280 has five entries and class map471294 spans49 bytes.
The switch mask700h maps0/400->OPEN_EXISTING,100->OPEN_ALWAYS,200/600->TRUNCATE,
300->CREATE_ALWAYS,500/700->CREATE_NEW. Unreachable default remains invalid.
Compiler-generated dispatch data is included in the entire1045-byte comparison.

Only create100h reads the fourth variadic argument. Complement permission mask
AND permissions AND80h selects normal versus readonly. Temporary40h adds DELETE
access and delete-on-close without changing sharing;1000h adds temporary attribute.
Sequential20h wins over random10h. No cleanup of the reserved descriptor is added
when CreateFile fails. INVALID_HANDLE_VALUE alone fails. GetFileType zero closes
the handle BEFORE GetLastError; exact2/3 set device/pipe flags, without byte masking.

Direct native calls bind _alloc_osfhnd to470b40 and _set_osfhnd to470c00.
The latter takes file then handle and its return is ignored. Existing _close
binding46a9d0 is retained. _read binds46abd0 and _chsize binds473800; their
611/359-byte extents remain unreconstructed. No stubs replace these dependencies.
Windows import metadata independently identifies CreateFileA IAT64c3bc,
CloseHandle64c358, GetFileType64c2d4 and GetLastError64c338. IATs are distinct
from code thunks. Already bound imports retain their prior evidence.

Descriptor flags use existing8-byte layout and64ae60 block table. The source
reloads the volatile block pointer after I/O before appending. Non-device/non-pipe
text read/write files seek minusone from end. Exactly minusone with DOS error131
continues successfully; other failures close. Otherwise read0 and byte1a trims
at the previous end position. A negative read does not itself fail opening.
Rewind exactly minusone closes/fails. Append8h sets descriptor20h only for
non-device/non-pipe. Existing errno and other state effects are preserved.

## Validation status

Focused comparison build/matching/982a2b532e6a43b0a89a1889949107b5/comparison.json
records a relocation_match across all1045 bytes. Source uses ordinary C switches
and variadic access; no assembly or instruction blobs. Repeating the device/pipe
mask expression allows compiler CSE to allocate the native temporary; a redundant
explicit mask variable produced four stack-slot byte differences. Capturing the
descriptor pointer before modifying flags avoids two volatile block-table reads.
The active-bit update after _set_osfhnd schedules between native argument pushes.

Independent audit /tmp/inspect-ignition-sopen.py decodes all five native targets
and49 class entries, checks the generated section-local label relocations, and
authenticates both complete4-byte COFF initializers against the original. Its
output is build/crt-sopen-object-mapping.json. No global label addresses are added.
Full-queue completion protects every established match and refreshes authoritative
database plus both dashboards. Object relocation matches cannot establish complete
production linking, data layout or EXE equality.
