# Named primitive copy lifecycle and default backing

Baseline `f7dc933` has 465 relocation-aware matches, 470 different functions,
one blocker and 99 complete production units. The owner remains the existing
`graphics_resources.c`. Preflight covers new RVAs `0x60CB0`, `0x60CF0`,
`0x60D70`, the existing initializer `0x60B50`, source and shared graphics header.
Original image SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Original source names and historical C signatures are unknown.

| Function | Original/source extent | Remaining differing bytes |
| --- | --- | --- |
| Gfx_CopyNamedPrimitiveDefault | 63 / 63 | 15 |
| Gfx_CopyNamedPrimitiveDescriptor | 117 / 117 | 8 |
| Gfx_CopyPrimitiveParameters | 102 / 102 | 4 |

These are complete source candidates, all still `different`. No new function
match or exact executable equality is claimed. No range is shortened, padded,
normalized or assembled from copied original instruction bytes.

## Authenticated instructions, callers and storage

Fresh identity-first metadata, full instructions, decompilation and xrefs for
all four scoped functions are retained in
`build/graphics-named-constructors-ghidra-next.json` (17 requests).
`build/graphics-named-copy-raw-next.json` authenticates complete function bytes,
the full existing string-copy callee, 77 bytes of default backing and 15 direct
call windows (22 requests). `build/graphics-named-copy-init-tail-next.json`
authenticates the initializer tail-jump window (two requests).

Independent executable-section E8/E9 scanning finds four default-constructor
calls, seven indexed-constructor calls and four packet-copy calls. Ghidra omits
two default calls (`0x460BF1`, `0x460C1D`) and two indexed calls (`0x4609C0`,
`0x460C64`). The existing initializer is reached by E9 at `0x45E751`, not an E8
call. Every displacement and instruction context is checked; the scan is retained
in `build/graphics-named-copy-direct-transfers.json`. All four packet-copy
callers overwrite EAX before observing it after return.

The original default constructor loads source VA `0x51AAE0`, sets ECX to 19,
executes REP MOVSD then MOVSB. The valid indexed path uses the same complete
77-byte transfer from a table entry. Owned name and parameter pointers are at
37 and 41, with the original 37-byte named prefix at zero and an opaque 32-byte
tail at 45. Existing assertions for prefix size/fields and complete descriptor
size/owned offsets remain. New assertions cover the default backing's 77-byte
extent and prefix offset zero.

The prior COMMON declaration reserved only 37 bytes, although the constructor
reads 77. It now reserves 77 loader-zeroed bytes at the same established address
correspondence. The 37-byte named prefix type is preserved as a typed view;
initializer writes use that view and emit the same complete code/references.
No field, ownership cell or opaque tail is reset beyond original stores. The
original 77 bytes lie in loader-zeroed virtual .data, without file payload. The
source COMMON extent changes from 37 to 77, with no copied data initializer.
All ten original PE relocation operands targeting this span belong to the
initializer's nine prefix writes and the constructor's base address. There is
no other established source global correspondence inside it. This recovers a
logical backing extent; final section ordering, alignment and layout remain open.

## Behavior and compiler limitations

Default construction copies every byte before duplicating the name and packet
stream, then reads both new pointers before publishing owned fields. The indexed
constructor rejects nonpositive IDs, IDs at/beyond live capacity, and NULL slots
by calling the default constructor. It uses the canonical named-control table
at VA `0x5203B8`, including capacity at +8 and records at +12. There is no new
control-table storage, allocation guard or copied source function body.

Parameter records carry signed byte lengths. Each nonzero length from 1 through
30 advances the byte cursor; zero ends scanning and its complete DWORD is copied.
Lengths are not required to be aligned or multiples of four. A negative value
or value above 30 publishes NULL without allocation. A NULL source also publishes
NULL. Valid input allocates the wrapped accumulated byte count plus four,
publishes the unchecked result, then copies bytes forward using a signed bound.
Aliases, NULL allocation faults, partial writes and malformed inputs receive no
new recovery. The source explicitly preserves observed raw EAX results: 1 for
NULL source, the rejected header bits on rejection, and copied byte count for
ordinary success. This is an observed register contract, not a claim about the
historical C return type; original callers discard it.

