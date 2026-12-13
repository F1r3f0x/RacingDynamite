# Windows network dialog enumeration callbacks

Target standard IGN_WIN.EXE SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner complete decomp/src/network.c; original source filename unknown. Baseline
05b015c:743 relocation-aware matches,341 differences,zero blockers. Complete
provider5A7A0/140 and session5AC40/134 regions. Preflight is
build/network-dialog-callbacks-preflight.log. Fresh identity-first read-only
Ghidra bodies/callers are build/network-dialog-callbacks-ghidra.json/-ghidra.log.

Provider first dereferences dialog context, then tests only GUID Data1 against
685BC400. It inserts the supplied name into list3EB with message143. Index-1
skips allocation. Otherwise GlobalAlloc(42,32) is passed directly to GlobalLock,
even if allocation returned0. A nonnull locked pointer receives eight zero DWORDs
without CLD, then four interleaved GUID DWORD loads/stores. Send list item data
with message151; both message calls read the live import slot. Return1 on all
normal branches. No unlock/free, handle recovery, pointer check or allocation
failure repair is introduced; DF and source/destination overlap remain observable.

Session tests flag bit0 before argument/descriptor accesses, retaining saved
register pushes even for the return0 branch. Otherwise cache dialog-message API
once before reading descriptor name at48, insert into list3EC, then allocate/lock
16 bytes. Interleave four instance-GUID loads/stores from descriptor+8 with
argument pushes and publish using the same cached API. Return1 even for failed
insertion/lock; preserve leaked allocations and all original alias/fault effects.
Timeout pointer is unused. Do not change API caching when callbacks mutate imports.

Eighteen complete-unit C copy/zero variants recover provider140 as the existing
zero loop plus memcpy of the typed GUID. Session memcpy/GUID-copy forms recover
134 but differ by eight register-allocation bytes. Eight explicit API-cache/
pointer variants and sixteen local/register/type refinements still differ.
Commands, full objects and strict results are retained in
build/network-dialog-callbacks-c-trials.json, -c-refine.json and -c-registers.json.
Keep ordinary C for provider; document a symbolic session exception retaining
native saved registers and load/publication ordering. Typed descriptor offsets,
GUID extent and argument offsets derive from sizeof/offsetof. No backing, header,
qualifier, existing assertion, profile, range or address-binding changes.

Require full completion protecting all743 matches, required tests/fidelity/db/
exports, normal actual-index gate, code/data preservation, and fresh production
link/layout audits. External compiled Win32 input scripts are diagnostic only,
never production replacements or native dialog/game acceptance. No copied code,
filler, byte directives, shortened comparisons or guessed addresses. Original
absolute layout and exact executable equality remain unfinished.

## Qualified compiler-generated C callbacks

Provider5A7A0/140 and session5AC40/134 now use matching ordinary C under the
existing STRICT/ordinary-cell context. The direct API form retains the native
cache; explicit caching remains a rejected24-byte difference. Both natural source
frames reproduce original140A/1409. Full-owner preservation and unchanged data,
assertions, profiles and ABI remain mandatory. See
[the joint C evidence](windows_network_callback_c_recovery.md).
