# Windows vector distances and small-routine follow-up

Ownership: existing `math3d` and `file` modules. Preflight covers RVAs
`0x65a40`, `0x65a70`, `0x461d0`, `0x46220`, `0x57590` and their complete
production translation units. Only the two vector distance source bodies change.
Authenticated Windows target SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

The separate project-local Ghidra session first verified program identity with
`get_program_info`. Function disassembly and xrefs succeeded for distance,
squared distance, double sign and file write. Integer sign is not defined as a
Ghidra function; both requests explicitly failed with FUNCTION_NOT_FOUND.
Its FPO extent was inspected directly from the authenticated PE. A direct-call
scan from the beginnings of all inventory code ranges found no calls to that
integer-sign entry; this does not establish absence of indirect callers or code
outside the inventoried ranges.

## Distance evaluation order

VA `00465a40` is the complete 43-byte distance entry; `00465a70` is its complete
41-byte squared-distance counterpart. Both load argument one into EAX, argument
two into ECX, then form Y, Z and X differences in that order. With X/Z/Y on the
x87 stack, `FXCH ST(2)` brings Y to the top; Y is squared, Z is exchanged and
squared, the pair is added, then X is exchanged, squared and added. Distance
adds `FSQRT`. Both return in ST(0), without temporary memory stores.

The previous C expression emitted different x87 schedules: 47 bytes for distance
and 39 for squared distance. Squaring all three named variables first emitted
45/43 bytes. Reusing the Y difference as an accumulator gives the original
schedule: square Y, add Z squared, add X squared, then return or apply sqrt.
The pinned VC++ 4.2 compilation of the complete production TU matches all 43/41
bytes. No assembly exception, extent change, global binding, assertion removal
or comparison relaxation is involved. This retains original x87 operation order
rather than relying on algebraic equivalence for nonfinite/rounding behavior.

Ghidra lists distance calls at `0046400e`, `0046402a`, `004642d1`, `00465627`
and squared-distance calls at `00465261`, `00465298`, `004652e7`, `004657fd`.
Independent authenticated disassembly from each caller's inventory extent start
confirms these calls. At `0046400e` the caller pushes two local vector addresses,
calls distance, stores ST(0) to binary32 and removes eight argument bytes. At
`00465261` the lightmap caller likewise pushes two local vectors, calls squared
distance, stores the floating result and removes eight bytes. The existing two
pointer cdecl interface and vector layout remain unchanged.

## Retained differences

`File_Write`, VA `00457590`, remains 84 bytes with seven differing bytes. Original
ESI holds the stream and EDI the requested size; the current C compilation uses
EDI for stream and ESI for size. Both complete instruction streams were inspected,
including fopen/fwrite/fclose calls, null-open error 2000, short-write error 2020
without close, and successful return 1 after close. Register/local-count and
branch-structure C trials did not match; the original source body was restored.
Callers include Menu_Tick (`004030b5`, `0040315f`), track/ghost cache writers and
`00446165`. The authenticated inventory scan additionally finds `004129ae`, which
was absent from the returned Ghidra xref list. Menu_Tick pushes size 0x597, buffer
004bf580 and filename 0047e940 before the first call, with caller cleanup.

`Math_SignInt`, VA `00446220`, remains different: original 30 bytes, current C 26.
The original has separate positive/zero returns followed by XOR EAX,EAX, TEST ECX,
SETL AL, SUB EAX,2 and RET. C trials representing the final comparison explicitly
produced 34-byte branch-based results. They were discarded; no unrelated assembly
exception or optimization-policy change is introduced to force register selection.

`Math_SignDouble`, VA `004461d0`, remains 71 original bytes versus 69 emitted.
The original equality check separately loads the low argument DWORD into ECX;
the emitted code ORs directly from the stack. The original comparisons, raw
signed-zero check and four constant-result paths were inspected. No source or
constant address binding changes are claimed. Its callers include vehicle input
and polygon collision routines; `00421e5d` supplies a double and consumes ST(0).

Full workflow completion and the staged gate must preserve all established
matches. These are complete-function relocation-aware comparisons, not evidence
of an exact linked executable, completed data/link layout or native acceptance.
