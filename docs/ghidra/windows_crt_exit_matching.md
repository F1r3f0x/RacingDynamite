# Windows CRT exit and returning cleanup

This batch owns RVAs697e0/69800 (18 bytes each),69820/69830 (15 each), and
69840 (163) in the complete crt_exit unit. Normal C exit and quick _exit retain
their distinct COFF spellings. The two returning entries are reconstructed as
_cexit and _c_exit based on their authenticated argument triples, not Ghidra names.
Original source filenames remain unknown. Evidence includes complete instructions
and94 direct inventoried call contexts in build/crt-exit-entry-original.txt and
build/crt-exit-entry-callers.json. Read-only Ghidra inspection first verified the
program identity, then decompiled normal/quick exit and doexit. The project has
no function objects for the returning wrappers; those tool failures are retained,
and authenticated original instructions establish their complete15-byte bodies.
No project mutation or manufactured function ranges are used.

Argument triples are (status,0,0), (status,1,0), (0,0,1), (0,1,1). The shared
routine first tests completion flag4bb0f8 for exactly1; it calls
TerminateProcess(GetCurrentProcess(),status), then retains the native continuation
if the API returns. It sets processing flag4bb0f4 and stores only the low byte of
return_mode to shared g_crtExitReturns4bb0f0, while retaining the complete argument
for the final return/ExitProcess decision. Thus nonzero return_mode values with a
zero low byte retain their original distinction. The byte remains owned by stdio.

Nonquick cleanup snapshots onexit end64bf78, starts one callback before it, skips
NULL callbacks and walks backward while comparing against begin64bf7c after every
callback. Callback mutation of begin is observed; callback mutation of end does
not change the current traversal. No new synchronization, pointer validation,
range normalization or clearing is added. Invalid pointer ranges retain the
original flat32-bit target behavior. Processing and completion flags are not
cleared by returning cleanup. The final completion flag is set only before
ExitProcess; returning forms still run the applicable tables.

The first _initterm range is [47c018,47c020), traversed only for nonquick cleanup.
It contains an opening NULL at18 and the existing Crt_TerminateStreams pointer at1c;
its NULL endpoint20 is excluded. The always-traversed range [47c024,47c028) contains
one NULL and excludes its NULL endpoint28. Authenticated table values are retained
in build/crt-exit-table-evidence.json. Four semantic NULL contributions use ordered
.CRT$XPA/XPZ/XTA/XTZ sections. The stream terminator retains stdio ownership and
initializer and its existing .CRT$XPU contribution between XPA and XPZ. These section
names express a reproducible ordering recipe; historical source section names
and final executable placement are not claimed. The five cells span20 original
bytes, with one verified function-pointer relocation to46a770.

IAT operands agree with authenticated imports: ExitProcess64c31c,
TerminateProcess64c320, GetCurrentProcess64c324. Existing _initterm implementation
and all previously matched complete translation units remain protected. Whole
COFF extents and verified references determine current function matches; ordered
metadata contributions and source-built exit support are not executable equality
or native release certification.

Focused comparisons match all five complete exit-family extents (229 bytes total),
plus the existing20-byte stream terminator. The remaining non-code validation
checks all five ordered table cells, two flags and both zero-filled callback-range
pointers. Native process-exit validation still awaits the real complete dependency
closure; no returning substitute for ExitProcess/_initterm is introduced.
