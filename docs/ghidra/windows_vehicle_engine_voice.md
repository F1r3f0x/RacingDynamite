# Vehicle engine and optional ghost voices

Race owns the complete1649-byte RVA452C0, called without arguments at442116.
The source remains in the complete existing race translation unit; original
filename is unknown. Identity-first read-only evidence is retained in
build/engine-voice-ghidra.json and build/engine-voice-data-ghidra.json.
The target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The Ghidra decompiler's inherited DEV-006 comment is historical analysis, not
original instruction evidence; no such protection or extension is reconstructed.

Six original readonly operands at47ACC0/47ACD0/47ACD8/47ACE0/47ACF0/47ACF8
are numeric C initializers. No storage or address is inferred for intervening
gaps. Existing racer curves, cinematic cameras, ghost descriptor, optional voice
handle and actual audio resolver retain their canonical owners.

Scoped assembly preserves the original paired live x87 operands, FABS/square
order, binary64 spill points, raw zero-bit tests and C0/unordered comparisons.
C expressions cannot specify that hardware evaluation/status contract; this
uses the same original-operand exception as the existing spatial-sound code.
It is not a copied instruction body, data-byte directive, new private callee or
substitute voice model. Integer control, curve indexing and voice updates are C.

## Recovered behavior and canonical state

The cached active racer uses the original0x484C stride. Only flags+354/+358/+35C
suppress engine voices; +270 is not an additional gate. Suppression clears the
volumes of handles+650 and+654 without overwriting their frequencies. The second
handle follows freshly loaded active-index and racer-base state.

The normal listener is the leading racer or a cinematic camera. Timer NaNs take
the leading-racer path. Initial X/Z subtraction order and binary64 spills match
the original. Nonzero absolute coordinate pairs are scaled by0.8 and spilled
again. Their squares are accumulated in extended precision, converted by the
real _ftol, and the signed low DWORD feeds the square root. Thus squared-distance
and RPM conversions retain low-word wrap behavior, not a wider or clamped fix.
The floating attenuation is (1500 - sqrt(signed_sum))*0.0006666666666666666,
rounded to binary64, with a lower-zero clamp that leaves unordered values alone.
A zero sum yields exactly1. Split-screen mode0 takes a maximum with a second
listener, using both coordinates without the0.8 scaling or intermediate spills.
Its zero branch retains the original integer quotient and FILD/store lifetime.

The converted racer RPM at+288 is doubled modulo32 bits and signed-clamped to
1..199. Four original signed-byte curve offsets are+658/+71F/+7E8/+8AF. The
volume rows deliberately start one byte before the nominal next200-byte row;
no alignment repair is made. Pitch is signed_byte*600+20000. Volume is the signed
byte times the floating attenuation times650, converted through _ftol with no
new upper/lower clamp. Negative frequency/volume and volume above65536 remain
possible. The curve bytes stay in existing racer storage; no curve allocation,
capacity extension or DEV-006 behavior is added.

The first pitch read uses the initial cached racer offset with a fresh base,
while its handle comes from the cached racer. Subsequent amplitude, second pitch
and second handle reads follow the original live reloads. Frequency precedes
volume on each successfully resolved actual SoundVoice. NULL, stale and disabled
audio states preserve the native read/skip behavior.

Optional ghost processing requires ordering flag553068==1 and game mode527F6C==2.
It reselects the active racer and applies the same three disable flags. Ghost
coordinates are signed DWORDs at+4/+C of the existing descriptor525E40. The
optional cinematic path deliberately omits the main path's camera-angle3 and
racer+604 exclusions. Ghost distance is not scaled by0.8, and its second listener
runs for split-screen1 even when the main path's split mode is nonzero. The
optional voice603AD8 receives attenuation*35000 without a frequency write.
The disabled path resolves and zeroes that same optional handle twice, with a
fresh handle read each time. That duplication is preserved.

The original caller442116 follows the surface-voice call442111. Its next two
instructions load ECX and overwrite EAX from game globals, establishing that
this function's incidental EAX is ignored. FPO and terminal RET agree with the
zero-argument cdecl interface. The control parent remains unsourced.

## Compiler and component checks

The new opt-in header follows all established definitions. It reuses the
canonical optional-voice declaration from race_sound_init.h; adding that include
resolves the initial VC++4.2 undeclared-identifier failure without duplicating
storage or altering shared headers. Source remains vintage C with scoped
hardware-operation blocks and complete translation-unit builds.

Initial focused build883185a145594e27aaba6f84237c2dad emits1686 bytes versus1649
original. Recovering the original scratch aliases reduces its local frame from
0x30 to0x20 bytes (original0x10); two explicit optional lookups restore the
original seven static resolver call sites. The retained body is1705 bytes,
recorded by build/engine-voice-focus.path and engine-voice-frame-trials.json.
All three shape trials pass the same424 component cases. The larger retained
body follows the authenticated lifetimes and duplicate-call structure; it is
not presented as an instruction match. The whole range remains unfinished; no padding, slice or relaxed
comparison is used. All60 previous race instruction bodies remain unchanged.
The source's six new readonly scalars add48 bytes:5428 becomes5476. Existing
named readonly bytes and the244-byte private numeric group retain their contents;
private record offsets move by48 and only their compiler-generated names change.
Mutable data remains3244 bytes, COMMON records and all prior assertions remain.

/tmp/probe-engine-voice.py binds three actual functions in the complete race,
audio and float-to-integer units. The original and actual source engine run424
paired cases, including13 faults. All ordered game/audio accesses, fault prefixes,
fixture data, conversion/resolution call counts, balanced cdecl returns and
nonvolatile registers agree. Measured x87 control/status/tag words and all eight
register values agree in every case. Full general processor states differ in193
cases; neither equal behavioral outputs nor equal states in the other cases
establish instruction equality.

