# LISA filter C/C++ and processor hypotheses

Owner: `lisa`, complete production `decomp/src/lisa3d.c`. Root RVA47FB0 is
Lisa_FilterTexture2x2, the complete575-byte body. Its direct caller is
Lisa_GenerateMipmaps at47280/830. The protected block filter481F0 and every
other owner body remain intact. Baseline8b1abd9e has105 logical owner functions,
106 physical bodies,96 matches and nine differences. Production uses C; historical
source language and processor options remain unknown.

## Authenticated dataflow

Identity-first, discard-only Ghidra reads cover both complete root/caller bodies
and their direct-reference windows. The ten responses under
build/lisa-filter-2x2-state-controls/original-evidence.json have SHA256
97f31bb88725939027e5573fe3abcb9eadd69e1acc837a0409f1080604870956.
Every memory read is independently checked against authenticated target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Use complete-function instruction boundaries for caller decoding; a short xref
window can start inside an earlier instruction. The filter fingerprint remains
c2a1dafad6cd5449efcb166ed91a0fa82127000ccd8260a505ac07ae34228268.

Eleven meaningful DWORDs occupy44 local bytes: x, a shared color word, y, last
column, three sums, last row and three errors. Bounds are cached once per admitted
positive-width row. The color word first holds a palette byte offset, then a
zero-extended chosen index. The output byte is written before feedback palette
reads, which reload the full cached color word; feedback does not reread the
output byte. Mutable source/destination argument objects have observable staged
publications, including subtract-width and add-stride stores at each row end.
Existing frame, lookup extent, data and layout assertions remain mandatory.
These observed roles do not prove an original C struct or source qualifiers.

## Complete-owner controls

All trials retain actual production header paths and compile the entire owner
with pinned VC4.2. Each folder retains sources, actual commands, objects, logs,
strict105-function results, code disassembly and an independent conclusion audit:

- build/lisa-filter-2x2-state-controls:22 controls, including paired unchanged
  C/qualified C++ controls and20 high-level trials under the existing local size
  pragma. Real scratch fields, cached bounds, a shared32-bit color lifetime,
  selective volatile fields and staged pointer publications are tested under
  G3/G5 and both frontends. High-level extents430..460 differ from575.
- build/lisa-filter-2x2-speed-controls:26 controls, including two unchanged
  controls and24 high-level trials with the ASM-specific size setting replaced
  locally by restored production O2 settings. Six source models test both
  frontends and G3/G5. A captured-height row predicate removes the extra admission
  read in the initial staged model; it remains an experimental candidate.
- build/lisa-filter-2x2-direct-controls:10 controls, including two unchanged
  controls and eight G5 high-level trials. Direct locals remove the proposed
  struct's physical-order constraint. Separate row-pointer publications, live
  parameter-object views and staged captured predicates are tested in C/C++.

The older reconstructed high-level body is recovered from backup Git object
bc68b8f8^, not treated as original source. C++ uses the previously qualified SDK
headers outside experimental game C linkage, and explicit extern on the14 actual
initialized const definitions. That preserves their existing C data ABI without
new declarations, storage or address guesses. Its unchanged owner retains all96
matches and nine differences, with no blocked comparison. The earlier13 blocked
C++ comparisons were missing private-name identities in a different linkage
control, not production blockers. See the additional ABI qualification below.

Normal-O2 results are complete extents, not near-match claims:

| Model | C/G3 | C/G5 | C++/G3 | C++/G5 |
| --- | ---: | ---: | ---: | ---: |
| Earlier reconstructed C | 520 | 562 | 525 | 566 |
| Ordinary scratch fields | 512 | 545 | 512 | 546 |
| Live sum/color fields | 493 | 536 | 523 | 571 |
| Live coordinate/sum/color/error fields | 496 | 528 | 526 | 563 |
| Staged pointer publication | 503 | 523 | 529 | 552 |
| Staged pointer/captured-height predicate | 499 | 519 | 525 | 550 |

| Direct-local G5 model | C | C++ |
| --- | ---: | ---: |
| Cached row bounds | 544 | 550 |
| Split row pointer stores | 563 | 567 |
| Live dimension-object views | 561 | 565 |
| Staged captured predicates | 550 | 547 |

Each of the52 high-level trials remains different; no root replacement is
accepted. Every trial retains the other95 accepted owner matches and their
actual source frame records, all106 physical identities, public symbols and
complete non-code contributions. The six unchanged controls retain all96 matches.
These are compiler/comparison controls, not fresh behavioral or native acceptance
of any replacement. Initial socket-denied Ghidra and missing-dependency setup
attempts are retained separately; only completed successful reads/compilations
and independent audits support the conclusions.

## Compiler evidence and remaining recovery

The O2/G5 earlier-source trial generates exactly the original initial MOV of
height from entry ESP+10 before allocating its own stack frame. It then reserves
48 bytes rather than the original44. G5 also naturally generates NOPs and
XOR/byte-load zero extensions in these ordinary high-level bodies. In contrast,
retaining the existing ASM-specific size pragma changes frame-pointer and load
selection and makes the G3/G5 candidate bodies identical within each source and
frontend pair. Thus neither a pre-frame height read nor these scheduling features
alone proves original assembly. Prior finite C failures and the current protected
assembly implementation do not establish such provenance.

A direct-local C trial attains44 local bytes yet still differs in code and
scheduling. Other models introduce an extra cached stride-minus-width word,
different local homes or different palette/channel/pointer registers. Near extent
571 is not an accepted575-byte function. The full pre-frame admission, aliasing,
read/write schedule, fault behavior, all instructions and relocations remain
requirements. Do not add padding, dummy fields/declarations, instruction donors
or a smaller comparison. G5 is a useful next compiler hypothesis, not an adopted
production profile or a conclusion about original language. Keep the protected
assembly reference until a complete high-level owner passes the full gate.

Production accounting remains733 relocation-aware matches:350 C/C++ without
assembly,21 hybrid,362 whole assembly;70 differences and zero blockers. This batch
recovers no production function and resolves no production blocker. Original
executable layout, non-code metadata and literal executable equality remain
unfinished.

## Live-argument and independent-object continuation

Three further ten-control folders retain30 complete-owner trials under
build/lisa-filter-2x2-stride-controls, build/lisa-filter-2x2-local-objects-controls
and build/lisa-filter-2x2-color-object-controls. Each has two unchanged controls,
actual commands/objects/disassembly and an independent audit. All preserve the
other95 accepted owner matches, actual frames and complete data/public identities.
No LISA body, frontend, profile or address mapping is adopted.

Live stride-object reads remove its cached-register role. Explicit versus memset
initializers and ordinary versus volatile color fields emit571..578 bytes. One
C++ body has575 bytes but477 differing bytes, beginning at offset28; equal extent
provides no match. The aggregate record permits sum/error accesses through one
pointer with a constant16-byte displacement. Separate real arrays instead recover
independent indexed accesses. Existing declaration-order and initializer controls
still emit563..567 bytes and retain different local homes/registers.

A live full32-bit color object and a separately cached lookup result preserve the
distinction between output and feedback: publish the word, write the cached byte,
then reload the word for feedback. Both final C/C++ memset trials reach575 bytes
but still differ, including the y/color/last-column homes and loop scheduling. The
C trial differs in467 bytes, beginning at offset12. The volatile color field alone
would introduce an extra read before output, so that trial is not an accepted
behavioral replacement. Native row-end stride capture and argument publications
also remain requirements. These finite failures establish neither original
assembly nor source language; retain the protected reference.
