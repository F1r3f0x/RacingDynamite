# Native CRT file-opening and position boundaries

Authenticated Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline e450b95: 217 relocation-aware matches, 401 differences and one blocker
among 619 reconstructed functions. All 30 complete production units compile.

## Ownership, original instructions and callers

Existing crt_stdio owns the FILE/stream acquisition and lifetime graph. This
batch adds complete fopen (RVA69390, 21 bytes), _fsopen (RVA69360, 37 bytes)
and fsetpos (RVA69d20, 27 bytes) to that production translation unit. Original
filenames and TU boundaries remain unknown. The original FPO extents and hashes
are retained. get_program_info precedes read-only Ghidra disassembly/xrefs in
build/crt-file-boundaries-ghidra.json. Independent authenticated PE decoding and
the inventoried direct-caller scan are in build/crt-file-boundaries-original.txt
and build/crt-file-boundaries-callers.json (19 call sites).

At VA469390, fopen loads the mode argument, pushes share value40h, reloads
filename and forwards all three to VA469360. It returns that EAX unchanged.
At VA469360, _fsopen calls the established stream allocator VA46bb50. A null
stream returns null; otherwise filename, mode, share value and stream are
passed in that order to VA46b940 and its return pointer is forwarded. The
callee consumes the fourth stack argument as its FILE record. These direct
operands establish _Crt_OpenFile -> VA46b940. This correspondence does not
claim the 526-byte underlying open/parser routine is reconstructed.

At VA469d20, fsetpos reads both DWORDs through its position pointer and forwards
them as a single signed 64-bit offset, preceded by stream and followed by
origin zero, to VA46f770. The int status in EAX is returned without translation.
The 173-byte callee consumes a FILE pointer, two offset words and origin, and
returns zero or -1; its validation/error path sets errno22. Thus _Crt_Seek64
maps to VA46f770. That callee remains unfinished. The pinned stdio.h declares
fpos_t as __int64 on the active Win32 compiler configuration. No offset word
is discarded and no null-position check or additional error handling is added.

File_ReadAt and File_LoadToMemory call fsetpos at VA45745b/457548. Other fopen
callers include File_GetSize, File_CheckReadable, File_Write and path opening.
The wrappers use the established CRT stream allocator and native caller-cleanup
ABI. Source definitions use C spellings fopen, _fsopen and fsetpos, keeping
COFF decoration separate from the legacy inventory's imported names.

## Independent pixel investigation

Math3d ownership was preflighted for complete-module analysis of RVA64b80,
64ff0 and65030. Authenticated instructions/callers and Ghidra identity/xrefs
are retained in build/math-pixels-next-* (18 routines, 62 direct caller sites).
Row pretesting/do loops and direct palette indexing produced original 62/121
byte extents but retained register/scheduling differences. Quantization remained
124 bytes versus122. Count-up and postincrement variants did not produce a
match. All pixel probes are discarded and math3d.c is restored to HEAD; its
11 established vector matches are retained. This remains independent unfinished
reconstruction rather than a claim of pixel instruction equality.

The new file boundaries use C only, without instruction data or assembly.
Complete source-unit comparisons and the full staged gate protect existing
matches. Linking, remaining parser/seek bodies, LISA region mapping and whole
executable equality remain unfinished.

The reconstructed C definitions now establish _fopen, __fsopen and _fsetpos
at their authenticated inventory entry RVAs. Redundant explicit aliases are
removed (their previously recorded VAs are checked equal), preserving strict
conflict rejection. The two unreconstructed underlying callees retain explicit
evidence-backed correspondences; no comparison rule is changed.

## Focused result

The entire complete crt_stdio production unit compiles. All three new COMDATs
match their full 37/21/27-byte extents after verified relocation resolution,
adding 85 source-built matching bytes. The 16-function focused comparison has
12 matches and four existing differences, preserving all nine established
stdio matches. No field-size assertion, reference check, compiler profile or
original extent is relaxed. New code is C using the pinned compiler's native
fpos_t; no new assembly exception or copied instruction data is introduced.