353 cases also pass independent arithmetic and voice-byte oracles. That model
uses rational binary64/extended rounding and integer square-root midpoint tests,
with signed low-DWORD conversion and exact signed curve-byte expectations. It
checks frequencies, unconstrained volumes and independent callee counts. The
oracle excludes masked negative-square-root results; those remain in the paired
checks rather than being converted to oracle successes.

Coverage includes all three active indices, both listener modes, angle3 and+604
exceptions, exact and NaN timer gates, all disable flags including ignored+270,
ordering/game-mode values, signed curve extremes and row offsets, RPM clamps
and doubling overflow, distant squared-distance wrapping, optional-coordinate
extremes, six masked x87 controls and three-deep incoming FP stacks. NULL/stale
handles, shared engine/optional voices, guarded racer/listener/camera/coefficient/
ghost/audio/curve accesses and protected voice writes retain partial effects.
Guarded listener-Z and ghost-Z reads verify live paired operands at faults.
Injected active/base/ordering/optional-handle changes occur at real callee entry;
the actual resolver still executes, without a successful service model or a
substitute global. Source execution is forbidden in the original image, whose
executable sections are cleared. There is no original instruction fallback.

## Remaining work and batch gates

All495 established matches must survive the full99-unit build and normal
actual-index staged gate. Required validation also includes163 tests, fidelity
and tracking audits, consistent exports, original-code/data/caller and component
material checks, and a fresh production-link diagnostic. Database, SQL, inventory
and both dashboards are exported from that one current recorded comparison.
Expected reconstructed count is998; the new different function adds no claimed
match and resolves no Lisa perspective-region blocker. The engine body, surface
body, remaining control/powertrain parents, final link/layout, unmasked native
exception delivery, audio-device behavior and exact executable equality remain
unfinished.

## Integer scratch and hardware predicate refinement

Follow-up scope is the existing452C0 function and race_engine_voice.h. Fresh
identity-first inspection in build/engine-integer-scratch-ghidra.json authenticates
all458 instructions again, including the DWORD writes/FILDs at45444/455A9/45641/
45877 and the original AX-based predicate branches. Original ranges and addresses
are unchanged. The private double union gains a signed integer member at offset0;
an additional assertion fixes its four-byte width without removing any existing
size, field or layout assertion.

The integer converted-distance and amplitude operands now use the low DWORD of
the first FP scratch slot. Ordinary C temporaries remain in registers when possible;
only the FILD input is stored into that evidenced union view. The original uses
the same slot after its floating coordinate lifetime ends. The zero quotient,
partial DWORD overwrite and later binary64 factor overwrite remain distinct.

Timer, clamp and maximum predicates keep FNSTSW status in AX and branch directly
on the original AH masks, rather than creating an extra C status local. Scoped
symbolic assembler branches name real C/local labels and retain complete blocks;
no instruction bytes, padding or new callees are emitted. The maximum copies both
integer words in the original read/write order, including unordered cases.
The original hardware-operation exception above covers these status and lifetime
operations; public interfaces, compiler flags and comparison rules are unchanged.

The retained complete body is1640 bytes versus1649 original, down from1705.
An intermediate integer-view candidate was1689; removing the status spill gave
1647, and the integer-layout assertion changed VC++4.2's complete-unit allocation
to1640. A register annotation gave no further improvement and was removed.
Equal or near-equal extent lengths are not matches. This function remains different.

The source now reserves0x14 local bytes and saves three general registers; the
original reserves0x10 and saves four. Both have32 bytes of active frame depth.
The source still spills its cached racer pointer where the original saves EBP;
those saved-register/encoding differences are unfinished. Crucially, both FP
scratch slots now occupy the original absolute caller-stack locations, at
incoming ESP-16 and ESP-8. Their complete16-byte ordered access trace and final
contents agree across the new component suite.

/tmp/probe-engine-integer-scratch.py runs428 original/source pairs, with13 faults
and357 independent arithmetic/voice oracles. It checks the original424 cases plus
four ghost-descriptor coordinates aliased to the FP scratch words. Both full game/
audio access traces and all16 scratch bytes are checked, with actual conversion
and voice callees. Measured x87 control/status/tag/register state agrees in every
case. Full general processor states differ in all428 cases; normal cdecl balance
and nonvolatile preservation agree. There are still no successful service models
or original instruction fallbacks.

Fresh negative controls run the previous committed actual-index object
8b51c6c0ea92423e9f85d1128e75914a. The scratch-trace control fails at case0. A second
control excludes scratch tracing and passes the old424 cases, then fails case424:
a ghost coordinate reads the native final amplitude scratch value, giving original
optional volume32013 versus old-source35000. The new source gives32013, also
checked by the independent rational model. The receipt
engine-scratch-negative-alias.json binds that concrete mismatch to the old object
hash. This is a recovered alias behavior, not a native audio/game certification.

Fresh full completion and the actual-index gate must preserve all495 established
matches and all60 other race instruction bodies. Initialized data, all existing
address correspondences, COMMON records and unrelated units must be unchanged.
Counts remain998 reconstructed,495 relocation matches,502 differences and the
single Lisa perspective-region blocker unless current reports prove otherwise.
Database and both dashboards are regenerated from the current full comparison;
final production linking and exact executable equality remain unachieved.

The four specialized alias oracles also model the second listener's fresh reads
of the now-overwritten coordinate words. In the low-word split-screen case the
new signed square sum is negative; the native C0 maximum copies the unordered
factor and the final masked _ftol produces low DWORD0. These four cases extend
the ordinary353-case oracle above, whose negative-square-root cases remain
excluded. No oracle is counted merely because original/source outputs agree.
