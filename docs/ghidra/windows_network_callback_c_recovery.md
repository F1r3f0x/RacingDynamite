# Matching C for DirectPlay dialog callbacks and joining

Owner: complete `decomp/src/network.c`. Targets are provider callback5A7A0/140,
session callback5AC40/134 and join5A8A0/289. The preceding send batch has733
relocation-aware source matches,70 differences and zero blockers among803 source
functions; its matched forms are342 C/C++ only,21 hybrid and370 whole assembly.
Pinned default runtime libraries remain external provenance.

## Authenticated evidence and original behaviour

Original image SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The three complete fingerprints, in provider/session/join order, are
`cbd59c242e9e70e374922643cbe37b586cbd699ab41aaac635070bd47b4c5fc6`,
`c60fc3e50169c5fa0c0a28965653c1da0331ac736de3ac0aba4c060dd52fd389`,
and `f8f9bf5f8433153675dbae29ac99e0a83beddeb9ad1bbe2e0b24e2f8c25975a2`.
Fresh identity-first Ghidra reads include whole bodies, callback references,
original caller windows and the actual session-creation callee. Every returned
byte is independently checked against the authenticated PE; analysis is discarded.
Callback evidence has seven responses, SHA256
`343c97589695adcad0e55c58730ff3522e2dd9ccd20de85978ee4157f0ef2c12`.
Join evidence has eight responses, SHA256
`bc9e8547b15fc5a000486bb432141fe4a45ebe1bd0e4527e12cc4da1f3b57c65`.

Provider first dereferences context, then tests only GUID Data1 against685BC400.
It inserts the supplied name into list3EB. Successful insertion allocates32 bytes
and passes the allocation directly to GlobalLock even if allocation returned0.
A nonnull lock receives eight zero DWORDs, the16-byte GUID, and item-data
publication. Original DF-sensitive REP behaviour, overlapping GUID effects,
leaked handles and unconditional return1 remain. No unlock, free or repair is added.

Session tests flag bit0 before descriptor/context loads; that branch returns0.
Other paths insert into list3EC, allocate/lock16 bytes, interleave four GUID
loads/stores with argument pushes, and publish through the original cached
message API. Ordinary direct API calls produce that cache in the pinned compiler;
an explicit source function-pointer cache is a rejected different result. Timeout
is unused. Failed insertion/lock still returns1 and retains original leaks.

Join rejects only selection-1. The item pointer is unchecked before the complete
80-byte global descriptor clear and16-byte instance-GUID copy. Open uses flags1;
only a negative result skips the rest. GetDlgItemTextA receives the original200-byte
buffer. Ordinary strcpy targets the start of the existing200-byte local-state
object, preserving overwrites of caps/player/active fields beyond its80-byte name.
No truncation, pointer guard or new backing is introduced.

The original clears all16 name-descriptor bytes, then installs size16, short name
and an explicit long-name zero. That second long-name zero is retained. CreatePlayer
uses an unwritten player output slot; nonnegative status publishes whatever the
SDK left there. Session is reloaded after the callbacks. Child failures, partial
state, DF-sensitive bulk operations and unconditional return0 are preserved.

## Controlled C recovery and native frame records

Current frontend stays C, pinned CL10.20.6166 /TC /O2 /Gy /Z7, with the already
qualified owner-local STRICT model and consistently ordinary session cell. Headers,
profiles and bindings are unchanged. Historical language, SDK switches, qualifiers
and translation-unit boundaries remain unknown; SDK structures do not prove C++.
Older failed C trials describe their compiler contexts and do not prove assembly.

Seventeen complete copied-owner controls retain actual sources, commands, objects
and logs. Unchanged copied-source/header-path controls retain all20 matches.
Provider and direct-message session C each recover their complete bodies. Their
joint control retains every raw code/reference tuple. Explicit message caching
instead differs by24 bytes and is rejected. All20 baseline functions are freshly
required and independently recomputed from actual objects.

Restored byte-loop join is241 bytes. Genuine bulk operations recover290. Clearing
the complete name descriptor recovers the native zero register and opening
schedule but emits285 because the later explicit long-name zero is missing.
Restoring that observed field write, in three ordinary initialization orders,
recovers all289 bytes. The selected size/short-name/long-name order is combined
with both C callbacks; all20 matches survive. No dummy declaration, padding,
instruction payload, donor, new assembly or shortened comparison is used.

Two full66-owner canonical builds must retain all804 raw instruction bodies,
425536 code bytes, all data/public identities, code flags and733 matches. Only
GUI own-section label spellings may change at independently verified identical
offsets. Every existing source/header layout assertion remains; only obsolete
local assembly-offset enums are removed. Prior assembly remains in Git history.

The three source frame records now naturally reproduce original debug metadata:

| RVA | Bytes | Local DWORDs | Argument DWORDs | Flags |
| --- | ---: | ---: | ---: | --- |
| 5A7A0 | 140 | 0 | 5 | 140A |
| 5AC40 | 134 | 0 | 4 | 1409 |
| 5A8A0 | 289 | 55 | 1 | 030B |

Those original records are read from physical file offsets907456,907536 and907488.
No frame is patched. The other788 compiler records remain unchanged. The prior
naked producers emitted zero local/flag fields; they are not retained as original
metadata when the real compiler now emits authenticated native fields.

## Full gate and limits

Normal adoption requires unchanged25-case/15-owner/105-control calibration,
completion, all required tests/audits/exports, pinned-default-library linking,
independent clean reproduction, fresh paired game smoke and the normal staged
and commit gates. Intended forms are345 C/C++ only,21 hybrid and367 whole assembly;
totals remain733 matches,70 differences and zero blockers.

Executable equality is still unfinished. Frame corrections do not establish
original absolute layout, remaining metadata, physical Windows operation or live
DirectPlay multiplayer parity. Wine game smoke does not exercise a real joined
session. Blocked/different functions and assembly/hybrid recovery remain debt.

Research: `build/network-dialog-callbacks-current-context/` and
`build/network-join-ordinary-cell-current-context/`.
Canonical/full-gate receipts: `build/network-dialog-c-recovery/`.

The first full validation retained all733 matches and passed840 tests, but its
independent clean link differed in one unwritten MISC reserved byte. That failure
is retained; it does not qualify reproducibility. Basename-only compiler-output
controls retained every code/data/frame identity but still failed the reserved
check. The renewed batch additionally pins the generic deterministic guest-heap
condition described in [the host evidence](windows_linker_heap_reproducibility.md),
and requires fresh full validation against the changed input closure.
