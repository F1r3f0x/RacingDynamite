# Native CRT scope unwinding and exception dispatch

Owner crt_seh, complete production crt_seh.c/h. Scope RVAs6E13E,6E1D2,6F11C,
6F1D9 plus observed notification record4BBEB0. The three established helpers
6E0FC/6E11C/6E1A6 must remain matched. Fresh read-only program identity, memory
and address-xref evidence is build/crt-seh-scope-next-ghidra.json. Complete original
boundaries/callers and shared-tail limitations are recorded in
windows_crt_seh_closure_matching.md. Native assembly exceptions preserve explicit
EBP funclet handoff, FS chain, stack layout, DF clear and private register inputs;
ordinary C callbacks do not express those recovered contracts. No opcode data
array, patched original instruction bytes or fabricated handler is used.

A complete pinned-compiler __try/__finally/__except fixture at
build/crt-seh-scope-probe/59105a0847414e07b2bc193c03884614/probe.obj emits actual
__local_unwind2 and __except_handler3 references. Its runtime-references.json
binds the object/source hashes. An auxiliary initial symbol JSON serializer failed
after compilation; the original object and compile log are retained. Combined
with native caller/argument/frame evidence, the private C spelling _local_unwind2
replaces the previous analysis name Crt_SehLocalUnwind at the same authenticated
RVA. Existing __except_handler3 address binding moves from an explicit unsourced
alias to its actual source-defined function; its address is unchanged.

The notification source record has four observed DWORDs: signature19930520,
destination, frame argument and frame pointer. Native code writes offsets8,4,C
from ECX,EAX,EBP in that order. The EBP entry reads ECX from [EBP+8], not from the
pushed marker; its RET4 still consumes that marker. This observed behavior is
preserved. Numeric signature/zero field initializers reconstruct the complete
16-byte view semantically; no data beyond that observed view is claimed owned.

## Original operations and native exceptions

Local unwind saves EBX/ESI/EDI and publishes a four-DWORD temporary registration
through FS:[0]. The collision handler, initial level minus2 and target registration
are actual stack fields. Each scope transition updates both the temporary level
and application registration level before a termination funclet runs. Non-null
filters are skipped during local unwind; null-filter termination entries invoke
the notification and handler with the application's EBP retained. Stop-level and
minus1 exits restore the prior FS head and saved registers. Both FS PUSH and POP
are explicitly DWORD sized. An initial implicit-size POP candidate emitted an
incorrect103-byte section and was rejected by the complete comparison; it was
never used for native execution.

The main handler clears DF, tests exception flags6, and either searches filters
or locally unwinds all scopes. Search publishes the temporary exception/context
pointer pair at registration-4. Filter calls run with EBP=registration+10h;
signed results choose continue execution, outer search or global/local unwind and
handler transfer. The positive path uses the real RtlUnwind helper and updates
the registration level before calling the selected handler. Private saved frames,
callback ordering and the native epilogue are explicit source operations. The
frame adapter reads its descriptor's saved EBP at0, registration at18h and stop
level at1Ch, then calls local unwind and returns with RET4. The single complete
27-byte stdcall COMDAT is mapped explicitly; no range is trimmed or split.

## Complete source comparison and data ownership

Focused build/matching/362e5d02511b4398b42822d85f419467 matches all seven complete
SEH functions, preserving the three earlier helpers. Newly reconstructed extents:

| Function | RVA | Bytes | Original SHA256 |
| --- | --- | ---: | --- |
| _local_unwind2 | 6E13E | 104 | 4e4c896e1540838b7188f7e05cd856a08173b6aedb5fb821fc3e669ad24ab242 |
| Crt_SehNotifyFromEbp | 6E1D2 | 24 | d7ea658c10dcd6bd082024e3c7fd2c037d959f918f08551db548660e47ab1505 |
| _except_handler3 | 6F11C | 189 | 7282a17710c5cae6050d808e84446581cf16f37fc57fbd653dcdb2168181d596 |
| Crt_SehUnwindFrame | 6F1D9 | 27 | 1eedfce67481c4a98ede3ce5f2a5fb95830d59bb45ee309561659e7c2f1c2bb6 |

Every instruction, relocation/addend and full extent remains in the comparison.
All77 other production units and807 prior code definitions must remain unchanged.
The only new runtime data is the initialized16-byte writable notification view,
with exact original signature/zero fields and no relocations. Its full compiled
extent/flags are checked against the authenticated PE. The audit checks660 prior
mapped data/COMMON extents for overlap; no new COMMON allocation, private FP
marker or original asset modification is introduced. Scope/registration and
notification field assertions bind the recovered layouts.

## Fresh native execution and limits

Focused native receipt
build/crt-seh-scope-native/9cb6141bcaba4841893746720c76f600/result.json passes512 cases
(64 iterations of eight scenarios) using the complete current source unit:
normal finally, positive/negative/zero filter results, outer-handler search and
OS unwind of an inner frame, early return through finally, __leave, the stdcall
frame adapter with notification-field checks, and an exception escaping a finally
while local unwinding is active. Compiler-generated __try/__except/__finally
funclets use the real source-defined _except_handler3 and _local_unwind2. The
escaping-finally case exercises the installed collision registration under real
kernel32 RaiseException/RtlUnwind processing. Callback trace, filter exception/
context information, FS restoration, return values and notification invariants
are checked. The adapter also checks RET4 stack balance and the observed EBP+8
notification input against a sentinel.

Pinned LINK uses /NODEFAULTLIB, kernel32 and validated code-free absolute-symbol
metadata only. There is no default CRT, substitute unwind/handler, original code
blob or production stub. The earlier292 native frame-helper cases are renewed
with the expanded complete unit. Fresh full/index audits additionally preserve
all prior runtime material and repeat the existing collision/query component
checks. Native execution is under Wine; arbitrary nested-fault states, original
native-binary differential execution and complete-game behavior are not certified.

The unused NotifyFromEcx entry at6E1C9 remains analyzed without source. It shares
the14-byte tail inside NotifyFromEbp's complete24-byte COMDAT. The current strict
range mechanism cannot silently select that interior tail as a complete COMDAT;
its nine-byte entry and shared tail must both be accounted for before a match.
No duplicate tail, fabricated alias bytes, comparison relaxation or dropped region
is introduced to resolve it. This is a concrete remaining original-layout/code-
region issue, separate from supplying the main callable SEH dependency.

The production diagnostic must verify that __except_handler3 is genuinely resolved
without new unresolved definitions or duplicates. A reduced missing-symbol count
does not certify a complete game link, original section placement, deterministic
metadata, two reproducible executable builds or exact executable equality.
