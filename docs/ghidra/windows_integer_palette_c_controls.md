# Integer, palette and ownership C recovery exclusions

Accepted baseline `c7301f47`:803 source functions,729 relocation-aware matches,
74 differences, zero comparison blockers;311 C/C++ without assembly,24 hybrid
and394 assembly matches. This investigation adopts **no** production candidate.
Every target remains unfinished high-level recovery; depth flattening also remains
byte-different. Finite exclusions do not establish original assembly or language.

## Declared owners and authenticated evidence

| Owner | Routine | RVA / complete bytes |
| --- | --- | --- |
| memory | Mem_DestroyPool | 5B080 /182 |
| lisa_palette_filters | Lisa_ConvertPaletteRGB24ToRGB32 | 47F10 /41 |
| math3d | Math3d_ClearRGB | 64FF0 /62 |
| audio | Audio_FreeSampleGroup | 594D0 /53 |
| lisa | Lisa_FlattenDepthBuckets | 4B570 /107 |
| color | Color_InitTableOfSquares | 2260 /67 |
| color | Color_AverageRGBPair | 2810 /59 |

All evidence binds the original Windows image SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Five fresh identity-first, read-only Ghidra sessions provide45 responses and29
file-backed memory reads. All returned bytes and actual caller windows are
independently authenticated against the PE. No unsaved project changes are kept.

| Evidence directory under build/ | original-evidence.json SHA256 |
| --- | --- |
| memory-palette-typed-evidence | 19c8c5b8bb9d9ffb83e1f1751b6eeee86485d9d2745085511911d17a450e4ecd |
| rgb-typed-c-evidence | 3605ffad0f492d564f495a36a593ed70b2be2d36415ace9ad2de28e5560fcb6f |
| group-depth-c-evidence | 0c8cdc49aab4d6048795e82ab3c11956f44105591826a1fd4507fd72a64676ee |
| square-table-c-evidence | d8817b49a81d993d2879ed2844fd29ea6cee66ca992b250ea87a387ed4548473 |
| rgb-pair-c-evidence | a7a107fe409f6a92979a9bc7fd6d67f1597178ce02867bd7ad3cc508f3fd5dbe |

## Concrete hypotheses and results

**Pool destruction, six controls.** The original page-cache store follows its
nonnull test; older C moves it before that test. Scoped volatile page-to-free
caches, separate real block cursors and native countdowns emit178/180 bytes.
Variants retaining indexed induction still emit180. Every candidate also changes
the established127-byte Mem_Free to128. None is adopted. Current pool roots,
conditional size-gated releases, cached objects across real free calls, field
layouts and the protected assembly reference remain intact.

**Palette conversion,22 controls.** Indexed source/destination induction emits
52..55 bytes. A used RGB24 structure view retains41 bytes and improves the
measured difference from25 to13 bytes; initializing a real four-byte output
cursor first reaches8 differing bytes. It still preloads the destination before
the source, and decrements the count before the green read. Both orders differ
from the native first source load and green-read/decrement schedule. The97-byte
filter sibling and complete storage survive these trials, but an equal-sized
different body cannot replace the established palette match.

C/C++ frontend and /G3,/G4,/G5 controls do not recover the complete41 bytes.
A register-volatile count emits55 bytes. A copied public header with a typed
three-byte input pointer preserves the two-pointer cdecl ABI but emits41/47-byte
differing C/C++ bodies. Neither that header nor the experimental layout views
are installed. Original RGB byte order, sequential overlapping access and the
unwritten fourth output byte stay protected. No address correspondence is added.

**RGB clear, four controls.** Actual three-byte array/structure pixel views and
modular stride arithmetic preserve62-byte extents but leave20..29 differing
bytes. They also disturb the matched triangle-lightmap setup; structure forms
disturb ApplyLight. All initialized numeric contributions remain unchanged and
their private identities are measured from complete backing, not guessed by value.
The accepted source remains unchanged, including the original ambient fill12,
signed dimension gates and counter/access/fault behavior.

**Sample-group release, four controls.** The current owner now includes the
recovered live-format PCM converter, so the old group experiment is rechecked
in that actual context. Plain count-first C matches the complete53-byte group
release, but regresses the106-byte volume table; unit-end placement still leaves
eight table bytes different. Retaining the existing, used slot-stride enum does
not restore every match. Some trials also disturb the309-byte silence function.
The already-different converter changes4304 to4308 bytes, providing no behavioral
retention proof. No such owner is adopted and no C-only match is credited.

