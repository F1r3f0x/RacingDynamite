# LISA scene polygon handler selection in C

The selector caches the camera pointer and its signed word at offset `0x88`.
It computes `floor(depth / 4) + 1`, publishes that quarter word, reads expansion
mode, then publishes the original depth minus the cached quarter. Camera option
word `0x58` is read afterwards. Final stores clear camera counters `0x68` then
`0x6c` through the cached camera pointer, including when the first store aliases
the camera global. The original initialized data and 24-entry dispatch backing
are retained; expansion mode's original initial word is `0x13131313`.
[Original/C comparison](../../tests/lisa_handler_select/oracle.py) and
[review](../../tracking/behavior/0x4b480.json).

Without expansion, reset state is always read before selection. A nonzero
camera option first writes the batch handler to slot 17, then overwrites it
with `4E1B0` when reset is nonzero. Those two writes remain observable through a
volatile table view. With a zero camera option, slot 17 chooses `4C2E0` or
`4DC60` according to reset. Slot 21 chooses `4D550` or `4E900` by reset.

With expansion, a nonzero camera option selects the batch handler without
reading reset state. A zero camera option reads reset and chooses `4C2E0` or
`4C610`. Slot 21 always receives `4D550`. These describe recovered pointer
selection, without assigning unproved material/quality meanings to the flags.
Function identities are bound to the frozen original RVA inventory.

The complete comparison covers 481 cases: signed depth extremes, arbitrary
nonzero flag words, aliases among camera/global/table storage, unaligned and
invalid cameras, protected writes and random words. It compares complete
supplied PE/RAM images, ordered reads/writes, normal-return stack/nonvolatiles,
integer-body FP state and first fault prefixes.

The [native fixture](../../tests/lisa_handler_select/caller.c) invokes the real
`Lisa_RenderVisibleSubmeshes` caller for 315 independently generated
[original scalar/handler controls](../../tests/lisa_handler_select/original_controls.py).
It checks both dispatch slots, preserved other entries, quarter/remainder and
cleared counters. It then runs the existing three-polygon batch protocol through
that caller and the selected batch handler, checking original packet words and
bucket links. A deliberate quarter-increment mutation must fail the original/C
comparison and the native quarter check.

Private stack/code aliases, scratch flags/volatile registers, exception recovery
and concurrent mutation are excluded. Fault prefixes are emulated; native cases
return normally. Native flag-matrix controls use zero visible objects; only the
common batch selection also executes its selected handler. Other handler bodies,
exhaustive scene geometry/assets, timing and whole-game visual/audio fidelity
remain outside this contract. The separate latest paired game checkpoint is
[compositing integration](../game_smoke.md#reviewed-compositing-integration).
