# Unfinished CRT file-handle producer refinement

Declared owner is the existing complete crt_stdio unit. Reviewed extents are
_get_osfhandle70D40/67 and its _commit6FAE0/111 consumer. Identity-first
read-only evidence in build/crt-handle-ghidra.json authenticates both whole
bodies and direct references with48-byte caller windows against target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
No production stdio source/header, data, ABI, address, range, status or compiler
profile is changed. Both functions remain different and unfinished.

The getter's complete C extent is67 bytes but reverses the original register/
memory CMP and unsigned branch, differing in two instruction bytes. Four fresh
control-flow forms, nine captured-bound/type/view/control forms, eight widened
comparison/array-index forms and four whole-unit processor candidates are
retained under build/crt-handle-{c,register,wide,cpu}-candidates, including their
complete source/object/commands/hashes/comparisons. None matches. Explicit
unsigned64 comparisons fold to the same differing32-bit producer. G3/G4/GB
retain that producer; G5 changes it to71 bytes and regresses established matches.
No processor override is installed.

A complete mnemonic native getter candidate matches its67-byte extent locally
but regresses eight established stdio matches. It is rejected along with all
other candidates. Early-goto and temporary forms also perturb older matches;
local getter success cannot override the complete-unit preservation gate.
No dummy declarations, padding, byte payloads, new owner, translation-unit split,
weaker comparator or original-code fallback is used to bypass this result.

The inspected commit consumer still emits110 versus111 bytes, with reversed
bound comparison and a combined memory TEST instead of native MOV AL/AND AL.
Its earlier failed producer evidence remains in
windows_crt_error_commit_refinement.md. New handle candidates do not resolve it.
Independent graphics-backend register-flow work continues without installing
any of these rejected file candidates.


## Local optimizer follow-up afterfa4770e

Fresh identity-first whole getter/commit and caller evidence is retained in
build/crt-handle-optimizer-ghidra.json. Sixteen complete-unit pragma candidates
wrap one function at a time and restore command-line optimization afterward:
g/a/y/w/p off, t/s on and all-off, for each function. The pinned compiler emits
no warnings/errors for these trials. None recovers a match. Getter global/all
optimization off grows to119 bytes, frame-pointer omission off to72; size mode
retains67 bytes with26 differences. Commit equivalents grow to202/115 or shrink
to105, respectively. Other tested forms retain the old differing producers.
All remain rejected under build/crt-handle-optimizer-candidates. No pragma,
processor change or production stdio edit is installed. Independent audio C
volume/pool register-flow recovery proceeds with its own preservation checks.

## Capacity/file-length follow-up afteraed4414

Fresh identity-first receipts are build/crt-handle-capacity-view-ghidra.json
and build/crt-filelength-context-ghidra.json, including complete getter67,
file-length138, seek188, setmode128, chsize359 and fprintf55-byte originals
and caller windows. Eight getter capacity-view casts preserve its two opposite
CMP/branch bytes and are rejected. No shared volatile declaration is weakened.

The new complete mnemonic _filelength candidate matches138 bytes locally, with
real _lseek calls and unchanged native saved registers, errno/doserrno stores,
unsigned index guard, ignored restoration error and -1 current-position path.
It regresses the established setmode, chsize and fprintf matches. Twenty-four
coupled control-flow/local-order trials and three complete-unit definition-order
trials also fail the preservation gate. Their full sources/objects/commands,
hashes and comparisons remain in build/crt-filelength-{native,context,placement}
-candidates. None is installed; every CRT source/header/profile stays unchanged.
The file-length comparison remains different and unfinished. Independent input
state/clock ownership recovery proceeds without accepting any regression.

## Superseding close/length schedule evidence

windows_crt_close_length_matching.md records the accepted complete-unit close/mode
schedules, unchanged C length recovery, protected prior matches and fresh evidence.
The historical rejected candidates above remain retained with their limitations.

## Superseding low-IO initialization and lookup evidence

windows_crt_lowio_init_lookup_matching.md records the accepted coupled complete-unit
schedules, two additional matches and five preserved helper outputs. Earlier C,
rejected context and matching results above remain historical and unaltered.
