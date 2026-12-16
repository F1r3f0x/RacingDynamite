# Chunk parser dispatch and live field addresses

This historical source-lifetime analysis is followed by the
[current C behavioral review](../ports/chunk-resource-parser.md), which preserves
those live fields and corrects the name-copy and initial filename reads.
Instruction allocation, size and private frame differences are accepted under
the behavioral workflow.

This is a fidelity improvement to the existing ordinary-C parser, not a new
relocation-aware match. The complete owner remains `decomp/src/chunk_input.c`.
The selected frontend is C; historical language and original source boundaries
remain unknown. No assembly implementation, public interface, header, layout,
compiler option, address mapping or runtime-library policy changes.

The authenticated Windows parser is RVA `0x68300..0x68B4D` (exclusive end),
2,125 bytes, SHA256
`ef8e5205a8ed9f781d5a3a8f15f2146aae732f2ec6733829a1339c5f5b3b4865`.
Its full extent contains 2,038 code bytes, two alignment bytes, a 20-byte jump
table and 65 selector bytes. Every byte remains subject to the existing strict
comparator. The prior canonical C emits 2,101 bytes; the selected H6 source
emits 2,109. The 16-byte extent gap is not a count of differing instructions.
The parser remains `different`, with zero new matching functions or C/C++ bytes.

## Authenticated observations

One identity-first, discard-only Ghidra session retained 56 responses at
`build/chunk-parser-type-proposal/ghidra-evidence/original-evidence.json`, SHA256
`b0c6a7cdf27999f3a6c88c55441ef673cab3d6f61fdd8260145e357b1be7d5cd`.
All returned instruction and memory bytes were independently checked against
the authenticated PE. The companion evidence map has SHA256
`4dd7376fa35dc484a06fa0ef1499be10dd46ea675a7c87c477aca35cfd8c06bb`.
The sole direct parser call is at VA `0x468222` in the complete 337-byte loader;
the parser does not call itself. All six chunk helpers and relevant shared data
were inspected. Loader-zero cells and the file-backed binary32 coefficient
255.0 remain distinct. Compiler-runtime routines remain external provenance.

The root tag is zero-extended before a DWORD comparison. Texture item 3100 and
secondary item 5100 instead use direct WORD comparisons; the two primitive item
tests retain DWORD comparisons. Root/group/secondary switches and those real
single-use item lifetimes reproduce the observed dispatch families. Group
bodies now follow the native secondary/texture/primitive order, and the secondary
5110/5120/5130 tests form the native comparison ladder.

Native polygon parsing keeps a previously resolved resource in a real local
word. Making the existing `carried_resource` local volatile retains this memory
lifetime without introducing a padding object. Its initialization remains at
4140 entry; zero or unresolved later texture IDs still retain the previous
resource. No per-polygon reset is added.

The native `LEA EBX,[EDI+0xC]` at VA `0x4687B3` captures the actual polygon-count
field address. Five subsequent accesses use that address. The source now keeps
an ordinary pointer to this volatile word, rather than snapshotting its value.
Existing signed loop tests and live count reads remain. Offset 12 is already
checked by `GfxPrimitiveKind1Parameters`; no shared type or backing changes.

These real lifetimes restore the 96-byte frame and the observed balanced-stack
homes: carried resource +14, polygon index +18, append link +1C and the existing
77-byte named descriptor +20 (hexadecimal offsets after the four saves). The
link-node pointer remains at +10. Natural compiler FPO fields are 24 local words,
zero argument words and flags 0x1407. Function length and linked placement remain
different; this is not equality of the complete original FPO row.

## Bounded exclusions and selected source

Eight canonical invocations include the unchanged owner control. Stable packet
identities, actual commands, objects, logs, comparisons and terminal results live
under `build/reconstruction-experiments/`; source snapshots are reachable under
`refs/reconstruction-candidates/20261128-chunk-parser-types/`. The two initial
field/dispatch extensions and subsequent reassessments record their new evidence
before execution. No source-order or register-name permutation search is used.

H6, `secondary-tag-switch`, is selected from these experiments. Its full source
SHA256 is
`613b6ff9ea3b7ac024df12e1568581e1c16f867456f8746fc2ca97781f4dfb01`.
Its terminal is
`build/reconstruction-experiments/run-d162526e375f4c6b8d0f19286e2c644a/terminal.json`.
The complete owner retains all eight matching siblings, non-code storage and
publics; the raw target FPO tuple changes with the actual body and frame.

The final H7 next-field-pointer proposal emits 2,117 bytes but is rejected:
it fails to recover the native EBP pointer/filename schedule, swaps the qualified
carried/index homes and changes alignment. A smaller extent gap is insufficient.
H6's native homes and dispatch are stronger evidence than H7's closer length.
Independent H6 source review is retained at
`build/chunk-parser-type-proposal/review/h6-source-review.json`, SHA256
`267c45ebfef20f5a8eab0ebea52500d4b9e723a5ebfaac5ff6e51d1b9992302c`.

## Remaining work and qualification

The first relocated-prefix difference remains the root branch displacement at
+0x16. The next actual instruction mismatch is the native texture-node next-field
address capture at +0x1DA; later texture tags use a signed balanced decision tree
while this source retains an if chain. Whole-function instructions, relocation
addends, tables and alignment remain different. No region is trimmed, padded or
normalized, and no failed experimental receipt is promoted to a match.

Wrong roots still execute the final Leave. Only omit value 1 suppresses secondary
chunks. Live cursor reads, malformed-name behavior, unchecked allocation and
count handling, packed writes, carried-resource behavior, and all existing
descriptor/layout assertions remain. The historical 191-case probe is not fresh
execution evidence for this source. Arbitrary stack aliases, fault-time machine
state, full native graphics/heap behavior and game acceptance remain unproven.

The source-only qualification batch is recorded under
`build/chunk-parser-fidelity-adoption/`. It requires full queue preservation,
fresh 25-case calibration, named strict-matching/source-form/experiment fixtures,
fidelity/database audits, current exports, pinned production linking and the
normal fresh actual-index commit hook. The final receipt binds actual artifacts
and results. The original executable, all data/zero cells and every previously
accepted match/form remain protected. Literal executable equality, two clean
identical release builds and native smoke checks are still unfinished.
