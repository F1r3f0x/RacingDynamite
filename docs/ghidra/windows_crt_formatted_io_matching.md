# Native formatted IO wrappers

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline5deddc8:238 relocation-aware matches,412 different,1 blocked among651
reconstructed functions. Owner crt_stdio, complete decomp/src/crt_stdio.c.
Preflight declares sprintf RVA695c0/103 bytes, fprintf69770/55,
printf6a500/61 and vsprintf6a790/103. No extents are changed.

Read-only Ghidra get_program_info precedes disassembly/xrefs for all four wrappers
and their common formatter at46c2f0 (build/crt-format-ghidra.json and .log).
Independent authenticated instruction decoding is build/crt-format-original.txt.
The pinned stdio.h and stdarg.h define the native cdecl/va_list signatures.
The actual C names replace legacy decorated inventory spellings; redundant
_printf/_fprintf/_vsprintf correspondences are removed only after confirming
the same original addresses. The new __output COFF correspondence is46c2f0:
all four authenticated CALL targets agree with that existing inventory extent.
It is an external declaration, not a source reconstruction of the formatter.

fprintf retains its input FILE, calls _stbuf before formatting, calls _output
with the first unnamed argument address, and always calls _ftbuf with the saved
temporary-buffer result and same FILE. Return the formatter result unchanged,
including errors; cleanup status does not replace it. printf performs the same
sequence on stdout, original _iob+32 at4bb190. No locks or error checks are added.

sprintf/vsprintf each allocate one original32-byte FILE on the stack, initialize
only flag42h (string+write), base and pointer to destination, and count7fffffff.
All other FILE fields remain uninitialized as in the native instructions.
Pass the FILE, format and original vararg cursor to _output. Regardless of its
return value, decrement the resulting FILE count; if nonnegative, append zero
and advance its pointer, otherwise call _flsbuf(0,&stream). Return the saved
formatter result. No bounds check, validation or failure-only omission of the
terminator is introduced. sprintf constructs its va_list; vsprintf forwards it.

No copied instructions, padding, extent trimming or comparison exceptions.
The formatter body, other unmatched CRT functions, production linking, executable
layout and whole-image equality remain unfinished. Existing FILE layout assertions
and all established matches are protected by complete production-unit gates.

## Comparison and access ordering

All11 Ghidra requests succeed. Independent inventory-range caller decoding records
166 direct call sites in build/crt-format-callers.json, including menu formatting,
network-lobby strings, debug overlays, logging and Lisa initialization diagnostics.

Focused complete-unit build/matching/217afc82083b43e5a25d6c669347995e/comparison.json
matches all four entire COMDATs after their actual relocations resolve:322 bytes
in total. Initial ordinary FILE setup and pointer postincrement gave99-byte string
wrappers because the optimizer removed the dead final pointer increment and moved
setup stores. Explicit volatile initialization stores retain native field ordering.
A combined volatile pointer postincrement gave104-byte wrappers by retaining a
register increment plus pointer writeback. Separate byte store and volatile FILE
pointer increment recover native memory INC and the full103-byte extent.
vsprintf then matches; sprintf still schedules its format load before the FILE
initializers. A volatile view of the format parameter at the call retains its
single native load after those stores, recovering the remaining sprintf bytes.
These are evidence-backed C accesses, with no injected instructions or padding.
The final source comments explain the retained accesses. Full completion and
staged gates must recompile the complete queue and preserve all238 HEAD matches.
