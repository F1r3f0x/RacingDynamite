# File reader recovery in high-level source

Target: authenticated IGN_WIN.EXE, SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner: file, complete decomp/src/file.c. Production edit: File_ReadAt, RVA57420,
123 bytes; original fingerprint
36a70e26ad888272691cc85c8761d1b0c72388e5cd760f047b6963b57a868025.
File_Write RVA57590/84 was inspected and tested but retains its established body.
Original source filename and historical C/C++ language remain unknown.

## Authenticated instructions and callers

Fresh identity-first, read-only Ghidra requests are retained in
build/language-file/original-evidence-v2.json, SHA-256
8229f5dcfb2285a2ddd8150afe38fe6f32dd7936376c7231783e3af7ba562b20.
All34 responses include complete reader/writer regions, xrefs and29 caller windows;
every memory response is checked against the authenticated PE. The original reader
FPO tuple is (RVA57420,123 bytes,2 local DWORDs,4 argument DWORDs,flags0209).

The reader opens the canonical binary-read mode, returns2000 on null, sign-extends
its32-bit offset with CDQ into a64-bit position, ignores fsetpos status, then loads
the requested count and buffer. It passes one-byte elements to fread, compares the
retained count against EAX and returns2010 without closing on a short read. Success
ignores fclose status and returns1. The original read/store/call and error order,
including the leak, remains unchanged.

## C and C++ hypotheses

Complete-owner trials under build/language-file/trials-v2 and trials-v3 test a
signed64-bit position, value lifetimes and both pinned /TC and /TP frontends.
C++ linkage trials explicitly wrap the complete file in extern C; raw /TP alone
fails on the existing memset declaration's linkage versus the pinned SDK string.h.
This is reconstruction declaration evidence, not evidence of original C source.

Two32-bit position words using a shift generate SAR and125 bytes. A signed
__int64 position generates the native CDQ sequence. An ordinary result temporary
under C still reverses the CMP operands by one byte; corresponding C++ trials can
match the reader but change File_LoadToMemory. In C, capturing count after fsetpos
and reusing the size parameter for fread's result produces the entire native123
bytes. Both equivalent comparison directions and both local declaration orders
in that family match. No unsequenced assignment/comparison is used.

The adopted formatted proposal is build/language-file/proposed/file.c, with command,
source/object hashes and nine strict comparisons in proposed/report.json. Its
complete owner has the same nine code bodies and relocation lists as the accepted
baseline, without renaming references. All non-debug non-code sections (directives,
read-mode backing and initialized data) also agree exactly. Every existing layout
assertion, including the borrowed FileReadFrame view, remains. No header, mapping,
flag, library or original data change is needed. The assembly reference remains in
Git history. This is a valid C reconstruction, not proof of the original language.

Writer controls in trials-v2/v4/v5 remain different: ordinary C exchanges ESI/EDI
for seven differing bytes; early count capture and alternate branch forms also
fail. Meaningful local-name controls do not resolve it. The writer remains
assembly-backed reconstruction debt; failed C/C++ trials do not prove original
handwritten assembly. No padding, dummy declarations, opcodes or relaxed comparison
is introduced. The independent29-byte vector-dot controls under build/language-dot
also remain different; those production implementations are untouched.

## Adoption gate

Run focused reader/writer comparisons, full workflow completion and preservation,
required tests, fidelity/DB audits and exports, fresh production linking, and the
actual-index staged/commit gate. Report source-form migration separately: one
assembly-backed match becomes assembly-free; total relocation-aware matches and
matched-code bytes must not decrease. Literal executable equality remains unfinished.
