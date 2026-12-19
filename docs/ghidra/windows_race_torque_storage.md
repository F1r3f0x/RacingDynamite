# Race torque storage ownership

Race owns the mutable torque view at VA0054F9F0. This batch changes data ownership
used by RVA44E20, with original producer RVA1D190 and row builder RVA11DC0;
RVA42670 is the next unsourced consumer. Neither producer nor powertrain is
claimed reconstructed by this data recovery.

## Authenticated extent

Identity-first read-only Ghidra evidence in build/powertrain-producer-ghidra.json
and build/torque-builder-ghidra.json binds SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The latter contains all236 instructions/734 bytes of11DC0. The former contains
only the first500 producer instructions, authenticated against the image, and
all475 instructions of42670. The producer listing covers the torque loop through
41D74F; three unreachable ADD ESP instructions at41D40F,41D51E and41D702
following nonreturning calls are excluded by Ghidra. Each listed instruction is
authenticated at its own address; concatenation is not asserted contiguous.
It does not cover the complete5552-byte producer. Independent complete
Capstone listings are retained in build/powertrain-producer-original.txt and
build/powertrain-powertrain-original.txt. Read-only sessions discarded changes.

At41D294 the output cursor starts54F9F0. Calls41D57F,41D5B1,41D6AD pass rows
at offsets0,190h,320h. The alternate driver path calls41D61D,41D665,41D6AD
with the same row destinations. At41D70C each outer iteration advances the
output by4B0h; the model counter starts zero at41D2AE, advances10 at41D739
and repeats while below110 at41D74C. Thus eleven output slots each contain
three rows with a400-byte stride.

The builder's three signed loop counts are x1-x0, x2-x1 and x3-x2. Each loop
writes one short per iteration. It then writes a final short at the accumulated
index (412093); omitting that endpoint would undercount the view. All33 original
model parameter sets at492568 + model*96 + row*32 and the three alternate sets
at492988 + row*32 have x0=0, strictly increasing x1,x2, and x3=199. They write
indices0..199 inclusive: exactly200 shorts per row. These parameter bytes were
read from the authenticated image, not inferred from neighboring globals.

The complete producer-consumed view is therefore11*3*200*2=13200 bytes,
54F9F0..552D7F, ending exclusively552D80. The original loader supplies zeroes
throughout that range. No other configured global correspondence occupies it
except the two prior row views. This is a consumed view; the original allocation
boundary, subsequent gap and final linker placement remain unproven.

## Canonical source ownership

race.c now owns one int16_t g_raceTorqueCurves[11][3][200] COMMON. The opt-in
race_gear_selection.h exposes it and defines the former row names as array views
[0][1] and[0][2]. Their addresses remain54FB80 and54FD10 through400/800-byte
DIR32 addends. Two standalone400-byte COMMONs and their global correspondences
are replaced by the canonical base correspondence; no overlapping backing is
introduced. The existing400-byte assertion remains; model1200 and total13200
assertions are added. Initialized constants and comparison rules are unchanged. VC4.2 changes the
scheduling of the two differing consumers after the ownership change. A volatile
selector count local preserves the original counter-before-limit read sequence.
The surface timer comparison requires a scoped x87 assembly exception: ordinary
C with a temporary duplicates the volatile timer read, while the direct C
comparison reverses the timer/threshold load order. Fresh negative traces are
retained in build/torque-gear-paired.log, build/torque-surface-paired.log and
build/torque-surface-paired3.log. The exception performs the original symbolic
FLD timer, FCOMP threshold, FNSTSW AX and C0 branch without copied bytes or
fabricated opcodes. All remaining control flow stays C. C use of numeric array dimensions does not establish link layout.

## Validation scope

The batch audit normalizes equivalent DIR32 target-plus-addend pairs and checks
the unchanged59 race code bodies, initialized data and unrelated COMMONs against
the last
actual-index build d7498f4b122c4f6bb2fb68063f3e9bcc. Fresh paired execution covers
the gear selector, surface voice and engine integer scratch cases using actual
complete compiled units. These component checks do not prove a whole game link
or executable equality. Full workflow completion and the actual-index staged
gate must preserve all495 established relocation-aware matches. The single
Lisa code-region blocker and remaining differing functions stay unfinished.


## Complete setup-producer inspection after b0c8ca3

Fresh identity-first read-only evidence is retained in
build/race-setup-producer-ghidra.json/log. The full1D190/5552-byte producer is
now covered by bounded4096+1456-byte reads and independently decoded in
build/race-setup-producer-original.json:1333 contiguous instructions ending at
41E740, including the native interior NOP. The sole reported entry caller is
418C03 in the stage-two race loader. This corrects the earlier inspection scope
of only500 instructions; it does not add a production implementation or match.

The wheel-copy phase starts its output at5537D0, advances820h per wheel and
repeats four wheels. Its outer repetition is the live NumRacers count loaded at
41D755, saved at41D768 and decremented at41D8AA..41D8B3. Copy length is derived
from mesh vertex/polygon counts (3*vertices+11*polygons+2 DWORDs), with no fixed
clear, allocation end or independent total scratch bound in this full producer.
The projection/header walk starts527F80, before the consumed projection prefix
527F94, and advances200 bytes per live racer. Shadow output starts603710 and
advances120 bytes per live racer. None establishes a total static allocation.

The existing incomplete wheel/shadow/projection externs therefore remain
undefined; neither neighboring globals nor normal racer counts justify a size.
No fixed buffer, new source-data arena, array bound or alias is introduced.
All reported xrefs to those scratch bases and63A170 ray candidates were also
inspected in that fresh session. The raycast list has no newly authenticated
allocation end. These storage prerequisites remain explicit in production linking.
Further ownership must come from an independent producer/allocation or complete
non-code layout evidence, preserving actual overlap and unchecked writes.
The whole setup body, numeric/model tables and full behavioral validation remain
unfinished, with its existing analyzed/unreviewed status unchanged.

Later shared image-backing recovery: [windows_zero_fill_layout.md](windows_zero_fill_layout.md). The complete PE zero region supplies physical backing without assigning individual buffer capacities; the incomplete arrays/non-owning views and unchecked indexing remain. Historical linking limitations above are retained as prior results.

Later complete builder source: [windows_vehicle_setup_children_matching.md](windows_vehicle_setup_children_matching.md). The734-byte builder is reconstructed in ordinary C but still differs; complete1D190 setup remains unsourced. Canonical torque storage, all dimensions and original native behavior remain unchanged.

## C torque builder at 0x11dc0

[Vehicle setup](../../decomp/src/race_vehicle_setup.c) passes all eight
coordinates as full signed words of 32 bits each. In particular, the last
height affects the second tangent and the third cubic before the endpoint
store narrows it. With the first model's first row and a last height of
65539, sample 100 is 21023 and sample 199 is 3.

The [builder](../../decomp/src/race_torque_builder.c) rounds the two
interior tangents and polynomial coefficients to binary32. It evaluates
each segment from local sample zero, truncates through the CRT and appends
the low 16 bits. A nonpositive span contributes no samples or padding.
The endpoint is still written when all three spans are negative.

The [review](../../tracking/behavior/0x11dc0.json) compares ordered stores
and guarded outputs for all 36 original rows and synthetic inputs at two
x87 precisions. The [native caller](../../tests/torque/caller.c) runs the
model loop with zero racers and synthetic placements. This leaves the rest
of vehicle setup, fault behavior and gameplay outside the review.
