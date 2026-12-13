# Native exponential, fixed and general text builders

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baselineaf2f7e3:254 relocation-aware matches,416 different,1 blocked among671
reconstructed functions and1084 candidates. Owner crt_float_format, complete
decomp/src/crt_float_format.c. Preflight declares _cftoe RVA6bdb0/310 bytes,
_cftof6bef0/251, _cftog6bff0/176, _shift6c170/43 and _fptostr71c30/129.
No original extent changes. Preserve the five existing matched callback/adapters.

Read-only Ghidra get_program_info precedes disassembly/xrefs of all five routines,
the record producer71cc0 and overlap-copy callee71df0 (build/crt-float-builders-
ghidra.json/.log). Independent original instructions, caller contexts and record/
data checks are saved under build/crt-float-builders-*. Existing decorated inventory
names become actual C spellings. Redundant __cftoe/__cftof/__cftog address bindings
are removed only after confirming the same verified VAs. No host formatter is used.

## Record and state

The producer at471cc0 accepts8 payload bytes by value, passes their address to
471d30, invokes digit conversion4747d0 and constructs the16-byte record at525d68:
DWORD sign at0, decimal point at4, status at8, mantissa pointer at12. Its stores
at525d68/6c/70/74 authenticate every field. Model the incoming two-DWORD binary64 layout explicitly. The retained by-value
double call compiles to two DWORD loads/pushes, without x87 loading, rounding or
NaN canonicalization. Assert payload8 with low/high offsets0/4 and record16 with
offsets0/4/8/12. No producer
record backing is duplicated; _fltout remains external work at authenticated471cc0.

Existing mode4bbc40 and locale decimal byte4bc588 are reused. Recover general
record pointer525c20 as loader-zero BSS, exponent4bbc44 as initialized DWORD0,
rounded4bbc48 as initialized byte0. Preserve observed live pointer/exponent reads
with volatile state and publish the rounded byte while retaining its local result.
The producer's mantissa text and status semantics remain the producer's concern.

## Builders

_cftoe normal mode obtains the digit record and calls _fptostr for precision+1,
leaving room for sign and a decimal byte only for positive precision. General
mode reuses the saved record and shifts existing text by(precision>0). Emit minus
only for sign exactly'-'. For positive precision move the first digit left and
insert the current decimal byte. Copy six bytes of e+000 including NUL at the
native precision/mode-dependent position, then reload mode to locate the exponent
marker. Uppercase changes only e to E. For nonzero original mantissa, decimal
point-1 determines exponent; negative gets minus, magnitude is split into signed
hundreds/tens/ones using the original thresholds. Return the original buffer.
Do not clamp precision, exponent, malformed digits or output-buffer bounds.

_cftof normal mode requests precision+decimal-point rounded digits; general mode
reuses saved digits and, when exponent equals precision, writes0/NUL at the native
position. Emit sign, insert a leading0 for nonpositive decimal point, otherwise
advance to that point. Positive precision inserts decimal byte. Negative point
requires leading fraction zeroes: full negated point in general mode, min of that
and precision otherwise. Shift existing text, then intrinsic-fill ASCII0. Preserve
repeated record reads, original write order and unchecked arithmetic. Return buffer.

_cftog obtains/publishes a record, saves initial point-1, rounds precision digits
after sign offset, then compares the updated point-1 with the saved exponent.
Publish that rounded flag, reread the point through its captured address and
publish new exponent. Use fixed iff exponent>=-4 and exponent<precision. If fixed
and rounded, postincrement-scan to NUL and remove the byte at cursor-2, then call
_cftof_g; otherwise call _cftoe_g with unchanged precision/uppercase. Do not
normalize precision or clear persistent pointer/exponent/rounded state on exit.

## Support behavior

_shift returns without reading the string for distance0. Otherwise call native
memmove471df0 for strlen(buffer)+1 bytes, destination buffer+signed distance.
The authenticated callee checks overlap and copies backward where required;
its cdecl3-argument stack contract and destination return are visible in code.
No forward-only memcpy substitute is introduced.

_fptostr captures mantissa, writes a leading0 guard, then emits exactly positive
count bytes from mantissa, padding with ASCII0 once the mantissa NUL is reached.
Write NUL at cursor. Nonnegative final count and next signed char>='5' cause
rounding: walk backward over9, replacing with0, then increment stopped byte.
If the guard became1, increment the record's decimal point and retain it;
otherwise use the native intrinsic strcpy from buffer+1 to buffer, including NUL.
That forward copy deliberately overlaps, matching the original algorithm rather
than modernizing its C-library precondition. Negative count suppresses rounding.
No new length/error/overflow validation is added.

