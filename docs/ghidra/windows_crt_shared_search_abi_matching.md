# Windows shared character/substring search ABI

Baseline89b3d9f has452 relocation-aware matches,466 differences and two blocked
functions. Owners crt_substring and crt_byte_strings retain their complete
production translation units and all original width/layout assertions. Target
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Declared original scope: strstr RVA69CA0 has128 bytes plus the separate live
5-byte return at6F6A0; strchr RVA6F6B0 has188 bytes. No code range is removed,
no gap included and no original padding copied into a source function.

build/crt-substring-shared-library-identity-next.json authenticates the entire
128-byte intel/strstr.asm text from pinned LIBC member724040 and the entire
204-byte intel/strchr.asm text from member716768 against the original. The latter
contains the five-byte return,11 alignment bytes and the188-byte public search.
The archive exports ___from_strstr_to_strchr at section offset22, exactly the
public strchr entry+6. The actual substring REL32 at entry offset111 targets
that private exported alias. These are actual labels/operands, not guessed
interior correspondences or inferred conventional function boundaries.

Identity-first Ghidra raw instruction/xref evidence is retained in
build/crt-substring-shared-raw-next.json, independently checked against original
PE bytes. Original substring calls are456134 and457B38. Character search is
called at477356. Its prefix-hit branch46F6CD reaches the shared return46F6A0.

## Documented assembly exception

An ordinary C call cannot express restoring substring's saved registers and
then tail-jumping into strchr+6 with the low-byte character already in EAX.
The original entry first XORs EAX and loads AL from its stack argument; the
private entry skips exactly those six bytes, pushes EBX and retains the source
pointer in the original first argument slot. A prefix hit returns through a
separate code block that computes EDX-1 and pops that saved EBX. This block is
actually reached by the real character-search implementation, not an unused
helper made to satisfy a mapping. Ordinary C previously emitted173 substring
bytes and235 character-search bytes without these shared entries/returns.
Use semantic symbolic naked assembly for that private ABI, as for the existing
shared string-copy tail. There are no raw instruction blobs, _emit statements,
compiler prologue copies, synthetic padding or patched displacements.

The shared return lives in the complete substring source object because the
strict region mapper resolves complete COMDATs within that one object. It is
logically shared runtime code, not a recovered original translation-unit layout.
The character-search object references it as a real external branch. Its verified
original address is46F6A0. object_regions69CA0 names the whole _strstr and whole
_Crt_StrchrPrefixReturn COMDATs, preserving both original ranges. The shared
five bytes are counted once through that existing substring row, never claimed
as a new independent conventional function match.

Original byte-read order, overlapping candidate restarts, paired comparison,
empty-needle no-haystack-read behavior, character low-byte truncation, aligned
word detectors, candidate reload and target-before-NUL comparisons are retained.
No host CRT, fallback search, extra validation or state is introduced.

Focused build78d717ce6f234d958976b69452c1f024 compares both original
substring regions against complete source COMDATs. The live five-byte return
agrees; the entry emits136 rather than128 bytes because VC4.2 reorders its basic
blocks. Register-CMP encodings also differ. Total substring code is141 versus133;
this resolves the missing-region blocker but remains DIFFERENT, with no added
whole-function match or separate match count for the five-byte fragment.
The character search emits192 versus188 bytes because its external conditional
branch expands to a near form. strlen100 and copy139 retain their old differing
results and complete code/reference tuples unchanged.

An attempted byte-register PTR qualifier is rejected by the pinned compiler.
Whole-unit processor candidates G3/G4/G5/GB and loop/size trials retain the
136-byte entry; disabling global/all optimization emits172. No trial compiler
override is retained. Internal SHORT syntax states the original branch intent;
the compiler's actual complete extents are always compared without coercion.
No unavailable alternate assembler or raw-opcode escape is used.

Fresh source-native receipt:
build/crt-substring-native/93c31401bc9b41b4b3aee627d0749cba/result.json.
The actual two complete production units link with Kernel32 and NODEFAULTLIB,
without fixtures, substitute helpers or original instruction bytes. It passes
530,675 cases and2,136,016 assertions using an independent naive byte oracle:
all16 alignment pairs, binary ASCII/high bytes, random strings, overlaps, all
single-byte values, readonly page boundaries, empty needles with inaccessible
haystacks, stack/nonvolatile-register and DF checks. Seven separate actual
access violations verify the exact read addresses and instruction owners for
NULL needle/haystack and protected second/third needle/haystack-byte cases.

The focused build's crt-shared-search-paired.json separately records17,847
original/source x86 cases:17,844 complete returns and three expected faults.
It compares exact input-read sequences, EAX/ECX/EDX and EFLAGS, callee-saved
registers, stack balance, DF and input immutability. The real source private+6
entry executes4,138 times and its real shared return1,487 times. This proves the
mapped five-byte block is live, not a manufactured dead helper. All public
character-search low-byte patterns include signed/high integer arguments.
There are no callee models or original-code fallback from source execution.
This is emulated original/source evidence plus source-native execution, not
native original-binary differential execution or full game acceptance.

All source and metadata changes still require full workflow completion, tests,
data/material/provenance/export checks and the actual-index staged gate. No
complete linked image, original linker layout or exact executable equality is
claimed. The substring and character-search byte differences remain unfinished.

Later complete-unit schedule work is recorded in [windows_crt_substring_schedule_matching.md](windows_crt_substring_schedule_matching.md). The historical results above remain unchanged.
