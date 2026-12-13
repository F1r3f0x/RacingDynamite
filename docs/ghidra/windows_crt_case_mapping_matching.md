# Windows CRT case conversion and locale mapping

This batch owns RVAs71550 (229 bytes),78a40 (187),73bc0 (555) and73df0 (44)
in complete crt_case_conversion, crt_locale_mapping and crt_bounded_copy units.
Original source filenames remain unknown. Authenticated instructions/callers are
retained in build/crt-case-conversion-original.txt (three direct calls),
build/crt-locale-map-original.txt (three) and
build/crt-bounded-string-count-original.txt (one). Read-only Ghidra sessions first
verified program identity, then inspected both consumers and the mapper. Its
nine-argument inferred mapper prototype is incorrect: original pushes and callee
stack slots establish seven cdecl arguments.

C-locale tolower changes only signed int values A..Z. In other locales, its
character<256 test has no lower bound; the single-byte classification path keeps
the original unchecked negative indexing, while multibyte mode calls _isctype.
Accepted high bytes marked8000 form a two-byte input; otherwise only the low byte
is mapped. Failure returns the original full integer. One mapped byte is returned
unsigned; longer results pack output[1]<<8 | output[0], retaining original byte
order rather than normalizing a double-byte character representation.

_strupr walks signed bytes in the C locale and modifies only a..z. Non-C locale
uses a mapper sizing query, real malloc, a second mapping call and unchecked
strcpy back into the original buffer on success. It returns the original pointer
and frees even a NULL temporary. No destination resizing, expansion guard or NULL
validation is added. Mapping failures leave the original string unchanged.

The mapper probes LCMapStringA then W using the existing original empty strings.
It caches2 or1 at originally-zero4bc83c; failed probes leave0, unexpected nonzero
cached values are returned unchanged. Positive source counts call the bounded
counter and reload the shared selector afterward. The counter's original loop
reads the byte at the count limit after exhaustion, including count0. The source
preserves that read and the resulting possible fault; it is not a modern strnlen
substitute. No copied original instructions or forced volatile reads are used.

ANSI dispatch forwards adjusted count and all other arguments unchanged. Unicode
fallback defaults codepage0 to the existing selector, sizes with conversion flags9,
allocates query_count*2 unchecked bytes, then converts with flags1. Mapping uses
the queried wide count, not the second conversion's actual result. The map query
count is likewise retained even if a later map call returns a different count.
SORTKEY400 uses byte-oriented destination capacity, returns the queried required
count when capacity0, rejects smaller signed capacities and frees both temporaries
(including NULL). Other mappings allocate a second wide buffer, map, then convert
back using flags220; zero destination capacity queries bytes with NULL output.
Preallocation failures return directly; all later failure/success paths retain
both original frees. No new allocator, codepage or API-error policy is invented.

Authenticated operands and import recipe establish LCMapStringA IAT64c2ec and
LCMapStringW64c2e8. Probe strings47b41c/20, locale/classification state and production
heap support remain owned by their existing units. Current complete-COMDAT
comparisons determine matching state. Function matches and native memory probes
do not establish a complete production link or byte-identical executable.

Focused results match complete tolower229 and _strupr187 extents. The mapper
currently emits541 versus555 original; the44-byte counter differs in four loop
register operand bytes. Both remain different with full comparisons intact.

build/crt-bounded-string-count-final-native/result.json records68704 normal cases
and68706 assertions using the complete bounded-copy production unit and Kernel32
without default CRT or substitute helpers. Two separate guarded-page probes
confirm access violations for count0 unreadable input and a nonterminated input
ending exactly at the count limit. These are original memory-read quirks, not
successful modern bounded-length safety checks. Original-binary differential
execution and full locale integration remain unproven.

build/crt-case-mapping-strncpy-preservation.json verifies all240 prior copy code
bytes remain identical to the independently native-tested production object.
build/crt-case-mapping-backend-data-check.json verifies the original four backend
bytes and actual compiled backing. These component receipts do not establish
whole-file equality or final source-link provenance.

A later signed byte-count probe at RVA73DF0 is retained in
`build/crt-count-register-next-ghidra.json` with fresh authenticated instructions,
identity and callers. Sixteen complete-unit declaration, loop and counter-type
trials are recorded in `build/crt-count-register-trials-next.json`,
`build/crt-count-flow-trials-next.json` and `build/crt-count-type-trials-next.json`.
Trial bodies emit 44 or 46 bytes; none matches. The retained 44-byte C body
still exchanges the counter/test registers, and unsigned-counter forms emit 46 bytes. Every
trial preserves the established unsigned comparison-count helper match. All C
changes are restored; this signed helper remains different and unfinished.


## Complete mapping/dependency follow-up

The [mapping and copy reconstruction](windows_crt_map_pair_matching.md) recovers
complete555-byte ANSI and524-byte wide mapping wrappers plus the254-byte strncpy
dependency. The two byte counters retain their existing44-byte matches. Queried
counts, distinct backends, native SORTKEY asymmetry and real copy/heap paths remain
original. Bounded paired API-model results and native copy execution are separate
from the blocked full-source native NLS observer; game/link/layout identity is
still unfinished.