All prior matches, original bugs and width/layout assertions remain protected.
No padding, copied instructions, assembly, range trimming or comparator changes.
Digit generation, missing CRT/game bodies, Lisa mapping, production link/layout
and exact executable equality remain unfinished.


## Current comparisons and declared limitations

All15 initial read-only Ghidra requests succeed. Independent inventory-range
caller decoding records17 direct call sites across the declared routines and
record/overlap-copy dependencies. Producer stores authenticate the complete record;
no source record at525d68 or digit-generation behavior is fabricated in this batch.

Complete-unit build/matching/33978ac14e0e4330ba7efb3fea1f64fd/comparison.json
records _cftof251-byte and _shift43-byte relocation-aware matches. _cftoe has its
full310 bytes with2 differing ADD operands at offsetsb5/b7: native adds cursor
then precision to the mode-dependent offset, rebuilt adds precision then cursor.
_cftog is175 versus original176 with value/buffer register allocation and remaining
scheduling/operand differences; the native EBP-based input load needs a zero
member displacement absent from the corresponding rebuilt ESI access. _fptostr
has its full129 bytes with8 differing argument-load/prologue/scheduling bytes.
These three remain DIFFERENT and unfinished; no prefix matching or padding fixes
an extent, and commutative ADDs are not normalized away.

Initial two-DWORD-struct argument passing reverses the native load/register order;
using the actual by-value double call produces the native copies without any
x87 instructions, recovering _cftof's six remaining bytes and improving _cftoe.
Capturing the general-mode shift pointer before passing distance, and retaining
native expression grouping, reduces _cftoe40 to2 differing bytes. A separate
exponent cursor gives307 bytes and is discarded. _cftog initially emits194/195
bytes through excess volatile global reads. Capture the actual returned record,
reload the published pointer once, and retain the computed new exponent locally
through its publication/branch, as the original does; this yields175 bytes while
preserving required live global and record reads. Initializing its digit cursor
early or expressing the offset as an addition makes no further byte improvement.
Moving the rounder's mantissa initialization first gives134 bytes and is discarded;
removing redundant pointer locals returns129 bytes but not the native prologue.
The five established callback/adapters remain protected in their complete unit.

The actual compiler literal ??_C@_05OFLO@e?$CL000?$AA@ contains exactly6 original
bytes e+000/NUL and has no relocations. Only after checking the complete object
constant and original47b038 data is its correspondence added. The initialized-data
audit checks11 bytes (literal6, exponent4, rounded1). The common-symbol pointer
has size4 in the COFF symbol table; its original525c20 backing lies past the PE
section's raw end and within its virtual tail, establishing loader-zero BSS.
Do not mistake the COFF COMMON symbol for initialized bytes or invent raw storage.
A retained data report documents both initialized and loader-zero evidence.

Full-queue and staged gates must preserve all254 HEAD matches and record the
current actual states, refreshing authoritative DB/SQL/inventory and both
dashboards. Original executable layout and native game release checks stay open.

## Scientific-formatter follow-up

The remaining two6BDB0 ADD operands are recovered by explicit32-bit cursor-address
addition before the precision offset; see windows_crt_float_format_refinement.md.
The complete310-byte function now compares as a relocation-aware match. Earlier
trial limitations above remain historical; fixed/general and rounder evidence
is not replaced by this new result. The other two differing formatter bodies
remain unfinished, and no executable equality claim follows.

## Rounder initialization-order follow-up

The complete129-byte _fptostr now matches with ordinary C: separate its existing
pointer declarations from initialization and assign mantissa before cursor. No
extra record alias, volatile read or assembly remains. See
windows_crt_fptostr_order_matching.md for66 complete-TU candidates,958 fresh paired
states,792 independent decimal-output/record oracles and the native link limit.
All14 sibling tuples and data are preserved. Earlier eight-byte rounder
limitations above are historical; the general formatter and executable equality
remain unfinished.

## General formatter follow-up

The complete176-byte _cftog now matches through a documented symbolic register/
publication-order assembly exception after48 failed complete-TU C trials. The
other14 function tuples and data are preserved; all15 formatter-unit functions
now match. See windows_crt_general_formatter_matching.md for372 fresh entry/
continuation component states,324 independent output/publication oracles and the
explicit upstream-digit-generation/common-memmove/native-link limits. Earlier
175-versus176 general formatter limitations above are historical. This completes
this unit's current function comparisons, not original executable reconstruction.
