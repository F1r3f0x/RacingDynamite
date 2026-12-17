# Menu lobby, polling and synchronization

The Windows game calls [the menu owner](../../decomp/src/menu.c) and
[the network owner](../../decomp/src/network.c) with 32-bit cdecl arguments;
the session methods and enumeration callback are stdcall. See the independent
[controls](../../tests/network_menu/run_common.py), [retail comparisons](../../tests/network_menu/oracle.py)
and [linked native calls](../../tests/network_menu/caller.c).
Historical matching labels describe the import, not these C verdicts.

## Player poll, [0x59e80](../../tracking/behavior/0x59e80.json)

The session at VA 004bab04 is read before the player-limit reset and again
after callbacks. Clear the 23 enumeration flags and IDs but only the first
name byte and five capability fields per record. Enumeration uses flag 16,
the original callback and a pointer to an unwritten word. Zero and size the
40-byte capability descriptor for each query. Capabilities publish 1 and then
0 if bit 1 was clear. A failure in enumeration, local or peer capability
lookup returns 3000, 3010 or 3020 without unwinding the earlier publications.

Only active value 1 is pruned. Duplicates search *all* retained IDs, including
inactive ones. Only an existing count exactly 23 returns 3250 and sets the
limit word. A merge with 22 players and two distinct new IDs writes through
the nominal boundary: ID 23 aliases the limit and the first word after 23
100-byte records is the enumeration count. The pending loop count was saved
before this copy. This is a reconstruction of the observed x86 layout, not
a safe general-purpose collection. Player queries include inactive slots and
reread the count after callbacks. Success returns 1.

## Transition, [0xd200](../../tracking/behavior/0xd200.json)

At VA 0040313e the tick pushes settings and then state; the call at 00403148
returns to an eight-byte cleanup. There is no integer return contract, retry
loop or 30-second timeout. A host receives once from any sender, reads the
count before publishing marker 8, broadcasts four bytes to every slot, and
sets state[2] to 2. The second mode read can then admit the client path.
The client polls, receives from the remembered slot and requires return 1.
For marker 6, each nonzero mapped racer receives flags, car and a formatted
name. Every racer gets the option, including mapped slot zero. Selection is
consulted repeatedly. The live player count controls the loop. A final marker
8 read can still publish readiness after settings changes.

## Lobby, [0xcec0](../../tracking/behavior/0xcec0.json)

The page frame calls at VA 0040b595 with the same argument order. Hosts
poll on the sixth tick, count exact active ones, send eight-byte probes to
all slots, then the full 244-byte type 6 settings only to active peers. A
single all-sender receive precedes setting the local flag to 2 even on
failure. A type 7 response updates the sender's slot plus one. The return
is whether the ready count changed. Clients poll every tick, reset selection,
and on the sixth tick receive and send once per slot, including sending on
a failed receive. Only the first qualifying probe when host is -1 latches
the host and selection. The client returns zero; non-network modes return
the input mode unchanged.

The private packet aggregate places the type 7 and type 6 buffers at entry
ESP-272 and ESP-244. Keep the 27-byte short send and 244-byte long send,
including bytes left behind after NULs. The comparisons retain complete
payloads on patterned stack histories. This narrows the historical DEV-017
question for these entries; it does not establish identical stack histories
through every preceding call. Unchecked names and indexes have no new bounds.

## Evidence boundaries

A first C translation issued the transition type store before reading the
count and moved the host receive slot. The first client lobby load after
polling also moved past the selection reset. With protected count pages this
changed the fault prefix. The final snapshot ordering and packet aggregate
preserve those observations without modifying the comparator.

The harness authenticates each target, original call and caller. It compares
the shared image, observed reads and writes, callback order, arguments,
payloads, status and selected faults on a clear-DF x86 ABI. Menu differential
runs execute the retail car mapper while scripting string formatting, polling
and transport; poll runs script the session and enumeration output. Native
controls execute linked tick/page call spans, real polling, enumeration,
transport, sender resolution, filtering and formatting against a scripted
session. The span returns before the next menu instruction. These are not
live DirectPlay, rendering, timing, arbitrary stack corruption, unbounded
strings, or whole-session tests. For counts use `python tools/port_status.py`.
