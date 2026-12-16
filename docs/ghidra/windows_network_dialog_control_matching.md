# Windows network setup and unfinished dialog control

Target standard IGN_WIN.EXE SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner complete decomp/src/network.c; original source filename unknown. Baseline
580bfa5:749 relocation-aware matches,335 differences,zero blockers. Scope is setup
59D40/205 and controller5A3C0/580. Preflight and fresh identity-first read-only
Ghidra instructions/callers are build/network-dialog-control-preflight.log and
build/network-dialog-control-ghidra.json/-ghidra.log.

Setup clears mode and two state words, loads the active-array address at its
original point, clears player/enum counts and sets state1. Four distinct REP STOSD
runs clear23 words in active, player-ID, enum-active and enum-ID order without CLD.
Do not clear active slot23 or introduce a direction-flag repair. The scalar loop
walks23 records by the existing100-byte type, clearing only first name byte and
five DWORD caps fields in each enum/player record, interleaved in original order.
The remaining79 name bytes stay intact. Read window instance exactly once, pass
it both as dialog instance and LPARAM alongside template66, parent0 and existing
controller pointer. Ignore DialogBoxParamA result and return1, including failures.
Preserve partial initialization and live API mutations on faults/return.

Sixteen complete-unit C variants test initialization/record barriers, outer
message switch and count branch. Setup205 still differs in store scheduling.
Document one symbolic setup exception with existing typed count, record stride/
fields and active offset. No storage, header/qualifier/assertion, binding, profile,
range or unrelated source changes; no instruction copies, filler or directives.
Full objects/commands/results are build/network-dialog-control-c-trials.json.

Controller remains unfinished; no controller source edit or new match is adopted.
Ordinary outer switch and explicit count-enable branches reach the complete580
bytes, retaining all compiler-produced tables and alignment, but six register
bytes differ in the enumeration case: cached message API and count use different
scratch registers. Six declaration/cache/scope forms and seven count/type forms,
repeated in the final setup context, still fail. Two single-case assembly trials
reach580 but disturb original entry ordering. Preserve the strict failure rather
than trim tables, patch bytes, add filler or assign guessed interior labels.
See build/network-dialog-control-c-refine.json, -c-count-trials.json,
-final-context-trials.log and -hybrid-trials.json. Setup is independent of solving
that difference. Full completion must continue to report controller as different.

The entire controller580 includes executable bytes0..548, compiler alignment
bytes549..551, five relocated table DWORDs at552..571 and eight selector bytes
at572..579. Every byte remains in the comparison. Code flow selects controls
3EA,3EF,3F0,3F1 only; high word is ignored. No inferred UI policy is changed.

Require full completion protecting all749 matches, tests/fidelity/db/exports,
normal actual-index gate, preservation and fresh production link/layout audits.
Compiled external dialog-call inputs are diagnostic only and do not execute the
unfinished controller or establish native dialogs/game acceptance. Original
absolute layout and exact executable equality remain unfinished.

## Behavioral C follow-up

The [setup review](../ports/network-setup.md) recovers the complete setup in
C and verifies the observed store order, backward clears, selected partial
faults and the menu CALL span. The earlier compiler scheduling differences
remain historical. The dialog controller and actual Win32/DirectPlay interaction
are outside this individual setup verdict.
