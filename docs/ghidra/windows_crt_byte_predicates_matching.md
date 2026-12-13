# Windows CRT byte predicates

Baseline d3fca1a has442 relocation-aware matches,466 differences and two blockers
among910 reconstructed rows. This batch belongs to existing crt_multibyte; all
functions are compiled in its complete production C unit. No existing unit is
split, no shared header changes and no compiler/profile override is introduced.
The target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

| RVA | Function | Original bytes | Character mask | Multibyte mask |
| --- | --- | --- | --- | --- |
| 6E380 | _ismbbkalnum | 18 | 0 | 1 |
| 6E3A0 | _ismbbkprint | 18 | 0 | 3 |
| 6E3C0 | _ismbbkpunct | 18 | 0 | 2 |
| 6E3E0 | _ismbbalnum | 21 | 107 | 1 |
| 6E400 | _ismbbalpha | 21 | 103 | 1 |
| 6E420 | _ismbbgraph | 21 | 117 | 3 |
| 6E440 | _ismbbprint | 21 | 157 | 3 |
| 6E460 | _ismbbpunct | 18 | 10 | 2 |
| 6E4A0 | _ismbbtrail | 18 | 0 | 8 |
| 6E4C0 | _ismbbkana | 42 | 0 | 3 |

Masks are hexadecimal. The kana wrapper first requires codepage932; all other
wrappers use the current table bits without a codepage guard. Each predicate
returns exactly0 or1. The shared classifier truncates the unsigned argument to
its low eight bits and indexes table element byte+1, even for EOF/all-ones input;
there is no EOF special case, range validation or replacement locale behavior.

build/crt-byte-predicates-library-identity.json authenticates all216 complete
original code bytes and actual relocations against member402948 of pinned
LIBC.LIB (ismbbyte.c). The library's public function labels, complete COMDAT
extents, original FPO ranges and original CALL operands agree. Its private
x_ismbbtype corresponds to existing Crt_TestMultibyteType at46E4F0; codepage
reads address existing g_crtMultibyteCodePage at4BC05C. No library object is
linked and no original instruction bytes are inserted into production.

Identity-first Ghidra raw instructions and caller queries are retained in
build/crt-byte-predicates-raw-ghidra.json. All21 requests succeeded and all raw
bytes agree with the authenticated PE. Current Ghidra xrefs are empty for these
ten entries; that does not prove absence of indirect or unanalyzed consumers.
Existing _ismbblead6E480, classifier6E4F0 and _getmbcp6EEF0 are guarded together
with these additions. Canonical table state and all layout assertions remain.

Focused build685177eaf6514dc7949351919e10985b matches all ten new complete
functions (216 bytes) and all three previously matching owner functions. The
whole unit has13 isolated matching definitions. It uses ordinary C expressions;
there is no assembly exception, function splitting or comparison relaxation.

The unchanged owner data contains265 semantic initialized bytes (257-byte table,
4-byte codepage and4-byte locale), with three retained compiler alignment bytes.
Actual COFF symbol offsets0/260/264 agree with original addresses4BBF58/4BC05C/
4BC060, and all268 complete initialized section bytes agree with the original.
No new initialized or COMMON storage is added.

The focused build's crt-byte-predicates-native-receipt.json binds a fresh pinned
native executable and result. It executes all13 production functions from the
complete production object, linking only the probe and Kernel32 with NODEFAULTLIB.
It checks1,351,680 predicate cases,983,040 direct-classifier cases, five codepage
queries and55 stack/callee-saved-register cases. All byte values are tested with
three high-bit variants,32 deterministic table patterns and codepages0/932/936/
1252/FFFFFFFF. Direct classifier masks include zero, high and all-ones bits.
The native integer calls preserve the x87 control/status words and two live
80-bit values. The only external data fixture is514 bytes of character-class
patterns; the byte table and codepage/locale storage are real production objects.
No helper model, default CRT or original instruction bytes are used in this
native contract probe. Native locale initialization is not covered.

crt-byte-predicates-paired.json separately records6,656 original/source emulated
x86 cases using the real classifier. It checks all low-byte values and arbitrary
high input bits, full8-bit multibyte table patterns, full16-bit character masks,
unchanged canonical cells, stack/callee-saved registers and the kana short-circuit
call trace. Source execution cannot enter original code. There are no callee
models. This is component evidence with documented table fixtures, not native
original-binary differential or complete locale/game execution.

Full workflow completion, tests, audits and the actual-index rebuild remain
required. A relocation-aware object match does not establish production linking,
original executable layout or exact executable equality.
