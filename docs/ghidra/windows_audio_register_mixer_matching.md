# Windows register voice mixer

The [current C review](../ports/audio-mixer.md#playing-voices) supersedes the
assembly requirement below. The three register interfaces describe the
original calls. The rebuilt group uses typed C calls internally and keeps
the four-argument public interface.

## Historical compiler trials

Owners: complete audio_voice_mixer.c for public65DD0+28 and contiguous private
68EE8+246,68FDE+87,69035+190; existing audio.c for the investigated table66030+106.
Target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Original source filenames are unknown. The source owner groups the complete
private register closure and its sole public bridge, not selected instruction
fragments. The shared sample96/voice36/binding12 and legacy cursor20 types and
all existing assertions remain. Typed declarations retain their legacy logical
parameter views, explicitly documenting that only register calls are valid.
The naked definitions read no formal stack arguments or cursor object.

Identity-first read-only Ghidra full bodies and caller windows are retained in
build/audio-register-ghidra.json. Independent complete decoded instructions are
in build/audio-register-original-complete.txt. The original public cdecl bridge saves
EBX/ESI/EDI and loads voice/output/count/binding into ESI/EBX/EAX/EDI; its only
private call enters68EE8. The contiguous private closure ends at4690F3. Kernel
calls chunk on partial and full segments, chunk calls row and saves all GP
registers using PUSHAD. No other private C callers exist.

The original absolute operands bind one initialized32-byte scratch at4BB06C:
requested0,destination4,voice8,binding12,chunk16,integer20,fraction24,source28.
Existing audio binding5203F8 supplies table0,rate4,master8. The scratch stays in
its existing audio.c data contribution. All other data bytes, flags and relative
symbol offsets therefore stay intact. The scratch's original
and compiled complete payloads are zero and writable; no second backing or
independent member definition is introduced. The new base correspondence uses
original decoded absolute instructions, not an address inferred from rebuilt
code. All assembler member operands use checked C field names.

The ordinary C public bridge with one inline register call emits all28 original
bytes. The three private entries require symbolic assembly for their register
ABI, PUSHAD, live source/fraction returns and instruction-ordered fault context.
The previous complete C adaptation produced569/134 bytes for kernel/chunk and
used a cursor object for row; it did not reproduce the private interface. No
opaque instructions, byte directives, padding or original code data are used.

Complete-unit trials are retained under build/audio-register-trials and
build/audio-register-processor-trials. Default,/G4,/GB encode both SAR-by-one
instructions with explicit counts, producing89 versus87 bytes for chunk.
/G5 emits the authentic two-byte forms and matches the complete private chain.
Applying it to all audio.c was rejected because25 prior matches regress. The
private code closure therefore has its own complete direct owner and /G5
qualification. This is an experimental compiler setting, not a historical
compiler/source-layout claim. Existing unit settings are unchanged.

Kernel publishes the first four scratch words before its unsigned DIVs. Zero
divisors and oversized quotients fault without a fallback; the second division
uses the first remainder as its high word. The fraction loses four low bits.
Distance subtraction retains phase borrow, integer-step nibble truncation,
unsigned ceil and signed requested-count comparison. Full looping chunks
advance destination in two separate additions, decrement repeats and subtract
loop length before testing the remaining signed count. A completed nonloop
voice sets frequency zero. No new validation or allocation bound is added.

Chunk preserves signed volume comparison (negative values remain unchecked),
low32 multiplication, arithmetic pointer half-shift, and its complete GP save.
Row prefetches sample/table bytes in the original order, reloads scratch steps,
adds output pairs as DWORDs (including carry between the two16-bit samples),
and performs a genuine WORD tail read-modify-write. Overflow, signed count
quirks, aliases, access widths and partial fault effects remain original.

Table66030 remains unfinished. Earlier complete C trials emit102/128 bytes.
The renewed symbolic trial emits105 versus106 because pinned inline assembly
canonicalizes the original zero-disp8 stack store. Further local/ESP expressions
are rejected for incorrect frame operands. No invalid frame or byte padding is
installed; the existing C producer is retained. See windows_audio_volume_table_matching.md.

## Validation and limits

Baseline91f759b/run546:711 relocation-aware matches,373 differences,zero blockers,
170799 unique matched code bytes. The four new complete matches add551 bytes:
715 matches,369 differences,zero blockers,171350 unique matched code bytes.
All711 prior matches must remain. The table stays102 versus106. The unchanged
DirectSound initializer67920 stays964 versus1531; removing the old private C
bodies changes its scheduling but leaves every statement/reference intact. Its
complete original/caller evidence is retained in the collateral Ghidra record
and independent decoded listing; it remains unfinished.

Shared-header no-argument prototype trials disturbed identifiers and compiler
allocation in unrelated matched audio/menu/network code. The full guard rejected
them without recording a run. The existing typed declarations/formal views are
retained, with explicit register-only documentation; no dummy declarations,
unrelated function changes, guessed aliases or comparison relaxation hide the
failed trials. Source storage remains in audio.c to retain all original compiled
data bytes, flags and symbol offsets. The new code owner supplies no runtime data.

Fresh diagnostics use actual complete production objects and all private callees:

- 718 paired cases, including50 divide/access-fault observations,308
 independent packed-row oracles and18 alias cases. All163 instruction starts
 are exercised. GP registers, flags, full mapped RAM/stack, ordered accesses and
 fault points agree; DF clear/set cases are included. Here paired execution is
 Unicorn instruction emulation, independently supported by native checks below.
- 636 normal original/source native pairs plus48 fault pairs,1368 executions,
 using the pinned linker,120 complete code owners, /OPT:NOREF and /NODEFAULTLIB.
 Sample/voice/binding/scratch/output and all GP registers/flags agree; disjoint
 row cases also use an independent integer oracle. No successful callee model,
 fallback source or installed audio device boundary is involved.
- 253 repository tests, full workflow completion, fidelity/provenance audit,
 append-only database history review, export checks and staged actual-index gate.
- Production diagnostics retain/verify all1087 compiled bodies,114 original import
 lookups,666 shared-zero labels and17 renderer-state views, with zero unresolved
 or duplicate definitions. The separate native observer retains1087 bodies but
 leaves six unrelated private operands unbound; every exercised mixer root is
 verified. Main production link evidence verifies all1087 with zero blockers.

Retained scripts under build/audio-register-retained-tools regenerate the full
comparison, paired/native execution, preservation/layout audits, literal actual
index capture and post-commit receipt. All receipts bind fresh manifest/object,
source/compiler and original-image hashes. Authenticated original PE bytes are
used only for separate diagnostic execution; production sources contain symbolic
instructions and semantic C data. The diagnostic original loader applies only
HIGHLOW relocations and uses RWX probe pages; this is not game loader/protection
acceptance. Final actual-index results and receipt remain under build/.

Original absolute layout, all other metadata, two clean identical builds,
complete native startup/menu/input/audio/race/shutdown acceptance and exact
executable equality remain open. These are relocation-aware function matches.
