# Lap-time formatter matching and shared output backing

Existing owners menu:RVA C520/114 and race:RVA407C0/114. The menu formatter now
has a complete114-byte ordinary-C match. Race improves115 to114 bytes but remains
**different at30 bytes**, starting+29:the default CPU schedule uses FLD/FISUB
where the original uses FILD/FSUBR. This is unfinished reconstruction. No assembly,
compiler-profile change,extent change or comparison exception is installed.

## Authenticated operands,callees and callers

Identity-first discard-only project-local Ghidra reads both complete roots,the
real39-byte _ftol and103-byte sprintf,all complete inventoried callers,and the
numeric/text operands. Additional inspection covers65-byte write_char,49-byte
write_multi_char,55-byte write_string and the whole2466-byte _output dependency.
Every read is independently bound to Windows target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The menu root SHA256 is
09b51ec9aefb46c6d20475cd6144de391bffad931ce91ae04d01481771488edc;
race is0295aae8369dec1c192a03d37cfb36df4a5f64b36e424048377ac392ae904d81.
Decoded complete inventory regions identify10 direct calls across callers
C1E0,38A60 and3EF30. Ghidra entry xrefs and full caller chunks are retained.
Whole-file address patterns are presence checks,not a proof about computed calls.

Original FMUL operands at+04/+44 identify menu binary64 factors479278/479280
and race47A950/47A958. Both pairs are the nearest binary64 value of1/60
(little-endian111111111111913F) and100.0(0000000000005940). Their actual immutable
compiled cells remain byte-identical:menu$T28899 at readonly offset1328,
$T28900 at1336;race$T30049 at7680,$T30051 at7688. Original PUSH+55 names49210C,
the15-byte NUL-terminated "%.2d:%.2d:%.2d";both complete source owners retain the
same compiler COMDAT identity
??_C@_0P@NJAB@?$CF?42d?3?$CF?42d?3?$CF?42d?$AA@ and all15 bytes.
PUSH+5A and MOV EAX+67 bind menu output4BFB30 and race output4CD888. These seven
operand-backed correspondences add no numeric/string initializer or new storage.

## C schedule and original behavior

Compute minutes using the actual binary64 minute factor,truncate through the real
signed64 _ftol and use its low32 result. Only minutes>99 clamps. Convert whole
seconds through _ftol,compute the wrapped seconds-within-minute work value before
the final conversion,and reuse the integer conversion slot for hundredths. The
existing scalar literals and sprintf call remain. Locals are renamed converted
and seconds_part to reflect their work roles. No corrected division,negative
normalization,lower bound,round-to-nearest conversion or output guard is added.
The native text includes the original precision-two signed integer behavior.

Three extra-local expression forms recover114-byte bodies but regress two bytes
of the established Menu_DrawNotifications SIB encoding;they are rejected. Reusing
the three existing local slots preserves all earlier bodies. Long-double casts,
seven expression/qualifier/pragma forms and five additional floating work-value
forms do not recover race's original FILD/FSUBR schedule. Barrier/volatile/reverse
forms can add bytes or use another frame and are rejected. Menu keeps its already
qualified /G5 setting;race keeps the default. All old public headers,assertions,
code-order entries and original assets remain.

## Canonical zero storage

Both output addresses lie in the authenticated original writable virtual-zero
region. Their existing volatile char[32] and char[16] views become exact typed
externs at canonical labels702/703. These source sizes are retained views,not
new claims about original allocation capacities. The701 previous labels and the
complete1634848-byte numeric zero producer remain unchanged. Only duplicate zeros
are removed:32 bytes at old menu writable offset3576,and16 at race offset24.
Most subsequent fields rebase by those amounts. The two race leader words
additionally consume four bytes of obsolete pre-array alignment:old40/44 become
20/24. Both remain zero and four bytes apart;the existing original addresses
4949A4/4949A8 have that same relation. No alignment or allocation bound is guessed.
No header or initializer assertion is removed. The normal zero-region gate rejects duplicate backing.

This restores the output starts and relationships to neighboring original state,
including race palette view4CD8A8 at output+32. It does not certify final absolute
placement. All1106 other complete code bodies and targets remain;465 earlier
non-debug noncode contributions are unchanged and two lose exactly those48 zeros.
No readonly numeric/text byte changes. Public fields retain their audited offsets modulo the removed spans and the
explicit alignment rebase;both old buffers now have one backing.

## Native validation scope

A separately compiled observer links every real production object and import.
An independent exact-Fraction generator rounds x87 arithmetic at24/53/64
significand bits in all four rounding modes,uses signed64 truncation/indefinite
results and signed low32 work values,and generates precision-two integer text.
Its128 raw binary64 inputs include signed zero,subnormals,normal minima/maxima,
minute/clamp/centisecond neighbors,negative times,32/64-bit boundaries,NaNs and
infinities.1536 input/control oracles run through each formatter at two incoming
x87 stack depths:6144 normal calls. Allocating/stdio paths use DF clear.

Hardware observations check all18432 actual _ftol return pairs,entry/return
control word and stack depth,all6144 sprintf argument lists,unchanged input bits,
physical caller stack and the shared format pointer. Both output pointers,text,
terminators,untouched surrounding bytes and four preserved registers are checked.
A68-byte observation window is fixture storage observation,not a capacity guard.
The maximum expected text is20 bytes;240 race calls write beyond its retained
16-byte view. The complete surrounding window is checked and restored before the
next case;the real source formatter and CRT perform every write.

Six terminal faults cover the first FLD argument read at each actual root with
both DF states,and readonly output at the matched write_char+13 byte store.
The former check original entry PC,physical stack,registers,CW,DF and no output
publication. The latter check three real conversions,sprintf publication,actual
FILE fields,counter decrement and unchanged first output byte. They do not claim
that the source _output frame matches its different2466-byte original. The real
_output producer remains2442 bytes and different;no helper is substituted.

These required observations supplement16808219 prior normal cases and97 terminal
scenarios,for totals16814363 and103. All304 tests,fidelity,DB/export audits,the
fresh full queue and normal actual-index regression gate must pass. Source links
retain/verify all1108 bodies,121 code owners,four numeric producers,five code-free
metadata objects and114 original imports. All previous relative-layout groups
remain checked;703 canonical zero labels replace the former701.

Full completion records809 relocation-aware matches(+1),296 differences(-1),
zero blockers and25 unreviewed candidates. Unique matched bytes rise114 to191231.
SQLite history is append-only;SQL/JSON and both dashboards derive from one current
snapshot. Race's30 differing bytes,_output,memmove373/334,matrix11 bytes,
primitive-list645/646,other unsourced/different code and metadata,original absolute
layout,two clean identical builds,native game acceptance and exact executable
equality remain unfinished. Finite/NaN masked-control text observations are not
unmasked exception-delivery or full machine-state equivalence claims for race.
