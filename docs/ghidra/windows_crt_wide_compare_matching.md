# Complete wide-input NLS comparison wrapper

Existing owner `crt_collation`, complete `decomp/src/crt_collation.c`.
Scope: `Crt_CompareWideStringLocale` RVA768c0/571, formerly inventory
`___crtCompareStringW`. The semantic C name avoids confusing decorated inventory
names with source definitions. Its own initialized backend DWORD at4bcc2c is
separate from the ANSI-input wrapper's4bcc30. Original filenames remain unknown.

Identity-first read-only Ghidra inspection is retained in
`build/crt-wide-compare-ghidra.json`; whole Windows SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Independent complete571-byte/224-instruction decoding is retained in
`build/crt-wide-compare-original.json` and -original.txt. Function SHA-256 is
`8481e49300575d284eee5617cbe7ce4219db143837904e34b7462ba2432abc8d`.
Ghidra xrefs and decoded inventoried code regions contain no direct caller; this
is not proof the wrapper is unused. Its seven cdecl arguments follow from the
actual frame and all API/real scanner calls. The decompiler prints six arguments
but reads the seventh codepage from the stack; its first-argument wide-pointer
type is also wrong. Source keeps LCID, flags, two UTF16 pointer/count pairs and
UINT codepage. Established extent/fingerprint and every shared header remain intact.

## Original state and behavior

Backend0 probes CompareStringW first with the existing empty W string47b420,
then CompareStringA with existing empty A47b41c. It caches1 or2 respectively;
complete failure returns0 and leaves the cache0 for retry. The actual wide IAT
pointer is read once per wrapper call, before the wide probe when needed, and
retained across scanning. Positive signed counts call real wcsncnt476b00 before
backend selection, including its post-limit reads. Nonpositive counts skip scanning.

If either adjusted count is0, equal counts return2. Otherwise the sign of wrapped
32-bit left-minus-right gives1 or3; signed overflow is retained rather than replaced
with a mathematical comparison. Backend1 calls the cached wide API directly.
Backend2 substitutes the existing shared conversion codepage4bc6e8 when the
argument is0, queries and converts the left string with flags0x220, then the right.
It allocates exactly each queried byte count through real malloc, compares the
converted buffers using queried counts through CompareStringA, and frees left
then right through real free. First-query/allocation failure returns directly;
later failure frees the left buffer and right pointer, including NULL. No new
validation, rollback, codepage rule, errno handling or Unicode policy is added.

An unexpected nonzero backend restores without assigning EAX. It retains the last
scanner result if a positive count ran, otherwise the incoming EAX. Separate early
and cleanup epilogues preserve their original stack, register and flag effects.
The borrowed probe strings, shared locale and production heap remain their actual
source-owned records, without duplicate backing or fabricated globals.

## Compiler and complete symbolic schedule

Sixteen complete-unit C variants are retained in
`build/crt-wide-compare-candidates/`, with pinned CL10.20.6166
`/TC /O2 /Gy /Z7`, actual commands, objects and comparisons. Variants change local
ordering, buffer initialization, register hints and equality operand order. They
include an explicit incoming-EAX capture for the otherwise unspecified return;
this is not portable C. Every variant preserves the two existing sibling tuples,
but eight emit598 bytes and eight emit595 bytes versus571. No rejected candidate is installed.

The documented symbolic exception represents the complete native operation with
named frame/argument fields and asserted layout, cached API pointer, actual
scanner/allocator/free calls and typed Win32 IAT operands. The entire571 bytes
and every verified reference agree without truncation or padding. No opcode data,
emit directive, guessed address/range, changed flag or comparator relaxation is
used. The prior749-byte core and59-byte multibyte wrapper remain byte-identical;
the three complete owner functions cover1,379 bytes. The four-byte backend is the
only new production data record. Function matching is separate from complete
native NLS integration, original link/layout and exact executable equality.


## Fresh component and preservation evidence

`/tmp/probe-crt-wide-compare.py` executes the complete original/source wrapper with
six real source-built callees: the51-byte word scanner, malloc, allocation policy,
raw allocation, free and small-block lookup. Four complete code units and one
data-only unit provide the actual production objects. Eight source-owned records
authenticate2,091 bytes, including borrowed probe strings and shared locale/heap
state. Threshold0, new-mode0, an empty self-linked actual head and a fixture Win32
heap handle bound the exercised heap paths; no small-block allocation is claimed.

All614 paired cases agree in ordered accesses, faults, stack/data/IAT state, GPRs,
flags and physical x87 state:595 returns and19 faults. Independent return, complete
API-sequence, backend and cleanup oracles cover all595 returns;609 explicit API
calls have argument oracles. Actual source calls include99 malloc entries,93 free
entries and383 scanner entries. All224 wrapper instruction starts are reached.
Cases include zero/positive/negative/extreme counts, embedded terminators, arbitrary
16-bit values, probe/cached/unexpected backends, every query/allocation/conversion
failure, both API comparison failures, cleanup and protected arguments/cache/IAT/
stack/source/codepage/return slot. Mutations after the probe and scan verify the
retained original wide IAT pointer; a post-scan backend mutation verifies scratch
EAX retention. Zero-side INT_MIN cases check wrapped subtraction rather than an
unbounded mathematical relation.

The five explicit service models are CompareStringW, CompareStringA,
WideCharToMultiByte, HeapAlloc and HeapFree. These deterministic outcomes and
unprovided-API fetch boundaries do not certify real Windows NLS/heap behavior,
native fault timing or arbitrary asynchronous equivalence. No CRT callee model,
original-code fallback, substitute global or default CRT is supplied.

`/tmp/native-crt-wide-compare.py` attempts a real NLS/heap observer with an archive
of all99 fresh complete production objects, pinned LIB/LINK, eight authenticated
import libraries, code-free absolute SEH metadata and `/NODEFAULTLIB`. It remains
blocked_link with the same12 actual game/data definitions unresolved, and does
not execute. Rehashed source/object/support/archive/observer/log receipts are
retained under `build/crt-wide-compare-native/`. No stubs are added to force a run.

The full build preserves all561 previous matches and adds the571-byte wrapper:
562 relocation-aware matches,470 differences and the unchanged LISA region blocker
among1,033 reconstructed functions, with57,384 matched code bytes. Both prior
collation tuples, their data, all98 other runtime units, headers, assertions and
original code ranges remain unchanged. The only new data/address record is the
authenticated four-byte wide backend. All163 tests and fidelity checks pass.
Full/staged regression gates, preservation audit and synchronized database/both
dashboards are required. No production-link blocker, original-layout issue or
exact executable equality is claimed resolved.


A final complete-TU data-order trial places the new backend definition before
its older ANSI counterpart. The compiled mutable cells then have offsets0 and4,
matching their authenticated original relative order4bcc2c/4bcc30 and all eight
original zero bytes. All three code matches and both prior sibling tuples survive.
`build/crt-wide-compare-data-order/` retains that source/object/command result.
Only this declaration placement is selected; no section-address recipe or final
link placement is inferred from an object-relative data order.
