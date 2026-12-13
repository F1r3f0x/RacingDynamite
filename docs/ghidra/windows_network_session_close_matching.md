# Windows DirectPlay session teardown matching

Target standard IGN_WIN.EXE SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner complete decomp/src/network.c; original filename unknown. Baselinee5b0d68:
737 relocation-aware matches,347 differences,zero blockers. Complete scopes are
Network_CloseSession59E10/97 and Network_DialogCloseSession5A610/104. Fresh
identity-first read-only Ghidra covers complete bodies, original callers and
session/state cells: build/network-close-ghidra.json/-ghidra.log, preflight in
build/network-close-preflight.log. Existing shutdown notes are behavioral history.

Both entries test the volatile session first. Ordinary close accepts modes3/4;
dialog close also accepts1. Preserve repeated live mode reads. The teardown reads
the local player before reloading session, then calls DestroyPlayer at vtable36,
Close16 and Release8. Each call uses one live session reload shared by its self
argument and vtable lookup. A callback can replace the global pointer for the next
call; null replacement faults rather than adding a guard. Every return value is
ignored. Clear the pointer only after Release returns, including replacement
pointers published by Release itself. No new ownership repair is added.

Ordinary close clears multiplayer mode then state4BAB00 on every return path,
using the original XOR/flags schedule. Dialog close clears only mode and retains
state4BAB00. Nonnull pointers in other modes are retained, even after mode clears.
No extra player check, mode clamp, retry, cleanup or failure policy is introduced.

Eight complete-TU C forms vary player temporaries, code-free barriers and local
declaration order. They remove duplicate volatile session reads but emit95/102
bytes versus97/104, with different EAX/ECX operand/register and fault schedules.
Original C emits115/122. All actual commands/logs/objects and strict results are
retained in build/network-close-c-trials.json. Documented symbolic exceptions use
existing NetworkLocalState/NetworkSessionVtable offsetof constants. Headers,
qualifiers, named types, old assertions, globals/COMMONs, correspondence addresses
and compiler settings remain. No new storage, copied bytes, directives, padding,
trimmed ranges, relaxed comparisons or replacement production APIs.

Require all737 established matches, full completion, required tests/fidelity/
database/export checks, normal actual-index gate, preservation and fresh link/
layout audits. Paired execution uses compiled external COM reply/mutation inputs,
never linked as production replacements. This is not a real DirectPlay network,
native game acceptance, original absolute layout or exact executable equality.

## Complete-owner preservation

The first full gate rejected a sender-slot CMP/branch schedule change at5A310 and
an unresolved compiler-renamed GUID operand in the established session creator
5A830. Retain both earlier matches. Current private symbol
_g_networkDirectPlay2aInterface$S25499 denotes the same16-byte readonly numeric
GUID at47B590 previously referenced as$S25494. Fresh identity-first original
creator/sender bodies, callers and GUID bytes are in
build/network-close-preservation-ghidra.json/-ghidra.log. Numeric GUID fields,
complete source extent/flags/ownership and absence of duplicate old source backing
are checked independently. Add the current correspondence; preserve all old
bindings, including the unused old spelling. No address is inferred from candidate
instruction operands, and no additional data or new session-creation match is counted.

Eight further C comparison-order/register-hint forms do not recover both original
sender CMP/branch pairs. Retain its entire166-byte established tuple with a
symbolic producer derived from existing word/active-field types. Keep HRESULT
mapping, five-word caller ABI, live count rereads, active-array access even for
zero/negative count, unchecked indexing and out-slot publication. No new match
count or safety repair. Sources/objects/logs/results are retained in
build/network-close-preservation-c-trials.json. The fresh sender evidence above
and normal full/index gates protect the original tuple.

## Recovering the sender lookup in C

The dynamic receive caller at VA 0x45A1F0 calls the system handler at 0x45A25F and the sender lookup at 0x45A286. The caller pushes five words for the lookup and releases 20 bytes. The lookup writes one signed slot through the first argument on success. The payload and size arguments have no memory accesses. The system handler returns two distinct results for the message tags 0x31 and 0x101, with the same live global cleared for both.

The five error exits in the first 72 bytes of the sender lookup precede access to the player table. The success path sets a signed slot to zero, tests the live count at VA 0x50F7A8 and starts a byte displacement for the 32-bit tables at 0x50F7B0 and 0x50F878. At each step it checks the ID first and checks the active word only for an equal ID. It advances the displacement by four and the slot by one, then reads the count again. It tests the active word for the resulting slot even on loop exhaustion or with a nonpositive count. A matching active value must equal one during the scan. The post-scan test distinguishes zero from any nonzero value. The C body preserves the unchecked access and the later signed bound test.

The historical C body in commit `6d95331f0c4d07079892f503b793214491a77212` was rebuilt in the current complete network unit. Its single-index loop produced 166 bytes with five differing register-encoding bytes. Expressing the simultaneous ordinal and byte displacement in C recovered the full sender body but changed the dialog procedure. Reading the system message tag directly in the preceding switch preserves the original single read and its full 96-byte body. With both changes the sender's six DIR32 operands and all 166 bytes match, and every sibling retains its entire code and relocation tuple. The dialog's switch table and its target symbols retain their previous identities. The recovered FPO record reports one saved nonvolatile register and five argument words, matching the original 166-byte record. The previous naked implementation's record lacked the saved register.

Pinned VC++ 4.2 compiles the full unit as C on both tested hosts. The SDK's default C++ DirectPlay interface rejects the recovered C vtable spelling. Two complete C++ controls used the SDK C interface with its reference argument, or its virtual QueryInterface and Release calls. With explicit game C linkage the sender still occupied 166 bytes but differed in four and nine bytes respectively. Default linkage also changed game symbol spellings. The DirectPlay method table is SDK evidence. These experiments establish a viable C reconstruction of the receive branches and leave the original language of this game unit open.

The original and relocated source body passed 164 paired normal executions and 24 paired access-fault executions. They covered every explicit status, ignored payload arguments, negative and empty counts, a full 23-player table, missing or inactive IDs, output aliasing live globals, and both settings of the direction flag. A separate return-value and slot oracle was applied to every normal execution. Register state, flags, fault instruction, ordered accesses and complete mapped pages were compared. The fresh Ghidra identity, body and caller report has SHA-256 `d5a06754269bd244b83660aa01d9aad6850125c6f8e3dfe01bb2882f279d4d19`. The relocated sender code has SHA-256 `1079ef9f2e72b1226dfc9b5c0caebfbad0e42c26660da0ed9c4d0db343516877`.

## Qualified compiler-generated C shutdown

The full97/104-byte bodies are now recovered in ordinary C with a consistently
ordinary session cell and the pinned SDK STRICT handle model local to network.c.
A used sender declaration order preserves its166-byte schedule. All20 network
functions and all804 code bodies/791 frames across66 owners survive two canonical
builds. The newS25560 GUID correspondence retains the same full16-byte backing,
original47B590 address and every earlier alias. Failed older trials did not prove
original assembly or language. See
[the full C/SDK evidence](windows_network_shutdown_c_recovery.md) for controlled
failures, actual callback semantics, full gates and unfinished release limits.
