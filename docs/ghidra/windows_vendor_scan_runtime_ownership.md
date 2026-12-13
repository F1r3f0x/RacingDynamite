# Whole pinned formatted-input runtime ownership

Target IGN_WIN.EXE: SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The user's default-library authorization replaces redundant scanner C with complete
locked compiler objects. This does not certify an identical executable.

| Module | RVA | Logical definition | Complete bytes |
| --- | --- | --- | ---: |
| crt_scan_entry | 0x6a800 | sscanf | 68 |
| crt_scan_input | 0x6fbd0 | _input | 3225 |
| crt_scan_input | 0x70870 | _hextodec | 62 |
| crt_scan_input | 0x708b0 | _inc | 35 |
| crt_scan_input | 0x708e0 | _un_inc | 24 |
| crt_scan_input | 0x70900 | _whiteout | 43 |

This consolidates the parser and helpers into their one whole input.c member;
the obsolete helper-only module becomes crt_scan_entry for the separate sscanf.c
member. No member is split. Before adoption the strict queue has 1,033 matches,
119 differences and zero blockers. The 3,229-byte manual parser is different;
the other five functions already match and must remain protected.

## Authenticated evidence and identities

Fresh identity-first Ghidra inspection read every selected body, all ten scanset
bytes, locale/callback state, four external callee bodies and fifteen caller
windows. All memory reads agreed with the authenticated PE. The 36-response,
5,097-byte local receipt SHA-256 is
`67b8f9b1aa6249b1dd7fda4e07f04c55857da9f362f1a982b1b59fe4734753ca`.
No analysis was saved. Full PE instruction decoding is retained locally alongside
that receipt. Historical behavior/evidence is also in windows_crt_scan_input_matching.md
and windows_crt_scan_ctype_matching.md; their old source-only ownership statements
are superseded by this explicitly authorized library adoption.

sscanf has observed game calls at VA 0x461ed9, 0x461f54 and 0x461fcc in the
routine at 0x461ea0. It constructs FILE flag 0x49, pointer/base/count and a stack
va_list, then calls the parser at 0x46a837. The parser's complete switches include
all embedded pointer/index tables. It retains its initial uninitialized token
word, unchecked widths and pointer arithmetic, I64n zero accumulator, I64p decimal
branch, permissive incomplete float exponent, unterminated scanset behavior and
wrapping 255 range endpoint. Wide-conversion error state remains unchanged.
No parser bounds checks or corrected behavior are substituted.

The four local helpers preserve raw hex adjustment, FILE count decrement and
actual refill, EOF-suppressed pushback, and counted whitespace through actual
isspace. Observed direct caller totals are 2/18/9/2 respectively, with caller
windows inspected; these observations do not exclude indirect callers.

LIBC.LIB SHA-256 is
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`.
Whole input.c at archive offset 0x9edb0 is 6,255 bytes, SHA-256
`8fc8a691c229ab9f8a0e0dbd675842a19f0903a594ab641d45d04796133dcd48`.
Whole sscanf.c at 0xa4b3e is 352 bytes, SHA-256
`1f2c8c8c1b5480a3a441dec6c6807b0cf0829ee2032e506562ede71de8947c08`.
No instructions are copied from the target. Both complete members compare with
all original extents and every DIR32/REL32 addend resolved independently.

External callee correspondences require their existing unique CRT inventory
identity, exact ABI, owner, complete range, original body hash and evidence:
_isctype 0x6f950/145, mbtowc 0x73060/259, isspace 0x73280/45,
_filbuf 0x6aae0/240, ungetc 0x734a0/136 and compiler-private _allmul 0x69730/52.
The string entry requires the complete new parser owner at 0x6fbd0/3225.
This authenticates correspondence, separately from transitive callee code equality.

Stock data spellings bind existing authenticated source identities: __mb_cur_max
at VA 0x4bc584, _pctype at 0x4bc378, __decimal_point at 0x4bc588 and
_cfltcvt_tab at 0x4bbc28. The latter is the existing six-slot floating callback
table beginning at g_crtFloatingMain; the raw parser's actual +8 addend calls
g_crtFloatingB at 0x4bbc30. Addresses are not inferred from matching operands. Both links additionally check
the existing complete 529-byte character/locale initializer and all six floating
callback initializers and their HIGHLOW sites against their actual trap owner.

## Whole data ownership, metadata and cleanup

The complete input.c writable contribution is ten bytes: NUL-terminated
`" \t-\r]"` at VA 0x4bc590, two zero alignment bytes, and NUL-terminated `"]"`
at VA 0x4bc598. The existing two global correspondences authenticate this native
span. Every stored byte and absence of relocations is checked. The source already
emitted exactly this same ten-byte section.

On the checkpoint copy only, metadata exposes four private function order keys,
renames the whole .data contribution to the existing .RTEXT$ZC placement group,
binds four undefined stock data names to the existing locale/callback source
variables, and appends two public aliases for the existing g_crtScanStringSet and
g_crtScanCharacterSet definitions. Original symbols keep their indexes, values
and semantic reference targets. Four undefined symbol names change through the
authenticated global correspondences; their type, value, index and relocation
addends remain intact. No code/data payload, relocation record, FPO row, flag or
extent changes. Raw and derived hashes are recorded separately. sscanf.c is
unchanged. The default vendor image still consumes both original raw members.

The default link's private function names are scoped to LIBC:input.obj. Private
scanset addresses come from the independent COFF companion with complete program
layout/relocation congruence, owner-scoped input.c records and complete initializer
proof. They are not inferred by reading linked instruction operands.

Delete the two redundant C files and their unused private headers. Retain all
three scanner assertions verbatim in the code-free pinned compiler ABI unit:
va_list width, 352-byte token union and floating assignment pointer width. Shared
FILE assertions remain compiled. Existing CRT power data-neighbor checks remain
unchanged, including both old public scan-state names and owner.

Both links must preserve all six bodies, all switch tables, the complete
3,419-byte parser/helper group including 30 padding bytes, six native FPO rows,
complete HIGHLOW sites and the writable strings. Complete original placement,
whole executable equality and native release certification remain unfinished.
