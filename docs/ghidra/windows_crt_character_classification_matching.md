# Windows CRT character classification

RVA 6f950 (145 bytes) is the C `_isctype` entry; RVA 72870 (291 bytes)
is the six-argument cdecl `__crtGetStringTypeA` compatibility wrapper. Both
belong to the complete `crt_locale` owner because they consume its existing
classification table, locale and code-page selectors. Original source filenames
remain unknown. Read-only Ghidra inspection verified authenticated program
identity before decompilation; its inferred seven-argument wrapper prototype is
incorrect. The original instructions push exactly six wrapper arguments, and
callee stack accesses establish their order.

Evidence is retained in `build/crt-character-classification-original.txt`,
`build/crt-character-classification-callers.json` (35 direct call contexts), and
`build/crt-character-classification-decompile-ghidra.json`. The byte fast path
accepts character values -1 through 255 with an unsigned wrapping range test.
Other integers contribute their low two bytes only. A high-byte table entry
marked 8000 forms a two-byte sequence; otherwise only the low byte is classified.
Failure returns zero; success masks the first WORD, including for two-byte input.

The wrapper probes ANSI first, then Unicode, caching 2 or 1 in the originally
zero DWORD at VA 4bc704. Both failed probes leave zero for future retries.
Unexpected nonzero cached values are returned unchanged. ANSI dispatch uses the
locale parameter, defaulting to the locale selector; Unicode dispatch uses the
code-page parameter, defaulting to the code-page selector. Its sizing conversion
uses flags9, then real calloc(2, required), conversion flags1, GetStringTypeW
with the actual converted count, and real free even on NULL/failure. No invented
argument validation, CRT substitutes or locale setup is added.

Authenticated original operands and the import recipe agree on GetStringTypeA
IAT VA64c3b8 and GetStringTypeW IAT VA64c3c4. Original probe string locations
47b41c and47b420 contain zero narrow/wide terminators. Source defines semantic
one-character immutable empty arrays at these correspondences, rather than
copying instruction bytes. The existing initial C locale data remains unchanged.
Current whole-extent comparisons determine matching status; native integration
checks do not establish original executable equality.

The current focused build matches the complete 145-byte classifier and
preserves the existing wctomb match. The 291-byte wrapper differs only at
offset ab: the original compares EBX with the zero-valued ESI buffer pointer,
whereas the rebuilt code tests EBX against itself. Both bytes remain compared;
no masking or register-forcing assembly is introduced. Two explicit backend
assignments and a separate encoding local reproduce the original cached-store
and register lifetimes without volatile qualifiers.

## Complete wrapper comparison follow-up

The291-byte wrapper now matches through a documented symbolic comparison-state
assembly exception after62 rejected complete-TU C variants. Existing wctomb and
_isctype matches and the still-different259-byte mbtowc body are preserved. Fresh
288-case proof executes the actual classifier/calloc/free/small-block lookup with
five explicit Windows API boundary fixtures. See windows_crt_string_type_zero_matching.md
for complete data/loader-zero provenance and the fresh native link limitation.
Earlier two-byte wrapper differences above are historical. No native NLS/heap,
original-game or byte-identical executable certification is claimed.
