# Native FILE-opening mode parser

Authenticated Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline d2f26cb:226 relocation-aware matches,404 different,1 blocked among631
reconstructed functions, with30 complete production units compiling.

Owner crt_stdio, complete production crt_stdio.c and its existing FILE layout.
Target Crt_OpenFile RVA6b940, established526-byte FPO extent, unchanged original
routine hash. Original filenames/TU boundaries are unknown. Source/header and
entry were preflighted. The separate Ghidra session calls get_program_info first
and then reads parser/callee instructions and xrefs in
build/crt-open-parser-ghidra.json. Authenticated original parser instructions
are retained in build/crt-file-boundaries-original.txt; current caller and
counter scans are in build/crt-open-parser-callers.json and
build/crt-open-parser-counter-refs.json. _fsopen calls it at VA46937c.

## Original mode behavior

Initial a/r/w select open flags109h/0/301h and stream flags(default |2/1/2).
Other first characters return null without calling the descriptor opener.
The default flags cell is a file-backed zero DWORD at VA4bc694. No mask limits
other preexisting bits in that cell.

The nine modifiers are +,D,R,S,T,b,c,n,t. Plus selects read/write and update
stream mode; D adds temporary40h; R/S select mutually exclusive10h/20h access
hints; T adds1000h; b/t select mutually exclusive8000h/4000h; c/n select or clear
stream commit4000h and share one seen flag. Repetition or an unknown character
stops scanning while retaining accumulated flags, then opens the file. It is
not a strict rejection of malformed suffixes. The original increments mode and
reads its next byte before testing the stop flag; that read order is retained.

The original 40-byte jump table at VA46badc has ten targets (nine cases plus
default); the74-byte class map at46bb04 covers characters2bh..74h. Those tables
and each semantic case target are decoded in build/crt-open-parser-switch.json.
Source uses a C switch; no original dispatch bytes or instruction targets are
copied into executable arrays. The whole526-byte extent, including compiler
switch metadata, is required. No padding or table region may be trimmed.

_sopen is directly called at VA46ba9e with filename, complete open flags,
share mode and permissions1a4h, in that order. The pinned io.h declares its
four-argument variadic caller-cleanup interface. This establishes COFF __sopen
at VA470eb0. The underlying1045-byte descriptor opener was unreconstructed in this batch;
its later reconstruction is recorded in windows_crt_descriptor_open_matching.md.
A negative return gives null. Success increments shared activity, then sets
_flag,_cnt,_ptr,_base,_tmpfname,_file in the original order; _charbuf and _bufsiz
are not initialized. No rollback, extra errno write or cleanup is added.

## Shared state evidence

Direct authenticated memory operands increment VA4bb3f0 at parser46babc,
temporary-buffer activation46d0e4 and allocation470e41. The prior semantic
name g_crtBufferRequests described only the recovered allocation consumer.
It is broadened to g_crtStreamActivityCount, preserving that same verified VA,
file-backed zero, unsigned32 modular increment and width assertion. No thread
or original-name claim is inferred. The established _getbuf match is protected.
The new g_crtDefaultCommitFlags corresponds to the original read at46b974/984;
its complete four-byte initializer is independently authenticated. These state
correspondences do not establish original linked data placement.

## Complete-section label placement

The pinned C build produces one isolated526-byte code COMDAT, including its
40-byte jump table and74-byte class map. All nine classes and the default table
entry independently agree with the original semantic switch decode. The source
keeps cursor initialization before parser state and separate commit/access seen
values; its entire original instruction stream is reproduced by the compiler.
No original table contents, label addresses or code bytes are placed in C arrays.

The twelve COFF LABEL-class definitions are section-relative metadata, not
external globals. Their source-link addresses are computed as the authenticated
function placement VA46b940 plus actual COFF offsets. The two table placements
are offsets412/452 -> VA46badc/46bb04. The nine case labels and default at offsets
148,180,197,215,233,250,267,288,309,141 map to the original ten jump targets in
that order. Both original class/address operands and all ten original entries
were decoded before this rule was adopted. The audit is retained in
build/crt-open-parser-object-mapping.json.

The verifier now resolves only referenced LABEL-class symbols in the selected
complete code COMDAT, and only after its full extent length agrees with the
original region. Symbol offsets must be within the section, addresses must fit
PE32, names must be unambiguous, and existing correspondences must not conflict.
It does not infer foreign-section placement or supply undefined external targets.
Local names remain scoped to their one region/object; repeated names in different
objects cannot contaminate one another. Multi-range completeness, COMDAT isolation,
source/artifact hashing, strict bytes, actual addends and HEAD regression protection
remain required. The new tests deliberately change labels, addends and opcodes,
try foreign/undefined/ambiguous targets and invalid extents, and ensure those cases
cannot acquire matches. This is source-relative relocation evaluation, without
an original-byte mask, similarity comparison or guessed semantic target address.

A full scoped comparison of the parser agrees across all526 original bytes.
Normal workflow completion and the independent staged gate are still required.
The underlying _sopen descriptor opener, remaining stdio differences, independent
LISA code-region blocker, production linking, original data layout and whole-file
executable equality remain unfinished.
