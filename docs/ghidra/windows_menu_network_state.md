# Windows menu network state and dispatcher integration

Target is standard IGN_WIN.EXE, SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782,
image base VA00400000. Addresses below are RVAs unless prefixed VA.

The [load and start barriers](../ports/menu-ready.md) now have separate
behavioral C reviews, including native dispatcher calls with a controlled
session. The matching schedules, original layout and earlier diagnostic
commands below are historical. Live multiplayer remains open.

## Recovered routines and shared ownership

- D3D0 / VA0040D3D0: load readiness, 492 bytes. Host request9/reply10,
  counter threshold >5, phase3 publication and subsequent ready-flag clearing.
- D5C0 / VA0040D5C0: start readiness, 470 bytes. Host request3/reply4,
  threshold >10, phase4 publication without clearing ready flags.
- D7A0 / VA0040D7A0: race-state receiver, 2289 bytes. Host/client validation,
  actual E690 player-index mapping, signed command/event/byte flags, camera
  history, and host-only raw elapsed-time history publication.
- E0A0 / VA0040E0A0: race-state sender, 1514 bytes. Persistent198-byte packet,
  host per-peer/per-racer and client local-racer paths, conditional event-player
  publication, event clear, and per-racer command clear even outside modes3/4.

All bodies are cdecl. Preserve existing caller arguments: int32_t mode pointer,
uint8_t racer/camera buffers, and receiver double elapsed. Typed partial internal
views retain verified484C/1D0 strides; six flag fields need BYTE producer reads
and DWORD receiver writes to the same storage. Network_Send/Receive remain
network-owned, not menu replacements.

The dispatcher passes VA00552F10 directly to readiness routines, which update
phase at pointer+8. Existing race.c mode and game_state.c phase definitions are
separate objects and cannot support this integration. The production race-owned
12-byte array unifies mode, unclassified middle DWORD, and phase. Original
mapped bytes are zero; HIGHLOW references and Ghidra xrefs confirm the endpoints.
Do not substitute a copy/synchronize bridge or initialize away the unknown word.

Receive bases VA004C1B50/004C2B50/004C3B50 are4096 bytes apart, but observed
receive capacity is1024. This does not establish4096-byte allocation extents.
VA004C4B48 is independently referenced by F050; it must not be swallowed into
an invented receive allocation. Outgoing packet VA0063A310 and live incoming
pointer VA0063A460 have one menu owner.

## Behavioral C packet exchange

See [send](../../tracking/behavior/0xe0a0.json),
[receive](../../tracking/behavior/0xd7a0.json), the
[original comparison](../../tests/race_packets/oracle.py) and
[dispatcher control](../../tests/race_packets/caller.c).

The host visits nonzero active slots and sends every racer to each. The
transport itself still demands active value 1, so a nonzero value such as
2 need not reach a session callback. The client sends racer zero, tagged
with its selection and addressed to the remembered host. The host samples
the event just after copying racer +114h; the client samples just before.
The full event DWORD gates publication even though the wire word may
truncate to zero. An event of zero leaves the previous event-player word
in the packet. Modes 3 and 4 clear the event even after failed sends.
All modes clear command words at +4844h according to the live racer count.

A host clears the incoming type after loading the peer count and drains
each enabled slot. The client captures the host before clearing the type,
then stops on a sender mismatch. A successful receive publishes the
incoming pointer before checking type 5. There is no per-field minimum
payload check. Host indices include zero; clients map the signed index and
skip local index zero. Both update the command only if the wire word is
nonzero. For a nonzero event, the pointer for its player is read **before**
the event is published and dereferenced **after**. An initial C trial
delayed this pointer read while retaining final memory; ordered access
comparison caught the difference. Field groups reread the pointer instead
of copying a fixed struct snapshot.

Camera +38h/+50h pairs are shifted to +40h/+58h before new +68h/+70h
values populate both the intermediate and current pairs. Six signed flag
bytes expand to full words. At racer +53Ch, equal values clear +550h;
a change to nonzero sets it; a change to zero leaves +550h untouched.
Only hosts shift the +614h and +624h pairs and write both raw elapsed
words at +624h. Accepted racers get +4848h = 1.

The differential executes the Windows mapper and scripts transport,
with full sent payloads, callback effects, live pointer replacement,
overlapping data, signed boundaries, stale/short packets and selected
faults. Native tests use the linked dispatcher's adjacent argument setup,
two CALLs and cleanups with game transport and a controlled session.
They include host loopback and a raw non-finite timer bit pattern. This
does not cover the entire dispatcher, unbounded/malformed input, connection
setup, real peers, timing, driving synchronization or gameplay fidelity.

## Historical matching evidence

Local Ghidra identities, instructions, xrefs and body hashes are under
menu-network-barrier-ghidra1, menu-network-state-ghidra1 and
race-network-state-layout1 in build/workflow. D7A0 requires the offset500 tail
in addition to its first500 instructions. No raw decompiler output is proposed
for tracked documentation.

The tracked verifier `tools/verify_menu_network_state.py` compares full
production menu bodies with the original: 504 sender, 558 receiver, 224 readiness,
240 sequential readiness and 288 packet producer/consumer pairs. Tests compare
packet bytes, state, ordered public accesses, callback ordering and cdecl ABI.
Transport callbacks and synthetic racer/camera storage remain modeled.

