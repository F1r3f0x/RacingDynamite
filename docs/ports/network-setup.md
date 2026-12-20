# Multiplayer setup reset and dialog

`Network_ResetSetupDialogState` (RVA `0x59D40`, 205 original bytes) resets selected network
state before opening the multiplayer setup dialog. The observable original
caller is `Menu_ToggleScreenModeCallback`, with its call at `0x404673`.
The complete implementation is in [network.c](../../decomp/src/network.c);
its [reviewed record](../../tracking/behavior/0x59d40.json) binds the scoped
[behavioral replay](../../tests/network_setup/run.py), source and proof. Use
`python tools/port_status.py` for live counts.

The reset clears multiplayer mode, two state words and both player counts,
then sets the network state to one. Four distinct 23-DWORD clears operate on
active flags, player IDs, enumerated active flags and enumerated IDs, in that
order. The incoming direction flag is not cleared: with DF set the original
writes backward from each first element, affecting preceding cells. The pinned
VC4.2 C string intrinsic retains that observed behavior. The routine next visits
23 pairs of 100-byte records, interleaving the enum and player records. It
clears each name's first byte and five capability fields; the remaining name
bytes and active slot 23 are not deliberately cleared. Backward clears can
still affect overlapping preceding state.

The routine captures the window instance once and passes it as both the dialog
instance and the last argument to `DialogBoxParamA`, along with resource `0x66`,
a null parent and the existing dialog procedure. It ignores the dialog return
and returns one. Mode and count changes made by the controlled dialog callback
remain visible after return. This does not establish the behavior of every real
Windows dialog or DirectPlay implementation.

The [original controls](../../tests/network_setup/original_controls.py)
independently check every store's address, width, value and order, the final
seeded state, four DF-sensitive spans, dialog arguments and result. The model
compares 102 repeated-original/C cases, including 38 selected protected-write
or instance-read faults with partial state and 24 masked floating-point profiles
in each DF direction. The [native fixture](../../tests/network_setup/caller.c)
executes the actual menu CALL span with the complete independently relocated
original or complete-owner C, terminating before the caller continuation. Its
384 cases cover both DF values, masked FP profiles, seeded memory and controlled
dialog results/state changes. It authenticates all original PE relocations,
the complete linked caller/target and native data layout. A scoped state-one
to state-two mutation is detected by the model and native caller. The
[preliminary result](../../build/network-setup-next/reviewed-probe-v3-d2f2cb7490df4af3b68f009082c45ae9/result.json)
is retained separately from the fresh reviewed proof.

The dialog is an explicit modeled or native stub boundary. Native exceptions,
actual interactive dialog/DirectPlay behavior, arbitrary aliases, concurrency,
unmasked FP traps and the rest of the display-mode callback are outside this
acceptance. The bounded [whole-game controls](../game_smoke.md) are separate
and predate this setup change; they do not establish a call to this function or
multiplayer fidelity.
