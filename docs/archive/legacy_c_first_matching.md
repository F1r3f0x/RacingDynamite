# High-level C/C++ matching campaign

> **Historical reference.** This document describes the former byte-matching campaign. For current C qualification, follow the [Windows workflow](../workflow.md).

The final target remains a source-built, byte-identical authenticated IGN_WIN.EXE.
The primary source milestone is now compiler-generated C/C++ matching. Existing
assembly bodies remain valuable, protected instruction references; they do not
establish recovered high-level source. Original source text is not uniquely
recoverable from optimized instructions, so the aim is maintainable, equivalent C/C++
that the pinned compiler translates identically.

## Language hypotheses per owner

C and C++ are both testable hypotheses for each module/translation unit. The project
may contain both. Record the selected reconstruction frontend and linkage separately
from historical-language confidence: unknown, inferred or confirmed. No original
language is established by a reconstruction .c/.cpp extension, /TC or /TP flag,
generated symbol, Ghidra output, or a successful source match in either frontend.
Authenticated original compiland language records are direct evidence; original
application-specific class interfaces/RTTI/EH can support an inference. COM/SDK
vtables and compiler/runtime contributions must be distinguished from game code.

Test complete owners with either frontend before deciding on production changes.
Keep the source unchanged for a frontend-only control and record compile failures
and unresolved linkage explicitly. A separate source/linkage trial must explain its
change and validate actual emitted symbols and original ABI/address evidence.
Never guess decorated-name correspondences or globally flip the frontend. Adoption
requires the full code/data/frame/link and preservation gates for that owner and
its dependencies. See [the current evidence ledger](../ghidra/windows_language_hypotheses.md).

## Accounting and preservation

The baseline at84459e78 has728 relocation-aware matches and75 differences among803
source functions. Macro/inline-aware classification finds302 C-only matches,25
hybrid matches and401 assembly-body matches. The earlier quick303/24 split missed
Audio_UnlockDirectSoundBuffer's assembly-bearing inline helper. This is an accounting
correction, not a lost match. C-only excludes empty assembly barriers. Unknown and
ambiguous definitions never enter C-only progress. Per-form byte unions may overlap;
only the overall range union is the total matched-code measure.

The inventory JSON, Markdown, dashboard and fresh comparison reports expose source
form separately from byte status. Vendor runtime identities remain external and
contribute no source reconstruction progress. Every current byte match, original
layout assertion, authenticated data value/zero cell and library audit stays protected.
Completion and the actual-index gate derive baseline forms from committed sources
and headers and prevent accepted C matches becoming hybrid/assembly and accepted
hybrid matches becoming whole assembly/unknown. Prior implementations are recoverable
from Git; duplicate source archives are unnecessary.

## Compiler calibration before more assembly

Run `uv run python tools/compiler_calibration.py`. The hash-bound recipe
`decomp/compiler_calibration.json` selects twenty-five current C/C++-only functions across
memory, files, vector arithmetic, integer/FP conversion, easing, platform branches,
the audio integer table with a live caller argument, aggregate-return mesh-file
dispatch, live font glyph release, linked chunk-tail release and the extended x87
radians accumulator, unordered range wrapper, single-snapshot telemetry varargs
and unordered x87 integer sign classification, plus tracked release and signed
resource-table traversal in the C++ core, and native Win32 two-list cleanup.
Every case binds its owner, complete original extent/fingerprint and evidence file.

Two independent default builds compile the complete fifteen production owners. All
twenty-five functions must match the original and their code/relocation signatures must
repeat. Original source paths, actual commands/flags, CPU overrides, includes,
compiler-process boundaries, host/Wine version, source/toolchain hashes and actual
objects/logs remain in the manifests. This proves only the selected code/relocation
baseline, not identical objects, final image equality or a globally qualified profile.

Bounded controls then compile each entire owner using /TC or /TP, /O1, /Og- or /G3, a copied
source path, and a swap of two existing adjacent scalar extern declarations when
available. Declaration probes add no declarations, storage or executable code.
Differences, unresolved identities and skipped controls are explicit. No candidate
is automatically adopted or recorded as source progress. Production files and
options must remain unchanged throughout the run. Output is retained under
build/compiler-calibration with hashes for all produced sources, objects and logs.

