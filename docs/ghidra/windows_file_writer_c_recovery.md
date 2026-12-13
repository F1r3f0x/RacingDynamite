# File writer recovery in high-level source

Target: authenticated IGN_WIN.EXE, SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner: file, complete decomp/src/file.c. Production edit: File_Write, RVA57590,
all84 bytes. Reader57420 and loader574A0 are protected complete-owner consumers.
Original source filename and historical C/C++ language remain unknown.

## Original instructions and callers

Fresh identity-first read-only Ghidra evidence is retained at
build/highlevel-file-write/original-evidence.json, SHA-256
8229f5dcfb2285a2ddd8150afe38fe6f32dd7936376c7231783e3af7ba562b20.
All34 responses include complete reader/writer extents, xrefs and29 caller windows;
each memory response is authenticated against the PE. The original writer FPO
is (RVA57590,84 bytes,0 local DWORDs,3 argument DWORDs,flags0206).

The native writer opens the existing canonical write-mode string at VA49C9C4,
returns2000 on null stream, then loads the caller's requested count and buffer.
It passes one-byte elements to fwrite and compares EAX against the retained EDI
count. Any unequal return yields2020 without closing. Equal counts close the
stream, ignore fclose status and return1. Zero counts and short-write leaks
remain unchanged. The complete order of argument reads, calls and returns is
preserved, with no bounds, null-buffer or additional cleanup checks.

## C/C++ experiments and the selected C body

Earlier complete-owner controls under build/language-file/trials-v2/v4/v5 retain
seven differing register bytes in the direct C writer. The later trials-v6/v7/v8
capture the requested count after opening and reuse the size parameter for the
returned count. These reach one differing CMP byte; reversing expressions,
unsigned difference/zero tests and unsigned ABI-word type controls do not fix it.
G3 and C++ controls are also unfinished. None establishes original assembly.

A used static inline File_TransferComplete predicate compares the written and
requested unsigned counts. Together with sequenced count capture and parameter
reuse, this gives the original CMP EAX,EDI and the complete84-byte match in C.
Both predicate argument-order controls match; C++ controls change other file
bodies and are not adopted. Actual commands, sources, object hashes and strict
comparisons are in build/language-cppgate/inline-write-trials/report.json.

The predicate is the live error-condition computation, not an unused declaration
or an instruction-length aid. It emits no helper function or separate runtime
code. The formatted complete proposal and proof are under
build/highlevel-file-write/proposed. All nine compiled file bodies and relocation
lists are identical to the accepted assembly-backed baseline. No donor objects,
opcodes, padding, flags, address aliases or ABI changes are introduced. All old
layout assertions, including FileWriterFrame, remain active. Prior assembly is
recoverable through Git history; no source archive is added.

The compiler generates the original writer FPO fields directly: zero locals,
three argument words, two saved registers and a six-byte prologue (flags0206).
The naked reference emitted placeholder frame fields. The source-generated row
must also be checked at the actual linked function address, separately from
original absolute placement and literal executable equality.

## Adoption gate and remaining work

Run focused writer/reader/loader comparisons, full preservation and completion,
required tests, calibration, fidelity/DB audits and exports, fresh production
linking and the normal actual-index staged/commit gate. Count assembly-free
recovery separately from total relocation-aware matches; preserve every existing
match, original data/zero cell, layout guard and default-library identity.

SDK FILE/fpos_t experiments in build/language-cppgate/sdk-file-trials remain
unadopted because they reverse a loader comparison. Dot-product pointer-lifetime
experiments in build/dot-alias-trials remain different and have unresolved
compiler-private constants; no original address is guessed. These diagnostics
are unfinished hypotheses, not production matches. Original executable layout,
remaining differing routines and native game acceptance remain unfinished.
