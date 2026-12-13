# Windows extended-format binary conversion

Scope: RVAs 71640, 716b0, 71720, 717d0, 717f0, 71800, 71820,
718d0, 71aa0, 71ac0 and 73e20, owned by the complete direct translation
unit `decomp/src/crt_float_convert.c`. Historical filenames and unit boundaries
remain unknown. No existing production unit is split.

Evidence is the authenticated Windows target, complete original instructions in
`build/crt-float-convert-complete-original.txt`, direct inventoried callers in
`build/crt-float-convert-complete-callers.json`, and read-only Ghidra inspection in
`build/crt-float-convert-ghidra.json` (get_program_info first; all twenty function
and caller queries succeeded). The carry dependency is separately inspected in
`build/crt-float-convert-add-ghidra.json`.

The input is twelve bytes: a low guard WORD at offset 0, low/high significand
DWORDs at offsets 2/6, and sign/exponent WORD at offset 10. The private three-word
mantissa runs most significant word first. Header assertions preserve that packed
input layout. Integer signed division/remainder and unchecked index/shift inputs
follow the original; these helpers are not generalized safe arithmetic APIs.

The read-only six-int descriptors at VA 4bc698 and 4bc6b0 are respectively
(1024, -1023, 53, 11, 64, 1023) and (128, -127, 24, 8, 32, 127): upper exponent,
lower exponent, precision, shift, bit width, and exponent bias. Complete 24-byte
initializers must agree before their global symbol correspondences are accepted.
The wrappers at 471aa0/471ac0 push these descriptor addresses and call 4718d0.
Their former explicit callee correspondences are replaced by actual source definitions
at the same authenticated addresses.

ZeroTail excludes the selected bit; RoundMan calls it with bit+1, so that additional
bit is also excluded from the sticky decision. The original retains the guard bit
until a later shift and does not implement a conventional ties-to-even test.
The converter flushes extended denormals to signed zero (status 2), maps overflow
including extended NaNs to signed infinity (status 1), and returns status 0 for
normal output or signed zero. The underflow path restores the unrounded mantissa,
shifts and rounds again, ignoring that second carry. CopyMan copies forward even
for overlap. The carry helper tests both input operands against the modulo sum.
These behaviors and the absence of input validation are intentional reconstructions.

This is source/object reconstruction. A relocation-aware complete function match
is not exact executable equality; production linking and final layout remain open.

## Focused result and validation

The complete production unit builds with pinned VC4.2. Focused report
`build/matching/5b2984a72d974f44b4bb828ab8399196/comparison.json` records five
relocation-aware matches: ZeroTail (100 bytes), Increment (99), IsZero (29),
and the double/single wrappers (24 each), totaling 276 bytes. Six routines remain
unfinished: RoundMan is 155 versus 172 bytes; CopyMan has five operand bytes
remaining in its complete 29-byte extent; ClearMan has five operand bytes in 15;
ShiftMan is 171 versus 173; the core is 459 bytes with 84 instruction/operand
byte differences; AddWord is 35 bytes with four compare/branch operand differences.
No original extent, comparison rule, assertion or executable byte is altered.
Source expression/declaration and pointer-loop probes did not improve the match
count; the retained implementation uses clear integer operations and forward copy.

`build/crt-float-convert-data-check.json` verifies both complete 24-byte read-only
initializers with no relocations. `build/crt-float-convert-native/result.json`
records 19,384 conversions over 9,692 boundary/random extended values against an
independent Python arbitrary-width integer model. The actual complete production
object is linked without default CRT or substitute helpers to a Kernel32-only
driver and executed under Wine. Both output bits and status codes agree; the
single conversion also preserves the untouched high output DWORD. This validates
observed integer behavior, not byte equality for differing routines or original
binary differential execution. There is no new assembly exception.

## Helper refinement campaign

The follow-up scope covers the same complete unit and all eleven RVAs, preserving
its five established matches. Authenticated helper instructions and callers remain
in the complete evidence files above. ClearMan's three increasing stores are also
produced naturally by a three-word zeroing loop; explicit store chains used a
different pair of registers. Processor candidates are tested only on the complete
unit, with no per-function extraction, pragma or assertion change. Any retained
profile must preserve every established match; these experiments do not identify
the historical build flags.

