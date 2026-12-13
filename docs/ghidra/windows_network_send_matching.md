# Windows network send and enumeration matching

Target standard IGN_WIN.EXE SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner complete decomp/src/network.c; original source filename unknown. Baseline
03d97ea:741 relocation-aware matches,343 differences,zero blockers. Complete
regions Network_Send5A140/168 and Network_EnumPlayersCallback5ACD0/125.
Preflight build/network-send-preflight.log and fresh identity-first read-only
Ghidra bodies/callers build/network-send-ghidra.json/-ghidra.log retain evidence.

Send uses target0 only for slot1000000h. Other slots must be signed nonnegative,
less than23 and active exactly1; invalid returnsBD6 before argument/session reads.
Load size then data, push both and flags8, read session exactly once, push target,
read/push the existing local-player field, push that session and call its actual
vtable send method at104. No pointer guard or additional global read is added.
Map status8877010E toBE0,887700E6 toBEA,88770082 toBEB,80070057 toBEC,88770096 toBED;
zero returns1 and any other statusBF4. Do not publish an error-line write.

Enumeration has only an equality23 gate, not a repaired range check. Preserve
player-ID publication before descriptor/short-name loads; read count again for
the destination and again after copying. Ordinary strcpy emits the original
REPNE SCASB and DWORD/tail bulk copy, without truncation, capacity checks or CLD.
Incoming DF affects scan/copy exactly as in the original. Save old count, increment
the live volatile count, then mark that saved index active. Count/name/ID aliases
and overlong names retain original side effects and faults; no array end beyond
the established typed views is inferred.

Six initial complete-unit C trials combine a cached session/code-free barrier
with strcpy or explicit strlen/memcpy. Twelve refinements vary session-call
expressions and the count-increment form. The ordinary strcpy plus separate
postincrement matches enumeration125; receive-like cached session C still emits
send169 against168 (prior send173). Retain commands/objects/results in
build/network-send-c-trials.json and build/network-send-c-refine.json. The
symbolic send exception preserves full native register/load/fault ordering;
existing typed field/vtable offsets and slot count derive from sizeof/offsetof.
No instruction blobs, directives, filler, range changes or comparison weakening.

Require full completion protecting all741 matches, tests/fidelity/database/export
checks, normal actual-index gate, code/data preservation and fresh production
link/layout audits. Compiled external COM input probes are diagnostic, not real
DirectPlay/native game acceptance. Original absolute layout and exact executable
equality remain unfinished.

## Complete ordinary-cell C recovery

Network_Send5A140/168 is now compiler-generated C. In the consistently ordinary
session-cell/STRICT context, a direct call retains the native single receiver
read. A shared invalid-slot exit removes the duplicated C error block and
preserves every network sibling. Two complete66-owner controls retain all804
code/reference tuples,791 frames, storage/publics and all existing matches.
Historical failed trials remain context-specific evidence, not assembly proof.
See [the full C recovery](windows_network_send_c_recovery.md) for the original
caller evidence, seven controlled source trials, full gates and release limits.
