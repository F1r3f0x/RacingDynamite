# Native SEH frame helpers

This records the three-helper batch. Subsequent scope/handler reconstruction is
in windows_crt_seh_scope_matching.md; the evidence below remains historical.

Owner crt_seh, complete production crt_seh.c/h. Scope RVAs6E0FC,6E11C,6E1A6.
The authenticated target and eight-entry closure evidence are documented in
windows_crt_seh_closure_matching.md. Fresh read-only program identity, memory and
address xrefs are build/crt-seh-frame-helpers-next-ghidra.json. These frame
operations require explicit native assembly; no copied opcode data is used.

The original global-unwind helper calls thunk47761E after pushing four DWORDs:
registration, its own resume label46E114, null exception and null return value.
The thunk jumps through IAT64C374, identified by original PE imports as KERNEL32
RtlUnwind. This authenticates the _RtlUnwind@16 correspondence. The declaration
has four DWORD-sized arguments and callee cleanup; it does not use a substitute
unwinder or default CRT. The source resume label must resolve inside the complete
32-byte COMDAT; no original target address is embedded as a production constant.

## Documented native assembly exceptions

The previous collision C candidate preserves the DWORD read via a volatile local
but emits45 bytes and changes private ESP/EAX on input faults. Direct C and even
a volatile record pointer emit a31-byte byte test, changing page-boundary read
behavior. Those trials and fault-state differences are retained in the closure
document. The retained naked native callback has no private local stack and uses
the original full DWORD flag test. This recovers both the public disposition and
native fault context; it is not a weakened comparison of the prior C candidate.

Global unwind explicitly saves the frame and callee-saved registers, supplies an
internal resume IP to the real OS unwinder, then restores its saved frame. A
normal C prologue and ordinary callback signature do not express that handoff.
The local-unwind query reads FS:[0], checks the installed collision-handler
identity, then compares enclosing_level at temporary-frame+8 against the target
registration's try_level at+12. It intentionally avoids the target dereference
when the handler differs. Named registration views and layout assertions bind
those observed fields. These are reconstruction types, not original type names
or claims about larger historical allocations.

FS:[0] is an evidenced constant ABI offset. It adds no C storage or new reference
to __except_list; the existing absolute metadata recipe still authenticates only
the compiler-generated startup references. The complete query comparison checks
every FS instruction byte. No compiler flag, data backing, region mapping or
layout-assertion weakening is introduced. All code is mnemonic inline assembly
compiled in the complete production unit; no emitted/copied opcode array, patched
instruction stream, fake unwind service or default CRT library is used.

## Complete comparisons and component evidence

Focused build/matching/c1f3b0961e9b48c6aeb8d0defe998d03 matches all three isolated
complete functions. Original hashes and sizes:

| Function | Bytes | SHA256 |
| --- | ---: | --- |
| Crt_SehGlobalUnwind | 32 | b7826261d2cddbe214b861986b4d0b582a282359d6fac3982702363474a497ec |
| Crt_SehCollisionHandler | 34 | acab246fa724e03d54a6f2365e1b7cad7356227fab8b38038b127f95e385873e |
| Crt_SehIsLocalUnwind | 35 | 2a8128b00bea57aad9df6579502503a376f730c83a932338c9de544ccf39043e |

Global unwind's DIR32 local-label operand at12 resolves to entry+24; its REL32
operand at20 resolves to original RtlUnwind thunk47761E. The query's sole DIR32
operand at12 resolves to collision handler46E11C. The callback has no relocations.
All bytes and actual addends are compared; no padding/regions are dropped.

The audit repeats11,520 successful collision operand/alias cases and five paired
pointer probes (one ignored output, four faults). Input width, fixture memory,
return values, ABI registers, private fault-time ESP/EAX and read/write trace
now agree between complete original and compiled callback. A further1,024 query
cases cover handler identity, level equality and the early return with an
inaccessible registration pointer. Two query pointer faults also agree. These
are emulation checks, not original native OS unwind integration.

Fresh native complete-unit evidence is retained under build/crt-seh-frame-native.
The focused receipt438c2e371ae64e67924d869f9674fee0/result.json passes292 cases:
257 direct collision calls, three FS-chain queries and32 actual kernel32 RtlUnwind
calls. Each actual unwind visits two test registration callbacks in order, stops
at the target registration and returns with balanced stack. The source unit is
linked by pinned LINK with /NODEFAULTLIB and kernel32 only; there are no substitute
production helpers, original instruction blobs or compiler FP markers. Test-only
registration callbacks observe real OS unwind flags; they are not implementations
of missing production functions. Fresh full/index objects are checked separately.

The batch must preserve all77 other complete units and807 prior code definitions,
including runtime data/COMMON extents, and all349 established matches. No new
runtime data or COMMON allocation is introduced. The full production link still
lacks _except_handler3, local scope unwinding and other real definitions. These
three helper matches do not establish a complete SEH implementation, historical
linked layout, original native differential execution, reproducible whole-image
equality or native complete-game acceptance.
