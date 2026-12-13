# Native dialog-control argument lifetime

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline29a1183:361 relocation-aware matches,452 different,2 blockers among815
reconstructed functions. Owner: network, complete production network.c. Edited
RVA5a6f0/29 bytes. Expanded preflight includes compiler-affected differing entries
5a710,5ab50,59e80 and label-renumbered5a3c0. No header, layout assertion, original
range, compiler setting or symbol address changes.

## Original instruction/caller evidence

Fresh read-only program identity, metadata, complete instructions, decompilation
and xrefs all succeed in build/network-dialog-enable-next-ghidra.json. The
original function loads enabled from ESP+Ch first, control ID from ESP+8 and
dialog from ESP+4. It pushes enabled, control ID, dialog, then calls GetDlgItem.
That two-argument stdcall consumes only its own arguments, leaving the saved
EnableWindow BOOL on the stack. The helper pushes returned EAX and calls
EnableWindow, whose stdcall cleanup removes both remaining arguments. The helper
returns with ordinary RET/caller cleanup of its own three DWORD parameters.
EAX retains EnableWindow's result, despite the semantic source void interface.

The original imported cells64c404 and64c400 identify GetDlgItem and EnableWindow
in USER32.dll. The audit independently derives those identities from the
original PE import table and verifies the complete source object's two actual
DIR32 references. Eleven recorded direct callers come from dialog initialization
and dialog procedure paths. Every declared original extent and its inventoried
caller instructions are retained in network-dialog-enable-original-callers.json
inside audited build directories. No indirect-call completeness claim.

The previous C temporary forced GetDlgItem to finish before reading enabled.
Replace that pair of statements with the nested expression
`EnableWindow(GetDlgItem(dialog, control_id), enabled)`.
The pinned VC42 compiler now evaluates and pushes the outer enabled argument
before evaluating the nested call, matching the original lifetime exactly.
This is demonstrated compiler behavior, not an ISO C evaluation-order guarantee
or a claim about recovered historical source spelling. No new validation,
BOOL normalization, window lookup, fallback, assembly or copied bytes.

## Complete-unit comparison and incidental compiler effects

Focused complete build9d04f0085c45436aa3d8fee1c40ef294 compares all20 network
functions:5 matches and15 different. All four prior matches survive. The entire
29-byte helper agrees after actual import relocations are resolved, SHA256
cd0cd489f1ddc51e8da3bdd1c5d202f18fddbb3d488cb2ad87fdfbec7a3cd555.

Three unedited, already-different functions change register allocation or operand
encoding: DialogEnumerateSessions193/193, DialogFreeListItems85/85 and
PollPlayers701/701. Reviewed instruction diffs are saved in each audited build.
Their source bodies remain unchanged and no new matching/native integration
claim is assigned. DialogProcedure's complete572 code bytes are unchanged;
seven compiler-local relocation label names change. Each old/new label is
independently checked as LABEL storage in the same owning code section, with
identical in-bounds offsets564,544,157,203,257,488 and534. This is a source-object
identity audit, not an original-region comparison or an extent exception.
All16 other network runtime definitions (including that procedure), runtime
data/directives/COMMON and all77 other production units remain unchanged.

## Component checks and remaining scope

The audit executes the full original and full source-built helper for8,192
boundary/seeded cases, including raw32-bit BOOL values, arbitrary handle/ID/API
result words, and API fixtures that mutate the original argument slots after
the first call. Independent expected arguments confirm GetDlgItem receives the
original dialog/ID, then EnableWindow receives the returned control and original
enabled. All registers, EFLAGS, stack bytes/accesses and stdcall/cdecl cleanup
agree. In a specific mutation witness, the original/new helper forwards1 while
the prior source forwardsFFFFFFFE after the slot changes; the former late read
is not silently treated as equivalent. Three paired fault probes cover an
unreadable enabled argument, inaccessible IAT and unavailable first API target.

API hooks are explicit emulator-only fixtures, not production stubs, linked API
substitutes, or actual USER32 dialog/network execution. No native whole-network
or whole-game acceptance is claimed. Full workflow completion, required tests,
fidelity/audit/export checks and the normal actual-index gate must preserve all
361 prior matches and export the genuine new result to SQLite and both dashboards.
The two code-region blockers,28 unresolved link symbols, original executable
layout and byte-for-byte executable equality remain unfinished.
