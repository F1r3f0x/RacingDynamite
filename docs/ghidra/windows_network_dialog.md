# Windows multiplayer setup dialog

The original `IGN_WIN.EXE` has SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
and image base `0x00400000`. Original FPO extents and body hashes are:

| RVA | VA | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| `0x59D40` | `0x00459D40` | 205 | `605c37e7aefabf0a4ed43779b7f95562ea58ccede176a92805b6d75387350c00` |
| `0x5A3C0` | `0x0045A3C0` | 580 | `e079e73b381b0a5854564c28a60ba299940b6ce0ab414fc54d653660b5456fdd` |
| `0x5A610` | `0x0045A610` | 104 | `c23f0abefc489f9fc36166a5ffa4dc37437f23ad93a8a5d12023a092227bb28b` |
| `0x5A680` | `0x0045A680` | 103 | `37bac94f5cc582edff6db1f3932451eefb882d09426a7b708af9f35975dc5b3e` |
| `0x5A6F0` | `0x0045A6F0` | 29 | `cd0cd489f1ddc51e8da3bdd1c5d202f18fddbb3d488cb2ad87fdfbec7a3cd555` |
| `0x5A710` | `0x0045A710` | 131 | `ed5b55a568921e39e52088c63be15b68c8cc69c343cb78945f3f5bd1031cc15a` |
| `0x5A7A0` | `0x0045A7A0` | 140 | `cbd59c242e9e70e374922643cbe37b586cbd699ab41aaac635070bd47b4c5fc6` |
| `0x5A830` | `0x0045A830` | 104 | `807c10a500c4eaae4e17d76c36020c986206da4f029e0aa9c91fcc1bcec5abcb` |
| `0x5A8A0` | `0x0045A8A0` | 289 | `f8f9bf5f8433153675dbae29ac99e0a83beddeb9ad1bbe2e0b24e2f8c25975a2` |
| `0x5A9D0` | `0x0045A9D0` | 369 | `e874686df9cd33fd35f96ccbf674d00201b832f9e39de014d2daf6e3612b2e23` |
| `0x5AB50` | `0x0045AB50` | 225 | `f5d2a149a62586b4a1dce1b6cd456808c9d8d52ca37d7ca2dd72d8ff79efb10c` |
| `0x5AC40` | `0x0045AC40` | 134 | `c60fc3e50169c5fa0c0a28965653c1da0331ac736de3ac0aba4c060dd52fd389` |

The menu screen-mode callback calls `0x00459D40`. It clears the original
multiplayer mode, four 23-entry tables, counts and selected fields of 23 pairs
of 100-byte player records, then invokes `DialogBoxParamA` with resource ID
`0x66`, the application instance as both instance and parameter, no parent,
and callback `0x0045A3C0`. It returns 1 regardless of the dialog result. The
24th active-player entry and unused bytes of each record are not cleared.

The callback handles destroy, initialization and four command IDs. It keeps
the original busy guard, multiplayer-mode changes, control enable sequence,
list query and dialog close calls. Its close helper destroys the player,
closes and releases the current session for modes 1, 3 and 4; it differs from
the existing general shutdown helper, which also changes another state word.
The control helper calls `GetDlgItem` and `EnableWindow`. The cleanup helper
retrieves list item data and calls `GlobalHandle`, `GlobalUnlock`,
`GlobalHandle`, and `GlobalFree` in that order until each list returns 0 or -1.
Incidental return-register values from the two void helpers are outside their
C interfaces.

Initialization calls DirectPlay enumeration through original DPLAYX ordinal 2,
selects the first provider list entry and configures the dialog controls. The
stdcall provider callback accepts only providers whose GUID begins with
`0x685bc400`, adds the provider name to the list, allocates and locks a
32-byte zeroed record, copies the 16-byte GUID into it, and associates that
record with the list item. Allocation and lock failures retain the original
control flow, including the call to `GlobalLock` when allocation fails.