Ordinary void-return C produced 100 bytes. Preserving the actual EAX contract
produces 102. A documented instruction-free inline assembly scheduling barrier
keeps output publication before resetting the EAX counter. Remaining differences
are the publishing register operand, a commuted copy address and comparison/
branch operands. Constructor C emits complete 63/117-byte copies; two
instruction-free barriers in each retain both pointer reads before owned stores.
Without them, VC4.2 reorders reads/stores and changes partial-fault memory behavior.
These barriers emit no opcode, padding, relocation, data or substitute helper.
Register selection and epilogue scheduling still differ. Scratch registers,
flags and fault-time processor state are unfinished, rather than accepted as
instruction-equivalent.

Focused manifests and execution receipts are located through
`build/graphics-named-copy-focus.path`. Discarded ordinary/volatile, local lifetime,
return-contract and assignment-form trials are retained under build/, including
`graphics-named-parameter-copy-form-trials-next.json`. Early shared-header exposure
of the full descriptor type changed old code, so that trial is discarded. The
retained header changes only the backing declaration; the existing descriptor
view remains local and every old graphics body/reference is preserved.

## Execution evidence and required gates

The fresh paired probe executes the three full source functions, the actual
existing source string-copy function and source parameter-copy callee. Reference
execution uses separate authenticated original functions. There is one explicit
allocator service model and no source execution fallback to original code.
The 2,456 cases include 1,918 normal returns, 538 faults and 1,252 independent
packet/descriptor/service oracles. All valid single-record lengths 1..30, chained
and unaligned records, zero terminators, rejected signed extremes, NULL sources,
ID bounds/empty slots, allocator source mutation, NULL allocation, overlap,
self/global copies, guarded reads, readonly publication and partial writes are
covered. Fixture memory, ordered accesses, service arguments/results and fault
addresses agree; callee-saved registers/stack agree on returns and raw packet EAX
results agree. Full processor state differs in 1,069 cases. That diagnostic is
retained explicitly and is not a behavioral or function-match success claim.

Full workflow completion, 163 repository tests, fidelity, provenance, export and
actual-index gates remain required. SQLite and both dashboards record the three
new source functions as different. All 465 prior matches and all 33 previous
graphics function bodies/references must remain intact; other 98 production units
must retain runtime material. The only prior backing change is the evidenced
COMMON extent. Native allocator/image-loader execution, full production linking,
the LISA multi-range blocker, original layout and exact image equality remain
unfinished. Independent memory/string compiler trials produced no retained edit
or match: pointer growth became 132 versus 133 bytes with a barrier, and string
local-order/type trials remained 70 versus 72 bytes.

## Indexed-copy epilogue follow-up

The complete117-byte60CF0 indexed constructor now matches after one documented
instruction-free barrier preserves its native final-store/POP order; see
windows_graphics_copy_refinement.md. Two targeted readonly final-store cases
recover the captured original fault-time GPR/flags/ESP state. Earlier different
results above are historical for this body. Default, packet and string-copy
callees remain different; the fresh component still reports its allocator model
and other register differences rather than certifying the whole subsystem.

## Default-copy partial follow-up

A matching instruction-free boundary now also restores the default constructor's
native final-store/POP order. Its complete63-byte comparison improves from15 to9
differing bytes, with the early load/LEA and temporary registers still unfinished;
see windows_graphics_default_copy_refinement.md. Two targeted default final-store
faults recover captured saved-register/ESP state while temporary registers still
differ. This does not establish a new function match; indexed60CF0 remains matching
and the string/packet callees remain different.

## Default constructor complete-code follow-up

60CB0 now has a complete63-byte relocation-aware match; see
windows_graphics_default_return.md. An explicit source result preserves the native
post-call name pointer in EAX, and a pure address-expression order recovers the
remaining MOV/LEA bytes. No new assembly boundary or storage is added. Both
constructors now match; packet/string-copy callees remain different, and component
register differences are still reported rather than called native game equality.
