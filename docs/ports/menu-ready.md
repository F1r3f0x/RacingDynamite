# Waiting for multiplayer racers

The [dispatcher](../../decomp/src/game_state.c) passes the address of the
[three-word network state](../../decomp/include/race_network_state.h) to two
different [menu routines](../../decomp/src/menu.c). Both return `void`. The
dispatcher reads the phase at `+8` after each call. The middle word is not a
second return value. If the load call advances the phase, the dispatcher can
reach the start check in the same frame.

| Original call | Function and review | Client request → host reply | Retry when incremented counter exceeds | New phase |
| --- | --- | --- | ---: | ---: |
| `417b77` | [WaitForLoadReady](../../tracking/behavior/0xd3d0.json) | 9 → 10 | 5 | 3 |
| `417bba` | [WaitForStartReady](../../tracking/behavior/0xd5c0.json) | 3 → 4 | 10 | 4 |

In mode 3 the host reads the count **before** zeroing the packet marker.
It polls slots with a nonzero active word. Each successful receive is followed
by another attempt from the same requested peer with the full 1,024-byte
capacity. A matching request credits the **returned** sender slot without
another range check. The marker is cleared after each success, including
unknown messages. An error ends that peer's drain without clearing the marker.

The host then counts flags equal to one across **all** slots in a fresh count
snapshot, even inactive ones. A positive scan compares the total to another
live count. Zero players can pass; a negative count fails. The load barrier
uses the comparison count for its first send test. Start fetches it again
before writing the reply. Both attempt four-byte sends in slot order, ignore
their results and reload the count after each attempt. Only load clears the
flags: **after** writing phase 3 it re-reads the count and clears that many
words if positive. The pinned C fill inherits the direction flag, so a set
flag can overwrite earlier words. Start leaves the flags in place.

In mode 4 the barriers share a wrapping 32-bit counter and use a signed retry
test. The client captures the host slot before resetting the counter and
sending. It makes one receive attempt even on a tick without a send. It
reloads the host slot for that attempt and checks the resolved sender against
the live host again on a matching reply. Other modes do no work.

The [differential cases](../../tests/menu_ready/oracle.py) compare full mapped
image digests, public access order, transport arguments, selected protected
accesses, partial writes, cdecl state and both directions. A first C trial
cleared the marker before faulting on an unreadable count. The `fault-count`
case now requires the original marker to survive. `count-at-reply` distinguishes
the send-limit reads. Each negative changes only that function's host reply
to the request code.

The [native control](../../tests/menu_ready/caller.c) runs the linked
dispatcher from its argument push through the phase comparison, using the
[authenticated original or C target](../../tests/menu_ready/native.py), real
[transport functions](../../decomp/src/network_transport.c) and a scripted
session vtable. It stops before the conditional branch. These controls do not
verify the rest of the dispatcher, audio or timing work, real DirectPlay
delivery, multiple machines or a playable multiplayer race. See the
[separate whole-game checkpoints](../game_smoke.md).
