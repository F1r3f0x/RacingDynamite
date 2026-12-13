# Windows network dialog join and host matching

Target standard IGN_WIN.EXE SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner complete decomp/src/network.c; original source filename unknown. Baseline
df4dc00:747 relocation-aware matches,337 differences,zero blockers. Complete
join5A8A0/289 and host5A9D0/369. Preflight and fresh identity-first read-only Ghidra
bodies/callers are build/network-join-host-preflight.log and
build/network-join-host-ghidra.json/-ghidra.log.

Join caches message API and rejects only selection-1. Its returned item is not
validated before clearing the global80-byte descriptor without CLD, setting size
and copying four instance-GUID words. Preserve partial global changes on bad item
and DF-dependent clearing. Open uses one live session with flags1; only negative
status skips the remaining work. Read200-byte player text, scan/copy with original
DF-sensitive REP instructions into the start of the existing200-byte local-state
span, including caps/local-player/active fields. Do not truncate to name80 or
repair those overwritten fields. Then zero all16 name-descriptor bytes with
interleaved argument pushes, install short-name/size16, reload session and create
player. Nonnegative result publishes the actual local output scratch, even if
SDK left it unwritten; negative status retains preceding global changes. Return0.

Host caches message API and rejects selection-1, item-1 or null, then copies the
provider GUID and calls actual matched creation helper while ignoring its status.
Cache text API once for both200-byte local session/player reads. Clear the global
descriptor without CLD, read live application-GUID pointer, write size80/flags44
and interleave four GUID words with Open arguments. Read live session before
max_players23 and the pointer to local session text are installed; then Open with
flags2. Preserve the dangling stack text pointer after return. On nonnegative
Open, read player text, zero/fill all16 descriptor bytes, reload session, create
player and publish output only for nonnegative result. No host copy into the
global local-state name span is added. No null/status/output initialization or
cleanup policy is repaired; SDK failure outputs/mutations retain original effects.

Twelve complete-unit C forms combine typed GUID memcpy/assignment/word copies,
ordinary bulk strcpy across local state, descriptor zeroing and session-cache
barriers. Join emits274..303 and host359..385 against289/369; none matches.
Commands, whole objects and strict results are build/network-join-host-c-trials.json.
Document symbolic exceptions retaining full load/store/register/fault order.
Checked private nonbacking local views retain220/436-byte areas,16-byte descriptors,
16-byte provider GUID and original200-byte text buffers. Existing headers,
qualifiers/assertions, backing, profiles, ranges and bindings remain unchanged.

Require full completion protecting all747 matches, tests/fidelity/db/exports,
normal actual-index gate, preservation and fresh production link/layout audits.
Compiled external Win32/COM inputs are diagnostic only, never production stubs or
actual native/game acceptance. No copied code, directives, filler, shortened
comparisons, guessed addresses or data-size repairs. Original absolute layout and
exact executable equality remain unfinished.

## Qualified compiler-generated C join

Join5A8A0/289 now matches from C with real bulk operations, a complete name
descriptor clear and the original second long-name zero. Its natural55-DWORD
frame/030B flags agree with the authenticated original. The original local-state
name overflow, unchecked item and unwritten player output remain. Host remains
assembly-backed and unfinished high-level recovery. See
[the joint C evidence](windows_network_callback_c_recovery.md).

## Native C host and packet dependencies

Host5A9D0/369 now has qualified ordinary C with its original109-DWORD/1413
compiler frame. All old join/provider/session bodies and frames remain. The
unchanged session callback and enumeration definitions precede host as a tested
compiler condition; native link order is separate. Four packet definitions move
to their shared-header owner, and direct dialog imports retain the native cache.
Every original unchecked output, failure, leak and dangling pointer remains.
See [the two-owner evidence](windows_network_transport_c_recovery.md).
