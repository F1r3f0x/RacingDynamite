# Native formatted IO state machine

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline4ea49bc:249 relocation-aware matches,413 different,1 blocked among663
reconstructed functions. Owner crt_stdio; complete decomp/src/crt_stdio.c.
Preflight declares _output RVA6c2f0, complete2466-byte original extent including
all native inline dispatch tables. No extent, comparison rule or old match is
changed. Historical inventory __output becomes actual C name _output; remove its
redundant COFF __output binding only after confirming the same VA46c2f0.

Read-only Ghidra get_program_info precedes disassembly/xrefs in
build/crt-formatter-ghidra.json. Independent authenticated instructions are
build/crt-formatter-original.txt; original inline switch-table decoding, callers
and initialized-data evidence are retained under build/crt-formatter-*.
The source composes actual FILE/descriptor helpers, source-built argument readers,
locale-owned classification state, wctomb and existing startup-owned mutable FP
callback slots. No callback state is duplicated and no host formatter is used.

## Packed lookup and backing

The read-only89-byte table47b058 packs ASCII20h..78h classification in low nibbles
and state transitions in high nibbles. Class0=other,1=percent,2=dot,3=star,4=zero,
5=digit,6=flag,7=size,8=type. The first72 high nibbles encode9 classes by8 states.
State0 emits text,1 resets conversion locals,2 flags,3 width,4 precision start,
5 precision,6 size modifier,7 type. Source macro combines the recovered two
semantic nibbles per entry; no original instructions are copied. Remaining high
nibbles are preserved as original initialized data. Class/type coverage follows
the table, including recognized but unhandled B, F, L and N characters.

Original narrow null text47b050 is7 bytes; wide text47b040 is7 WCHARs/14 bytes.
Initialized mutable pointer cells4bbc4c/4bbc50 point to these actual arrays.
Retain explicit sizes and the original8-byte counted-string layout: signed WORD
length at0, maximum WORD at2 (unused), pointer at4. Reuse locale classification
pointer4bc378 and startup callback slots4bbc28,4bbc2c,4bbc34. Cast existing generic
startup callback types only at typed cdecl call sites; use live volatile slots.
Their uninitialized-FP trap and initializer replacement remain startup-owned.

## Recovered control flow

Read each signed format byte and increment the format pointer before checking
written>=0. Use packed state transition then native state switch. Ordinary text
resets wide-text state, emits lead byte then consumes/emits its following byte
without extra NUL validation. Conversion reset clears flags, prefix length,
uppercase, wide-text and suppression, sets width0/precision-1, but does not clear
text pointer, text length, base or hex adjustment. Retain those locals rather than
invent initialization for malformed formats. Size I accepts only following64;
otherwise reset state0 and emit I as ordinary text. h sets20h, l10h, w800h;
recognized F/L/N size characters have no implemented action. Width star negatives
negate and set left alignment; negative precision star restores-1. Numeric widths
and precisions keep original32-bit arithmetic and no bounds validation.

C/S default to wide only without any of830h size flags. c/s use810h for wide.
Wide c reads low WORD via get_short_arg then wctomb; failure suppresses output.
s strings scan up to precision or7fffffff with original postdecrement and stop
at NUL; nulls use mutable original null pointers. Z uses counted-string pointer;
null record/buffer uses narrow null text. Wide Z sign-extends length then logically
shifts right1; narrow Z retains signed length. The maximum-length field is unused.
n writes current count to short for20h or int otherwise and suppresses output.

Integer d/i are signed decimal; u decimal; o octal with alternate leading-zero
flag200h; X/x hex with adjustment7/27h; p sets precision8 and uppercase hex.
I64 consumes8 bytes, other arguments4; h narrows signed/unsigned WORD. Signed
negative values become unsigned magnitude and set negative100h; non-I64 masks
magnitude to32 bits. Explicit precision clears zero padding; absent precision
becomes1. Zero magnitude clears prefix length. Reverse digits fill from the end
of the512-byte buffer using native unsigned64 quotient/remainder, with no
precision clamp. Alternate octal emits one leading zero if needed. Prefix sign
priority is minus, plus, space; hex prefix honors alternate form.

