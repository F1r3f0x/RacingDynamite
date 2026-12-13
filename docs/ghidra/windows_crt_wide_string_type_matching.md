# Wide string-type compatibility wrapper

Owner `crt_locale`, complete production `decomp/src/crt_locale.c`. Scope is the
existing authenticated RVA726b0/436, C spelling `__crtGetStringTypeW`. The old
inventory spelling includes its COFF decoration. Existing ANSI wrapper72870 and
locale conversion/classification definitions stay in this owner. No extent,
compiler profile, shared header or comparison rule changes.

Identity-first read-only Ghidra inspection is retained in
`build/crt-wide-type-ghidra.json`; the image SHA-256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
All436 bytes are read without gaps; independent full decoding and inventoried
direct-call/jump inspection are in `build/crt-wide-type-original.json`. Both
Ghidra and the inventory scan find no direct caller; this does not establish that
the entry is unused. Its six stack arguments are established by its actual loads
and native API/cdecl call setup. The new backend DWORD is at4bc700, immediately
before the existing ANSI backend4bc704. Original memory is eight zero bytes;
five original references independently establish its read/write correspondence.

The wrapper probes W before A, caches the W IAT pointer before probing, and stores
backend1 or2 only on success. Backend1 forwards four arguments to cached W.
Backend2 defaults codepage0 to the canonical locale cell, queries and converts
with flags0x220, using real calloc(1, required), then malloc(required*2+2).
It sets sentinel words at temporary+count*2 and temporary+count*2-2, calls A with
the queried byte count and defaulted locale, and copies exactly count*2 bytes
only when the lower sentinel was replaced and the higher remains0xffff.
The copy call targets the existing complete memmove471df0, despite Ghidra's
conflicting memcpy label; the canonical source symbol is used without a new alias.
The API return is retained even if false when those sentinels pass. Conversion
or allocation failures retain the original early-return/free sequence. Counts,
sizes and sentinel addresses are unchecked32-bit arithmetic, including negative
and zero counts. No clamp, output validation or rollback is introduced.

Unexpected cached selectors branch directly to the restore path with live EAX,
without loading the local result. Ordinary C cannot declare this incoming-register
result contract. A symbolic assembly exception must retain it, the cached IAT
pointer, sentinel partial-write/fault order and original stack/register schedule.
No byte directives, instruction arrays, original object reuse or runtime patching
are permitted. The pinned complete-TU build emits all436 original bytes with
verified relocations. The three established owner matches and the four differing
mbtowc bytes remain identical to the previous baseline. The old data section is
unchanged except for inserting the four zero backend bytes before its ANSI peer;
all old data values/relocations, COMMON extents and shared headers are preserved.

## Fresh execution and preservation scope

`/tmp/probe-crt-wide-type.py` binds four fresh complete production objects and
nine source-owned data records totaling2095 bytes. Seven complete functions are
strict matches: the wrapper, calloc, malloc, allocation policy/raw heap entry,
free and small-block lookup. The actual373-byte source memmove is installed in
both paired lanes as the same real dependency. Its original334-byte body is not
executed or claimed equivalent by this proof. This is wrapper equivalence under
that fixed source dependency, not a fully matched original dependency closure.
The source lane has no original whole-image/code/data fallback, test helper
replacement, or synthetic production global.

There are2194 paired observations:2174 complete returns,12 protected-memory faults
and eight intentionally stopped API transfers. Ordered reads/writes, fault state,
stack, data, globals, all GPRs/flags and physical x87/environment agree. All160
wrapper instruction starts execute. Five explicit API boundary fixtures model
GetStringTypeW/A, WideCharToMultiByte and HeapAlloc/Free;5420 independent argument
checks and2174 return/output/backend/cleanup oracles pass. These are controlled
API observations, not native NLS acceptance. Real dependencies execute596 calloc,
590 malloc,1167 free and166 source memmove entries.

Cases cover both cached backends, all three probe outcomes, unknown selectors,
zero/positive counts, default/explicit codepage and locale, both API return values,
short/correct/overlong sentinel writes, every allocation/conversion/classification
failure and ordered cleanup. A failed classifier can still write output when its
sentinels pass, as the original does. Guarded cases retain both sentinel write
faults, output partial faults, negative/huge arithmetic and a deliberately forced
negative-count copy fault. Mutating the W IAT after probing still calls the cached
pointer. A probe's own backend mutation is overwritten by its successful store.
No fixture asserts Windows itself produces those adversarial API effects.

Fresh whole-source native observer and production link diagnostics use all99
complete units, eight authenticated import libraries, code-free absolute SEH
metadata and `/NODEFAULTLIB`. Linking still fails at the same12 unresolved roots;
the observer does not execute. No replacement callee/global or default CRT is used.
All568 earlier matches must survive both the full build and actual-index gate.
The new total is569 relocation-aware matches,465 differences and one LISA mapping
blocker among1035 reconstructed functions, covering59329 matched code bytes.
Tests, fidelity, DB audit and all exports/both dashboards are required for commit.
Original memmove encoding, remaining source, full production linking/layout,
native game acceptance and exact executable equality remain unfinished.
