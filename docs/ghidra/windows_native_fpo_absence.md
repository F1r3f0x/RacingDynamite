# Qualified native FPO absence in link metadata

The baseline is b51e31298b62dbd6bf4e1120ef8746e56f8e2f71: 733 relocation-aware
matches, 70 differences and zero blockers among 803 source functions. Matched
forms are 352 C/C++ without assembly, 22 hybrid and 359 assembly bodies; the
matched range union is 269,104 bytes. This feature changes debug metadata only.
It adds no function match, source-form conversion or vendor recovery credit.
Historical language and original debug/compiler options remain unknown.

## Evidence and scope

Authenticated IGN_WIN.EXE SHA-256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Its complete 1,012-record FPO overlay contains 729 records at game-region starts
and 283 other records. The baseline linked image contains 782 game records and
283 vendor records, for 1,065 total. The difference is 61 extra game records and
eight missing game records; matching the count alone would not establish identity.

`build/image-layout-next-20261129/qualified-native-absence.json` independently
qualifies 59 extra placeholders. Each complete physical COFF region matches its
original instructions and all verified relocation references; every region of
its enclosing logical function is also required to match. The full original FPO
table has no record overlapping each selected extent, including records beginning
before it. The other two extra rows belong to the differing raster dispatcher
and flat-triangle routine and are excluded. The eight missing records likewise
remain unfinished; no guessed source frame is supplied.

Declared scope is `build/native-fpo-absence-20261129/scope.json`: 59 physical
regions, 58 parent RVAs and six complete owners (menu, race, lisa, surface,
renderer and audio_voice_mixer). Source C/C++ files, declarations, original code
ranges, assets, initialized/zero data, symbols and raw compiler frames stay intact.
A serialized identity-first, discard-only Ghidra session reads all 59 complete
regions and incoming references, with up to two caller/data windows per entry.
All returned memory is independently checked against the PE. Its 195 responses
are `build/native-fpo-absence-20261129/evidence/original-evidence.json`, SHA-256
b8727f38c8f6400a7a1571863ee9e3f42dd6ce55d9aa324677fc00c84bf17ff0.
One PE-header data-reference window lies outside the section-backed caller-window
scope; the complete image fingerprint authenticates that header as well.

## Producer and mandatory guards

`decomp/native_fpo_absence.json` names every complete source region, authentic
fingerprint and observed compiler placeholder. Its original source/symbol/range
scope is hash-locked in `tools/native_fpo_absence.py`; silently dropping, retargeting
or broadening an entry fails. Current code-order ownership and the complete
original body/FPO absence are checked independently of that scope hash.

Production compiles the same complete pinned VC4.2 translation units. The raw
objects retain all 790 compiler FPO records and all 804 code/reference bodies.
Only link copies receive IMAGE_SCN_LNK_REMOVE on the selected `.debug$F` section
headers. Every placeholder payload, relocation and symbol remains unchanged in
the COFF copy. No instruction, ordinary data, public, code-section attribute or
original FPO field is changed. A future fully matching C/C++ body that naturally
omits its placeholder is also accepted and needs no projection.

Complete matching parent regions, unique frame ownership, exact placeholder
fields/flags and natural-or-projected absence are required. Duplicate and
alias-bound records, stale compiler fields, wrong original fingerprints and any
original overlapping record fail closed. The existing stack/source preservation
checks remain mandatory. The linker must retain every active source FPO row and
have no unexpected row inside any complete game function. A separate linked audit
requires absence over all 59 actual function extents, correct object owners and
the original section names/characteristics, including the writable data-class
renderer code regions. The two previously qualified omission producers remain
independently guarded.

The recipe, producer and evidence cannot disappear from a later staged index.
All raw build inputs and link-copy outputs remain hash-bound. The metadata
projection follows the existing shaded-row/initializer approach; it supplies no
original instruction bytes, function donor, output patch, padding or shorter
function comparison.

## Exclusions retained from this investigation

Ghost loader RVA 0x20240 remains unfinished. The unchanged whole owner reproduces
1,478 bytes; a G5-only trial emits 1,527, actual wheel-byte induction 1,533, and an
independent wheel-model lifetime 1,532, against 1,571 original bytes. All four
invocations across three hypotheses preserve the 713-byte motion match, backing
and publics. The original pool slot remains different. G5 recovers instruction
families, and byte induction recovers the signed 0x2080 wheel bound, but neither
is a function match. Proofs and reachable source/config trees are retained in
`build/ghost-loader-loop-lifetimes-20261129/conclusion.json`. Rotate after these
failures; retry with new private-lifetime/compiler evidence. Signed input-record
induction remains untried and is recorded for a later independent return.

The prior C-managed race raster wrapper matches its own 32 bytes but regresses
protected consumers; those exclusions remain. A fresh scoped frame-pointer-option
control/candidate pair preserves every race body/reference/frame but leaves the
synthetic wrapper FPO row unchanged. Neither proposal is adopted. The two fresh
invocations and authenticated wrappers/callee are retained in
`build/race-raster-c-frame-20261129/`; this is not high-level source progress.

## Limits

With the current compiler placeholders, projection removes 59 unoriginal linked
rows, leaving 1,006 total: eight original records remain missing and two unmatched
regions still have extra records. This is an explicit partial metadata repair,
not an identical FPO table or executable. Whole-file size is not the acceptance
criterion. The 70 function differences, original code/data/layout, assembly
recovery, two independently built original-identical outputs and native release
checks remain unfinished. Required tests, full completion/calibration, complete
code/data/frame audits, production linking, exports and normal actual-index gates
must qualify the implementation before adoption.

Adversarial tests in `tests/test_native_fpo_absence.py` cover exact recipe scope,
original frame overlaps (including preceding records), every complete parent part,
changed/truncated instructions, alias-bound/duplicate/changed placeholders, natural
compiler absence, and link-only flag preservation. Linked-image negative cases
retain the authentic original and corrupt only an in-memory candidate frame or
section/range to ensure that ownership, frame absence and native section permissions
remain mandatory. No test image is used as a production input.
