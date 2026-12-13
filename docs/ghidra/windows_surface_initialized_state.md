# Windows surface initialized state

Target: authenticated standard IGN_WIN.EXE, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Owner: complete `decomp/src/surface.c`; original source filename unknown.
Affected complete regions: open RVA5B740/1575, rebuild5BD70/745,
shutdown5C060/229. No function boundaries, compiler flags or instructions are patched.

A fresh read-only project-local Ghidra session calls get_program_info first,
checks that identity and inspects all three complete bodies, their callers,
all four data xrefs and96 bytes at4BAC8C. Retained diagnostics:
`build/surface-state-ghidra.json`, `build/surface-state-ghidra.log` and
`build/surface-state-evidence.py`. Independent PE decoding authenticates the
instructions below at starts in complete inventory regions.

| Original VA | Offset | Semantic field | Original operand starts |
| --- | --- | --- | --- |
|4BAC8C|0|four-byte clipper pointer, initially null|45BCA7 push address;45BCD7/45BCF7 reads;45C06B test;45C074 read|
|4BAC90|4|four-byte desktop bit depth, initially8|45B86B store after GetDeviceCaps product|
|4BAC94|8|32-byte NUL-terminated `Backbuffer couldn't be obtained`|45BB73/45C003 message pushes|
|4BACB4|40|46-byte NUL-terminated `The maximum amount of backbuffers is exceeded`|45BA33/45BC2E/45BECD message pushes|

The text lengths are31 and45 excluding NUL. The strings are adjacent: there
is no padding between them. Two zero bytes after the second terminator finish
an88-byte, four-byte-aligned known span ending4BACE4. The next bytes are excluded;
this span does not establish an original struct type or buffer capacity.
The complete span is file-backed initialized writable `.data` (C0000040).

Previously the clipper and depth were independent writable definitions and both
messages were readonly arrays. One ordinary C aggregate now places all four fields
at their authenticated relative offsets, initialized from null,8 and semantic
text. Named pointer/int volatile qualifiers and const char array views remain.
Checked offsetof/sizeof expressions enforce every field and the88-byte span
with the pinned compiler. Existing legacy source names are macro field views,
with no duplicate storage or runtime alias helpers. Existing global
correspondences remain as historical typed views; the new aggregate and desktop
correspondences have their own authenticated bindings here.

The workflow checks the entire compiled writable initializer, including both
trailing zeros, all complete-owner hashes/inputs, no pointer relocations or
foreign/legacy duplicate backing, and every native field reference/addend.
Rebuild and shutdown must retain their full relocation-aware matches; constructor
remains a differing complete routine. Final absolute placement, original complete
section layout, native game execution and exact executable equality are unfinished.

VC4.2 initially inferred a byte-sized CMP for the new struct member in inline
assembly, while the original45C06B tests the full pointer DWORD. Explicit
`dword ptr` retains the original229-byte shutdown and full-width behavior;
the first diagnostic mismatch was rejected. Rebuild remains745 bytes. Constructor
remains1610 versus1575, retaining its original source statements and all seven
field references with identical instruction offsets and base-plus-field addends.

The new aggregate changes VC4.2 register allocation in the unedited constructor:
GetDeviceCaps temporaries and two surface loops use different registers/compare
operand order. Its1610-byte extent and every relocation location/target/addend
(after the declared field rebinding) remain. All1086 other compiled bodies and
references agree after rebinding. This is not a constructor match claim.

VC4.2 raises this owner's `.data` contribution alignment from4 to8 bytes
(C0300040 toC0400040), retaining writable initialized non-code permissions. The
first24 bytes are exactly the old contribution's bytes4..27; the new88-byte
aggregate follows at24. The previous78 readonly message bytes disappear. That
compiler contribution alignment does not prove original absolute placement at
4BAC8C: a final initialized-data layout recipe is still required for this owner,
whose other existing globals also have separated original addresses. The audit
records the exact changed flags/bytes rather than claiming unchanged layout.
