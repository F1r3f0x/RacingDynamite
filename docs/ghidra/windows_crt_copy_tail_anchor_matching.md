# Shared copy-kernel block order

Owner `crt_byte_strings`, complete `decomp/src/crt_byte_strings.c`. Scope is the
existing strcpy RVA77480:7-byte adapter plus127-byte private region774f1. The
106-byte hole, overlapping strcat range77490/224, object-region mapping, headers,
layout assertions and compiler profile remain unchanged. No new routine is counted.

Identity-first read-only Ghidra evidence in
`build/crt-copy-tail-anchor-ghidra.json` authenticates the whole240-byte original
member and xrefs, including the direct strdup call. Target SHA-256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The complete independent decoding/geometry in
`build/crt-copy-concat-section-original.json` retains the7/97/127-byte entry,
concatenation-scan and shared-kernel layout and nine alignment bytes. The public
entry jumps into the kernel; three concat paths jump there and one falls through.
No guessed caller, code boundary, alias or data address is introduced.

## Compiler scheduling

The old source orders the five-byte word-write block before the word-read block,
as the original does. VC4.2 moves it below a terminal return and adds a two-byte
back jump, producing129 bytes. Splitting the assembly block at its existing
copy_write_word target makes that target a C label visible to the compiler's
block scheduler. The original word-write/read order and all127 bytes now agree.
The label adds no runtime operation, local storage, padding, register assignment,
opcode directive or comparison exception. The original shared ABI assembly
exception is unchanged: EDI is the output cursor and the borrowed stack contains
saved EDI, caller return, original destination and source.

Ten complete-TU source experiments are retained in
`build/crt-copy-tail-anchor-candidates/`, with sources, commands, real objects,
compiler logs and result.json hashes. Six word-write-anchor variants match127;
two word-read-only anchors produce127 bytes with58 differences, and two
terminal-word-only anchors retain129 bytes. All four sibling tuples, non-code
storage and COMMON definitions are preserved. The installed variant is the
single word-write C label without extra branch qualifiers or pragma changes.

The public adapter still emits10 bytes with a cross-COMDAT REL32 jump versus the
original seven bytes with a short jump. The parent therefore remains different:
aggregate139 bytes improve to137 versus original134. Its second complete region
is a relocation-aware match; this is not a matched function or executable.
The original shared240-byte section, public aliases and alignment producer remain
unfinished. No original instruction bytes, archive object, table or filler are
copied into production, and no complete extent is sliced to manufacture a match.

## Fresh execution and preservation

`/tmp/probe-crt-copy-tail-anchor.py` binds the actual complete fresh object. The
original7/127 and source10/127 regions execute at their evidenced starts, using
only the actual external-jump relocation. The source has no original code/data
fallback, owned data or modeled service. Public entry and advanced-EDI private
entry observations cover all49 kernel instruction starts. All6333 paired cases
agree in ordered accesses, partial faults, stack/data, GPRs/flags and physical
x87/environment:6304 returns and29 faults. Independent disjoint-copy/canary data
oracles pass6242 cases;6304 return/stack/nonvolatile-register/DF checks pass.
Seventy overlap observations include60 returns and ten faults, with no independent
overlap data oracle claimed. Two second-payload-read mutations and two changed
return-argument reads retain the original behavior. Guarded cases preserve byte,
halfword, third-byte and word writes, source prefix/word/second-read faults,
return-argument/return reads and the public register save.

`/tmp/native-crt-copy-tail-anchor.py` builds a fresh native observer from five
complete production units: byte strings, substring (its shared search return),
duplication, heap and small-block heap. Pinned LINK uses Kernel32 only and
`/NODEFAULTLIB`; real heap initialization supplies all native heap state. No
helper/global replacement, default CRT or original instructions are installed.
Native Wine execution passes3349 cases and13923712 assertions, including direct
private-tail entry, all source/destination alignments, byte patterns, canaries,
guarded page endings and real duplication across heap thresholds. Five separate
native runs observe the expected access violations. The linker map and executable
retain the complete10/127 source copy regions,137 bytes, without trimming.
These native source observations do not establish original native game behavior.

Full completion and actual-index gates rebuild all99 production units, preserve
all569 established function matches and98 unrelated runtime units, and retain
all source/header/data/COMMON/address/range assertions outside the selected
kernel. Totals remain569 matches,465 differences and one LISA mapping blocker
among1035 reconstructed functions, with59329 matched code bytes. No blocker or
whole function is newly resolved. SQLite, its exports and both dashboards record
the real per-region improvement. Tests, fidelity, export and preservation audits
are required before commit. The fresh complete production-link diagnostic still
has the same12 unresolved roots, eight import libraries, one code-free SEH object
and zero duplicates. Complete linking, shared source placement/alignment, native
game acceptance and exact executable equality remain unfinished.
