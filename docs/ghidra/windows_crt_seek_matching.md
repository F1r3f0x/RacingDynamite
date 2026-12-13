# Native buffered FILE positioning

Authenticated Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline814a5a8: 220 relocation-aware matches,401 different,1 blocked among622
reconstructed functions;30 complete production translation units compile.

## Declared scope and evidence

Owner crt_stdio, complete decomp/src/crt_stdio.c with existing FILE/descriptor
layout assertions. New source bodies: fseek RVA69d40 (153 bytes) and semantic
Crt_Seek64 RVA6f770 (173 bytes). Preflight declares both entries and their
production source/header. Original names and TU boundaries remain unknown.
Existing FPO extents and authenticated routine hashes are preserved.

Read-only Ghidra inspection begins with get_program_info, then disassembly
and xrefs for both entries and their descriptor seek/tell dependencies in
build/crt-seek-next-ghidra.json. Authenticated PE disassembly is retained in
build/crt-seek-next-original.txt; the inventoried direct-caller scan is in
build/crt-seek-next-callers.json. Existing fsetpos calls VA46f770; the file-size
wrapper calls fseek, and CRT consumers also use it. No indirect-caller coverage
is inferred from that bounded scan.

## Preserved control flow and state

Both bodies read FILE flags before validating active bits83h and origin0/1/2.
Invalid input sets errno22 and returns-1 without a new null FILE guard. The
valid path clears EOF bit10h. Origin1 adds the current tell result to the
supplied offset, changes origin to zero, and does not detect a failed tell.
Unsigned intermediate arithmetic expresses the original modular x86 additions,
including 64-bit carry, without adding signed-overflow assumptions.

The internal flush call targets established Crt_FlushBuffer VA46a590 and its
status is ignored. FILE flags are reloaded after it. Update mode80h clears
read/write bits3; otherwise read bit1 plus owned-buffer bit8 without bit400h
sets _bufsiz to512. The descriptor seek receives stream->_file, the complete
offset and final origin. Only a result exactly equal to-1 returns failure;
other results return zero. No rollback restores EOF, buffer state or relative
offset after failure; _doserrno is not changed by the wrappers' invalid path.

## Underlying callee correspondences

Original fseek calls ftell VA469de0 (already mapped) and _lseek VA46f820.
The latter receives file ID, 32-bit offset and origin; pinned io.h declares
that native interface, producing COFF __lseek. Original 64-bit seek calls a
FILE-pointer tell operation at VA4724d0 and a descriptor/offset/origin seek at
VA4723e0. These use native EDX:EAX signed 64-bit results and four stack DWORDs
for descriptor seek. Their explicit semantic names are Crt_Tell64 and
Crt_SeekFile64; the stream-tell body remains unfinished; descriptor seek is reconstructed below.
The new Crt_Seek64 definition replaces its redundant explicit correspondence
only after checking the original VA agrees with the inventory. Likewise the
new fseek definition replaces the prior _fseek alias without changing its VA.

All code is C in the complete production unit. No original instruction bytes,
comparison relaxations, extent trimming or new assembly are introduced.

## Descriptor seeks and system-error mapping

The scope continues through _lseek RVA6f820/188 bytes, Crt_SeekFile64
RVA723e0/230 bytes and Crt_MapSystemError RVA6f8e0/105 bytes in the same
complete FILE/low-IO production owner. Native code and Ghidra inspection are
retained in build/crt-descriptor-seek-original.txt and
build/crt-low-seek-next-ghidra.json, including program identity first.

Both descriptor seeks unsigned-check the capacity and test active bit1. Their
cached values are the block-table slot address and descriptor byte offset;
the block pointer is read again after API/error handling before clearing flag2.
A failed capacity/active check sets errno9 and doserrno0. A later invalid native
handle sets errno9 while retaining doserrno. Null handles are passed through.
SetFilePointer returns the new low word and updates the high word only in the
64-bit form. The source uses an asserted 8-byte union with high offset4 to
express both words without pointer aliasing. A low result ffffffff calls
GetLastError; no prior error reset is added. A nonzero error calls the original
system-error translator; successful seeks clear descriptor flag2 and return
the position bit pattern, including signed-32-bit negative results other than-1.