**Depth flattening,13 controls.** Existing106-byte assembly remains different
from107 original bytes because the inline assembler canonicalizes the immediate
stack-counter store's zero displacement. C candidates use actual volatile
packet/link fields and raw32-bit address arithmetic. Both qualified aggregates
and explicit word views still produce a head-next load before the packet load;
this fails the native fault/alias ordering. Ordinary counters emit96 bytes and
volatile stack counters109. A common-store form emits107 with75 differing bytes,
starting at offset3. Equal length is not a match.

Six proposed isolated C/C++ owner controls emit96/109/107 and110/109/121 bytes.
They contain no runtime data; they do not establish a valid production split or
original language. One initial common-store candidate puts a declaration after
a statement, which VC4.2 C rejects; the corrected C89 control is separate. Existing
full-owner trials retain all96 prior LISA matches. No opcode producer, emitted
byte, padding, weakened extent or synthetic callee is introduced.

**Square table, four controls.** Captured center pointers, reversed gates,
scoped indices and mirror-read qualifiers emit70 versus67 bytes. They regress
AverageRGB and FindNearestColor. The native center publication, mirrored reload,
signed indices and scheduling NOP remain protected. Complete writable VGA backing
and loader-zero square storage are retained. No NOP is inserted to make C match.

**RGB pair, nine controls.** Explicit second-before-first byte reads, a signed
half-sum, the native unreachable265 clamp, real function placements and used
three-byte/three-DWORD views emit59 bytes with22 differences. They also regress
FindNearestColor. The native division, clamp, DWORD publications and original
input/partial-fault order remain protected; no differing candidate is installed.

## Retained controls and independent recomparison

Each directory contains complete sources, commands, source/object hashes, compile
logs and report.json. Compiler is pinned VC4.2; no modern compiler or donor is used.

| Directory under build/ | Trials |
| --- | ---: |
| pool-scoped-cache-c-controls | 4 |
| pool-conditional-cache-c-controls | 2 |
| palette-indexed-c-controls-v2 | 4 |
| palette-typed-c-context-controls | 10 |
| palette-dual-view-c-controls | 4 |
| palette-typed-interface-controls | 4 |
| rgb-clear-typed-c-controls | 4 |
| group-slot-stride-c-controls | 4 |
| depth-volatile-c-controls | 2 |
| depth-explicit-word-c-controls | 5 |
| depth-isolated-frontend-controls | 6 |
| square-center-c-controls | 4 |
| rgb-pair-c-controls | 6 |
| rgb-pair-typed-c-controls | 3 |

`build/integer-palette-c-controls-audit/report.json` independently repeats1268
complete-range comparisons from the actual61 compiled outputs. It authenticates
all source/header/object/log/report/evidence hashes and compiler paths, rechecks
complete existing-owner non-debug storage, and derives each private identity
from actual same-offset definitions and full backing. Isolated lanes are explicitly
separate and have no runtime storage. Zero candidates meet both target matching
and preservation of the original owner's established matches.

The first indexed-palette analysis script shadowed its COFF variable with source
text and stopped after compilation. The corrected v2 run supplies the actual
comparisons. That Python error is not a compiler limitation or a matching result.
The61 compiled outputs and one C89 compile failure above are counted explicitly.

## Current layout diagnostic and remaining work

The accepted linked image SHA256 remains
`38af34043000ac3cd74949e45749ca8b845f366d1cf9b30a4dae674131e9b82a`.
Its baseline diagnostic is retained at
`build/scalar-radians-c-adoption/image-diagnostic.json`. All remaining COFF/optional
header differences reported there are sizes, entry placement or data-directory
placement/extent fields; timestamps and other non-derived header fields already
agree. Changing those numbers alone would not reconstruct layout.

The original/new .text virtual extents are490380/489568 bytes, .rdata9632/9032,
and .data1900416/1902120. Later sections are displaced by4096 virtual bytes.
The writable512-byte STACK contribution agrees completely, but raw .text/data,
relocations and the executable still differ. Missing data or code cannot be filled
with guessed numeric objects, copied instructions or unexplained padding.

This batch records concrete exclusions and refreshes accepted-source validation;
it makes no new function or high-level source match claim. Full completion,
the18-case/eleven-owner compiler calibration, required tests, audits/exports,
production link and normal staged/commit gate remain mandatory. No production
source, header, compiler option, address, layout assertion, runtime policy or asset
changes. Further C/C++ recovery, all74 differences, original layout, two clean
identical images and native acceptance remain unfinished.