The combined diagnostic links complete production menu, race, platform and
game-state modules. The race module owns the actual 12-byte mode/phase block.
Actual dispatcher-to-readiness comparisons pass 12 inactive-peer cases, 64
host/client active-peer cases and 64 invalid-opcode cases. The opaque middle
word, state transitions, send/receive packet details and caller state are checked.
The original and rebuilt dispatcher and readiness bodies execute; other
dispatcher dependencies are intercepted by the existing platform test contract.
Twenty unresolved race/hotkey functions require explicit nonreturning validation
boundaries copied from that contract. The combined DLL also retains the shared
builder's existing CRT/graphics/resource boundaries. It is not a reconstructed
playable executable or proof of native transport.

Evidence: `build/workflow/menu-network-production-tests7`,
`menu-network-registered8` (a diagnostic directory name, not proof of registry
registration), `menu-network-full-link9`, `menu-network-full-link10` and
`menu-network-dispatcher-tracked11`. The first full link reported the 20 unresolved
children; no production stubs were introduced to hide them. The new tracked
builder/verifier requires its own fresh execution before completion.

## Remaining integration

The reviewed packet contracts do not clear frame/background 9FB0/B820
or other remaining scene/startup dependencies.
Private stack histories, physical adjacency outside the specified buffers,
native networking, interactive menus, audio/music and representative races remain
unqualified. Dispatcher DEV-016 remains open; these active-race cases do not
establish its uninitialized menu-code behavior.

### Shared zero-initialized packet storage

The 198-byte outgoing packet begins at VA 0x63A310. Both sender paths
push its address and length (0xC6) before calling Network_Send. The
receiver publishes the address of the existing buffer at 0x4C3B50 in
the pointer at 0x63A460. The 32-bit racer count at 0x63A3D8 lies two
bytes beyond the outgoing packet. The lobby and multiplayer transition
also read or write this count. All three locations lie in the virtual
zero-initialized tail of the original writable section.

Original HIGHLOW operands and complete menu COFF relocations give the
same ordered outgoing field offsets for all 116 references. The receiver
uses the incoming pointer 71 times. Eleven references use the racer count
across RVAs 0xCEC0, 0xD200, 0xD7A0 and 0xE0A0. The production objects
now use labels in the shared zero region at these verified displacements.

## Source-built lobby and readiness sequence

The complete VC++ 4.2 menu owner emits the following symbolic schedules.
The frames preserve both the original stack extents and the original
nonuniform return paths.

| Routine | RVA | Prior C bytes | Original bytes | FPO locals, arguments, flags |
| --- | --- | ---: | ---: | --- |
| Menu_NetworkLobbyTick | `0xcec0` | 821 | 818 | `72, 2, 5137` |
| Menu_SyncMultiplayerTransition | `0xd200` | 456 | 456 | `2, 2, 5136` |
| Menu_WaitForLoadReady | `0xd3d0` | 487 | 492 | `2, 1, 5136` |
| Menu_WaitForStartReady | `0xd5c0` | 464 | 470 | `2, 1, 5136` |

Authenticated Ghidra identifies the lobby call at `0x40b595` and the
transition calls at `0x403148` and `0x40b656`. The first transition
caller is Menu_Tick. Ghidra has no containing function object for the
two callers in the `0x40b5xx` and `0x40b6xx` ranges. The original
game-state dispatcher calls the two wait routines at `0x417b77` and
`0x417bba`.

Both formatting routines refer to the existing log-owned format for
the authenticated `%s` operand at `0x4920e8`. The transition's first
receive still passes an uninitialized slot. The load and start phases
retain distinct packet buffers, response markers and ready-state
writes. The frame check covers each complete relocated instruction
span. The link checks the four consecutive gaps through the receive
entry at RVA `0xd7a0` and verifies 36 INT3 bytes before it.

Eight compiler-private binary64 symbols retain their previous original
bindings under the new complete-owner names.

| VC++ 4.2 symbol | Original VA |
| --- | --- |
| `$T28139` | `0x479110` |
| `$T28141` | `0x479128` |
| `$T28140` | `0x479140` |
| `$T28309` | `0x479278` |
| `$T28311` | `0x479280` |
| `$T28259` | `0x4793a8` |
| `$T28260` | `0x4793c0` |
| `$T28177` | `0x479200` |


## Source-built race-state receive and send

The authenticated game-state dispatcher calls the sender at VA
`0x41758f` and the receiver at VA `0x4175b7`. Their separate host and
client paths preserve packet-field order, readiness and event-code
updates, and the original received-flag reset. The pinned complete C
owner previously emitted 2,315 and 1,552 bytes. The symbolic
schedules match the full 2,289-byte receive and 1,514-byte send extents
after relocation. The original FPO fields are `(2289, 2, 5, 5136)`
and `(1514, 0, 3, 5130)`.

The production link now verifies relative placement across the 6,096-byte span
from lobby entry to the car-index filter entry, including 57 INT3
padding bytes across six gaps. The bodies are matched independently
using the unchanged whole-function verifier. Absolute placement and
native multiplayer execution remain open.

The eight private binary64 operands retain the same original addresses.

| VC++ 4.2 symbol | Original VA |
| --- | --- |
| `$T28095` | `0x479110` |
| `$T28097` | `0x479128` |
| `$T28096` | `0x479140` |
| `$T28265` | `0x479278` |
| `$T28267` | `0x479280` |
| `$T28215` | `0x4793a8` |
| `$T28216` | `0x4793c0` |
| `$T28133` | `0x479200` |
