# Windows CRT environment startup and lookup

This batch owns _setenvp RVA6e530 (229 bytes), wide environment-block retrieval
RVA6e8a0 (509), narrow retrieval RVA6eaa0 (396) and getenv RVA75900 (150).
The complete crt_environment and crt_environment_block production units own vector
construction/lookup and native block compatibility, respectively; original source
filenames are unknown. Authenticated whole instructions and three direct inventoried
caller contexts are retained in build/crt-environment-startup-original.txt and its
callers JSON. The read-only Ghidra session in crt-environment-startup-ghidra.json/log
checked program identity before all four decompilations. Instructions and actual
caller behavior take precedence over inferred signatures and uninitialized values.

_setenvp consumes the real startup-owned raw block at4bb150, counts entries whose
first byte is not '=', allocates a pointer vector plus a sentinel, deep-copies
those entries, frees the raw block and clears its pointer. It preserves empty-vector
allocation and unchecked32-bit size arithmetic. Allocation failure calls the actual
_amsg_exit(9), then retains continuation if it returns. No cleanup, host environment,
new error return or stub is introduced. The original final path does not assign
EAX after free; the startup caller ignores the result. The int source function
therefore retains fallthrough without inventing a success value.

getenv lazily converts a wide environment only if the narrow vector is NULL,
then checks the name. NULL name does not bypass initialization. Lookup requires
entry length greater than name length, an '=' at that position and original
_mbsnbicoll equality; it returns an interior pointer to the entry. Empty names,
case/locale policy and failure returns are unchanged. Original __wtomb_environ
at4765b0 is now sourced by the environment-update batch with a complete138-byte
relocation match; its real setter/copy dependencies remain different. The collation batch sources
_mbsnbicoll at476570 and its real NLS/count dependencies; its comparison core
remains different by one operand byte. No ASCII comparison or host CRT substitutes them. Both narrow4bb0d8 and wide4bb0e0 vector
pointers have authentic zero initialization; raw-block backing remains startup-owned.

Both block wrappers prefer GetEnvironmentStringsW, fall back to the actual legacy
GetEnvironmentStrings API, and maintain independent backend caches (wide4bbf4c,
narrow4bbf50), initially zero. Native blocks are freed with the matching original
FreeEnvironmentStrings API after copying/conversion, with original failure-path
exceptions. The source exposes actual CRT heap-owned copies, not native pointers.
The original empty native block produces a one-character copied terminator rather
than adding another character. Narrow conversion from a wide block uses CP_ACP0,
flags0 and explicit full-block length including the final terminator. Wide conversion
from a narrow block uses shared locale codepage and flags1 per entry, sums queried
counts, allocates one extra wide terminator and advances output using real wcslen.
A failed initial per-entry size query returns NULL without freeing the native block;
that leak is preserved. Later failures retain their actual matching cleanup.

An unexpected nonzero narrow backend returns NULL. The original wide wrapper can
return with incoming EAX untouched for an unexpected backend. The source falls
through without a return-value assignment on that path. Returning an uninitialized
result local emitted an incorrect stack load: the original branch skips that load.
The whole-function comparison caught the single differing branch byte, and the
fallthrough now preserves the actual register behavior without manufacturing a
value or adding assembly. Existing layout assertions remain intact, and pointer/wide sizes
are asserted for new vector/block ownership.

Verified IAT operands are FreeEnvironmentStringsW64c2d0,
FreeEnvironmentStringsA64c380, GetEnvironmentStrings64c388 and
GetEnvironmentStringsW64c390. Existing conversion IATs and shared locale codepage
remain owned by their original reconstruction modules. Source reconstruction,
function comparison and complete native startup/linking remain distinct; missing
conversion/collation reconstruction and other CRT/game dependencies are not replaced.

Focused comparisons match all four complete extents (1284 bytes). The getenv
entry pointer is loaded before lazy conversion and refreshed only after a successful
conversion call, as in the original. Both block scans retain the original post-test
loop structure and actual allocation/count arithmetic. No source range, code gap,
local data, branch or comparison is omitted to obtain these matches.

The two vector pointers and two backend caches have16 original zero initializer
bytes across four source-backed records. build/crt-environment-data-check.json
binds both complete compiled units and verifies mutable backing/size against those
initializers. Native environment/lookup integration is still unproven while
remaining full production dependencies are missing; the sourced byte strings, setter/copy and NLS comparison still have
byte differences; the copy region map is declared and startup layout remains
incomplete. No synthetic
environment array, host getenv, substitute helper or replacement CRT state is used
for a native success claim.
