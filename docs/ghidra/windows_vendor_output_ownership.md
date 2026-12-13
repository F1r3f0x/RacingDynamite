# Whole pinned formatted-output runtime

Authenticated IGN_WIN.EXE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The user authorized pinned default libraries and removal of redundant CRT code.
The complete output.c member now owns the formatter, its six helpers and all four
initialized-data contributions. Remaining stdio functions and their header stay
in the complete crt_stdio source unit; every existing format assertion remains.

| Native key | RVA | Whole bytes |
| --- | --- | ---: |
| __output | 0x6c2f0 | 2466 |
| _write_char | 0x6cca0 | 65 |
| _write_multi_char | 0x6ccf0 | 49 |
| _write_string | 0x6cd30 | 55 |
| _get_int_arg | 0x6cd70 | 15 |
| _get_int64_arg | 0x6cd80 | 21 |
| _get_short_arg | 0x6cda0 | 16 |

## Fresh authenticated evidence

Identity-first, discard-only Ghidra inspection read all seven complete bodies,
the113-byte readonly data group, both writable pointers, the529-byte locale span,
six floating callback cells, both unsigned64 arithmetic providers, the11-byte
uninitialized-floating trap, wctomb and _flsbuf. Xrefs and seventeen64-byte caller
windows were inspected. The41-response,5155-byte receipt at
`/tmp/ignition-vendor-output-evidence.json` has SHA-256
`bb6d940f023cbdc9663b9c2cadf5f152ea416f9dd5da49d51f43fe62b51fd517`.

Independent original decoding confirms formatter calls from sprintf4695ef,
fprintf46978d, printf46a520 and vsprintf46a7bf, plus its internal emission/argument
calls and both helper calls back into write_char. Existing full formatter/helper
analysis remains in windows_crt_formatter_matching.md and
windows_crt_format_helpers_matching.md. Missing Ghidra function analysis is not
proof of absent callers. Inline table bytes are covered by whole-extent comparison,
not interpreted as an assertion that linear disassembly identifies every opcode.

The original formatter has584 local bytes and2466 complete code bytes, including
all dispatch/character tables. The prior C implementation has580/2442. Preserve
uninitialized conversion locals, signed format bytes, malformed conversion rules,
unchecked widths/precision, historical callback behavior, alias-sensitive FILE
accesses and short/64-bit argument-reader behavior. No cleanup, modern formatter
or replacement callback is substituted. Six helper bodies already match.

## Whole member and semantic data

Pinned LIBC.LIB SHA-256:
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`.
The unique6599-byte output.c member at archive offset656988 has SHA-256
`1a20d668ecb55c20569b1b85553716ffde8029db7e09cbc06c4bdbf6f253d16d`.
It contains seven complete isolated code COMDATs, seven native FPO rows, two whole
readonly string COMDATs, one89-byte readonly lookup and an eight-byte writable
pointer section. Every2687 code byte and118 initialized-data byte is accounted
for. No original instruction payload enters the build.

The lookup combines nine semantic character classes with nine-by-eight state
transitions. The first72 high nibbles are transition states; the remaining high
nibbles are zero. Low nibbles classify ASCII32..120, including the historical
recognized-but-unhandled modifiers/types. Both null strings derive from the text
(null), with ordinary narrow/UTF16 NUL termination. Existing authored symbols bind
wide text at47b040, narrow text47b050 and lookup47b058. The entire113-byte readonly
group includes two and one zero alignment bytes. Mutable pointer cells4bbc4c and
4bbc50 target the narrow and wide strings.

The old source's single118-byte readonly contribution contains110 initializer
bytes and eight source alignment bytes. Its replacement retains every initializer
in the three whole native sections, and verifies the original three linker
alignment bytes in the actual readonly group. This changes source contribution
boundaries without clipping or discarding any native section. The mutable eight
bytes and both pointer relocations keep their original ordered location.

Callee correspondence uses exact existing CRT inventory ownership, ABI, original
whole ranges/hashes and evidence: wctomb at71f70/146, _flsbuf at6c1a0/328,
_aulldiv at72010/104 and _aullrem at72080/117. The two arithmetic providers remain
whole pinned assembly recipes. Shared globals use the existing authored _pctype
and cfltcvt-tab correspondences at4bc378 and4bbc28. Locale initialization and all
six default callback cells are checked without duplicating backing. Identity and
ABI do not certify transitive callee code equality.

## Checkpoint metadata and cleanup

Six private helper symbols become public order keys on the checkpoint copy.
Two undefined data names bind to the existing locale/callback backing. Five public
data labels preserve semantic field names, and the whole pointer section retains
its .RTEXT$Y3 ordering group. Original symbol indexes, entry values, section flags,
payloads, raw relocation records, native literal keys and FPO rows stay intact.
Raw and derived hashes are separate. The default vendor link uses the raw member;
its six private function identities are read from owner-scoped map records.
No global private-name alias is inferred from an instruction operand.

Both links require all2687 code bytes,65 code alignment bytes, seven original
frames,52 raw code HIGHLOW sites, all four complete initialized sections, the
readonly alignment group and both pointer HIGHLOW sites. Raw duplicates, wrong
kinds, omitted sites, foreign owners and moved labels fail closed. Existing heap
and extended neighboring-data checks retain their full coverage with the exact
new formatter owner. One old naked-source frame placeholder becomes its native
saved-register/prologue row; other matched helper frames are retained.

All fourteen original formatter assertions move verbatim to the code-free pinned
compiler ABI unit, with the original counted-string type, callback type and sized
extern array/pointer views. No runtime definition or shadow backing is emitted.
The obsolete formatter bodies, lookup macros/data and private callback typedefs
are removed. The retained stdio unit preserves its established late locale
include context. Historical source and receipts remain available in Git.

Absolute original placement, remaining differences, original executable equality
and native release certification remain unfinished.
