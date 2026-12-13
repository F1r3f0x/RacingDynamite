# Windows network receive and system dispatch matching

Target standard IGN_WIN.EXE SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner complete decomp/src/network.c; original source filename unknown. Baseline
2dbf540:739 relocation-aware matches,345 differences,zero blockers. Complete
regions Network_Receive5A1F0/184 and Network_HandleSystemMessage5A2B0/96.
Fresh identity-first read-only Ghidra complete bodies, actual sender resolver
and original callers are in build/network-receive-ghidra.json/-ghidra.log;
preflight is build/network-receive-preflight.log.

The receive-all path allocates a four-byte sender slot without initializing it.
The old C initialization to0 is removed: an unwritten SDK output leaves the actual
incoming stack word, which can select player rather than system dispatch even on
failure. Other modes read the requested slot, reject negative/23-or-more/inactive
slots, and initialize sender from the existing ID table. Keep the early mode CMP
before saved-register pushes and each original pointer/argument access.

Receive uses one live session pointer per iteration, actual vtable offset100,
flags1 only for receive_all exactly1 (otherwise2), local sender address, and the
existing local-player global as the other SDK output. API failure can still change
outputs. Nonzero sender enters the real matched sender resolver; zero sender
enters the actual system handler. Preserve the SDK result, pointer aliases and
child arguments, write the returned value to the existing file-error-line field,
and loop only for system return1. No drain cap or new initialization is added.
Invalid-slot returnsBD7 without error-line publication.

The system handler's ordinary C switch retains the native block order and whole
96-byte match. Status8877001E mapsC44,80070057 mapsC4E,other nonzero mapsC58 without
reading the packet. For success, read one DWORD regardless of size: message31
clears network state and returnsC8A;101 clears state and returnsC80; other values
return1. No packet-length/null guard or cleanup policy is introduced.

Six complete-unit C trials combine switch/goto/if blocks with receive pointer
caching and a code-free barrier. The switch matches96; receive remains183/178
against184 despite removing the unsupported sender initialization. Retain actual
commands/logs/objects/results in build/network-receive-c-trials.json. A documented
symbolic receive exception uses a private checked40-byte saved/local/caller view:
sender16,return20,args24/28/32/36. It adds no backing. Local area, typed field/
vtable offsets and existing slot count derive from sizeof/offsetof. Headers,
qualifiers, old assertions, data/COMMONs and compiler settings are retained.

Require all739 prior matches, full completion, required tests/fidelity/database/
export checks, normal actual-index gate, code/data preservation and fresh link/
layout audits. Paired integration must execute complete source receive/system/
sender functions with compiled external COM inputs. It is not a real DirectPlay
session, native game acceptance, original absolute layout or exact executable
equality. No copied bytes, directives, padding, truncated comparisons, guessed
addresses or substitute production helpers are introduced.

## Complete C packet owner

Receive5A1F0/184 now has a qualified ordinary C model in network_transport.c.
The shared header and original caller/frame assertions remain; the assertions
move intact with receive. Its one-DWORD/140C source frame is emitted naturally.
Direct session reloads, unwritten sender scratch, local-player SDK output,
error publication and retry remain. The semantic four-function split, redundant
prototype cleanup and naturally cached dialog calls preserve all20 bodies.
Historical source boundary/language stay unknown. See
[the complete-owner evidence](windows_network_transport_c_recovery.md).
