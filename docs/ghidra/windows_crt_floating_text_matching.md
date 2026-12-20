# Native floating text callbacks and adapters

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline3564db0:249 relocation-aware matches,416 different,1 blocked among666
reconstructed functions and1084 candidates. Owner crt_float_format, complete
decomp/src/crt_float_format.c and named ABI header. Original filenames unknown.
Preflight covers callbacks RVA6bc70/101 bytes,6bce0/89,6c100/101 and general-mode
adapters6c0a0/43,6c0d0/38. No extent changes. Reuse startup callback cells and
locale classification/maximum-width state. Startup69570 and formatter6c2f0
preflight covers corrected typed callback addresses and return declaration.

Read-only Ghidra get_program_info precedes function disassembly/xrefs, saved in
build/crt-floating-text-ghidra.json; independent authenticated original instructions
and caller/data inspection are retained under build/crt-floating-text-*.
Existing generic address names Crt_InsertDecimalSeparator/BCE0/C100 are retained as
source names at identical verified VAs, with actual parameterized declarations.
Explicit redundant address bindings are removed only after confirming those VAs.
Startup stores converted function pointers in its existing generic slots; no
callback cells or initializer behavior are duplicated. Formatter's floating-call
return type becomes char*, whose result is ignored by that caller as before.

## Decimal and digit processing

Locale owns one-byte decimal separator4bc588 initialized ASCII dot. This recovers
only the observed byte, not the neighboring locale fields or locale mutation.
General floating mode is one initialized byte0 at4bbc40 owned by the new unit;
width assertions preserve both bytes and four-byte pointers/eight-byte doubles.

BC70 inserts the current decimal separator into the supplied mutable string.
Call native tolower471550 with the first signed char. If it is not e, increment
the cursor at least once, continuing while the next signed char is a digit.
For maximum multibyte width>1 call native _isctype46f950 with mask4; otherwise
index the live locale classification pointer with the signed byte and mask4.
Do not normalize negative bytes, validate empty strings or add a bounds check.
Save the stopped byte, replace it with the decimal byte and shift the rest right
one byte, including the terminating NUL. The original reads the following byte
before each store, even when the saved byte being written is NUL; keep that order.

BCE0 scans until NUL or the live decimal byte. On decimal, advance, scan fractional
text until NUL/e/E, save that suffix pointer, then walk backward over ASCII zeroes.
If the stopped byte equals the current decimal byte, step back once more. Copy
the exponent/suffix including NUL over removed characters. If no decimal appears,
leave the buffer unchanged. Preserve native underflow possibilities and alias
behavior instead of adding a generic safe string helper or validity filtering.

## Dispatch and mode adapters

C100 routes format e/E to native _cftoe46bdb0 with value pointer, buffer, precision
and uppercase; f to _cftof46bef0 with the first three; all other formats to
_cftog46bff0 with four arguments. Retain cdecl argument order and callee result.
_cftoe_g/_cftof_g set shared mode byte1, call the corresponding unadapted converter,
then set the byte0 and return the original callee result. No prior-mode restoration,
error checks, exception cleanup or precision normalization is introduced. These
callee bodies remain external reconstruction work; their CALL targets, argument
counts and returns are authenticated, with no host-formatting replacement.

No assembly, copied instructions, padding, extent trimming or comparator changes
are introduced. Existing matches, layout assertions and native bugs remain protected.
Production linking/layout, deeper conversions, locale lifecycle, Lisa mapping and
exact executable equality remain unfinished.

## Evidence gaps and current full-extent results

The saved Ghidra project lacks function objects for the three generic callbacks:
six initial disassembly/function-xref requests return FUNCTION_NOT_FOUND. The
mode adapters and startup initializer inspect normally. Do not create functions
or mutate the analysis project merely to hide that gap. Separate read-only
get_program_info/read_memory/get_xrefs_to requests succeed for all three callback
addresses and both state bytes (build/crt-floating-text-raw-ghidra.json). Every
returned memory byte agrees independently with the authenticated original, with
no unmapped gaps. The inventory-range caller scan records43 direct call sites
across the declared routines and their tolower/isctype/conversion dependencies.
Startup69570 directly publishes the callback addresses; formatter uses live slots.

Focused complete build/matching/1bfd265b6a3a4158a90c409d74f95cde/comparison.json
records five relocation-aware matches, covering all372 original bytes. The first
BC70 source emitted101 bytes with7 differing rotation-loop operands; arranging
saved/output locals and old-output capture before the next-byte read reduces this
to4 differences. Combining assignment-result expressions does not help; removing
the displaced byte but testing an output local yields10 differing bytes and is
discarded. The retained source captures next byte, writes saved byte, rotates saved,
then tests the byte just written via *cursor++. The pinned compiler forwards the
stored value into native AL for the loop test, recovering the exact101-byte body.
No padding, assembly, opcodes or comparison exceptions are needed.

Correct parameterized callback declarations in startup preserve its existing
address-only initializer behavior via explicit generic function-pointer casts.
The compiler consequently renumbers CRT_Entry's private scope symbol from
$T25595 to $T25602. Resolve its actual local code-label relocations and compare
all12 original table bytes before replacing the binding: still(-1,469aa3,469abe)
at47afe0. The corresponding entry evidence is updated; no scope offsets, parent
code extent, layout assertions or comparisons change. The existing initializer
audit verifies64 original bytes across14 records, including callback defaults.
Both recovered state bytes are independently compared to their original data.

Full-queue and staged gates must preserve all249 HEAD matches, record current
states and refresh authoritative DB, SQL, inventory and both dashboards. Deeper
conversion functions and native whole-game release evidence remain unfinished.
