# Windows CRT intrinsic dispatcher and classification foundation

Owner crt_intrinsic_dispatch, new whole production source unit. Baselinef6018cf:
410 relocation-aware matches,458 different,two blocked,870 reconstructed.
The target SHA256 is7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first original instructions/callers are inspected in
build/crt-intrinsic-dispatch-inspection-next.json and
build/crt-intrinsic-stack-inspection-next.json. The earlier shared-error inspection
build/crt87-caller-inspection-next.json covers the internal error entry.

## Complete original boundaries

Read-only pinned archive evidence in build/crt-intrinsic-library-identity-next.json
authenticates all589 bytes at46CE60..46D0AC, and243 bytes at46D1A0..46D292,
including direct/indirect references and public symbol boundaries. Code member
812012 contains cintrindisp2+0,cintrindisp1+62,ctrandisp2+116,
ctrandisp1+485,fload+529, with total code extent589. Member817434 has
trandisp1+0,trandisp2+103, and the next independent return helper at+243.
Library SHA2562605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370.

The seven complete function ranges are RVA6CE60+62,6CE9E+54,6CED4+369,
6D045+44,6D071+60,6D1A0+103,6D207+140. The last five were absent from the FPO
inventory. Their nonoverlapping boundaries follow real archive public symbols,
full instruction streams, terminal returns/jumps and original call sites.
No standalone CF15 candidate or guessed code gap is introduced: the shared core
is inside the complete369-byte ctrandisp2 body. Its clear-intrinsic entry is
owner+58 (46CF0E); its preserve-intrinsic entry is owner+65 (46CF15). These are
original internal call targets, not separate source routines or truncated ranges.

## Assembly exception and state ownership

These compiler-private entries consume EDX descriptors, x87 operands and an
inherited EBP frame, return or tail-dispatch through that frame, preserve extended
NaN representations, and expose internal assembly entries. VC4.2 C has no calling
convention for these contracts; ordinary C double arguments/results introduce
stores, conversions and a different frame. Named naked inline assembly is used
for this original assembly ABI. It uses symbolic source calls/data, real x87
operations and semantic fields, never an opcode-byte initializer or copied object.
Shared internal calls use authenticated owner-relative addends58 and65; complete
strict comparisons and explicit source-entry audits guard that required layout.

The new unit owns six immutable binary64 constants at47B0C0 (48 bytes: maximum
finite, minimum normal,-1536,+1536,+infinity,+zero), a zero-filled eight-byte
result scratch at525C30 and one-byte intrinsic flag at525C38, and the original
writable16-byte FXAM translation table at4BBD3D. Adjacent data is not acquired.
The table uses symbolic real/zero/NaN/infinity descriptor offsets, retaining its
original treatment of unsupported/empty/denormal classes. Existing fastflag,
math policy and actual87except adapter are reused.

Source implementation and strict comparisons are under validation. This foundation
does not reconstruct asin/fmod descriptors or kernels, their remaining NaN/CPU
workaround callbacks, complete intrinsic operations, production linking/layout,
native game acceptance or byte-identical executable equality.

## Pinned compiler results

The archive .file records identify i386/87cdisp.asm and i386/87disp.asm. Source
uses the documented assembly exception above, without changing the pinned flags.
The local EXCPT.H leave macro is undefined. Reproducible complete-unit trials
show that VC4.2 global optimization deletes the explicit naked LEAVE and reorders
the shared block; disabling it preserves the actual inherited frame and entries.
Local size optimization recovers implicit-one shift encodings. Global optimization
is enabled only for the two frameless classifiers, where both full bodies match.
No raw instruction emission, byte patch, appended padding or instruction comparison
exception is used. The conditional-branch encodings in four other routines remain
different; source short annotations do not force the old encoding with global
optimization disabled. Rejected trials are retained in
build/crt-intrinsic-asm-trials-next.json and build/crt-intrinsic-opt-trials-next.json.

Focused complete-unit build/matching/44909964d4b747f982dbc80e00a53724/build.json
has three relocation-aware matches: ctrandisp1(44),trandisp1(103),trandisp2(140),
287 total bytes. cintrindisp2 is66 vs62 original,cintrindisp1 is58 vs54,
ctrandisp2 is424 vs369,fload is64 vs60. All four remain different. The owner
still contains its complete code, and its actual clear/common entries remain at
58/65 in the source object. Complete instruction/reference audits must check those
entries when changing the owner, including while its full-body result is different.
A match for the caller does not certify its differing callee.

## Component observations

The focused directory's crt-intrinsic-loader-class-audit-next.json binds the full
production object and4608 paired original/source observations:3072 complete raw
loader returns with live x87 values,512 complete classifier tail transfers, and
1024 entry prefixes through the actual loader/classifier to the descriptor target.
All four entry variants and both policy branches execute. The descriptor transfer
is guarded before callback execution; no fabricated kernel or return value is
supplied, and these prefix checks do not claim complete intrinsic operation.
Register/stack state, frame fields, caller arguments, live x87 payloads/tags/status/
control and actual tail destination agree. There are368 independent FXAM category
oracles. Another144 unsupported-encoding or binary empty-stack observations have
no hardware oracle: Unicorn does not faithfully model all such FXAM/FXCH cases.
Their paired observations are not native x87 certification.

