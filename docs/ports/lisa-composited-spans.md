# LISA compositing span rows in C

The Windows span routine uses the destination byte and sampled texture byte as
the low two bytes of a caller-supplied lookup address. This establishes table
indexing, without assuming a blend formula. Each lookup result is written to
the destination and retained in bits 8 through 15 of the packed row counter.
The complete C body preserves the six-field cursor adaptation of the original
private register interface. Four source calls in the composited triangle
parent replace its register adapters, covering eight original branch sites.
[Production implementation](../../decomp/src/lisa3d.c) and
[reviewed contract](../../tracking/behavior/0x558c0.json).

Destination bytes, texture samples and lookup results form a pipeline. Its
four-pixel groups and tails preload bytes before delayed right-to-left stores;
overlapping buffers therefore require the original order. Fraction addition
supplies the carry used by the eight-bit texture-column advance. The tail
subtracts and re-adds the fraction step before consuming that carry. Row stride
is read again after each row. Count and width tests preserve wrapped decrement
and sign tests, including signed-minimum overflow. The compositing routine has
no opaque packet lookahead and does not use the opaque interior dispatch table.

The pinned compiler moved the first destination read ahead of the lookup-page
read in an initial C trial. A volatile local capture restores their order;
the validator and observation boundaries are unchanged. The retained failed
trial is in `build/lisa-composite-next/07a8ebfb34e04d98be2fd030888caaba/`, with
its source in `build/lisa-composite-next/trial-v1.c` and first differences in
`build/lisa-composite-next/compare-v2.log`.

The [original/C comparison](../../tests/lisa_composite/oracle.py) checks all
six normal-return cursor outputs, complete supplied RAM and shared-state
windows, ordered reads/writes, overlapping buffers, wrapping counts/widths,
unaligned sampling/table addresses, varied strides and pointer/protection
fault prefixes. The original's five shared values are authenticated as zero
at startup. The tests set identical caller inputs on each implementation.

The [native caller](../../tests/lisa_composite/caller.c) exercises all three
triangle modes with the frozen original pixel planes and gradient words. It
also calls the complete C span for 199 patterned texture/table cases. Their
[original generator](../../tests/lisa_composite/original_vectors.py) records
every changed byte and normalized cursor field. Native checks reconstruct and
compare the entire supplied buffer, including untouched bytes. A deliberate
function-scoped pixel mutation must fail both differential and native checks.

Private cursor/stack/code aliases, incidental scratch flags/registers, exception
recovery, concurrent mutation, exhaustive geometry/assets, timing and general
visual/audio or whole-game fidelity are outside this contract. Fault-prefix
checks use emulation; native direct cases return normally. Parent constant
pixels alone do not establish general texture correctness. The complete [composited triangle parent](lisa-composited-triangle.md) has its
own original/C closure contract, mutation and native dispatcher caller.

The opaque span remains open. Its initializer writes eight actual entry-plus-
offset addresses and the frozen initializer contract authenticates the current
258-byte consumer. Preserve those required interior entries. Revisit with a
coherent reviewed producer/consumer ABI migration that preserves dispatch data,
all consumers, accepted contracts and native callers. This compositing port
does not replace that dependency or count the opaque span as C.