VC4.2 compiler bookkeeping can depend on declarations, paths, debug state and
compiler-process boundaries. LEGO Island documents this behavior in its
[compiler notes](https://github.com/isledecomp/isle/blob/master/CONTRIBUTING.md#notes-on-msvc-420).
[ReproBit](https://github.com/isledecomp/reprobit) packages related reproducibility
controls and provenance checks. It is pre-release and is a research reference here;
no dependency or replacement build system is introduced. Its donor/extraction,
instruction rewriting, binary surgery and reference-byte installation mechanisms
are excluded from this campaign. Our pinned toolchain, full-owner builds and strict
comparisons remain authoritative.

The source-form key `c` means C/C++ without assembly, not confirmed historical C.
"C-only" in historical reports denotes that source form, not an original-language
claim. Frontend hypotheses never alter this assembly-use classification.

## C/C++ conversion loop

1. For the next Phase A milestone, use
   `uv run python tools/workflow.py targets --nonmatching-only --json`. Choose
   the smallest eligible original function (RVA breaks ties) among the 70 recorded
   as `different` at `d25c1c7b`. Declare its owner and inspect instructions and
   callers. State the open question. If behavior is uncertain, compare one path
   using the [Phase A instructions](../legacy_byte_workflow.md#phase-a-functions-smallest-to-largest).
   Use its first unexplained effect to select a source hypothesis. If the effects
   agree, identify the instruction or allocation a compiler experiment should change.
   Identify an observation that distinguishes the first unexplained
   mismatch from the outcomes of prior trials.
   When the selected differing root first matches completely in assembly-free C/C++,
   retain its exact parent. Follow the Phase A integration procedure in `workflow.md`
   to review callers, related data and owner regressions before rotating.
2. Correct shared prototypes, signedness, pointer/record types, ABI, packing,
   aliasing and actual numeric/data correspondences before scheduling experiments.
3. Classify the first complete mismatch: control flow, call ABI, instruction family,
   register choice, stack placement, volatile read order or x87 rounding/spilling.
4. Predeclare evidence, frozen source, compiler/type assumptions, the first mismatch
   and a predicted instruction/allocation change using the
   [experiment commands](../legacy_byte_workflow.md#predeclared-recovery-experiments). Test one
   C/C++ source, frontend or linkage hypothesis in complete owners. Separate setup
   failures, instruction changes, local identities, relocations, data and frames.
   Identical output closes that hypothesis, not the function. Record shared blockers
   against affected smaller roots and revisit triggers, without creating a queue.
   Private ABI work records live inputs/outputs/flags, continuation and the smallest
   evidenced assembly boundary around recoverable high-level work. Near-equal size
   or failed trials do not prove original handwritten assembly.
5. Replace the existing assembly only after the same strict whole-function match,
   all previous matches and all data/frame/layout/link checks pass. Keep original
   behavior, including overflow, NaNs, unchecked indices and known bugs.
6. End rejected hypotheses at the complete-owner comparison and record the
   verdict. For a qualifying function, freeze the inputs and run completion,
   full preservation, required tests, calibration and audits/exports. Run the
   production link once for that candidate, then the fresh actual-index commit
   hook. Require all link and regression checks to pass. Report accepted C/C++
   bytes, new relocation matches and resolved blockers separately. Phase B
   certifies whole-image equality.

Work on an already-matching function or on tooling only for a named dependency
of the selected differing RVA during this milestone. Before moving on, verify any
blocker evidence and check changed inputs against its revisit trigger. Record the
reason, RVAs, evidence and trigger, then take the next independent smallest
differing function. Count a baseline RVA only when it qualifies as a fresh
`relocation_match` with form `c`. After the first such match, resume the full
smallest-first recovery order, including matching assembly and hybrid functions.
A genuine register-only ABI or otherwise evidenced original assembly may need a
narrowly documented exception; it stays outside C-only progress. Failed experiments
do not retire a function. New padding, unused production declarations, opcode payloads
and weakened comparisons are forbidden.

Final absolute PE geometry, data placement, code/link order, imports, resources and
debug metadata matching follow qualified function recovery and code-region coverage.
Keep current data/layout/production-link regression checks throughout, including
evidence work needed by a small target. A C/C++ match does not certify image equality.

## Community workflow findings

Reviewed 2026-11-29. The sources support incremental recovery; none of the following
documents establishes a universal strict ascending-size policy. Smallest-first is
our explicit scheduling choice, intended to give short hypotheses earlier feedback.
Byte size is a useful proxy for effort, not a proof that an ABI or compiler problem
is simple. Documented blockers and dependencies prevent a hard tiny function from
stalling all independent work.

| Primary source | Practice and application here |
| --- | --- |
| [OoT getting started](https://github.com/zeldaret/oot/wiki/Getting-Started) | Teaches recovery using a six-instruction function and replaces assembly incrementally with C. Start small and retain qualified references until replacement passes. |
| [objdiff](https://github.com/encounter/objdiff#usage) | Rebuilds and compares selected relocatable objects, including functions/data. Keep a fast owner-level feedback loop before full qualification. Our strict comparator remains authoritative. |
| [LEGO Island contributing](https://github.com/isledecomp/isle/blob/master/CONTRIBUTING.md) | Recommends small coherent changes and original-compiler fidelity. Documents VC4.20 sensitivity to declarations, paths and process boundaries; preserve complete-owner context and regression checks even for tiny edits. |
| [decomp-toolkit background](https://github.com/encounter/decomp-toolkit#background) | Describes incremental replacement of original-derived objects and full-binary verification. Borrow incremental comparison, not their original-code extraction mechanism, which our policy prohibits. |

Dependency-first scheduling helps recover shared types/callees, and owner-focused
batches reduce compiler-context churn. Use them to support the smallest selected
target, rather than to reopen a large routine by preference. Final image alignment
is a later work phase here; community projects may preserve whole-image equality
throughout using mechanisms we do not adopt. Existing executable checks still guard
our accepted baseline throughout Phase A.

The first selected C++ table-walk owner adds two cases without retiring earlier
coverage. Its C linkage, complete C parent preservation and native source frame
are qualified separately from historical language. See
[the current core evidence](../ghidra/windows_graphics_table_walk_cpp.md).

The native close-post case adds the23rd case across the same14 owners, retaining
all22 earlier cases and the bounded compiler controls. The unchanged G5 profile
now emits the protected21-byte call and natural original FPO106 from ordinary C.
See [the current close-post recovery](../ghidra/windows_platform_post_close_matching.md).

The explicit state-word lifetime adds the24th case across the same14 owners,
retaining all23 prior cases and bounded controls. The unchanged C/G5 owner emits
the native60-byte media/state initializer without assembly, code/data/frame
changes or new address bindings. See [the state-loop recovery](../ghidra/windows_platform_init_state_matching.md).

Network list cleanup adds the25th calibration case across15 owners without
retiring the previous24. Complete C matches preserve both native loop schedules,
all20 network functions and natural FPO140C. The unchanged copied-header control
explains earlier caller register regressions; retain production header paths in
source-only experiments and control any changed include context separately.
See [the cleanup recovery](../ghidra/windows_network_dialog_lists_matching.md).
