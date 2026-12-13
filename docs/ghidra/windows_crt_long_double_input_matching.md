# Windows CRT packed80 input adapters

Owner crt_long_double_input, new whole production translation unit. Scope is
RVA71AE0+129,71BB0+53,74780+73. Baseline489bbcd has415 relocation-aware matches,
462 different,two blocked among879 reconstructed functions. Authenticated target
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first Ghidra memory/xref inspection is retained in
build/crt-long-double-memory-next.json. These original functions are not defined
as Ghidra functions in the analysis project; their authenticated FPO extents,
complete raw instructions, callers and locked archive bodies supply boundaries.
No guessed function range or source instruction blob is introduced.

build/crt-long-double-library-identity-next.json authenticates all255 bytes and
every relocation in the complete original __ld12told,__atoldbl,___STRINGTOLD
COMDATs from members797128 and803756 of locked LIBC.LIB. Existing parser and
mantissa bodies remain in their existing full production units. New code calls
those genuine bodies; it owns no persistent data or numeric-address guesses.

The output is a packed ten-byte payload with low/high DWORDs and a sign/exponent
word at offsets0/4/8. Compile-time layout assertions remain explicit. Conversion
snapshots the guarded12-byte input, invokes real RoundMantissa at bit64, preserves
its excluded-bit65 tail-test quirk, and increments a16-bit exponent on carry.
It reports1 only when that resulting exponent is7FFF, with the original wrap/sign
behavior retained. It writes exponent, high word then low word in original order.

The53-byte text adapter enables parser guard processing and returns conversion
status while ignoring parser flags. The73-byte adapter forwards its guard option,
preserves parser flags and ORs2 only for converter status1. No modern strtold,
IEEE rounding correction, new bounds check or errno behavior replaces the original.
Strict comparisons and complete-unit behavior remain under focused validation.

Current reconstruction result: the complete53-byte and73-byte adapters are
relocation-aware matches (126 bytes). The converter has the correct129-byte
extent but62 differing bytes, beginning at offset9: its register assignment and
instruction scheduling remain unfinished. Eight local-initialization experiments
are retained in build/crt-long-double-local-trials-next.json; none matched all
three functions, and the baseline source was restored. No comparison was relaxed.

Original call instructions at471BCA and47479E target the real474030 parser;
471BDC and4747B2 target the converter. Identity-first Ghidra queries returned
empty xref lists for these undefined analysis functions, which are not treated as
proof of absent callers. The complete locked-library relocations and original
instructions authenticate these four call sites without inventing caller extents.

Validation receipts are retained with the focused and full build manifests. Native
checks use eight complete production objects, the pinned compiler/linker, real
kernel32 imports and an explicit four-byte external errno fixture; no default CRT,
helper model or original code is linked. An independent integer oracle covers
all65536 sign/exponent words with four guard/mantissa combinations, plus all65536
guard words at the overflow boundary (327680 cases). It includes the excluded
bit65 tail quirk, mantissa carry, exponent7FFF/8000 behavior and sign wrapping.
Eighteen text-adapter checks cover six simple exact inputs through the genuine
parser/scale/converter chain, with both guard options for STRINGTOLD. The probe
checks unchanged errno, the full28-byte x87 environment and two live80-bit values.
These checks do not establish exhaustive decimal parsing or native pointer faults.

The batch audit compares all runtime section bytes, relocations, section flags,
logical sizes, common storage and function definitions of the93 prior complete
units against baseline489bbcd; this unit adds three definitions and no data or
global-address correspondences. Full workflow completion and the actual-index
hook preserve the415 established matches and refresh SQLite and both dashboards.
Two discontiguous-region blockers,25 unresolved production-link symbols, complete
link/layout reconstruction and exact executable equality remain open. A different
converter remains unfinished despite the native behavioral checks.


Follow-up after8638034: eight signed/unsigned-short, register-keyword and unsigned
status trials are retained in build/crt-long-double-type-trials-next.json. None
matched the converter (129-byte candidates still differ47 or62 bytes), both text
adapters stayed matched, and the committed baseline source was restored. Work
continued on independent production-link dependencies; no converter match claim.

## Packed80 schedule follow-up

The subsequent windows_crt_packed80_order_matching.md batch recovers all129 bytes
of converter71AE0 through a documented symbolic schedule exception after192 new
complete-TU C trials. All three owner functions now match, totaling255 code bytes;
the53/73-byte text adapters and every header/packed-layout assertion remain exact
source tuples. Fresh3676 paired states include3632 independent integer oracles,
2724 aliases and44 faults, reaching all43 original root instruction starts with
five actual source functions. Original sign/exponent carry/wrap and excluded-bit65
rounding behavior remain. These are relocation-aware matches, not image equality.

The new native attempt uses35 complete current CRT units including canonical
crt_stdio errno storage and authenticated code-free SEH metadata. It fails linking
on _WinMain@16 and _Menu_InitModelDataThunk. Its331776 vectors are unexecuted;
no substitute parser, errno cell or application entry is supplied. Earlier native
receipts above with an external errno fixture remain historical, and do not validate
this changed source. Native/parser/game acceptance and exact executable equality
remain unfinished despite the newly complete function comparison.