The session-creation helper calls DPLAYX ordinal 1, queries the original
IDirectPlay2A interface GUID at `0x0047B590`, writes the output pointer only
on successful query, and releases the initial interface when non-null. Hosting
and session enumeration copy the selected provider GUID, use the application
GUID pointer owned by the platform at `0x004C53A0`, and use the original
80-byte session descriptor layout. The host opens a session with flags `0x44`,
maximum 23 players, and then creates the local player. The enumeration callback
returns zero for timeout, otherwise stores a copied session GUID in list item
data. The host's global descriptor retains its original pointer to the local
session-name buffer after return. Both host and enumeration ignore the creation
helper's status and may dereference an unchanged null session on failure, as in
the original. Both read the current session pointer at the original call sites,
including after callbacks that can change it.

Joining opens the selected session and then creates the local player. Its
original name copy starts at `0x0050F810` and can write 200 bytes, crossing
the 80-byte name into capability words, the local-player ID and active-player
flags. The production module represents that contiguous region as one object
with member views; it preserves those writes and the original null-item fault
instead of truncating the name or adding a check.

The callback and helper addresses were undefined labels in the existing Ghidra
project. A read-only disposable project copy was authenticated against the
target SHA and used to create transient functions for decompilation; the
original project was not modified. Instruction and FPO checks use the original
Windows executable. The production network module owns the dialog globals at
`0x004BAAF8`, `0x004BAAFC`, `0x004BAB08`, and `0x0050F9E8`, and reuses the
existing player/session globals and platform application-instance owner.

The differential contract compares the actual original and complete C bodies
with modeled Win32 and DirectPlay calls. It
checks 270 callback cases, 24 close cases, control and cleanup sequences, and
the root's selective initialization, plus provider selection and allocation
failure cases. It additionally checks 25 session-creation cases, 290 host
cases, 26 enumeration cases, 49 session callback cases, and 289 join cases,
including selected null-interface fault paths, API failures and names spanning
the overlapping fields. Three more cases execute the real dialog callback
through the join, host and enumeration children. Other invalid pointers and
fault prefixes are not exhaustively covered. Linking original dialog
resources into the reconstructed executable and actual DirectPlay session
operations remain open. A standalone native fixture
initializes the original dialog template as described in [resource evidence](windows_native_resources.md).
This component evidence does not establish native startup, interactive menus or
playable races.

A separate native component contract freshly compiles the production dialog
root, dialog procedure and provider initialization with the 32-bit SDK, links
the original resource object, and invokes the real Win32 and DirectPlay APIs
under Wine. A fixture thread waits for dialog initialization, checks the three
control-enable states, and posts the single-player command. The test checks the
dialog instance, return value, resulting mode and the root's selective player
initialization. It verifies all linked resource payloads against the original.
The menu mode, platform instance and application GUID pointer are fixture-owned.
The test does not establish successful provider enumeration, host or join
behavior, reconstructed game startup or game menus.

Native executable diagnostic `0e8f86a338cb4f46a923e639bb9c8a21` freshly
compiled all 27 production modules and the original resource object with the
real 32-bit CRT and SDK and no game stubs. At that point the host and
enumeration symbols resolved, but the link still failed on 43 distinct game
symbols, including the then-unreconstructed dialog join child. No executable
was produced.

After reconstructing join and the shared local-state layout, diagnostic
`2ec6549ccf364948b0d050a4686607fe` freshly compiled all 27 production modules
and the original resource object with the real 32-bit CRT and SDK, without game
stubs. No network symbols remained unresolved; 42 other game symbols still
prevented the executable from linking.

## Behavioral C follow-up

The [setup review](../ports/network-setup.md) checks the complete original and
C initialization, including direction-sensitive clears, selective record
writes, the one window-instance capture, dialog arguments and the ignored
dialog result. Controlled callback state changes survive the return. The
reviewed native caller cuts at the target return with the Win32 dialog
substituted; actual interactive dialog and DirectPlay behavior remain separate.
Earlier machine-code comparisons are historical rather than acceptance criteria.
