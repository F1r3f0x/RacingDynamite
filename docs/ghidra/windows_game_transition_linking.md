# Active-vehicle input and effects dispatch

Owners: existing complete production `input` and `race` units. Authenticated
Windows IGN_WIN.EXE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Baseline16f6b2f:981 reconstructed functions,490 relocation-aware matches,
490 differences and one blocker. This batch adds two complete source bodies;
it adds no byte matches and does not certify a complete link or game execution.

| RVA | Function | Owner | Original bytes | Rebuilt bytes | Result |
| --- | --- | --- | ---: | ---: | --- |
| 20E60 | Input_DispatchActiveControl | input | 65 | 60 | different |
| 2BC20 | Race_DispatchVehicleEffects | race | 81 | 75 | different |

No original ranges, symbol addresses, public headers, layout assertions,
compiler configuration or existing function bodies change. All62 previous
physical functions in the edited units retain their instructions and resolved
references. New callee declarations provide no code or storage and cannot
satisfy the missing descendants in a production link.

## Original evidence and ownership

Identity-first Ghidra metadata/decompilation/disassembly/xref inspections of
both entries are in `build/game-transition-linking-ghidra.json` (nine requests).
Original callers are Game_StateDispatcher calls at VAs41789D and41775F.
The first calls input dispatch for a selected controllable vehicle during the
subtick loop; the second dispatches effects after per-vehicle simulation.
Independent PE decoding checks both complete extents and caller boundaries.

`build/game-transition-raw-ghidra.json` (13 successful requests) authenticates
both full entry ranges, both caller windows, seven descendant ABI windows and
the joystick polling entry. `build/game-input-callee-abi-ghidra.json` records
identity-first metadata, decompilation and instruction/caller inspection for
421BC0/442030/441390 (13 requests). The last full disassembly requires more than
the default500 instructions: this partial response is not a complete-instruction
claim. No Ghidra analysis changes or historical behavioral receipts are reused.

Inherited Ghidra comments label20E60 as HUD timing; its actual instructions
show input/control dispatch. DOS `main.c`/`fx.c` bodies are not used as Windows
evidence or production implementations. Original Windows translation-unit
filenames remain unknown. The input and race owners follow the observed state
and dispatch roles, without moving or splitting any established source unit.

## Input dispatch and the misleading fastcall inference

Read the canonical pause DWORD494990 first. Any nonzero value calls442030 with
four zero32-bit stack words, cleans16 bytes and returns without reading player
or active-index state. That child's original stack loads and decompilation show
two unsigned and two signed word arguments; no floating argument is invented.

When unpaused, read active index5285C0, then player base552FFC, and read the
signed device word at `(base + index*76 + 8)` using wrapped32-bit address
arithmetic. A positive device calls441390; vehicle-controls poll421BC0 always
follows. Pause/index/player changes made by the first callback do not cause a
second condition check. No new keyboard or joystick implementation is supplied.

Ghidra guesses ECX/EDX fastcall parameters for441390 and propagates them to
459A20. They only occur at that nested call in its pseudocode. Original polling
instructions establish their own state and argument registers: ESI/EBX are
zeroed, EDI is the fixed JOYINFOEX view, and the first API call receives two
pushed words. Canonical production Joystick_PollDevices already has its verified
no-argument boundary. Do not convert incidental live ECX/EDX arithmetic in the
parent into new semantic parameters. This batch keeps the existing no-argument
441390 declaration and does not claim its missing body has been recovered.

## Effects dispatch

Read active index5285C0 once, multiply by484C with32-bit wrap, then read racer
base5DAFFC once. Short-circuit live DWORD fields354/358/35C of that cached record.
If all three are zero, call2BC80,333E0,338D0 and33F90 in exactly that order.
All eligibility reads precede the first call; changes to flags, index or racer
base during a child do not cancel or redirect the remaining three calls.
No effect producer is replaced with a no-op or a DOS body.

The input original uses saved EBX for its device load and ordinary calls; current
VC4.2 folds loads/tests and tail-dispatches the final poll. The effects original
also saves EBX, keeps separate load/tests and calls its final child; emitted C
folds tests and uses a tail transfer. Empty scheduling barriers, pause branch
reordering and per-function g/t/y/gy optimization experiments did not match.
All such source changes were rejected. The committed implementations are plain
C with the original provisional global flags, no new assembly or pragmas,
no padding and no copied instruction bytes. Both results remain unfinished.

## Explicit production-link frontier

Defining these genuine entry points removes unresolved20E60 and2BC20 while
exposing six missing original descendants. The expected unresolved count moves
14→18, not toward a successful link yet. Existing unresolved441390 remains.
The six new boundaries have original direct-call targets and existing complete
inventory extents, not guessed names or substitute definitions:

| Original RVA | Original bytes | Remaining production work |
| --- | ---: | --- |
| 21BC0 | 1766 | keyboard/joystick vehicle-control polling |
| 42030 | 1595 | four-word vehicle control application |
| 2BC80 | 9816 | skid-mark producer |
| 333E0 | 1262 | tire dirt/debris producer |
| 338D0 | 1727 | landing dust producer |
| 33F90 | 509 | tire smoke producer |

Initial investigation also inspected unresolved34190/496 bytes and35350/885
bytes (`build/race-tick-linking-ghidra.json`, nine requests). They dispatch the
particle-handler graph and per-frame effects/weather/control state and need
additional original handlers and numeric/state correspondences. Their bodies
remain unreconstructed. This is a concrete dependency queue, not an external
prerequisite or evidence that the goal is blocked.

## Fresh validation scope

A current-object-bound supplemental probe executes the two actual new source
entries with seven explicitly modeled original children. It has complete code
extent guards and no original-code fallback. All746 cases agree in ordered
fixture accesses, bytes, fault locations, callee identities and stack arguments;
46 cases fault and700 have independent path/argument oracles. Normal cdecl
preservation agrees. Full GPR/flags/IP states differ in193 cases and are not
claimed equal. Cases cover signed/nonzero pause and device words, wrapped
indices, guarded later fields and callback mutation of pause/index/racer/flags.
The paused path independently checks that it reads only the pause cell; the
four-word neutral-control call and child order are checked independently.

Models validate only the entry boundary: they do not execute missing children,
WinMM/input APIs, vehicle physics, native memory faults or the game. Matching
and production linking remain separate from that limited evidence. Fresh full
workflow and staged-index rebuilds preserve all490 established matches and
synchronize SQLite plus both dashboard exports from genuine reports. The
separate LISA mapping blocker, original executable layout and exact executable
equality remain unfinished.
