# Windows spatial raycast boundaries and register kernels

Current follow-up: the complete958-byte parent is now source-reconstructed in
menu.c and remains different (930 source bytes). See
[body/state evidence](windows_menu_spatial_raycast.md). Its candidate-buffer
base is an incomplete external array; total extent/allocation remain unresolved.
Earlier statements below that the parent is unsourced are discovery history.

Authenticated Windows SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first read-only evidence is retained in build/race-raycast-boundary-ghidra.json
and build/race-raycast-kernels-ghidra.json. No DOS signatures/source are Windows evidence.

## Newly recovered complete ranges

- Raycast entry412FC0 through41337D inclusive:958 bytes,256 instructions. Two RETs
  at413081/41337D. All internal branch targets are included. Padding41337E/7F is
  excluded; established triangle-height callee413380 follows. Four calls are
 42474E,4254E0,426CED,42A362. Stack words are X,Y,Z, caller-cleaned; EAX points at
 the shared result, while incidental EDX is not a64-bit public return.
- Positive-span kernel446578 through4465E0 inclusive:105 bytes,45 instructions.
 Sole call413030. Negative-span kernel4465E1 through446649 inclusive:105 bytes,
 45 instructions, sole call41304F. Native interior NOPs4465D1/44663A are included
 in the full extents; they must not be trimmed by comparison.

These entries were absent from baseline477ad3c inventory/FPO extents. Complete disassembly,
entry/caller operands, every reachable branch/RET and adjacent bytes establish
boundaries before admission; no inferred alignment gap or convenient prefix size
is used. Native raycast's hit path is real: Ghidra's apparent always-miss result
comes from failing to model EDI advancement across the private register calls.
The removed-block warnings do not establish unreachable Windows instructions.

## Ownership and interface

Menu spatial builders/population and413380 already own the related spatial-grid
state. New complete kernels belong to decomp/src/menu.c under existing Menu_
ownership. Original translation unit remains unknown. Raycast remains unsourced
until its full shared hit/result/scratch ownership and selection semantics are
reconstructed; no early-return or stub implementation is admitted.

Native kernel inputs: ECX count, EDX X, EBX Z, ESI pointer table, EDI output cursor.
EBP is preserved. EDI advances by eight per accepted pair, ECX decrements to zero,
and ESI is left as the next table's loaded pointer; EAX/flags are incidental but
observable. Zero count only saves/restores EBP and tests ECX, reading no table.
Every nonzero iteration loads the next pointer even after the final row. This
lookahead and fault order are intentional reconstruction requirements.

Consumed24-byte trapezoids hold X/Z origins, signed16.16 boundary slopes, signed
16-bit Z span at16, unsigned16-bit triangle DWORD offset at18, and an existing
LisaSpatialObject pointer at20. The object mesh pointer at4 uses the canonical
Lisa type. An accepted output is object pointer then mesh pointer plus unsigned
triangle offset times4. No table, mesh or output capacity is inferred.

## Reconstruction in progress

Register-only entry/output conventions require a documented assembly ABI exception;
normal C parameters/returns cannot express these mutations at the original entry.
Typed layouts/offsets and readable boundary-test, append and lookahead phases
follow actual Windows instructions and caller. Canonical LisaSpatialObject and mesh
offsets are reused. No original instruction byte payload, executable patch,
fabricated address, new backing, header/compiler-profile change or comparator change is used.

## Focused results and limitations

Both complete source kernels emit104 bytes, versus105 native. Their44 operations
and internal branch targets agree with native after a read-only diagnostic accounts
for the single inert NOP at byte89. This is diagnostic only; the NOP remains inside
the entire105-byte comparison range. No source padding/byte payload is added to
manufacture a match. Both strict results remain different. Initially disabling all
optimization or only global optimization emits128 bytes with near branches; the
default pinned profile emits104. Those unsuccessful local trials are restored;
there is no historical optimizer or original translation-unit qualification.

The fresh1900-case component executes only two actual source kernels from the
complete menu TU, with no callee models or original-code fallback. All checked
integer registers/flags/ESP, all eight physical x87 registers/control/status/tag,
ordered table/row/object reads, pair writes, full64KiB fixture and fault access
tuples agree.34 cases fault, including six final-lookahead faults and six partial
publication faults. There are438 accepted pair writes,458 independent zero-count
or zero-slope geometry/output checks, and24 two-kernel chains carrying EDI across
positive then negative calls. Fixtures include signed span/coordinate limits,
wrapped slope products, unsigned WORD offsets, mesh-address wrap, degenerate rows,
unaligned tables/rows/objects/output, multiple rows, six x87 controls and nonempty
FP stacks. No guessed output or table capacity is admitted.

The initial bulk Unicorn run reported a carry-flag discrepancy on protected
second-pair stores, despite identical ADD operands/result and instruction sequence
apart from native NOP. Fault fixtures now step each actual instruction so ADD
state commits before the faulting MOV; full EFLAGS comparison is retained. Normal
fixtures and chains use ordinary execution. The old failure is retained in
build/race-raycast-kernels-initial-paired.log, and stepped/chain reports are fresh,
hash-bound to the probe and menu object. This does not certify OS exception delivery,
EIP/FIP/FDP or full native CPU execution. No failing state is reported as matched.

Fresh full/index audits must preserve504 existing matches, all prior menu bodies
and references,98 other runtime units and all prior data. Three new authenticated
inventory rows and two reconstructed source functions are the only additions;
raycast itself stays analyzed/source-null. There are no new mutable data, readonly data or public declarations. One existing
compiler-private correspondence is renamed as documented below. Complete production linking,
raycast hit/result ownership, parent collision/race integration, native game and
executable equality remain unfinished.


## Existing private notification-zero correspondence

The appended type/offset declarations rename the existing compiler-local zero
from$T28509 to$T28543. Both complete immutable definitions are eight zero bytes at
readonly offset1080; the complete readonly section and every prior runtime datum
are unchanged. Menu_DrawNotifications'99 instruction bytes and relocation offsets
are unchanged; only that reference's local name changes. Fresh identity-first
Windows disassembly in build/race-raycast-private-zero-ghidra.json confirms its
FCOM at4043A5 still consumes binary64 zero479140. The obsolete compiler-name map
is replaced with$T28543 at the same verified VA, recovering the incidental blocked
comparison without equating unrelated zero constants. Original extent and the
notification routine's18 byte differences remain strict and unchanged. This is
an existing address correspondence under a new compiler-local name, not new data
or an executable layout assumption.

## Dense-kernel follow-up

The current [spatial kernel schedule](windows_menu_spatial_kernel_schedule.md)
supersedes the earlier104/105-byte diagnostic above. Both authenticated interior
NOPs are retained as source instructions; scoped size optimization emits two
complete alignment-one105-byte COMDATs. Both now relocation-match,and the linked
pair retains the entire original210-byte span. No opcode payload or invented
padding is emitted. Fresh source-native checks cover12288 calls,including480
explicit arithmetic discriminators,and64 guarded terminal scenarios. The parent
remains930/958 bytes and different; complete raycast/game acceptance and original
absolute executable layout remain unfinished.