crt-intrinsic-core-audit-next.json binds1200 additional complete returns from the
two real internal core entries with fastflag, intrinsic/stack arguments, error
bytes, scaled under/overflow, inexact, masks and payloads varied. The source core
calls the genuine reconstructed87except/raw-control/status/decomposition/hook/
errno bodies. There are296 complete88-byte exception-record and296 post-handler
control/result oracle checks. One explicit RaiseException boundary model observes
and mutates the real record/control/pointer before stdcall return; production
uses the actual import. No math helper is replaced. Stack/callee-saved registers,
caller/frame data, errno and x87 state agree. This is emulation, not native SEH,
unmasked hardware-trap or whole-application validation.

The full queue and actual-index hook must rebuild all92 units and preserve every
410 baseline match and all91 prior units' runtime material. The batch checks the
48 immutable numeric bytes,16 writable table bytes and9 zero-fill bytes, all
symbol extents, internal entry offsets and complete original caller/reference
contexts. Tests, fidelity and database/export audits and a fresh production-link
diagnostic are required. Honest different/blocked results remain unfinished.

## Followup compiler limitation, source restored

After2792720, a fresh identity-first inspection of the four differing frame/load
entries is retained in build/crt-intrinsic-frame-followup-ghidra.json. Seven
complete-unit experiments are retained in build/crt-intrinsic-cframe-trials-next.json
and build/crt-intrinsic-cpu-frame-trials-next.json. An ordinary C12-byte local frame
with the actual x87 load body compiles to62 bytes under optimized size settings,
against original60. It uses SUB instead of the original negative ADD and the
compiler's MOV ESP/POP EBP epilogue instead of LEAVE. Unoptimized output is68.
/G3,/G4,/G5,/GB do not resolve the mismatch; one speed experiment also perturbs
established classifier encodings. None is a full loader match. All source,
compiler profiles, existing matches and runtime material are restored exactly.
These differences remain concrete unfinished compiler reconstruction, not a reason
to emit copied opcodes or weaken the comparison. Independent work continues on the
complete signed64 decimal parser documented in windows_crt_atoi64_matching.md.


## Native frame-description follow-up

The [native frame reconstruction](windows_crt_intrinsic_native_frames_matching.md)
uses compiler-visible descriptions of the existing672/12-byte native frames to
recover _cintrindisp2/1 and _fload, preserving all four other tuples and shared
entries58/65. Six owner functions now match463 bytes. Shared _ctrandisp2 remains
its original source424 versus369 bytes and is unfinished. Bounded loader,
classifier and entry-prefix observations do not certify a complete intrinsic,
native exception execution, game linking/layout or exact executable equality.


## Shared-core frame/order follow-up after b0c8ca3

Fresh identity-first full369-byte original and entry/caller evidence is retained
in build/crt-intrinsic-core-frame-ghidra.json/log, including actual internal
entries+58/+65. Complete-unit experiments in
build/crt-core-frame-order-candidates/result.json enumerate256 combinations of
eight real labels with the existing672-byte frame description and local global
optimization. All compile and preserve all six sibling tuples. The core emits
381,384,401,402,403 or412 bytes; none matches369. Smaller extent alone is not a
recovered native schedule: optimizer block order and branch extents still differ.

A further128 return/immediate-form trials are retained in
build/crt-core-return-order-candidates/result.json. Sixteen compile with the same
unmatched schedules. The112 rejected forms include naked C returns (C2490) and
unsupported immediate-size syntax. The ordinary32 and parenthesized32 forms
still select the longer accumulator encoding for two AND AX,32 instructions;
originals use the four-byte sign-extended immediate form. No rejected syntax is
executed or treated as behavior evidence. All sources, commands, hashes, logs,
objects and complete comparisons remain available. No trial is installed.

The production shared core remains424 versus369 bytes with its actual+58/+65
entries unchanged. All six established sibling matches, source data, headers,
assertions, compiler profile and mappings remain intact. There is no opcode
escape, copied instruction payload, source filler, range trimming or weakened
comparison. Its different result is unfinished; independent window-close frame
recovery proceeds without claiming this math-core or executable equality.

## Classifier and return entry layout

The second text contribution from i386/87disp.asm contains 458 bytes
starting at RVA 0x6D1A0. Both classifiers, both domain entries and seven
result handlers occupy one uninterrupted instruction stream. The public
symbols in the library member, the authenticated Windows disassembly,
and the dispatch descriptor entries identify their interior addresses.
The last return ends at RVA 0x6D36A, exclusive.

Byte-aligned contributions in crt_fmod and crt_inverse_trig preserve this
order after the two crt_intrinsic_dispatch classifiers. The linked check
covers all eleven entry offsets, the internal short branches, private
calls, and all four absolute operands. Those operands reach the FXAM
classification table twice, the binary64 value one, and the extended
indefinite value. Matching the complete region checks the flags and x87
instructions on paths shared by several public entries.

## Writable 87disp data

The 45-byte contribution starts at VA 0x4BBD20. The pinned archive names
its five labels __indefinite, __piby2, One, __cpower and XAMtoTagTab at
offsets 0, 10, 20, 28 and 29. The image initializes __cpower to one.
Its five HIGHLOW references address the extended indefinite, extended
half-pi, binary64 one and the class table (twice). The inverse-trig
reference at RVA 0x6CE20 is outside the classifier code member.

A packed C structure in crt_intrinsic_dispatch supplies all five fields.
After three zero alignment bytes, the 352-byte adj_fdiv data contribution
starts at 0x4BBD50. Ordered writable subsections reproduce that boundary.
The linked check compares all 48 bytes up to the division data and all
five incoming references, including their function-relative locations.
The separate division-table check covers the next 352 bytes and 64 code
pointers.
