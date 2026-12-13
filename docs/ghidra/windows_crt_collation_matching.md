# Windows CRT collation and comparison

This batch owns _mbsnbicoll RVA76570 (59 bytes) and Crt_CompareStringLocale
RVA76b40 (749) in the complete crt_collation unit, plus Crt_CountCompareBytes
RVA76e30 (44) in the complete existing crt_bounded_copy unit. The multibyte unit
owns its actual codepage4bc05c and locale4bc060 backing. Existing bounded-copy and
multibyte routines are in the preflight scope. Original filenames are unknown.
Authenticated whole instructions and five direct inventoried caller contexts are
retained under build/crt-collation-original.txt and its callers JSON. The read-only
Ghidra session in build/crt-collation-ghidra.json/log checked program identity first.
Raw call pushes and28-byte cleanup establish seven cdecl comparison arguments;
the decompiler's eighth return-address argument and shifted Windows types are wrong.

The multibyte wrapper returns0 for count0 without reading either string. Otherwise
it passes its own locale, NORM_IGNORECASE1, both strings with the same byte count,
and its own codepage to the actual NLS wrapper. Native comparison0 becomes INT_MAX;
other results are decremented by2. No errno update, ASCII comparison, host locale
or new parameter validation is added. Its codepage/locale globals are independent
from ctype locale4bc6d8 and ctype conversion codepage4bc6e8; all are real mutable
state, not aliases or fixed substitutes.

The comparison backend4bcc30 probes CompareStringA first with existing empty A
strings at47b41c, then CompareStringW with existing empty W strings47b420. Success
caches2 for A or1 for W; total failure returns0 and retries on a later call. Positive
signed input counts are clamped by the real bounded byte scanner before dispatch.
Backend2 calls CompareStringA with those adjusted counts. Backend1 uses the supplied
codepage or existing conversion codepage when zero, handles original empty/truncated
lead-byte cases, queries counts with MultiByteToWideChar flags9, allocates real wide
buffers, converts with flags1 and compares using queried counts. Later conversion,
query or second allocation failures free the first allocation and the second pointer
(including NULL); first-query/allocation failures return directly. No new cleanup
or conversion validity policy is inserted.

If either adjusted count is0, equal counts return2; a right count greater than1
returns1 and a left count greater than1 returns3. Remaining cases call GetCPInfo.
A single byte inside a native lead-byte range compares as empty. MaxCharSize<2
and unmatched range paths retain the original ordering results. Negative counts
retain signed control flow and can continue into conversion after the zero-side
checks. Lead-byte pairs use the original sentinel scan without a new array bound.
The decompiler's apparent write to the first CPINFO lead byte is not in the actual
instructions; source code only reads the returned structure. CPINFO size/lead-byte
offset and width are asserted.

An unexpected nonzero backend falls through without assigning a result, retaining
the last EAX value from probing/counting or the incoming register if neither ran.
No uninitialized result local or defined fallback is manufactured. The byte-count
helper retains the post-limit byte read, including count0; it is not modern strnlen.
All comparisons require whole isolated extents and real address correspondences.

Verified IAT operands are CompareStringA64c2fc, CompareStringW64c2f8 and
GetCPInfo64c398. The three new mutable DWORD records are zero in the original.
The existing writable257-byte multibyte table and shared empty strings retain their
own backing. Shared headers are unchanged; private declarations appear after the
existing definitions in the two older complete production units. Recovered source,
relocation-aware function matches, native integration and exact executable equality
remain separate claims.

Focused complete-unit comparison e75153cdba554d57bb97e67da65fbbab establishes
59-byte _mbsnbicoll and44-byte Crt_CountCompareBytes relocation matches. The749-byte
comparison core remains different by one CMP operand byte at offset0xfc:
original cmp esi,ebp versus rebuilt cmp ebp,esi. Equality behavior agrees, but
comparison stays strict and this function remains unfinished. Existing multibyte
18/58-byte matches survive. The older44-byte scanner at73df0 remains four bytes
different; strncpy remains240 versus254 bytes. Their existing bodies are unchanged.

The full bounded-copy production object is exercised with both real counters over
68,704 normal/guard-boundary cases,137,410 assertions and four observed native access
violations (zero count and unterminated limit, for both counters). The native test
uses actual kernel32 and /NODEFAULTLIB, with no substitute production helpers. It
does not establish original-binary differential execution or NLS integration.
Seven complete source records cover276 authenticated initialized bytes, including
the existing table, borrowed probe strings and ctype conversion codepage.

Full workflow completion must rebuild every reconstructed translation unit and
preserve all326 HEAD matches. The combined link diagnostic uses all fresh production
objects and available authenticated import libraries; unresolved source dependencies,
missing DINPUT.LIB/DPLAYX.LIB, executable layout and image provenance remain open.
No complete native locale integration or executable equality is claimed.


## Complete core schedule follow-up

The later [comparison schedule reconstruction](windows_crt_collation_compare_matching.md)
replaces the historical differing C core with a documented symbolic implementation.
Both complete owner functions now match808 bytes, with the59-byte wrapper, existing
bounded helper and all runtime data/layouts preserved. The paired API-model scope
and blocked native observer are reported separately; native NLS and executable
identity remain unfinished.


## Wide-input wrapper follow-up

The [wide comparison reconstruction](windows_crt_wide_compare_matching.md) adds the
complete571-byte wide-input wrapper and its separate backend4bcc2c. All three
owner functions match1,379 bytes; both established tuples and backing data remain
unchanged. Real word-count and heap callees are retained. Paired API-model results
and the blocked native all-source observer are separate evidence scopes; full
native NLS/game linking, layout and executable equality remain unfinished.