Both original indirect API operands address VA64c3b0. Independently derived
import metadata identifies that exact IAT slot as KERNEL32 SetFilePointer,
matching the pinned stdcall16 declaration. This is an IAT correspondence,
not an API implementation or an inferred arbitrary code address.

The error translator stores doserrno first, scans45 initialized DWORD pairs
in ascending order, and returns the first matching errno. If no pair matches,
Windows errors19..36 map to13,188..202 to8, and every other value to22. This
includes error0: no new success special case is added. Authenticated records
at VA4bc210..4bc377 are decoded into semantic numeric initializers; the 360-byte
array, 8-byte record and field offset4 are asserted. Original first-key and
selected-value operands plus end pointer4bc378 establish the complete mapping.
All records and their original bytes are retained in build/crt-system-error-map.json.
No executable instructions are represented as data or copied into output code.

## Focused results and remaining compiler difference

The complete crt_stdio unit compiles and its21-function comparison has16
relocation-aware matches and5 differences. Four new routines match their full
153/173/188/230-byte extents, totaling744 code bytes. All12 HEAD stdio matches
remain protected. The full campaign still requires the independent completion
and staged gates. The entire batch's inventoried direct caller scan is retained
in build/crt-seek-complete-callers.json.

Descriptor positions use explicit byte offsets and capture the block-table
value once for each actual access. This preserves the observed one-reload
flag clear after the API, rather than the duplicate volatile reads generated
for the initial compound indexed expression. The captured descriptor pointer
is not reused across the API. Local lifetimes retain the native saved block
slot/byte-offset dataflow; no fixed register assembly or compiler switch is used.

VC4.2 rejected a nested offsetof(union, words.high) as a constant expression.
A named word-pair type permits equivalent and stronger assertions: pair size8,
high offset4, union size8 and union member offset0. Existing FILE/low-IO/header
assertions are retained. The45-record error-map initializer independently
matches every original byte in non-executable COFF data. Duplicate Windows
error6 records (errno9 first, errno22 later) and their order are preserved.
The new API operand is validated as the70th configured IAT correspondence;
the complete semantic import recipe still has8 DLLs and114 imports.

Crt_MapSystemError remains102 bytes versus105. The candidate keeps the input
in EAX, index in ECX and scan cursor in EDX; the original uses EDX/EAX/ECX.
The three-byte saving is one shorter EAX absolute store to doserrno plus
two shorter EAX immediate-compare encodings. Signed/unsigned
index, initializer placement and explicit cursor forms do not recover the
original assignment (the cursor/count form produces99 bytes). The final source
retains the clear size-derived45-record loop, including exact first-match and
range fallback behavior, but is not claimed as an instruction match. No range
or comparison is altered to accommodate it.

A later refinement at baseline076f0cb reauthenticated all105 bytes and ten
inventoried direct callers (build/crt-error-map-current-ghidra.json and
-callers.json). Volatile publication and an explicit captured input still give102
bytes; moving the definition after all callers gives104 with ECX/EDX/EAX input,
index and cursor allocation. Eight local-name pairs produce102. Eighteen adjacent
definition placements produce102 or104, never a match; all are discarded. Probe
reports are retained in build/crt-error-map-refinement-probes.json,
-name-probes.json and -placement-probes.json. Source remains unchanged and this
function remains unfinished; no padding or private register assembly is added.

The native stream-tell implementation, open parser, other stdio differences,
independent LISA code-region blocker, production linking and original executable
layout remain unfinished. No whole-executable equality is claimed.

## Superseding low-IO initialization and lookup evidence

windows_crt_lowio_init_lookup_matching.md records the accepted coupled complete-unit
schedules, two additional matches and five preserved helper outputs. Earlier C,
rejected context and matching results above remain historical and unaltered.