The retained refinement uses the packed `CrtExtendedFields` input type directly
in the private core, with explicit casts confined to its two opaque public adapters.
Its exponent/sign temporaries use signed/unsigned 32-bit long storage, consistent
with the native integer operations and the asserted mantissa word width. The
core remains 459 bytes; differences fall from 84 to 73, so it is still unfinished.
The public adapter bodies and the other established matches remain unchanged.
ClearMan now matches all 15 bytes through its three-word loop. Five routines in
this family remain different. No new CPU override is retained: `/G3` gave the
same six matches, `/G4` added none, and `/G5` regressed ZeroTail and IsZero.
Alternative carry predicates and copy/round loop forms added no matches and
were discarded. The original descriptor contents and all layout assertions remain.

Native refinement checks are retained separately in
`build/crt-float-refine-native/result.json`: 19,384 ordinary conversions and
19,384 conversions with overlapping input/output storage, against the same
independent arbitrary-width integer oracle. The checks compare both result bits
and statuses and preserve untouched output/input words. This continues to validate
behavior only; it does not certify any of the five differing functions.

## Complete mantissa-copy match

The follow-up at RVA717D0 uses explicit read/write cursors and a three-word
countdown loop in the same complete production unit. Its full29-byte COMDAT now
agrees with the authenticated original, SHA256
`3adc4434d02965acde199758af61f18752c7a403b98c44d033a139eb6232aa8e`.
There are no function relocations, skipped regions, compiler overrides or assembly
exceptions. Forward DWORD copying, including overlap propagation, is preserved.
The caller at471960 saves the mantissa before rounding;4719B7 restores it in the
underflow path. Both original call operands are authenticated. Fresh read-only
program identity, instructions and xrefs are retained in
`build/crt-mantissa-register-next-ghidra.json`.

`build/crt-mantissa-copy-trials-next.json` records the two rejected direct-pointer
forms and the retained cursor form. Seven further declaration/loop trials in
`build/crt-mantissa-copy-stability-next.json` found no form that both matched the
copy helper and retained every other code byte. The retained readable C body also
changes compiler scheduling in ShiftMantissaRight (171 to172 bytes, original173)
and reverses one equivalent compare/branch pair in ConvertExtendedCore
(459 bytes, original459). Those two bodies were not edited and remain different.
All eight other functions in the unit, its48 descriptor bytes, relocations and
COMMON extents are unchanged. This is seven established matches in the family;
the round, shift, core and add helpers remain unfinished. Nine carry-predicate
trials in `build/crt-mantissa-add-trials-next.json` added no matches and were
restored. The full comparison continues to include every original byte.

Fresh native validation in `build/crt-mantissa-copy-native-next/result.json`
executes the complete current unit with the pinned compiler/linker and no default
CRT or substitute helpers. All38,768 conversions pass the independent integer
model:19,384 ordinary and19,384 overlapping input/output conversions. The native
check covers the changed scheduling in the two differing helpers; it does not
claim their instruction equality or native complete-game certification. The batch
material audit additionally checks all other complete production units and all
unaffected local functions against the pre-batch objects.

## Complete rounding and right-shift follow-up

The subsequent windows_crt_mantissa_round_shift_matching.md batch recovers the
entire172-byte rounder71720 and173-byte right shift71820 through documented
symbolic schedule exceptions after64/128 complete-TU C trials. All eight previously
matched owner functions and the still-differing459-byte core remain unchanged.
All48 descriptor bytes and every header/layout assertion are preserved. Fresh
complete-unit native validation executes38768 conversions and51072 direct
operations, with469004 checks and actual linked172/173-byte body comparisons.
Fresh7368 paired states include7168 independent integer oracles and76 faults.
Ten of eleven owner functions now match; the core and executable equality remain
unfinished. Earlier differing round/shift claims above are historical.

## Complete format-directed conversion core

The subsequent windows_crt_extended_core_matching.md batch recovers all459 bytes
of core718D0 through a documented symbolic ordered-read/register/restore exception
after236 complete-TU C trials. All eleven owner functions now match, totaling1159
code bytes, with the other ten function tuples and48 readonly descriptor bytes
unchanged. Fresh3680 paired states include3584 independent conversion oracles,
2688 aliases,24 unsupported widths and68 faults; every one of the157 original
core instruction starts is reached. The actual nine-function source closure runs
without substitute helpers or original-code fallback. Fresh native execution passes
38768 real conversions and51072 direct operations/469004 checks, verifying all11
complete actual linked bodies. This supersedes the prior differing-core status;
production game linking/layout and exact executable equality remain unfinished.
