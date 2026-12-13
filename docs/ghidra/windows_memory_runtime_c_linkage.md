# Memory runtime declarations under C++

The existing malloc, free and exit declarations in decomp/src/mem.c now retain
their SDK C linkage when seen by C++. Their types, production C frontend,
definition order, headers and compiler profile stay the same. In particular,
exit already returned void; there is no return-type correction. Compiler runtime
implementations remain external pinned-library provenance.

## Original ownership and calls

The complete memory owner contains19 source functions, all previously matched.
Direct runtime consumers are Mem_Alloc (RVA5AE10/406), Mem_CreatePool
(5AD80/132), Mem_Free (5B000/127), Mem_DestroyPool (5B080/182) and
Mem_FatalOutOfMemory (46560/24). Their13 runtime operands comprise seven malloc,
five free and one exit references. The authenticated targets are VA469400,
4693B0 and4697E0 respectively. The last is ordinary exit, not quick _exit;
the COFF C identity `_exit` is the former's decorated spelling.

At446560 the fatal handler pushes the existing out-of-memory message, calls
Log_Printf at45B5C0, cleans that argument, pushes1, calls4697E0, cleans four
bytes and returns. Pinned STDLIB.H declares void __cdecl exit(int) at line423,
without a noreturn annotation. No assertion about an impossible return path is
introduced, and the original caller-cleanup instructions remain protected.

Identity-first, read-only Ghidra inspection of the complete fatal, allocator,
free and destructor entries and reported incoming caller windows is retained in
build/memory-runtime-prototype-controls/original-evidence.json. Its90 responses
have SHA256 4b38c381bc23fcf53c14b91582071f2b3fa8baffab68386f2ff7c30e15f23fa3.
Every returned memory span is independently checked against authenticated
IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Reported references are evidence for actual callers, not an exhaustive census
of computed calls. The Ghidra session retained no analysis changes.

## Complete-owner experiments

Twenty pinned compiler invocations test unchanged/guarded declarations, both
SDK include orders, SDK replacement and the existing high-level pool destructor
candidate under C/C++. Nineteen compile successfully. Independent object audits
repeat361 complete function comparisons and retain full storage, publics and
frame outcomes. The declaration-first unguarded C++/SDK owner fails three C2732
linkage conflicts. The same guarded owner compiles. Natural C++ without the SDK
also changes its13 runtime references from C++ identities to the actual canonical
C identities. Game function identities remain decorated and unmapped; neither
this correction nor a failed frontend control proves historical language.

The minimal guarded C owner preserves all19 raw code/reference bodies, frames,
publics and complete backing contributions. It is the selected production
change. Replacing the three manual declarations with stdlib.h instead loses
the accepted132-byte Mem_CreatePool: two register-operand bytes differ starting
at offset98. SDK-first/last with the manual declarations additionally grows
Mem_Free from127 to128. The known runtime contract therefore remains explicit;
unrelated SDK declarations cannot be added at the expense of existing matches.

The guarded high-level destructor workspace still emits180 bytes in C and179
in C++, against the original182, and changes other accepted functions. SDK
context does not repair it. The protected assembly reference and layout
assertions remain; this is unfinished high-level reconstruction, not evidence
of original handwritten assembly. Mem_Calloc's separate flag-preserving
assembly exception is unchanged.

An initial setup wrongly expected an int exit declaration and stopped before
experimental compilation. Its receipt and corrected model are retained; actual
production already declared void. The independent audit's initial frame check
also required JSON list normalization of parsed tuples; comparisons themselves
are repeated against the actual objects, without relaxing any byte check.

## Production qualification

The actual production memory source is separately compiled as a complete C++
owner to validate its19 bodies and13 canonical runtime references. Eight
code-free ABI fixtures exercise both include orders and frontends, guarded and
unguarded declarations. The unguarded declaration-first C++ fixture reproduces
the three expected C2732 errors. Seven successful fixtures contain only the
three canonical function-pointer references and no game instruction bytes;
none is linked into production.

Canonical C builds, focused comparisons, the full preservation workflow,
25-case calibration, tests, audits, exports, production linking and the actual
staged gates bind final adoption. No new original function match or high-level
conversion is claimed. Equality with the parent executable is checked separately
from equality with the authenticated original. Original executable layout,
literal equality, clean-build reproducibility and native acceptance remain
unfinished.
