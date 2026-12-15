# Windows multiplayer race notifications

## Original function

`Game_ProcessNetworkHostEvents` is a no-argument cdecl routine at VA `0x00417D20` (RVA `0x17D20`) in the authenticated Windows executable. Its complete 366-byte extent has SHA-256 `ae3c731397a3bd4937f018017d5142961d0d0963b708aa18072e398beb4075a8` and FPO fields `(366, 25, 0, 4622)`. The race state dispatcher calls it at VAs `0x004174FF` and `0x004175C9`, on either side of the race-state exchange.

## Reviewed C behavior

The handler reads the event word at VA `0x0054F97C` separately before testing for host departure (100), host restart (101), and player departure (102). A callback can change which later check runs. For example, a host-departure notification can be followed by a host-restart notification in the same call.

| Event | Conditions and effects |
| --- | --- |
| Host departure | With a clear host quit flag at `0x005532AC`, publish the localized text, then set the flag to 1. |
| Host restart | With a clear restart flag at `0x00563CE4`, publish the localized text, then set the flag to 1. |
| Player departure | With clear host and player quit flags, format the player's name into the localized message and publish it. Mark the racer quit or finished, clear its completed-lap count, conditionally set the host quit flag and finally set the player's quit flag. |

All three notices use duration 80, vertical offset 8 and target −1. The flag updates still run if the notification list is full. The writable string table at VA `0x00495BE8` has six 150-byte rows selected by the language at `0x00639933`. Each row contains player departure, host departure and host restart, in that order. The French host messages use the original wording with *client*. [Original table layout](windows_results_platform_layout.md)

Player records have stride `0x4C` with the name at `+0x3C`. Racer records have stride `0x484C` with quit or finished at `+0x528` and completed laps at `+0x374`. After the notice the handler rereads the player index and racer base separately for the two racer writes. It rereads the index again for the host-zero check and once more for the per-player quit flag at VA `0x006036F0`. A live change can send these writes to different records. [Racer field evidence](windows_race_recalculate_standings.md)

## Verification

The [differential contract](../../tests/host_events/host_events_contract.py) checks the original call boundary, all six languages, already-set flags, chained events, live index and base changes, and the first protected-memory faults under modeled formatting and notification calls. The [native fixture](../../tests/host_events/host_events_caller.c) enters the linked race dispatcher and uses the real CRT and notification publisher to verify a departure before the presentation callback. Changing the completed-lap write to the adjacent field fails both checks. The native fixture sends no multiplayer traffic. Network transport, modified format strings and fault recovery are outside the component test. [Reviewed verdict and evidence digests](../../tracking/behavior/0x17d20.json)

The production link retains the compiler-generated C frame. [Frame validation](../../tools/network_host_frame.py) checks the original extent and FPO record independently and checks the C frame against its complete compiled contribution. The [linked-image audit](../../tools/vendor_runtime.py) verifies the emitted record at the new address. The historical byte-matching workflow supplied the original FPO fields to a symbolic assembly placeholder.
