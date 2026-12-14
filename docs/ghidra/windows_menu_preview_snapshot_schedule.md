# Preview-state snapshot schedule

See the [reviewed C behavior](windows_menu_page_transitions.md#reviewed-preview-and-route-behavior)
for the current tests, snapshot order and coverage limits.

## Historical matching trials

Owner menu, complete decomp/src/menu.c; RVA11520, original106 bytes.
Original SHA256 c65385e40565ca7b5084efcfdeb5add6dc8ae6daf256871dd397541622b95aeb.
Target SHA256 7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Original source filename/boundaries remain unknown. Identity-first discard-only
Ghidra evidence includes the complete snapshot, inventoried callers, adjacent
25-byte control consumer, unchanged114-byte lap formatter and two readonly cells.
Independent PE authentication retains26 reads,65 instructions and nine direct
inventoried calls/jumps. Indirect uses are not exhaustively established.

Seven complete-owner C variants test the actual NOP at four loop positions and
a byte counter with two publication placements. They retain different instruction
and access schedules. The original is not merely one byte longer: each iteration
reads A then B before publishing A, advances/compares the byte counter, executes
its real NOP, and publishes B before the branch. The scalar suffix caches three
DWORDs, interleaves five DWORD stores with later reads, and publishes the WORD
before the final previous-selection DWORD. The compiler reschedules these accesses.

The documented symbolic exception matches all106 bytes and all existing canonical
field operands. It uses the checked MenuPageRuntime/MenuSelectionHistory views,
no new backing, addresses, callee, padding, raw instruction data or comparison
exception. The NOP is the authenticated original instruction at41153A, not an
invented gap. Seven old local names remain compile-time type witnesses. Two actual
ABI checks bind scalar widths, four64-byte arrays and existing structure offsets;
no runtime C homes, prologue or saved registers are introduced.

The compiler changes private labels after this function. Two existing bindings
for the unchanged lap formatter become $T28901/$T28902 from $T28902/$T28903.
Each retains the same readonly section9 offset1360/1368, eight bytes, original
address479278/479280, semantic value1/60 or100, and actual original operand.
No other owner defines either label. Both complete contributions and every
other raw body remain unchanged; private operands in six functions are compared
by proven source-owned immutable contribution identity. No address is inferred
from a new instruction operand or chosen solely by equal numeric value.
The other differing timer/renderer private operands remain unqualified.

A source-native observer links all1112 complete bodies. Its independent snapshot
oracle checks128 deterministic input/canary patterns across twelve masked x87
controls, both DF values and empty/seeded x87:6144 calls. Every surrounding byte,
all general registers, ESP/return slot, defined CMP flags, DF and physical x87
registers/control/status/tags are checked. The sixteen paired copies and five
DWORD/one WORD suffix preserve the neighboring two bytes after the WORD.

All sixteen real memory instruction sites define40 guarded scenarios: first and
last loop iterations for four loop sites and all twelve scalar sites, each with
both DF values. Decoded authenticated metadata supplies every observer PC.
Hardware observations protect data immediately before its real load/store.
Independent semantic partial-state and register/defined-flag oracles, original PC,
address/access, frameless return slot and pre/post physical x87 are checked.
No source callee is modeled or replaced; this leaf has none. Native game acceptance,
arbitrary asynchronous mutation and full application execution remain unproven.

The full queue is845 relocation-aware matches,264 differences,zero blockers
and21 unreviewed, with200817 unique matched code bytes. All844 earlier matches
remain protected. The144-byte relative two-entry prefix includes106 snapshot
bytes,six natural CC bytes,the already matching25-byte control consumer and
seven natural CC bytes. Both117-byte timer entries remain104-byte differing
source bodies. Final full/index/link/native receipts bind actual results.
Original absolute placement,LISA gaps11/15/1/3,complete non-code layout,two clean
identical images and native game acceptance remain unfinished. This is not exact
executable equality. See windows_menu_delta_schedule_diagnostics.md for the
unadopted math work in this batch.

The full working-tree run passes17157917 normal cases and466 terminal scenarios;
340 tests pass. The first new guarded run exposed two-character hexadecimal
selectors above15 against a one-character observer decoder. The runner now uses
single base36 characters and rejects directions outside0/1. All40 snapshot guards
and all34 publisher guards pass; a separate argument/log audit proves each index/
direction pair. This also executes the publisher's previously unexecuted eighth-
store guard in both directions. Its earlier nominal34-scenario report included
repeated lower-index guards for that final pair. The historical source match is
unchanged; the corrected coverage is established by fresh executions here.
Failed logs,objects and initial observer sources are retained.
