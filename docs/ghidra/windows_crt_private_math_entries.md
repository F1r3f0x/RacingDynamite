# Missing compiler-private x87 math entries

Current update after73e8ca1: the following is retained discovery history. The
shared dispatcher/classifiers were reconstructed in2792720, with three matches
and four still-different complete functions. The remainder entry, kernel, original
descriptor, special handlers and CPU workaround are now source-built in the two
crt_fmod units; see [current scope and limitations](windows_crt_fmod_matching.md).
All nine new functions match their complete relocation-aware extents, and the
80-byte descriptor is independently authenticated. The private asin operation
remains missing. Older statements below about both linker entries and all shared
dependencies being absent describe the earlier analysis, not current tracking.

The authenticated Windows target SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Fresh program identity, complete instructions, callers and Ghidra metadata are in
`build/crt-private-math-next-ghidra.json` and
`build/crt-private-math-dispatch-next-ghidra.json`. These entries were absent from
the previous1091-candidate inventory; none overlaps an established original range.

| Analyzed entry | VA | Complete bytes | Boundary evidence |
| --- | --- | ---: | --- |
| `_CIasin` | 469652 | 10 | descriptor load, terminal JMP; next entry46965C |
| `_CIfmod` | 46991A | 10 | descriptor load, terminal JMP; kernel entry469924 |
| `__cintrindisp2` (Ghidra analysis name) | 46CE60 | 62 | all branches and both exits; next entry46CE9E |
| `__cintrindisp1` (Ghidra analysis name) | 46CE9E | 54 | all branches and return; end46CED4 |

These are analyzed CRT code extents, not reconstructed functions, source-built
matches or FPO-derived routines. Shared dispatcher names are existing Ghidra
analysis labels, not newly proven COFF spellings. No production source ownership
or exact historical filenames are inferred. The menu/race call-site owners remain
unchanged; a CRT production owner must be declared when implementing these bodies.

## Compiler symbol correspondences

The actual complete-TU VC42 outputs provide three references to two missing
symbols: menu's `_Menu_DrawTransitionWave` and race's `_Race_DrawTransitionWave`
reference `__CIasin`; race's `_Race_DrawNotifications` references `__CIfmod`.
The corresponding complete original functions contain calls at4044D0/4382EC to
469652 and441281 to46991A. The source expressions use asin and fmod respectively;
no ordinary stack-argument CRT call is emitted at these positions. This
caller/source/compiler/original chain authenticates the explicit correspondences
`__CIasin -> 469652` and `__CIfmod -> 46991A` in matching.json. Leading-underscore
inventory names receive no guessed automatic decoration aliases.

Original `_CIasin` moves descriptor address4BBC60 into EDX, then tail-jumps from
469657 to46CE9E. Four original calls are4044D0,425CC2,425D82 and4382EC. Its input
is an x87 value, and callers consume the x87 result directly. The decompiler's
ordinary fastcall/dword signature is not adopted as a production ABI.

Original `_CIfmod` moves descriptor4BB100 into EDX, then tail-jumps from46991F to
46CE60. Nine original calls are425F35,42CAA0,42CAB8,42CFFB,435408,441281,443ABB,
44445F and4451BB. At441281 the numerator (notification elapsed ticks) is ST1 and
the divisor (twice its vertical offset) is ST0. The binary dispatcher exchanges
them temporarily to store numerator at EBP-86 and divisor at EBP-7E, retaining
the x87 operands. The later FPREM kernel at469924 alone is not a replacement for
the entry, common dispatcher, CPU-workaround and error paths.

## Concrete implementation dependencies

Both dispatchers establish an EBP frame, reserve2A0 bytes and save EBX/control
word. They branch on original cell4BC918. The unary path calls46D1A0, the binary
path46D207; both publish byte525C38=1 and call46CF15 before returning through the
original saved frame. Their alternate paths save the original floating arguments
without popping them before converging on the same processing path.

Those shared classification/dispatch/error bodies, descriptor object extents and
fields, kernel/dependency closure, and control/status/fault behavior are not yet
reconstructed. Table addresses are observed operands only: no guessed descriptor
struct, raw production table copy, fabricated result or default CRT library is
introduced. The two missing linker symbols remain missing. Recovering only a
thunk would not complete either callable operation.

## Verification scope

The batch authenticates every byte of the four contiguous extents, all13 original
math-entry callers, the two thunk-to-dispatch branches and each dispatch helper
call from the original image. Fresh complete menu/race objects retain the actual
private-symbol REL32 references. All72 complete production units/800 definitions
must retain identical runtime material; no C/header source changes are retained.
Full completion and the actual-index gate preserve the343 prior relocation-aware
matches. The three immediate callers remain different in full extent length:
menu440/source416, race transition413/source406, notifications260/source274.
An address correspondence does not override those complete comparisons.

No behavioral equivalence, completed dispatch mapping, full source-built link,
original linker layout or exact executable equality is claimed. Newly analyzed
extents stay unreviewed in matching-state counts until genuine source comparison.

## Independent memory trials

`build/pool-scan-next-ghidra.json` retains the authenticated127-byte Mem_Free and
182-byte Mem_DestroyPool evidence and callers. `build/pool-scan-trials-next.json`
and `build/pool-cache-trials-next.json` retain complete-unit C experiments for
stack-counter placement, cached-pointer scope and register hints. None yields a
complete function match. A same-length conditional-cache trial reloads the
volatile page slot and is rejected. Single-load variants retain the original
register-allocation/spill-order differences. Memory source is restored exactly;
these functions remain different, with no weakened comparison or new exception.
