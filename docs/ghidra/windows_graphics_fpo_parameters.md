# Graphics FPO parameter metadata

Baseline `5f57abbf` has 803 source functions, 731 relocation-aware matches,
72 differences and zero comparison blockers. Matched forms are 316 C/C++ without
assembly, 24 hybrid and 391 assembly bodies. The owner is the complete
`decomp/src/graphics_resources.c`; all three entries below already match in C.

| Entry | RVA | Complete bytes | Compiler parameter words | Original parameter words |
| --- | --- | ---: | ---: | ---: |
| Gfx_ResourceReturnZero | 0x61510 | 3 | 0 | 2 |
| Gfx_ResourceReturnVoid | 0x61520 | 1 | 0 | 2 |
| Gfx_FindOrAllocKeyedRecord | 0x63730 | 45 | 3 | 4 |

## Authenticated evidence and limits

The original image SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The exact code fingerprints and complete original FPO tuples are in
decomp/graphics_fpo_parameters.json. Every original frame overlapping each
complete code extent must be exactly the single authenticated record.
Procedure size, local-word count and prologue/register flags already agree.

Identity-first, read-only Ghidra evidence is retained in
build/graphics-fpo-abi-evidence/original-evidence.json, SHA256
`1f0011136edd0f645a1709a08cc71449d0506e95a510612d208c22f84b983a2a`.
Its nine responses cover the three entries, the complete lookup callee63760,
and incoming reference queries. All returned memory is independently checked
against the authenticated PE; analysis changes are discarded.

The additional reference-scan.json examines 1,156 authenticated inventory ranges
and 135,087 linearly decoded 32-bit instruction starts. It finds the direct
CALL46373D from the wrapper to lookup63760. A literal entry-VA word scan of every
PE section payload finds no entry pointer for these four routines. This bounded
search leaves computed entry and original declarations unknown. The compiler's
three observed wrapper arguments and void leaf signatures remain unchanged.
The FPO counts alone do not establish an extra argument's type, an original
C/C++ prototype, original source language or application reachability.

## Semantic metadata producer

Keep the existing matched C, public symbols, calling behavior, data and layouts.
The wrapper still returns a payload on a lookup hit, but an uninitialized
allocation base on a miss, publishes that base including null, and uses wrapping
size+12 arithmetic. The leaf bodies remain XOR/RET and RET. No formal parameter,
dummy declaration, call, check, initialization or assembly is added.

tools/graphics_fpo_parameters.py authenticates the exact three-entry recipe,
all 49 complete code bytes and the existing lookup/allocator correspondences at
463760 and45F4A0. It requires exactly one unmodified compiler FPO section per
entry, the original section flags, complete 16-byte field tuple and sole DIR32NB
relocation to that entry. Foreign, duplicated, discarded or altered records fail.

Only a link-only copy of the complete graphics owner is changed, after its
existing scene-frame conversion. Each parameter count is replaced by its
authenticated semantic value. The three changed byte positions must be the low
bytes of the three parameter-count words. All instruction bytes, runtime data,
section flags/extents, symbol records, relocations and other FPO fields remain.
No original instruction payload, function donor, executable patch, padding or
new address correspondence is used. Every linked original frame and code owner
is checked again; source prototype arity remains explicitly unconfirmed.

The recipe and helper participate in input hashes, including incomplete-component
failure. Completion checks all bodies and placeholders. The actual-index gate
retains an adopted recipe/helper/evidence component. Fresh production linking
validates the resulting fields and the complete source-to-image code binding.

## Qualification and remaining reconstruction

Focused comparisons must retain these three C matches. Full completion, all
804 code/reference tuples, 65 owners, 1,927 public identities, 1,093 existing
layout assertions, complete storage, the unchanged calibration corpus, required
tests, fidelity/exports, fresh linking and both normal staged gates qualify
adoption. Receipts live under build/graphics-fpo-parameter-adoption.

The expected source counts remain 731 matches, 72 differences and zero blockers,
with 316/24/391 matched C/C++, hybrid and assembly forms. This is non-code metadata
reconstruction with no new function match or high-level recovery claim. Other
frame differences, source differences and assembly recovery, absolute layout,
remaining code and metadata, two clean identical release images and native smoke
checks remain unfinished. Literal executable equality is a separate requirement.
