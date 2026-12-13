# CRT policy accessors and cleanup

Baseline b84665b: 434 relocation-aware matches, 468 different and two blocked,
904 reconstructed rows. The authenticated Windows target has SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

This batch keeps six complete original functions in existing production owners:

| RVA | Bytes | C name | Owner |
| --- | --- | --- | --- |
| 6AE40 | 16 | Crt_SetNewHandler | crt_heap |
| 6AE50 | 6 | Crt_QueryNewHandler | crt_heap |
| 6EEF0 | 6 | _getmbcp | crt_multibyte |
| 6F0F0 | 34 | _ioterm | crt_stdio |
| 71540 | 8 | _tolower | crt_case_conversion |
| 6F440 | 48 | _GET_RTERRMSG | crt_runtime_error |

build/crt-policy-cleanup-library-identity.json authenticates all118 original
code bytes and every relocation against pinned LIBC.LIB members355276
(handler.cpp),415534(mbctype.c),374774(ioinit.c),119710(tolower.c) and576328(crt0msg.c).
The first two original library symbols are C++-decorated set/query-new-handler
entries; semantic C names here preserve their actual caller-cleanup ABI and
32-bit handler representation. Existing Crt_CallNewHandler already consumes
the canonical handler at525C1C. No C++ runtime, alternate handler cell, library
code object, assembly exception or copied instruction bytes are introduced.

Identity-first raw instruction/caller inspection is retained in
build/crt-policy-cleanup-raw-ghidra.json. The initial function-analysis requests
in build/crt-policy-cleanup-ghidra-next.json return undefined-function errors;
those failures establish no boundaries. All six raw reads agree with the
original PE; Ghidra reports no current xrefs to these six entries, which is not
proof that indirect or unanalyzed callers are absent. Archive identity confirms
the original FPO extents; no inferred helper boundary or sliced prefix is used.

The setter reads the old handler before storing the new one and returns the old
value, with no validation or locking. Query reads that same volatile cell. The
codepage accessor reads existing crt_multibyte state4BC05C as one32-bit value.
Unchecked _tolower adds32 modulo32 bits for every input, including nonletters,
EOF and overflowing signed inputs; it does not perform locale classification.

_ioterm traverses the64 existing low-IO block pointers at64AE60..64AF5F in
ascending order. Each slot is read once, null pointers are skipped, and nonnull
pointers are passed directly to the real free at4693B0. It neither closes native
handles nor clears slots nor changes capacity. Repeated calls retain the original
stale-pointer/double-free behavior. Callback-visible changes to later slots are
read live; the current pointer is captured before free.

_GET_RTERRMSG scans the18 existing runtime-message codes in order. It then
performs the original final comparison at the selected index, including index18
after an unsuccessful scan. The existing152-byte overlay explicitly includes
that row: its code aliases the banner callback at4BC208 and its text aliases
4BC20C. No bounds guard, default message, extra record or copied data is added.

Focused build69196ce7c653476c9e6415adaffe4c13 matches all six complete
new functions. Across the five complete owner units,65 rows match and16 remain
different; all established matches in those units are preserved. This complete
source context also recovers two existing full matches without editing
their C bodies: calloc RVA692C0,148 bytes, and _chsize RVA73800,359 bytes. Both
formerly differed only in CMP/Jcc ordering, now equal to the original. Their
fresh instruction/caller evidence is in build/crt-policy-context-ghidra.json
and build/crt-policy-context-raw-ghidra.json. These eight added matches cover625
original bytes; final full-queue counts must come from workflow completion.

Four other existing bodies have context-dependent instruction selection but
remain different: fwrite RVA69B20 (384 original bytes), _read6ABD0 (611),
_ioinit6EF10 (472) and Crt_Tell64 724D0 (476). C bodies are unchanged. The
compiler changes equivalent CMP/Jcc operand forms or register allocation; their
whole extents remain strictly compared. Three other functions retain identical
code bytes with compiler-local relocation labels renamed; local-label resolution
remains guarded by whole-region placement, never an explicit guessed address.
The semantic initializers, all old data objects and COMMON extents must remain
unchanged. Forward declarations stay inside their owning C units. An initial experiment
put them in shared headers and the full gate rejected changed consumers and
compiler-local symbol identities. All five shared headers are restored exactly;
no rejected output is recorded as current evidence. These local declarations
retain the matching owner-unit context without changing other consumers. This
is compiler candidate context, not recovered historical source/header ordering.

The pinned SDK defines _tolower as a macro after the reconstruction header.
A local #undef before its real definition restores the addressable function;
the macro otherwise caused a genuine complete-unit syntax error. No shared
assertion, header contract or comparison rule is removed.

build/crt-policy-cleanup-probe.log and the focused build receipt record1,113
paired emulated x86 cases using objects compiled from the five complete source
units. There are1,049 complete returns, checked against independent modular
arithmetic, state and message-lookup oracles with stack/callee-saved-register
checks. Those include nonletter/EOF/wrapping _tolower inputs, arbitrary handler
and codepage bit patterns, duplicate message keys, null message results and the
index18 banner/text alias. One all-null teardown completes;64 nonnull teardown
cases stop at the actual free entry before executing it and verify the first
nonnull argument and unchanged slot table. No free model, original-code fallback
from source execution, default CRT or fabricated callee result is used. Allocator
execution, callback mutation, repeated teardown and native execution are not
covered by this component probe.

Full workflow completion, tests, data/material audits and the actual-index gate
remain required. These functions do not complete production linking, original
section placement or executable equality.

## Independent rejected trials

Fresh complete file-unit trials reversed the ReadAt comparison operands, captured
the fread result, used unsigned subtraction/XOR and moved the success branch.
None recovered the original CMP ESI,EAX; the source is restored exactly. The
original123-byte read wrapper still differs by one operand byte and the84-byte
write wrapper by seven register bytes. Evidence is retained in
build/file-comparison-ghidra-next.json and build/file-comparison-trials-next.json.
An unsigned countdown trial for Crt_CountStringBytes expanded44 to46 bytes and
was also discarded. Existing bounded-copy sources and matches remain unchanged.
