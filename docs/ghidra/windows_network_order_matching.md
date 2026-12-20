# Windows network code order and unfinished controller

Authenticated standard IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner is the complete decomp/src/network.c; original source filename and historical
compiler definition order remain unknown. Baseline8d428dd has751 relocation-aware
matches,333 differences and zero blockers. Scope includes all20 native network
functions; preserve all751 established matches and every complete code region.
Preflight: build/network-order-preflight.log. Fresh identity-first read-only
Ghidra instructions/caller: build/network-order-ghidra.json/-ghidra.log; full
4109-byte contiguous native span: build/network-order-span-ghidra.json/-ghidra.log.
The controller's callback pointer is passed by the real205-byte setup59D40.

The original complete function starts/extents in ascending RVA order are:

| RVA | Bytes | Function |
| --- | ---: | --- |
| 59D40 | 205 | Network_ResetSetupDialogState |
| 59E10 | 97 | Network_CloseSession |
| 59E80 | 683 | Network_PollPlayers |
| 5A130 | 6 | Network_GetConstantTwo |
| 5A140 | 168 | Network_Send |
| 5A1F0 | 184 | Network_Receive |
| 5A2B0 | 96 | Network_HandleSystemMessage |
| 5A310 | 166 | Network_ResolveSenderSlot |
| 5A3C0 | 580 | Network_DialogProcedure |
| 5A610 | 104 | Network_DialogCloseSession |
| 5A680 | 103 | Network_DialogInitialize |
| 5A6F0 | 29 | Network_DialogEnableControl |
| 5A710 | 131 | Network_DialogFreeListItems |
| 5A7A0 | 140 | Network_DialogProviderCallback |
| 5A830 | 104 | Network_DialogCreateSession |
| 5A8A0 | 289 | Network_DialogJoin |
| 5A9D0 | 369 | Network_DialogHost |
| 5AB50 | 225 | Network_DialogEnumerateSessions |
| 5AC40 | 134 | Network_DialogSessionCallback |
| 5ACD0 | 125 | Network_EnumPlayersCallback |

Each successive original start is the previous complete end rounded up to16.
The old diagnostic link reproduces only1 of20 start offsets relative to59D40;
its other functions are interleaved in reconstruction definition order. This is
measured from build/production-link/add3fa18de184344a19a2a682b09368c/link.map.
Order the complete annotated definitions by those authenticated RVAs, with exact
forward signatures/native calling conventions. Hoist nonfunction declarations in
their unchanged relative order so all existing checked local views precede use.
No additional storage, altered public data offsets, removed assertions, guessed
original compilation unit, linker address assignment, padding or instruction data.
The complete COMDATs request native16-byte alignment via actual compiler flags.
Fresh pinned LINK reproduces all20 relative starts and all171 linker-generated
CC gap bytes across the4109-byte span. The first working-tree proof is
build/production-link/de5404ab593d49148828425faca6d30c/result.json; the final
actual-index proof must repeat those measurements after the normal staged gate.
This source order is a tested layout candidate, not proof of historical source
order; a linker ordering recipe could also explain the original placement.

Ordinary C outer message switch and explicit count-enable branches replace the
old if chain/boolean call argument. The complete controller becomes580 rather
than572 bytes. It still has six differing scratch-register bytes: original caches
SendDlgItemMessageA in EBX and count in ESI, candidate uses ESI and EBX respectively.
All549 executable bytes,3 compiler alignment bytes,20 relocated switch-table bytes
and8 selector bytes remain compared. All31 alignment/table bytes agree. No fake
local, cached instruction bytes, table trimming or guessed code-label binding is
introduced. The controller remains different, and no new function match is claimed.
The existing windows_network_dialog_control_matching.md records the earlier trials.

Two whole-owner order trials preserve all19 network matches; neither fixes the
controller. Seven further semantic local/parameter/enable forms also fail and are
not adopted. Artifacts: build/network-order-trials.py/.json/.log and
build/network-controller-local-trials.py/.json/.log. The adopted ordinary C form
retains the original busy gate, message/case ordering, low16-bit command selection,
API/child calls, state publication and enable conditions. Preserve all underlying
callee behavior, leaks, errors, unwritten scratch and incoming-DF bugs.

Hoisting the unchanged private GUID definition gives compiler name
_g_networkDirectPlay2aInterface$S25491. It is the sole16-byte immutable numeric
9D460580-A822-11CF-960C-0080C7534E82 contribution, without relocations. Original
QueryInterface operand and numeric payload authenticate VA47B590; preserve both
older S25494 and S25499 bindings and add this spelling. This compiler-context
identity is not a new guessed address or additional runtime GUID. Whole-owner
trials check the exact numeric bytes, readonly flags and one source owner.

Require fresh focused/full comparisons, data/function preservation audit,264 tests,
fidelity/database/export checks and normal actual-index gate. Fresh pinned LINK
must independently bind every compiled body/import and test all20 relative network
placements against the authenticated original. Retain the measured offsets and
full-span diagnostic in build/network-order-layout.json alongside the fresh
build/network-order-final-link.json. Matching code order or start offsets
does not certify padding bytes, the differing controller, absolute image placement,
other modules, two clean identical builds or native game acceptance. Exact executable
equality remains unfinished.

## Semantic packet ownership

Four unchanged native-order entries5A140/5A1F0/5A2B0/5A310 now name the actual
network_transport.c producer. Symbols, RVAs, full extents and ordering stay;
network.c retains all session/data definitions and other sixteen bodies. The
source split is semantic and historical compiland boundaries remain unknown.
All20 raw bodies, code flags and data/public identities survive two full67-owner
production-path trials. Linked layout remains subject to the ordinary full gate.
See [the ownership evidence](windows_network_transport_c_recovery.md).