Floating E/G set uppercase and become lower-case conversion; e/f/g set signed
flag, default precision6 (g explicit0 becomes1), consume double and invoke the
existing five-argument callback. Alternate form precision0 invokes force-decimal
slot; nonalternate g invokes crop-zeros slot. Strip initial minus into sign flag
and compute text length with native strlen intrinsic.

Padding sequence remains spaces unless left/zero, prefix, optional zeros, text,
then trailing spaces if left. All calls are unconditional as in native flow;
helpers manage written=-1. Wide text converts one WCHAR at a time into the native
two-byte temporary buffer, stops on conversion<=0, and uses write_string for each
converted chunk; no new error assignment. Existing32/64-bit widths, FILE offsets,
callback pointers, counted string and recovered data assertions remain mandatory.

This is unfinished reconstruction until complete byte comparison agrees.
Floating callback bodies, missing CRT and game code, Lisa mapping, production
link/layout and exact executable equality remain open. No assembly, padding,
trimming, masks, layout-assertion removal or copied code manufactures a match.

## Complete-unit result and remaining differences

All three formatter Ghidra requests succeed. Four authenticated direct callers
are the now source-built sprintf/fprintf/printf/vsprintf wrappers, saved in
build/crt-formatter-callers.json. build/crt-formatter-dispatch.json decodes all
four original inline jump tables and three dense character maps plus the packed
lookup; all cases and default targets were reviewed against the C switches.

Focused build/matching/4f08adfa8fba416a853971099aff88d1/comparison.json records
DIFFERENT: entire COMDAT2442 bytes versus original2466, including all inline
switch tables. The rebuilt frame is244h rather than248h, flags live in EBP
rather than ESI, precision spills rather than living in EBP, and scheduling/
branch and local assignments differ. Do not truncate, pad, map individual labels
to original offsets or claim an operand-only match. An explicit register hint
for precision produced the same2442-byte result and was discarded. The initial
read of uninitialized conversion locals remains present in the pinned compiler
output; no default values are invented for malformed formats. This does not
establish identical stack layout or exact behavior for every unfinished path.

build/crt-formatter-data-check.json compares all118 initialized original bytes:
89-byte packed lookup,7-byte narrow and14-byte wide text plus two4-byte pointers.
The actual two DIR32 object relocations target the source text arrays; their
resolved values exactly equal the original pointer cells. Existing startup FP
callback storage is reused, with no duplicated defaults or forged target pointers.

The object's unsigned64 arithmetic emits actual compiler helper references
__aulldiv and __aullrem. Additional read-only Ghidra inspection (get_program_info
first, all five requests succeed) and independent original instructions are in
build/crt-formatter-division-ghidra.json and -division-original.txt. Native calls
46c8d8 and46c8c0 target472010 and472080 respectively. The104-byte quotient helper
and117-byte remainder helper use unsigned DIV, normalize a wide divisor, correct
the trial quotient by comparing its product with the dividend, return EDX:EAX,
and end RET16. The remainder helper subtracts the corrected product from the
original dividend; the division helper returns the corrected quotient. These
identify the compiler-generated four-DWORD private ABI and exact callee roles;
map those two external symbols to their authenticated targets. Their bodies are
not claimed source-built or matched by this batch. All other external references
reuse verified source/state correspondences. Rebuilt local COFF labels remain
local and cannot be placed at original offsets while the extent differs.

Full-queue and staged gates must preserve every249 HEAD match and record this
function as unfinished, refreshing the authoritative DB and both dashboards.

## Declaration-order regression protection

The first full-queue gate correctly refused this batch: including crt_locale.h
near the top changed VC4.2 declaration ordering and regressed Crt_OpenFile,
_lseek, _alloc_osfhnd, _sopen and _isatty despite unchanged source bodies.
No downgrade was recorded. Keep the additional locale include beside its first
formatter consumers, after all existing stream/helper definitions. This is still
one complete production unit with its real header; no function extraction,
conditional trimming or comparator change is introduced. Complete stdio-focused
build/matching/29c8d07d2bd44b939c4e6121a45c40a4/comparison.json restores all39
HEAD stdio matches while retaining the formatter's2442-byte differing extent.
The source comment documents this evidence-backed declaration-order constraint.
The initialized-data audit still passes. The relocation audit separately confirms
33 verified external references and43 section-local references with no unknown
external symbols; local labels cannot be assigned original offsets at this size.
