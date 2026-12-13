# LISA entry alignment diagnostic

Owner lisa;existing complete entries47FB0/575,481F0/1069 and48620/567. Target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first discard-only Ghidra evidence in build/lisa-entry-alignment-ghidra.log
reads all complete entries,lookup strings,real direct callees and inventoried
callers. Existing original one/three-byte gap assertions remain unchanged.

A full-owner diagnostic places semantic ALIGN16 directives at the three original
entry starts. Every complete body retains its existing relocation-aware match,
but all three COMDAT headers still require only one-byte alignment. The directives
therefore do not restore the original linker gaps. No instruction bytes are added,
trimmed or patched;the ineffective directives are removed. Full source,compiler
command,object flags and comparisons are retained in
build/lisa-entry-alignment-trials/results.json. Previous pre-body pragma failures
remain historical evidence rather than missing-byte recipes.

The new separate palette/filter owner retains original41/97-byte bodies and the
seven-byte natural CC gap between them. Its selector ends immediately before the
alignment-one2x2 entry;the original fifteen-byte selector gap remains different.
The strict new assertion build/assert-lisa-palette-selector-gap.py is retained
alongside the two older gap assertions. Earlier passing layout assertions are
copied unchanged except for new whole-program graph totals and copied-script
paths;the adaptation manifest records original/adapted hashes. No original script
is modified and no byte/address/layout condition is weakened. Original absolute
placement,full texture-group layout and executable equality remain unfinished.

## Additional complete matching entry groups

Baseline commit `fc7a5a58` has 989 relocation-aware source function matches,
110 differences and no blockers. This batch extends the existing link-only
alignment recipe for 18 already matching functions in `decomp/src/lisa3d.c`.
The earlier 33-entry group across its three source owners remains mandatory.

Identity-first, discard-only Ghidra inspection authenticates all four complete
spans, their padding and the original direct/scene-table references. The saved
51 responses cover 10,115 bytes in
`build/lisa-alignment-extension/ghidra-evidence.json`, SHA-256
`47e703d86bc4bbf169f30c57b5a050b30ce5d74597a54c35f765c3b5e3a0715f`.
Complete instruction listings and the explicit 18-RVA scope are retained beside
that evidence. The target hash remains the authenticated Windows hash above.

| First RVA | Last entry RVA | Entries | Complete code bytes | Inter-entry INT3 bytes | Relative span bytes |
| --- | --- | ---: | ---: | ---: | ---: |
| `0x466D0` | `0x4B560` | 33 | 19,890 | 233 | 20,123 |
| `0x4B5E0` | `0x4B690` | 2 | 375 | 11 | 386 |
| `0x4CAA0` | `0x4CB00` | 4 | 68 | 45 | 113 |
| `0x4D0F0` | `0x4F070` | 10 | 8,108 | 77 | 8,185 |
| `0x516F0` | `0x51730` | 2 | 87 | 0 | 87 |

Every entry is the next 16-byte boundary after the previous complete extent;
every intervening byte is INT3. The new groups add 8,638 code bytes and 133
alignment bytes, totaling 8,771 bytes of relative layout. Together with the
existing group, the recipe covers 51 entries and 28,894 relative bytes, including
366 gap bytes. These are complete native extents, not prefixes or guessed tails.

The line/point packet emitters, four scene wrappers, billboard/triangle packet
emitters, raster table initializer and perspective wrapper/step initializer stay
in their existing owner. Their instructions, caller interfaces, globals, layout
assertions and known behavior are unchanged. Some pinned compiler COMDATs retain
byte alignment when size optimization selects the native instruction encodings.
The recipe changes only their alignment header bits on link-only copies after
complete function comparisons succeed. LINK supplies the padding naturally.
There are no inserted instruction payloads, runtime helpers, fixed entry RVAs or
truncated comparisons.

The gate requires all five groups and checks every source owner, whole body,
original boundary and padding byte. Both production link paths must verify each
actual entry, section, 16-byte alignment, relative offset and every linked gap.
Tests preserve the old 233-byte assertion and extend it to 366 bytes, reject
missing/foreign/misaligned entries and altered padding, and check that the object
conversion changes only alignment flags. Original absolute placement, the 110
remaining source differences, complete metadata, native game acceptance and
whole-executable equality remain unfinished.
