Current reader and shared-mode ownership follow-up: [windows_file_read_state.md](windows_file_read_state.md). The unfinished reader notes below describe earlier experiments.

# Native file and pool reconstruction

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline 436fdd6: 216 relocation-aware matches, 402 differences and one blocker.

Owners: file (RVA57420/574a0/57590/576e0), memory
(RVA5ad80/5b000/5b080); complete production units and file.h.
Preflight and authenticated whole-module instructions/caller scans are retained
in build/file-next-* and build/memory-next-*; no original data is modified.
Read-only Ghidra program identity precedes disassembly and xrefs in
build/foundation-next-ghidra.json and build/file-next-ghidra.json.

The search-path opener at RVA576e0 loads its second argument as a path-pointer
array and its first as filename. After SUB ESP,204h and two pushes the second
argument is at ESP+214h; after two further pushes the first is at ESP+218h. It uses inline strcpy/strcat into 516 stack
bytes, tests File_CheckReadable(filename) for nonzero, and opens the combined
path in rb+ mode. The original mode operand at VA45777b names VA4ba798,
whose complete four bytes are 72 62 2b 00. The compiler literal
??_C@_03OJHL@rb?$CL?$AA@ has that exact initializer. No inventoried direct
callers of this wrapper were found; the signature follows its actual operands.
The existing filename-first signature in source and header is retained. No guard for a null path pointer, buffer overflow or error-valued
readability result is introduced.

File_ReadAt sign-extends its offset into one signed 64-bit native file position.
The original CDQ and adjacent two-word stores correspond to __int64 conversion,
not a conditional two-word construction. Short reads still leak the stream;
fsetpos/fclose status remains ignored.

Pool creation distinguishes copied-name and null-name terminators. It attaches
the pool before initialization, reads the source byte before testing the 63-byte
limit and preserves the tail. The native pool destruction epilogue recomputes the final root
slot from the pool ID; the source now expresses that calculation again after
the free calls. This is an instruction reconstruction, not a new cleanup rule.
All existing hierarchy sizes and layout assertions are retained.

## Focused results and remaining differences

All 179 search-path opener bytes now match after relocation resolution.
The complete literal initializer in the current file.obj agrees with the
original four bytes, and the relocation names the literal just documented.
File_ReadAt now has 123 bytes instead of 136; one CMP ModRM byte remains
(EAX,ESI versus original ESI,EAX). Operand reversal, a result local and unsigned
subtraction did not fix that choice; reversing success/error source blocks
produced 25 differing bytes. Those probes are discarded. Offset sign extension,
call arguments and complete error/success cleanup are retained in C.

Mem_CreatePool now has the original 132 bytes instead of 127. Two SIB bytes
still differ: EDI+EAX versus EAX+EDI in copied-name and terminator stores.
Integer-address and direct-member views did not change them; the original
volatile destination view is retained. Mem_DestroyPool has 181 bytes versus
182 and still differs in register allocation and spill scheduling. Both are
unfinished. No global/header layout assertions were removed.

Whole-unit processor probes /GB,/G3,/G4 preserve the existing focused matches
but add none beyond search-path opening. /G5 regresses ten memory matches
and is rejected. No new processor override is adopted. Artifacts are retained
in build/file-pool-processor-probes.json. All probes compile complete memory
and file units; no extracted function or copied instruction sequence is used.
The source and all comparisons use the existing default processor candidate.

The inventory scans found 58 file-wrapper caller sites and 131 memory sites.
No known direct caller of the search-path opener exists in those recorded
ranges; this is not a claim about indirect or uninventoried code. Other file
loading/writing and memory allocation/free differences remain unfinished.
The independent LISA code-region blocker, production link, original data
placement and whole-executable equality are outside this resolved function.


## Current File_ReadAt comparison follow-up (unfinished)

Fresh identity-first `build/file-read-compare-ghidra.json` authenticates the whole
123-byte reader and23 direct caller references. Their surrounding instruction
bytes are authenticated again in `build/rgb-clear-register-ghidra.json` after its
own identity check. The current C body remains byte-for-byte unchanged from
a27be76: native CMP ESI,EAX at457478 versus C CMP EAX,ESI, one ModRM byte.
The signed64-bit position, original calls, ignored statuses and short-read leak
are preserved; the function is still different.

Nineteen fresh complete-file C condition candidates under
`build/file-read-compare-candidates/` add no match. Eight compiling hybrid candidates
under `build/file-read-hybrid-candidates/` also fail: physical comparisons lose the
live size value, explicit register retention adds instructions, and manual argument
blocks force a different frame. Those are diagnostics, not installed alternatives.
The separate inline capability tests in `build/file-read-inline-candidates/` record
rejected syntax and frame/extent changes, including the unsupported private literal
name; no private-name instruction reference is retained in source. There is no new
string backing, guessed address alias, frame padding, instruction patch or weakened
comparison. Continue independent reconstruction while this concrete code-generation
gap remains open; the ClearRGB update is documented in windows_math3d_clear.md.
