# Complete network dialog and cached API schedule

Authenticated standard Windows target SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Baseline `a01eedf`:761 relocation-aware matches,323 differences,zero blockers,
46 unreviewed. Owner: `network`, complete production `decomp/src/network.c`.
Scope declares all20 owner RVAs; actual source edits are controller5A3C0/580 and
provider callback5A7A0/140. No header, qualifier, layout assertion, range, compiler
option, correspondence or runtime data changes.

## Original evidence and C controller

Fresh identity-first read-only Ghidra root/caller evidence is retained in
`build/network-dialog-schedule-ghidra.json` and
`build/network-dialog-provider-schedule-ghidra.json`. Independent PE read and xref
authentication is in their corresponding `-authentication.json` files. The
controller's580-byte hash is e079e73b381b0a5854564c28a60ba299940b6ce0ab414fc54d653660b5456fdd;
the provider's140-byte hash is cbd59c242e9e70e374922643cbe37b586cbd699ab41aaac635070bd47b4c5fc6.
Setup59D40 passes the controller to DialogBoxParamA; initialization5A680 passes
the provider callback to actual DirectPlayEnumerate. These are callback-address
references, not direct CALL instructions or an indirect-call completeness claim.

The original enumeration command caches the imported SendDlgItemMessageA pointer
in EBX at45A526, clears busy, obtains the count into ESI and retains both across
four real enable calls. It tests count against-1 and0, then uses the same cached
API for selection. Existing ordinary C has only six differing register bytes.
Function-scoped explicit cache declarations still differ28/31 bytes. Scope both
the correctly typed WINAPI function pointer and LRESULT count inside case3F0,
with the cache assignment immediately after real enumeration and before clearing
busy. This ordinary vintage C produces the complete580-byte match, including all
549 executable bytes, three alignment bytes, five relocated switch DWORDs and
eight selector bytes. Preserve the outer/inner switch, low16-bit command
selection, busy gate, mode publications, ignored return values and exact callees.
No new validation, altered UI policy, assembly switch or copied table bytes.

The focused trials retain full source files, compiler objects/commands and
comparisons under `build/network-dialog-schedule-candidates`,
`build/network-dialog-lifetime-candidates` and
`build/network-dialog-cache-type-candidates`. Historical experiments in
windows_network_dialog_control_matching.md/windows_network_order_matching.md
remain historical failures; this scoped cache is the newly successful C form.

## Preserving the established provider match

The newly used function-pointer type changes VC4.2's later provider allocation:
context/dialog versus provider use different scratch registers, and the provider
argument is loaded before the context dereference. Its complete extent remains140
but17 bytes differ. This is a prohibited regression until resolved. Twelve fresh
complete-owner provider C forms (nested allocation, dialog initialization,
allocation/index/item scopes, GUID/byte views, scalar GUID copy, memset, explicit
provider snapshot, signed loop index and do/while clear) do not retain its match.
Used pointer/function typedefs also fail the controller or callback. No failing
trial is adopted. Artifacts: `build/network-dialog-provider-lifetime-candidates`
and `build/network-dialog-provider-view-candidates`.

Document one symbolic assembly exception for the complete callback to stabilize
its existing original schedule. Context is read first, then the four original
callee-saved registers are pushed, the HWND is dereferenced, and provider Data1
is compared with685BC400. Successful add-string obtains GlobalAlloc(42h,32) and
GlobalLock. A nonnull lock zeroes eight DWORDs with REP STOSD without CLD, copies
the16-byte GUID with the original interleaved loads/stores/pushes and publishes
the locked pointer as item data. Always return1/RET20, including ignored providers,
add failures and lock failures; preserve the allocation leak on lock failure and
incoming-DF bug. Existing SDK types size the32-byte item, clear count and argument
slots. No instruction blobs, filler, extra state, callee substitutes or removed
assertions. The compiled callback function/reference tuple is identical to HEAD.
All20 complete network functions now match; only the controller tuple changes.

## Native and link validation boundaries

The observer links all complete production owners and data/import support. Hidden
real USER32 STATIC/COMBOBOX/BUTTON controls supply local input. It invokes the
actual controller/provider, real enable/enumeration/free-list/close/join/host
helpers and real GlobalAlloc/GlobalLock/GlobalHandle/GlobalUnlock/GlobalFree.
No API patch, fake production callback or replacement helper is linked.
Refresh fixtures leave provider selection empty, so real enumeration returns
before creating a DirectPlay session. Host/join fixtures likewise use no selected
provider/session. A hardware execution breakpoint guards the real create-session entry throughout
the hidden-control phase and fails on any entry. No session is created, discovered
or contacted.

Hardware execution breakpoints record eight enable calls and one enumeration per
refresh, including HWND/ID/BOOL, busy and mode state and the retained count in ESI.
Some fixtures reset session contents at the first real re-enable entry; the
original count must still control join enabling while the real helper resumes.
Provider fixtures verify the real combo text/item data, GUID plus zero suffix,
movable global allocation and release. The existing free-list's control IDs,
leaks/failures and lack of item-data clearing are unchanged; the observer resets
controls after the real free to avoid revisiting dangling item data.

Two terminal native processes verify inaccessible provider context and GUID reads,
including actual root fault EIP, selected registers and saved ABI words, then
exit without repairing/resuming the fault. Other existing native checks remain.
These synthetic hidden-control tests do not execute DialogBoxParamA/modal UI,
provider enumeration, selected-session network operations, incoming DF1, allocation
failure paths or complete-game acceptance. Original native execution is unproven.

Full completion must preserve all761 previous matches and runtime storage, refresh
SQLite/SQL/inventory/both dashboards, and pass required tests/audits and normal
actual-index gate. Fresh pinned linking checks all1087 complete bodies,114 original
imports, original-relative network starts and171 generated gap bytes. The entire
4109-byte network span now agrees when actual relocations are normalized through
verified original correspondences. Original absolute placement and literal linked
span equality remain distinct. All322 other differing functions,46 unreviewed
entries, remaining data/layout, two clean identical builds and exact executable
equality remain unfinished.

## Measured batch results

The candidate fresh-link audit confirms all20 original-relative starts and the
complete4109-byte normalized span, including171 original CC gap bytes, with zero
differences. All1087 source-built bodies and114 original imports remain bound.
The only changed complete function/reference tuple is the580-byte controller;
the other1086 tuples, all runtime storage and every previous match are preserved.
Full comparison records762 matches,322 differences and zero blockers. Unique
matched code increases580 bytes to183147.

The native suite passes3758 cases and7760522 independent checks. New coverage is
256 actual controller calls,64 provider calls,1024 hardware-observed real enable
entries and128 real enumeration entries. Fifty-three relevant complete roots/helpers
are independently verified in the native observer image; all1087 remain retained.
All nine terminal fault probes pass, including provider context and GUID reads.
The regular Windows controls remain hidden; provider/session selections remain
empty on paths that could otherwise create or contact a DirectPlay session.
This focused Wine validation is not modal dialog or full network/game acceptance.

## Compiler-managed import cache

The two-owner packet/dialog model retains the complete580-byte controller with
direct SendDlgItemMessageA calls. The explicit cache local/assignment is removed;
VC4.2 retains the native cache/register schedule itself. All table/alignment/
selector bytes and seven same-offset own-section label references remain.
Removing four redundant local packet prototypes is a meaningful ownership
cleanup; their shared-header declarations remain. See
[the C packet/dependency evidence](windows_network_transport_c_recovery.md).
