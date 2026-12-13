# Complete-owner C controls: depth, strings, scalar loops and sample groups

Baseline `8f521dac` has729 relocation-aware source matches,74 differences and
zero comparison blockers among803 routines. Matching source forms are307 C/C++
without assembly,24 hybrid and398 assembly bodies. This investigation adopts
**no source, header, compiler-profile, mapping or source-form change**. Every
candidate below remains experimental. A matching selected routine with a
regression elsewhere in its complete owner is rejected.

## Declared ownership and authenticated evidence

| Owner / complete production source | Scoped RVA /bytes | Original SHA-256 |
| --- | --- | --- |
| lisa / `decomp/src/lisa3d.c` | 4B570 /107 | `6fcfb3b45f92570bc00bda46ef6dde882200b524e6edb32772f22e54803ca4b6` |
| graphics_resources / `decomp/src/graphics_resources.c` | 60480 /72 | `c74c6d2d995e97623501ae2f7f259573637233d61412dbf2db008c793eaa2e5d` |
| scalar_math / `decomp/src/scalar_math.c` | 46330 /93 | `9128cd5fe1e206f6c46d383539a2937a9a8de90ced8a94e33e147583576ad83e` |
| audio / `decomp/src/audio.c` | 594D0 /53 | `37133490a229fe1b88ccbf7066df6314fe38476029f7575eb34edac7e1a876e7` |
| audio / `decomp/src/audio.c` | 66030 /106 | `5589f3fb22052fdad03ad9befd7f15906ddb46687032ced6387f6a0362d3b61c` |

Read-only Ghidra sessions check program identity before reading full original
extents and incoming references. Each returned instruction/caller window is
independently checked against the authenticated Windows PE. No analysis changes
are saved. The image SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The evidence files and their hashes are:

| Evidence under `build/` | SHA-256 |
| --- | --- |
| depth-c-evidence/original-evidence.json | `b063bed607ddbf154399a56431c7d72f78d6b4a6644d1a4b259a2e3a31f44833` |
| string-c-evidence/original-evidence.json | `bfb41ca1809ee23d6296dd96bc7341507832f9d3fdaa58ff8cc3ea69807cc881` |
| radians-c-evidence/original-evidence.json | `0d67505d7d9cf6093f5338b026b0e5097d4e206dfd668d36ef37ef4bd2259003` |
| sample-group-c-evidence/original-evidence.json | `89761a1767cc94d966f56661c7d407979dd845d5c9fc9528ad5a1a0f9d76c1be` |
| sample-group-volume-evidence/original-evidence.json | `6ff4b8a46abaed2d3105ce5293cc6d05fa596ac05406a79e48ed53f14293aa8a` |

## Complete-unit results and concrete remaining differences

All99 new controls compile with the pinned compiler and the existing C profiles.
Every comparison includes every authenticated region of every tracked function
in the complete owner. LISA's explicit multi-region/shared-suffix mappings use
the existing placement and region comparators; they are not single-section
prefix comparisons. Every candidate retains the complete ordered non-debug,
non-code section sizes, flags, payloads and relocations. Experimental private
literal identities are checked by that storage identity, without production
address guesses or adopted aliases. Historical source language stays unknown.

**Depth buckets,24 controls.** Natural while/for/do traversal, packet-pointer
output types, actual inline packet/link helpers, branch factoring, explicit
count updates and automatic output induction emit78..109 bytes. Three branch
forms reach107 bytes but differ in82 instruction/operand bytes. All96 established
LISA matches survive. The original reads the head packet before its next link,
tests that link before publishing the packet, and reloads the link afterwards.
The latter reload matters for output/list aliases. The simple102-byte loop
instead tests the link after publication; the109-byte explicit-cursor form
loads the link before the packet. Neither is an equivalent instruction schedule.
Current production remains106-byte symbolic assembly, still different from the
original107-byte extent. These controls extend the preceding15 retained depth
experiments; they do not establish an original assembly implementation.

**Allocated strings,23 controls.** Restore the previously matching C producer
from Git, then test actual local declarations/types, complete-function placement,
commuted scan operands and a used inline byte reader. Ordering the real count,
input, index and output locals produces72 bytes with one remaining SIB byte
difference at function offset29: the compiler exchanges the base/index roles of
the source and count registers in the scan read. This is still a strict
difference, even when effective ordinary addresses agree. The best complete
owners also disturb the established260-byte mesh wrapper at61A90 by one SIB byte.
Other contexts disturb `Gfx_ShrinkNamePairs` or `Gfx_BuildResourceRotation`.
The current assembly string copy and matching C mesh wrapper both remain intact.

**Radians normalization,4 controls.** Ordinary versus volatile period/boundary
views and an actual inline addition helper emit95 or97 bytes against93 original
bytes. The four other scalar matches and all numeric storage survive. The
original negative loop folds its period read into FADD; the tested C scheduling
does not recover that complete sequence. Earlier failures are not proof that
the historical routine was assembly; high-level recovery remains open.

**Sample-group release and volume-table preservation,48 controls.** A C loop
with a real remaining-count local followed by its cursor local matches all53
bytes of `Audio_FreeSampleGroup`. It walks16 slots, frees nonnull current entries,
then frees the captured group and returns1, without new guards or error handling.
In the first complete owner it disturbs the already matching C volume table at
66030 and DirectSound silence at673D0. Moving the full group definition after
silence or to the unit end restores silence but leaves eight differing bytes in
the table's negative ramp: its accumulator and output cursor exchange EBX/ECX.
The table's106-byte extent, first ramp and live caller-step reads remain intact.

Real declaration order, separate positive/negative ramp locals, used inline
conversion/release helpers, meaningful local names, complete-function placements,
countdown forms and explicit index updates do not restore all65 established audio
matches together. The exact experimental group match therefore does **not**
increase accepted C/C++ recovery. Production keeps the existing assembly group
and assembly-free C volume table. No accepted C match becomes hybrid or assembly.

## Retained receipts and next constraints

`build/highlevel-c-controls-20261121/batch-evidence.json` binds all99 actual
commands/results and the hashes of every full source, object, compile log and
Ghidra evidence file. Its SHA-256 is
`9f1dce37996c9393df0d717f2f906d84b303c0639d1b325f72c71fe1907ad581`.
It records24 LISA,23 resource,4 scalar and48 audio trials and the actual regression
sets. Failed trial-launch scripts do not enter these99 successful compilations.
No reference instruction payload, dummy declaration, padding, donor function,
weakened comparator or production frontend change is adopted.

Further recovery must solve the complete-owner compiler context, not just the
selected leaf. The original data, known alias/fault ordering, every established
match and source form, and all layout assertions remain protected. Independent
source/data/layout reconstruction can proceed while these functions remain
unfinished. The normal completion, calibration, tests, export/staged checks and
production-link renewal validate retention; they do not turn these rejected
controls into accepted source progress or certify exact executable equality.
