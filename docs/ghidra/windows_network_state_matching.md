# Native multiplayer state and DirectPlay callee correspondences

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline0914007:203 relocation-aware function matches,402 different,14 blocked
among619 reconstructed functions. All29 production TUs compile.

Owner: complete network TU (20 sourced routines), with menu-owned multiplayer
mode and platform-owned native instance/application-GUID pointer. All three
complete modules are in regression scope; original TU boundaries are unknown.
Affected network blocker RVAs:59d40,5a2b0,5a310,5a830. Existing header layout
assertions remain. Read-only Ghidra identity agrees before instructions/xrefs
(build/network-state-ghidra.json). Authenticated complete decoding of all20
routines and54 direct caller sites is in build/network-state-original.txt and
build/network-state-callers.json. No original/Ghidra mutation is performed.

Reset459d40 clears four arrays with REP STOSD count23, and clears selected
fields in23 records with stride100; names are only byte0-cleared. It does not
clear the whole record. Local state is one200-byte backing: local caps+80,
local player+100, active array+104. The active array has24 cells; the reset
clears only23, retaining the original extra slot read by sender resolution.
Resolve45a310 tests active[index] before its final index<count check; no bounds
guard or reordered checks are added. System-message45a2b0 clears4bab00 for
31h/101h and retains original status returns. Lifecycle459e10/45a610 reloads
session after destroy/close/release through vtable slots24h/10h/8 respectively.
Poll459e80 supplies further array, record, player-limit and local-cap operands.

Dialog45a3c0 establishes busy4bab08 and instance50f9e8. Host45a9d0 resets80
bytes at50f938, sets size80/flags44h/maxplayers23 and copies16 bytes through
platform-owned application GUID pointer4c53a0. Enumeration45ab50 likewise
copies the GUID. Reset loads native instance4c5398 for the original dialog.
Platform and menu cells retain their original ownership, with loader-zero
initial definitions corrected only after authenticating the PE virtual tail.

Create45a830 calls4787ae, which is exactly JMP DWORD[64c2b0]; authenticated
imports.json identifies this slot as DPLAYX ordinal1. Original caller passes
(provider GUID, output interface pointer, NULL), queries the16-byte IID at
47b590 and releases the first interface through slot8. The pinned SDK declares
DirectPlayCreate with that signature. This establishes the source callee
correspondence _DirectPlayCreate@12=4787ae from original instructions and call
semantics; the import metadata itself remains unnamed ordinal1. Initialization
45a680 passes callback45a7a0 and context to4787a8, JMP DWORD[64c2ac], original
DPLAYX ordinal2, establishing _DirectPlayEnumerateA@8=4787a8. No guessed export
name is written into the semantic import recipe, and thunk/IAT remain distinct.

The source's immutable IDirectPlay2A IID is checked as16 original bytes:
9d460580-a822-11cf-960c-0080c7534e82. File-backed state words remain explicit
zero initializers. All listed virtual-tail state uses loader-zero definitions.

| C object | Verified VA | Bytes | Owner |
|---|---|---:|---|
| `g_networkSession` | `0x004bab04` | 4 | network |
| `g_networkSessionActive` | `0x004bab00` | 4 | network |
| `g_networkLocalState` | `0x0050f810` | 200 | network |
| `g_networkPlayerCount` | `0x0050f7a8` | 4 | network |
| `g_networkPlayerIds` | `0x0050f7b0` | 92 | network |
| `g_networkPlayerLimitReached` | `0x0050f80c` | 4 | network |
| `g_networkEnumPlayerIds` | `0x0050f8d8` | 92 | network |
| `g_networkEnumActive` | `0x0050f988` | 92 | network |
| `g_networkEnumRecords` | `0x0050f9f0` | 2300 | network |
| `g_networkPlayerRecords` | `0x005102f0` | 2300 | network |
| `g_networkEnumCount` | `0x00510bec` | 4 | network |
| `g_networkFlagPrimary` | `0x004baaf8` | 4 | network |
| `g_networkFlagSecondary` | `0x004baafc` | 4 | network |
| `g_networkDialogBusy` | `0x004bab08` | 4 | network |
| `g_networkDialogInstance` | `0x0050f9e8` | 4 | network |
| `g_networkSessionDescription` | `0x0050f938` | 80 | network |
| `g_networkDirectPlay2aInterface` | `0x0047b590` | 16 | network |
| `g_nativeWindowInstance` | `0x004c5398` | 4 | platform |
| `g_nativeApplicationGuidPtr` | `0x004c53a0` | 4 | platform |
| `g_multiplayerMode` | `0x0050f9e4` | 4 | menu |

Existing header size/offset assertions are retained. The complete storage
checker verifies the23-entry arrays,2300-byte record tables and24-entry active
view. The static IID's actual VC4.2 COFF symbol is
`_g_networkDirectPlay2aInterface$S25494`; correspondence uses that spelling,
not a nonexistent external definition. Its complete16-byte initializer is checked.

## Focused results and unresolved code generation

Twenty complete network routines compare with no address blockers: three
match and17 differ. Two new matches are ResolveSenderSlot45a310/166 bytes and
DialogCreateSession45a830/104 bytes, preserving the baseline constant getter.
All baseline matches in the complete menu/platform dependency TUs also remain.

Reset459d40 remains205 bytes with102 differing bytes, predominantly scheduling
and loop-counter/addend form. System-message handling45a2b0 remains96 bytes
with37 branch-layout differences. A C switch produced an isolated full match
for the latter but changed sender resolution to a four-byte CMP/Jcc operand-
direction difference. Moving the handler, reversing comparison operands,
preincrementing the loop counter and an explicit volatile memory view did not
retain both candidate matches. Those experiments are not adopted. The accepted
source retains the original sender helper and existing system-message branch
form; different results remain unfinished. No extra typedef declarations are
adopted from those experiments, and no established layout assertions are removed.

The strict workflow records the accepted combined result, not incompatible
candidate successes. All four previous network address blockers are resolved:
two become matches and two become differences. Other network lifecycle,
transport, polling and dialog routines remain different. No comparison masks,
range truncation, copied instructions, ABI stubs or assembly exceptions are used.
Final code placement, production linking and exact executable equality remain open.
