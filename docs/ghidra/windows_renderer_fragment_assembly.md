# Semantic production of the two orphan renderer spans

Baseline88b4039f has803 source functions,731 relocation-aware matches,72
differences and zero comparison blockers. Matched forms are316 C/C++ without
assembly,24 hybrid and391 assembly bodies. This change adds no callable function
or high-level source match. Existing complete owners and all their bytes, data,
frames and assertions remain protected.

## Positive ISA evidence and scope

Existing renderer ownership is decomp/src/renderer.c. The complete clipped cores
at67F97/53 and680C6/92 end with RET immediately before orphan instruction spans
67FCC/97 and68122/78. These spans contain no RET or branch. Neither start has a
reported direct reference; this does not establish that computed entry is absent.
The second is the first's complete78-byte suffix after19 bytes. Their complete
fingerprints remain in tools/code_coverage.py and tools/renderer_fragments.py.

Original Windows SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Fresh identity-first, read-only Ghidra evidence is retained under
build/renderer-fragment-gas-evidence/original-evidence.json, SHA256
c032ce85f7f13c5b7dcf6767b93bfc937a32496f55c6da8d1f7860ffcaa59ef6.
Its11 responses include six memory reads. Every instruction/caller read is
independently authenticated against the PE. Unsaved analysis is discarded.

Both spans finish with the actual16-bit address-size MOV AL,[BX] and ADD DI,80.
The prior complete semantic VC4.2 trial in build/text-coverage fails C2432 on
[BX]. This ISA form, mixed-width register interface and absence of an ordinary
return justify a narrow assembly exception for these two spans. Failed C trials
or register allocation differences are not the justification. No existing C/C++
function is converted to assembly and no original callable extent is enlarged.

## Whole source unit and pinned tools

decomp/metadata/renderer_fragments.asm is one complete GNU Intel-syntax assembly
unit. A source macro expresses the actual shared suffix. Its instructions,
including the unexplained immediate values123,1234 and4, are retained. There
are no instruction-byte arrays, emit directives, binary includes, alignments,
origins, padding, synthetic returns, donors or instruction patches.

The installed GNU Binutils2.47 assembler and objcopy are separately hash-locked
in decomp/toolchain.lock.json, together with their six loaded runtime files.
Preload/library-path overrides are removed and the locale, timezone and source
epoch are fixed for assembly/conversion. This is a Linux-host assembler exception, not a
replacement C/C++ compiler. Every C/C++ production unit still uses the same
pinned VC4.2 components and flags. Other hosts require an authenticated assembler
tool pair before this producer can run; there is no unpinned fallback.
GNU is the reconstruction producer; the original assembler is not established.

The local GNU assembler manual, /usr/share/info/as.info.gz, documents {load} as
the load-form selector for instructions with equivalent encodings. A default
direction control has the same semantic instruction streams but22/19 encoding
differences. The explicit register load-form source reproduces all97/78 bytes.
These are real assembler instructions and selectors; no output bytes are edited.
Controls and actual sources/commands/tool hashes remain in
build/renderer-fragment-gas-controls and build/renderer-fragment-comdat-control.

The assembler emits the whole32-bit unit; objcopy converts that entire ELF object
to i386 COFF. GNU ISA-note emission is disabled explicitly. The original three
empty default sections and both complete instruction sections are retained.
A link-only metadata adapter adds two NODUPLICATES section records and marks the
whole code sections as byte-aligned RX COMDATs. Only section/symbol metadata and
the COFF symbol count change. All175 assembled instruction bytes, public labels,
section extents and empty storage are independently checked before and after.
No original instruction data is an assembler, converter or metadata-adapter input.
The initial metadata-order probe was rejected by pinned LINK with LNK1143.
The corrected layout puts each section record/auxiliary before its public key,
as required for COMDAT ownership; no assembled instruction changes.

## Preservation and limits

Fresh source/toolchain/input/artifact manifests bind both complete source spans.
Validation requires exact original fingerprints and bytes, no relocations, no
extra storage or code, both public labels, the suffix relation and RET boundaries.
Link checks require full bytes in RX text and exact adjacency to the two retained
clipped cores. Truncated, padded or foreign contributions are rejected. Complete
source/tool provenance is required alongside byte agreement; byte agreement
alone cannot establish build origin.
The producer creates no FPO record and no callable-function match.

Coverage promotes these175 bytes only when a fresh compiled bundle is supplied.
An original-only audit continues to call them unproduced. Full image instruction
equality remains false:72 source functions differ and vendor provenance, layout,
metadata, two clean identical release builds and native acceptance remain separate.

## Independent high-level controls retained in this batch

build/record-argument-lifetime-controls tests actual cached/direct name and font
argument lifetimes in the complete menu owner; duplicate old sources are skipped.
Four fresh controls emit822/824 bytes and retain all107 previous menu matches,
but none matches the819-byte original. The complete-owner review of the existing
calibration controls rejects size/global-optimization/processor alternatives.
No compiler option, menu source, address or comparison is changed.

build/pool-cpp-linkage-controls tests the complete memory owner with the C++
frontend and explicit C build linkage. The retained assembly-reference control
compiles and retains storage but regresses six established high-level functions.
The C/C++ destructor still emits182 bytes with38 differences, first at42.
Both are rejected; historical language confidence remains unknown. No memory
source, header, runtime declaration, protected reference or existing match changes.
