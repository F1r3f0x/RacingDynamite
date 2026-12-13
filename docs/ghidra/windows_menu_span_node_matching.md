# Menu background-node creation and span filling

Authenticated standard Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline55773b1:773 relocation-aware matches,313 different,zero blockers and44
unreviewed. Complete owner menu.c; all114 menu routines are protected. Roots:
- AddBackgroundNode1140/75, SHA256
  fafe9efd96b80dfb58417cb540d1ca9a9d3616378586004d1adb3941f37380ba;
- FillSpan16D0/89, SHA256
  81bc6e4ddc2570ad34d82372e13f668fd031d99d79d3da093bd5e5df22cb0ea0.

Fresh identity-first read-only Ghidra and independent PE authentication cover
both complete roots and their inventoried direct callers (29640 read bytes), plus
complete calloc148, clear35 and recursive free32 dependencies (215 bytes).
The node calls real calloc(24,1), loads x/y before stack cleanup, writes x then y,
executes the original NOP40115A and reads flags/width/field from live caller slots.
It adds cached x to live width, writes remaining fields, restores EBX, clears next,
reads the live tail slot, publishes the allocated node there and finally publishes
its own next-field address as the new tail. Allocation and tail failures are not
checked or rolled back. The original wrapping sum and every store order remain.

Span saves EDI, reads mode then the count argument unconditionally. Nonpositive
counts skip color/destination accesses. Exactly mode1 selects remapping: the color
slot is read as one byte, its fixed remap-cell address is cached, and the cell is
reloaded for each output byte. EDI advances and EDX decrements before the original
NOP4016F6 and byte store. This path advances forward even with inherited DF set.
The raw path sign-extends the color byte, builds its repeated DWORD in registers,
and executes count/4 STOSDs followed by count%4 STOSBs with the inherited DF.
Backward DWORD and byte progress creates the original gaps; no CLD or alignment
repair is added. Native flags, lazy argument reads and partial-fault state remain.

Eight complete-menu C pairs try original calloc argument order, field order,
wrapping arithmetic, live volatile remap views, signed memset promotion and the
authenticated NOPs. Node remains70..73 bytes and span87..91; no pair matches.
The adopted readable assembly uses typed node members and stack constants checked
against36/20-byte borrowed frames, without runtime backing. Three full-owner frame
organizations retain actual artifacts. The selected organization puts the span
view before its root and the node view/assertions at EOF; both roots match while
all34 established menu matches, notification tuple and$T28655 zero binding remain.
No headers, previous types/qualifiers/assertions, flags, address correspondences,
code regions/order or runtime storage are removed or weakened. No comparison masks,
raw opcode blobs, copied instruction bytes, filler or substitute helpers are used.

Native/full completion, preservation/layout audits, required tests, authoritative
SQLite/exports/both dashboards and normal actual-index gate remain required.
Relocation-aware function matching is distinct from executable equality. Other
code/data, absolute layout, two clean identical builds and game acceptance remain
unfinished.

Validated results:775 relocation-aware matches (+2),311 different,zero blocked,
44 unreviewed and185305 unique matched bytes (+164). All773 prior comparison
rows remain identical full matches. Of1089 code/reference tuples,1063 are unchanged;
besides the two roots,22 already-different bodies change compiler allocation with
unchanged C text, and two tuples only rename same-offset private references.
Fifteen readonly data references also rename targets at identical section offsets.
All runtime payloads/flags/public definitions/COMMONs, old assertions/types,
headers, compiler commands, ranges/order and all correspondences remain intact.
Those22 differing bodies remain unfinished, with no new match claim.

Fresh pinned production/native links retain1089 full bodies from120 code owners,
three numeric producers, four code-free metadata objects and114 original imports.
Independent controlled private-data and linked-code proofs cover every body;
75 selected roots/helpers include both roots, real calloc and clear/free helpers.
Four matched background bodies10F0/1120/1140/1190 now occupy208 original relative
bytes:190 function bytes plus18 original CC gaps, with zero normalized differences.
Prior menu513/packing1345/network4109/CRT-FP2016/forwarder142-byte normalized spans
and all adopted initialized/zero storage proofs remain. Absolute placement differs.

The separate observer retains all245768 prior cases and adds16512 span fixtures
and232 node fixtures. Span's16384-case matrix covers all256 colors,8 signed counts,
4 modes and both DF states;192-byte independent storage oracles check unaligned
DWORD/tail progress and backward gaps. Sixty-four remap-table output aliases and
64 hardware-observed remap-cell/mode mutations verify live reads and cached branch
selection. Full parameter words retain nonzero high bytes; nonpositive counts
use invalid untouched destination values. Every nonvolatile register, DF, relevant
volatile result and all buffer/remap/canary bytes are checked.

Node fixtures cover128 single records,64 chains of1..8 records and40 controlled
caller/tail mutations. All456 actual calloc entries have the original24,1 packet;
456 return boundaries prove the actual24-byte zeroed result before stores,456
partial records prove x/y publication before remaining fields, and456 tail
boundaries prove initialization/EBX restoration before pointer publication.
Eight post-read tail mutations verify cached-slot publication followed by final
live-global overwrite. Independent unsigned arithmetic checks wrapping x+width
and native arithmetic flags. Real recursive clear/free and CRT heap run throughout.
All262512 cases and20842662 checks pass. Earlier pointer-output alias fixtures
use actual linked addresses; their ordered expectations here predict2182 triangle
and5782 point entries. No production helper is substituted.

Nine new span guard processes verify forward/backward DWORD and tail faults,
remapped-store faults under both DF states, the unconditional count-slot read and
both lazy color-slot reads. Actual PCs, access kind/address, progress registers,
DF/arithmetic flags, saved/caller frame and preceding writes are checked.
Three node guards verify unchecked NULL result, tail-slot store and final global
tail-store faults. The last uses a controlled readonly page after the real tail
read; the initialized allocation and first publication remain observable.
The NULL fixture verifies the original24,1 packet, then changes only the real
callee's count toFFFFFFFF at its entry. Real calloc rejects that size and returns
NULL; the root then faults without repair. This is a controlled boundary mutation,
not heap exhaustion or a fake allocator. An earlier uninitialized-heap assumption
was rejected because the actual small-block allocator can succeed; failed observer
artifacts remain. No production failure policy or substitute helper is introduced.
All49 previous and12 new terminal probes pass (61 total). These are bounded
source-built diagnostics under Wine, not complete original-game execution.

The final receipt in build/menu-span-node-final-receipt.json binds literal actual
index compiler/support captures, fresh link/native/layout/preservation checks,
284 tests, current SQLite/exports/both dashboards and normal staged commit.
Source/data reconstruction, original absolute layout, remaining311 different and44
unreviewed functions, two clean identical builds and native game acceptance remain
unfinished; normalized group/function matches are not exact executable equality.
