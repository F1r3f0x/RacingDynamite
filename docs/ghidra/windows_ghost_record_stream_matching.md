# Ghost record stream and mesh alias reconstruction

Owner: `race_ghost_motion`, complete `decomp/src/race_ghost_motion.c`.
Affected loader RVA `0x20240` owns all1571 original bytes; the existing713-byte
motion match at `0x45940` stays protected. `race` owns the inspected386-byte
Stage3 caller at `0x18C40`, with the loader call at `0x18CB0`; its source is unchanged.
Baseline `c48d943b` has733 relocation-aware matches,70 differences and zero blockers.
This correction leaves the loader different and adds no function match.

The target is authenticated IGN_WIN.EXE SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first, serialized, discard-only Ghidra observations and independent PE
checks cover the complete loader, motion and caller plus caller/xref windows.
Receipts remain in `build/ghost-record-stream-20261129/authentication.json` and
`original-evidence.json` (SHA256
`06bdec379e95686831f3f1e585da81247882b5075f45715ef705912cbf99feba`).
The complete routine hashes are respectively
`51b6a1acb30bae8a170bb1d1b60ae354ae6be1f46355d72549144c70da063014`,
`8236d03323dacbf68a9cadffac4a49ea3f41f6daaa09abf2f56fcde1d38a71ef`, and
`62bda8d486aa464ff4e2fe36eaf1f21036acfe9c9fd3298d56d5aea6ed7e9320`.
No address or code-region mapping changes.

## Source corrections

The packed14-byte trajectory record already has asserted field offsets. Its
seven halfwords are read through an ordinary input cursor; the destination root
remains volatile and is read seven times per iteration. A separate signed byte
counter advances14 through0x49D40, with a signed native JL. Under the selected
complete-owner /G5 context the complete117-byte copy loop has the original
instruction schedule. This local agreement is not a1571-byte function match.
The file-track cache has its own used local, separate from later wheel coordinates.

Each compacted face contains type20, three original indices and flag1. The
original reads model vertex_count five times, interleaved with these publications:
car offsets0x2C0,0x2D0,0x2EA,0x300,0x316; wheel offsets0x463,0x47A,0x497,0x4B0,0x4C9.
The former source cached source/destination offsets before all five stores.
Checked44-byte input and20-byte output face views now retain those live snapshots,
in-place aliasing and original source/destination strides. They add no storage.
The total-word expression uses the existing typed model header, with modular DWORD
arithmetic and the original signed capacity comparison; bulk input words and
compaction snapshots retain their explicit volatile accesses.

Wheel scratch advances by its actual2080-byte row size through the8320-byte
existing array, using signed byte induction alongside the logical four-row index.
The native nonempty-vertex path reads the car ID once at offset0x426, then uses
the same byte index for both X/Z tables. The source now snapshots that index
instead of expanding two independent volatile car-ID reads. The X/Z offsets,
unchecked indices and wrapped coordinate sums remain unchanged.

All existing shared ghost TU/header declarations are retained, and the now-unused
two-table macro is removed. Every
prior assertion, zero cell, symbol, literal, numeric value and failure path stays.
The unchecked name string, signed file header, partial/fatal creation behavior,
misspelled diagnostics and absence of added bounds checks remain intentional.

## Compiler controls and limits

C is the selected frontend for this owner. /G5 is an explicitly scoped candidate
processor context, supported by actual production-path owner controls that
recover the native record schedule and preserve the entire motion match. It is
not a claim about historical flags or language. Historical language remains unknown.
No other owner's frontend or flags change.

Forty actual complete-owner trials, each with a code-free ABI compilation, are
audited in `build/ghost-record-stream-20261129/review-extended.json`, checking551
artifact/evidence references and reachable candidate trees. Thirty-seven have
strict differing loader/preserved motion comparisons. One malformed preparation
removed required polygon types and fails compilation; its corrected trial passes.
The unchanged C++ frontend control compiles but both game entries have unresolved
decorated identities. Explicit C linkage alone leaves internal numeric identities;
adding external linkage to the seven real numeric definitions preserves motion,
storage/publics and frames, but the1602-byte C++ loader remains different.
These failures establish neither original C nor original assembly necessity.

The cleaned C candidate emits1551 versus1571 original bytes, retaining72-byte
locals; baseline C emitted1478. Remaining differences include car-loop register
roles, wheel cursor allocation, header evaluation scheduling and instruction
encodings. Equal local schedules, similar sizes and failed controls are not new
matches. All complete extents, relocation checks and preservation gates still apply.
Useful failed candidates remain reachable under
`refs/candidates/ghost-record-stream-20261129/`; raw objects and logs stay at their
recorded build paths. No expanded scratch checkout or duplicate source archive is
needed. The preexisting twenty-trial review remains historical, not overwritten.

Full workflow completion, complete-owner preservation, compiler calibration,
required tests, fidelity/audit/export checks, production linking and fresh actual-index
normal gates qualify this source correction. Evidence is retained in
`build/ghost-record-adoption-20261129-v2/`. An initial qualification at
`build/ghost-record-adoption-20261129/` preserves733 matches but fails the typed
extern contract after redundant TU declarations were removed. Those exact
declarations are restored; the audit is unchanged. Its superseded test run is
explicitly cancelled, and all checks run fresh on the corrected inputs.
The loader and all70 differing functions,
high-level recovery of protected assembly, original executable layout/metadata,
two independent original-identical builds and native release checks remain unfinished.
