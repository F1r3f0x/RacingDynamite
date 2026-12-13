# C packet owner and native dialog dependencies

## Scope and source hypotheses

The affected authenticated Windows ranges are Send5A140/168, Receive5A1F0/184,
HandleSystemMessage5A2B0/96, ResolveSenderSlot5A310/166, DialogProcedure5A3C0/580,
DialogHost5A9D0/369 and DialogEnumerateSessions5AB50/225. Four packet definitions
move to `decomp/src/network_transport.c`, sharing the unchanged `network.h`.
Session/data definitions, player polling and dialogs remain in `network.c`.
Every definition has one actual owner; native code order retains the same four
RVAs/extents/symbols with their new source paths. No original file boundary is
asserted. Both selected frontends are C; historical language remains unknown.

The separate owner is a semantic packet/result-dispatch family. It defines no
runtime data. It includes the real `geputget.h` error-line declaration and the
real session/player ABI from `network.h`. The four redundant local packet
prototypes leave the dialog owner; their public header declarations remain.
The checked40-byte receive saved/local/caller view and all four assertions move
intact with receive. Existing code, cells, original zero values and all other
layout assertions remain.

## Authenticated instructions, callers and behavior

Identity-first Ghidra inspection recorded44 responses in
`build/network-transport-c-recovery/original-evidence.json`, SHA-256
`677f33f2422c212edb6d23f7146eda247f2fc45e16dd3416dcd1f501017c0eaf`.
Every returned instruction/caller byte was independently checked against the
hash-authenticated PE. No analysis changes were retained. Earlier independent
send/receive, host and enumeration controls remain under their named build
folders; all evidence targets the same standard Windows original.

Receive retains its uninitialized receive-all sender scratch, exactly one live
session per iteration, selected-slot validation, SDK overwrite of local-player
identity, original system/player result dispatch, shared error publication and
system-only retry. No status, capacity, stale output or alias repair is made.
The sender's exhausted active lookup still occurs before its final count test.
Host retains full descriptor/name clears and the observed second long-name zero,
ignored creation failures, cached text API, dangling stack session-name pointer
and unwritten player output. Enumeration retains provider guards, ignored session
creation status, real GUID copies/80-byte clear, live application/session reads,
list reset and callback flags. Prior provider/session/join C bodies remain intact.

DialogProcedure uses direct real SendDlgItemMessageA calls. The compiler itself
retains the native import cache and register roles; the prior explicit C cache
local/assignment disappear. The whole580 bytes, including compiler alignment,
five relocated table words and eight selector bytes, remain unchanged. All
seven renewed own-section labels retain their original targets; none enters
the global address namespace. The complete16-byte immutable interface GUID at
47B590 retains the same source-owned spellingS25560, value and offset.

## Controlled complete-unit experiments

`build/network-transport-owner-controls/conclusion.json` independently audits
ten pairs/twenty actual complete-unit compiles. The initial C split matches all
four packet functions while disturbing three dialog schedules. Removing only the
redundant local packet declarations restores cleanup and the session callback.
Direct imported-message calls restore the last31-byte dialog register cycle.
Receive's original assertions can move to its real owner without a regression.
The selected complete pair retains all20 raw bodies, storage/publics, code flags,
assertions and only three new natural frame records.

A complete C++ transport control with explicit C linkage compiles but differs in
receive by8 bytes and sender by4. That result establishes frontend feasibility,
not historical language. Three monolithic C controls remain different in sender,
cleanup or enumeration; they do not qualify an alternative owner arrangement.
Five earlier newer-context receive trials likewise retain receive184 but regress
siblings. Failed trials are unfinished evidence, not proof of original assembly.

Two fresh canonical builds then exercise all67 real production owners, the real
four-function database/module assignment and actual native order recipe. Full
focused checks return0; full803-function checks honestly return1 for the existing
70 differences. Both preserve733 matches and report348 C/C++-only,21 hybrid and
364 assembly-backed matches. All804 raw instruction bodies/reference identities,
425536 code bytes,1909 publics, initialized/zero storage and code flags repeat.
Only the following compiler-emitted frames change; the other788 remain identical:

| Routine | Original extent | Natural local DWORDs | Arguments | Native flags |
| --- | ---: | ---: | ---: | ---: |
| Receive5A1F0 |184|1|4|140C|
| DialogHost5A9D0 |369|109|1|1413|
| EnumerateSessions5AB50 |225|24|1|030A|

The canonical trial restores source/order/module files and the exact parent
SQLite bytes after testing. Its manifests, real objects, comparisons, signatures,
source hashes and restoration receipt remain under
`build/network-transport-c-recovery/`. There is no function donor, original
instruction payload, padding, inline barrier or new assembly exception.

## Qualification and limitations

The25-case calibration corpus and fifteen existing owners remain, including
network cleanup; no case is removed or bound raised. Compiler/SDK profiles,
shared headers, address correspondences and pinned default libraries remain.
The pinned deterministic LINK host and strict raw MISC verifier remain unchanged.
Full completion, all841 tests, source/data/frame audits, exports, actual-index
and commit gates, production linking, independent clean reproduction and paired
actual-game smoke are required before commit.

Setup59D40 remains assembly-backed recovery debt. Eight copied pair controls
(sixteen complete units) retain the ordinary model's205 bytes but differ in
initial scalar/bulk scheduling and sibling registers. Making two setup-only
state words ordinary has no benefit; their existing qualifiers/zero cells stay.
A parent-unit G5 control regresses eleven matches and is rejected. Polling also
remains assembly-backed. No original-assembly conclusion follows from these
finite failed C controls. Original executable layout/non-code metadata, all70
function differences and literal executable equality remain unfinished.
