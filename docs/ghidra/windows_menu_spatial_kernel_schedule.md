# Dense spatial arithmetic kernels

## Collecting candidates

Both scans include the two Z endpoints and both X edges. The low 32 bits
of each slope product are shifted arithmetically by 16 before adding X.
The object pointer is written before the triangle offset is read. The
second output uses a fresh object read. A nonempty table needs one more
readable pointer after the last row, even when that row missed.

The [raycast](windows_menu_spatial_raycast_state.md#surface-selection)
is the sole caller. Its two original calls at 0x413030 and 0x41304F
supply table, count, X, Z and cursor in ESI, ECX, EDX, EBX and EDI.
EDI advances by eight bytes per match. The caller saves and restores
the registers around both scans. All three bodies changed together.
The private C functions take those five values explicitly and return
the cursor in EAX. Linking an old register caller to a C scan would
require an adapter.

The [scan tests](../../tests/menu_raycast/scan.py) compare these inputs,
the resulting cursor, accesses, aliases and partial writes on faults.
The [native raycast](../../tests/menu_spatial_height/caller.c) requires
both spans on their shared edge. See the [positive](../../tracking/behavior/0x46578.json)
and [negative](../../tracking/behavior/0x465e1.json) reviews. The guarded
large count stops at the first unreadable pointer. These tests establish
neither allocation bounds nor a completed traversal for that count.

## Historical assembly review


Existing owner menu, complete decomp/src/menu.c. Original private kernels are
RVA46578 and465E1,each105 bytes; together they occupy one dense210-byte span.
Original SHA256 de550388c60cf760c4660c6b48b62a06fb55fabbdc5642ec15b9ab2484644589
and e2aa05d2f87f7e3dd323102efef3dc1b425681ccef95a6bf6ec33ac569317cac.
Windows target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Original filenames/source boundaries remain unknown. Identity-first discard-only
Ghidra evidence authenticates four reads,all90 instructions,the210-byte span
and both direct calls in the complete958-byte raycast parent. That parent remains
different; no full raycast/game execution claim follows from these leaves.

The existing source already owns their documented register ABI and all44 useful
operations. Retain each authenticated interior NOP as an instruction,at4465D1
and44663A,before the second output store. These genuine original instructions
are not an invented alignment gap or copied opcode bytes. Both complete105-byte
COFF extents now match. Local size optimization supplies actual alignment-one
COMDATs and is restored after the pair; it changes neither kernel instruction
bytes nor any other complete body/data contribution. There is no filler,object
patch,range trimming,new address,header/profile change or comparison exception.

ECX is count,EDX X,EBX Z,ESI the pointer table and EDI the output cursor. Only EBP
has the ordinary preserved-register contract. Zero count reads no input; every
nonzero iteration loads the next pointer even after the last consumed row.
Keep signed Z comparisons,wrapped origin+signed16 span,low32 slope products
before arithmetic SAR16,wrapped X addition,and inclusive edges. Negative counts
are not clamped. Accepted rows publish the object before reading the triangle
word,reload the live object pointer,then read mesh+4 and publish mesh+index*4.
Output aliases may change future rows,triangle words,mesh fields and table entries.
No row,table,object,mesh or output allocation capacity is inferred.

A source-native private-ABI adapter links all1112 complete production bodies.
An independent byte-memory/interval/modular arithmetic oracle exercises128 fixture
families across both kernels,twelve masked x87 controls,empty/seeded x87 and both
DF values:12288 calls. Full arena canaries,all general registers,ESP/return slot,
defined final flags and physical x87/control/status/tags are checked. Fixtures
include signed/wrapped boundaries,large slope products,unsigned triangle offsets,
null/protected zero-count pointers,invalid-but-unread final lookahead values,and
live output aliases into a future row,current row,triangle/mesh fields and pointer
table. No helper or original code is substituted; these leaves have no callees.

Fourteen original memory instruction sites plus two bounded negative-count
lookahead cases define64 terminal scenarios across both kernels/DF values.
Authenticated decode metadata supplies every PC. Hardware observations protect
data immediately before the real access; independent partial-memory/GPR oracles,
original PC,address/access,borrowed four/eight-byte frames,saved EBP/output cursor,
return slot and pre/post physical x87 are checked. Huge negative counts terminate
at the guarded first lookahead; no completed multi-billion-iteration claim is made.

The fresh complete-queue result is847 relocation-aware matches,262 differences,zero blockers
and21 unreviewed,with201027 unique matched code bytes. All845 prior matches and
1110 other complete bodies,data,headers,code order,profiles and assertions remain
protected. The actual linked pair must retain its entire original210-byte prefix.
Final full/index/link/native receipts bind results. Unresolved LISA gaps11/15/1/3,
CRT search/copy encoding,remaining functions,absolute layout,complete non-code
metadata,two clean identical images and native game acceptance remain unfinished.
This is not exact executable equality. See windows_crt_search_short_diagnostics.md
for the uninstalled memory-search work in this batch.

The strengthened cumulative native run passed17170205 normal cases and530 terminal
scenarios,including all12288 new calls and64 unique spatial fault selectors.
An explicit480-case subset distinguishes wrapped X addition,low32 multiplication,
negative fractional arithmetic shift,wrapped signed Z endpoints and unsigned
triangle FFFF/mesh-address wrap. The independent oracle would reject wider
arithmetic or truncation toward zero on those fixtures. All340 repository tests
pass. Final actual-index compilation,link,layout and cumulative native checks
are required again after the normal commit; their artifacts are hash-bound in
build/menu-spatial-kernels-final-receipt.json.
