# LISA raw left-edge rows

The builder reads Y0, writes its signed integer row, then reads Y1 and writes
the wrapped difference of integer rows. Only zero skips the step/emitter calls.
After step initialization it rereads the header count and shared initial X.
All nine ordinary-left calls in the composited, wrapped-UV and textured parents
now use the typed C edge/workspace interface. Their other helper paths remain
open. [Original geometry analysis](../ghidra/windows_lisa_edge_geometry.md)

The emitter captures the shared X step once. It splits X and step into signed
integer and unsigned fractional words, stores each integer X, then advances the
fraction and adds its carry to the integer word. The original `DEC/JG` continues
exactly when the signed pre-decrement count exceeds one. Zero and negative
initial counts still emit one row. Signed minimum wraps the remaining word to
signed maximum but does not continue.

A private 28-byte C cursor carries the old working-register inputs and outputs.
The sole discovered register caller is now the complete C builder. The
[emitter comparison](../../tests/lisa_left_edges/emitter.py) checks every returned
cursor word, row stores, carry/sign/overflow boundaries, random values, first
write faults, unaligned/step-alias outputs and a changed shared step after the
first store. Output prefixes stop after 64 observed stores for long counts.
Cursor/private-frame aliases are excluded from this interface adaptation.

The [builder comparison](../../tests/lisa_left_edges/builder.py) executes the
original step and emitter through test-only register adapters, preserving their
actual shared operations. It compares complete caller-data/state pages, ordered
accesses, aliases, header mutations at step return, zero/negative counts and
pointer/write/division faults. Malformed long paths stop at 512 shared accesses.
Original private scratch results are not used by the discovered saved-register
parent sites; the C entries preserve the normal nonvolatile registers.

The [native fixture](../../tests/lisa_left_edges/caller.c) checks original zero
state and every pixel in 84 parent cases: 28 geometries for each of the three
parents, including both edge assignments, fractional/equal-Y shapes and clipped
integration. The [original runner](../../tests/lisa_left_edges/original_pixels.py)
renews those expectations and checks actual raw builder/emitter visits. Native
links bind the tested body and all three real parent callers. Separate direct
checks cover a zero-row builder and the emitter's signed-minimum one-row path;
the original register/header results are checked by the comparison oracles.
Both function-scoped mutations fail the native pixels.
[Builder review](../../tracking/behavior/0x24e240.json) and
[emitter review](../../tracking/behavior/0x24e470.json)

The private packet-loop symbol binding remains identical to production.
Private stack/code aliases, scratch flags, exception recovery, concurrency,
execution beyond bounded prefixes and exhaustive geometry/assets are excluded.
Constant texture/lookup pixels test supplied fill geometry, without a general
UV or compositing fidelity verdict. Whole-game integration is separate.
