# COFF uninitialized-section evidence and strict reader correction

Tool ownership: `tools/matching_core.py`, shared by all complete production
comparisons and generated import-library validation. The DirectInput metadata
binder also includes logical section size in its material identity.
No production C/header, symbol correspondence, original code extent or object
region mapping changes. The concrete affected owner is `color`, whose complete
production object has one uninitialized section. All 14 color RVAs were declared
in preflight; all 63 production units are rebuilt to preserve every HEAD match.

## Evidence

The authenticated original remains SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Fresh read-only Ghidra identity, initializer instructions and callers are retained
in `build/coff-uninitialized-color-ghidra.json/log`. RVA `0x2260` loads the
verified table center VA `0x63acd0`, publishes it to pointer VA `0x47c67c`, and
writes squares for indices 0 through 299 in both directions. The authenticated
caller at VA `0x402466` is in the blend-table builder. This tool change does not
reconstruct or change that algorithm.

Scan `build/matching/13f5dd058bba428289fdca383d4a225d/build.json` through the
pinned compiler's 63 complete objects: exactly one section has the uninitialized
content flag. `color.obj` section5 is `.bss`, flags `0xc0400080`, logical extent
2404, raw pointer0 and no relocations. It owns the source's private 601-DWORD
array. These are source-object facts, not proof of original allocation boundaries.
The observed original center/writes do not establish the source array's full
601-element allocation extent; this batch assigns no new original data address.
The complete scan is retained in `build/coff-uninitialized-before.json`.

The old reader takes 2404 bytes at raw offset0 and returns the object header,
including its timestamp and build-directory debug bytes, as `.bss` data. A larger
valid zero-fill extent can instead raise a false truncated-file error. Neither
result describes stored BSS payload. The prior observation and affected object
are retained in `build/sprite-x87-coff-uninitialized-observation.json`.

[Microsoft's COFF section definition](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format#section-table-section-headers)
distinguishes object section size from file-backed initialized data and specifies
a zero raw pointer for an uninitialized-only section. Its reserved-section table
identifies `.bss` as uninitialized data. The pinned object independently exhibits
that representation; no section-name heuristic substitutes for header flags.

## Representation and strictness

Every parsed section exposes its original header `size`. Uninitialized-only
sections expose an empty stored `data` payload and retain the exact extent.
No zero buffer is allocated, including for a 32-bit maximum declared extent.
No original or generated instruction bytes are added. Initialized payloads retain
the complete original file bytes, flags and relocations. Functions still require
an isolated code COMDAT, an unambiguous zero-offset definition, full original
extent agreement and evidence-backed references.

Mixed code/initialized/uninitialized content flags, nonzero uninitialized raw
pointers and unsupported uninitialized relocations fail closed. Nonempty file
payloads pointing into the COFF header/section table are rejected, preventing
header bytes from being interpreted as code or initialized data. The DirectInput
metadata proof includes logical section size so equal empty payloads cannot hide
a changed zero-fill extent. This does not introduce BSS function matches or a
linked-image zero-fill/layout recipe.

Portable regression tests cover zero, small, 2404-byte and maximum extents;
malformed content flags, stored payloads and relocations; a bogus uninitialized
function COMDAT; header-overlapping initialized pointers; and material proof
sensitivity to differing empty-payload extents. Existing full-section/relocation,
unknown-address, shared-range, prefix/suffix and match-regression tests remain.
Fresh full and actual-index builds, original-match protection, semantic import
and extended-factor checks, data/provenance/export audits and production-link
diagnostics are required. Exact executable equality remains unproven.

Focused complete-color report:
`build/matching/d387320868004f218fec96804fc86646/comparison.json`.
All 14 routines remain different; this parser correction does not resolve their
instruction/register differences or claim any new match. Full and actual-index
object audits compare against the committed old parser and previous 63-unit
objects, checking all executable/material bytes and references literally. Only
the one erroneous header-as-BSS payload is replaced by the logical extent and
empty stored payload; no runtime or source bytes are patched.
