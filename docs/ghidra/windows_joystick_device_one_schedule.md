# Joystick initialization register and x87 schedule

Owner: complete decomp/src/joystick.c. Authenticated standard IGN_WIN.EXE SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
RVA596A0/885, original body SHA256
`511253aa7f271bccc68dd5d54bd9f370b1b10d579a0f405d20e716af3806ad15`.
Original source filename remains unknown. Polling59A20/775 and shutdown59D30/3
are protected complete functions in the same translation unit.

Identity-first discard-only Ghidra reads in
/tmp/ignition-joystick-device-one-evidence.json cover the complete initializer,
poller,655-byte Game_InitResources caller,caller windows and the200/100 numeric
span. Independent local PE reads authenticate all2,523 returned bytes. The
existing original imports, typed device/capability/position/calibration storage,
field assertions and numeric data definitions remain unchanged.

The previous complete885-byte C producer differs in45 bytes starting at+20D,
after the second successful capability query. Its first525 bytes agree. The
later x87 sequence resynchronizes at+24A. Native ECX is cleared at entry to the
success path, EDX carries maximum buttons, EBX caches X maximum and EAX caches
X minimum. Enabled/present publication precedes the first unsigned-endpoint
scratch stores. C's maximum-button load uses ECX, delays its clear, and chooses
EDX for the X maximum, with earlier low-word scratch publication.

Twelve full-unit query-specific type/lifetime forms retain double or32-bit
unsigned X maxima or try a64-bit integer. Twenty-six further forms cover
code-free sequencing barriers, maximum-button locals, explicit minimum captures
and named zero values. The32-bit forms reach40 differing bytes; none matches.
A64-bit maximum requires893 bytes. The source does not adopt narrower endpoint
precision, an extra frame, a changed API, an altered range or a partial-prefix
comparison.

The documented symbolic assembly exception preserves the complete integer,
register and x87 schedule. Size/field/stride constants derive from the existing
checked C/SDK types. One eight-byte scratch slot receives each unsigned endpoint
as low DWORD plus zero high DWORD before signed64-bit FILD. It retains interleaved
next-axis loads, exact FSUBP/FDIVR/binary64-store order, partial publications,
shared API output and the cached WinMM entry. All twelve divides still reference
the named200.0 span. The two success paths retain distinct read/store orders.

Both position-size stores precede record initialization. Each record's six axis
WORDs and POV WORD are cleared separately; the button REP STOSD inherits DF, and
the loop's conditional branch consumes flags set before those stores. Reserved
fields and failed-device calibration data remain untouched. Device zero's enabled
flag is set unconditionally at the end. Incoming x87 state, zero/inverted ranges,
unchecked endpoints and API failures receive no repair.

The first producer used register-first device-array addressing. VC4.2 accepted
it but omitted EDX, producing876 bytes and the wrong addresses. Four equivalent
symbol-first/indexed forms instead produce the same complete885-byte matching
body; two OFFSET-in-address forms are rejected. The adopted source uses checked
symbol-first addressing. No byte initializer, emit directive, added padding,
original-code patch, new callee/address or weakened comparison is involved.

Trials, complete source copies, commands, source/object hashes and compiler logs
remain in build/joystick-device-one-trials, build/joystick-schedule-trials,
build/joystick-native-schedule and build/joystick-address-trials. Whole-project
completion, original frame metadata, linked operands, preservation, tests,
exports and the actual-index gate are required separately. A relocation-aware
function match does not certify original absolute layout, native connected-device
acceptance, unmasked exception behavior or exact executable equality.

## Original frame metadata and verification boundary

The native prologue reserves8 bytes, loads the position cursor, and saves EBX,
ESI and EDI in its first11 bytes. Its single epilogue restores EDI, publishes
device-zero enabled1, restores ESI/EBX, releases8 bytes and returns. These decoded
instructions derive the native FPO fields:885 code bytes,two local DWORDs,zero
argument words,three saved registers and prologue length11 (packed flags779).
The original FPO row must agree with this derivation.

The naked compiler producer supplies a zero-frame placeholder. On a link-only
object copy, tools/joystick_init_frame.py changes only that checked debug record;
all code/data payloads, symbols and relocations remain intact. The complete885
bytes and every referenced operand must match before frame binding. Existing
code-order completion/staged checks require the proof, and the actual production
link's debug verifier checks the resulting row at the real linked address.

The focused production build matches the initializer885,poller775 and shutdown3
complete regions. Seven adversarial frame tests cover wrong stack allocation,
register saves/restores, field addresses, premature return, extent, placeholders,
relocation kinds and forged native FPO fields. Original global types, storage,
layout assertions, compiler options and address correspondences remain unchanged.
Full-project preservation and linking remain separate required checks; native
whole-game execution and exact executable equality are still unfinished.
