# Complete floating-exception record bridge in C

Authenticated standard IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Existing crt_fp_exception owner, complete decomp/src/crt_fp_exception.c. Historical
source filename unknown. Baseline2a3a39d has752 relocation-aware matches,332
differences and zero blockers. Scope74DE0/876; preserve handler75150/704 and both
187/232-byte wrappers. Preflight: build/crt-fp-bridge-preflight.log. Fresh read-only
identity-first Ghidra instructions, decompilation and complete callers are retained
in build/crt-fp-bridge-ghidra.json/log;1583 raw bytes are independently checked
against the authenticated PE. Calls4721B7,474C72 and474D50 come from the real
87-exception adapter and two source wrappers. The original extent includes its
entire16-byte switch table; no table, compiler alignment or executable byte is cut.

Twenty-three complete-owner C trials recover the original representation and load
order:10 payload/boolean forms, seven enable-view forms and six view/snapshot
refinements.22 are rejected and the final SDK-shared/raw-first form matches.
The old word-array payload copies emit884 bytes. The checked binary64 payload view,
also present in pinned FPIEEE.H as _FP64, emits876 bytes with native integer MOV
copies; it adds no x87 load/store, NaN conversion, helper call or runtime storage.
Direct field assignments still differ62 bytes in enable publication; scoped SDK
flag views reduce that to20. One reusable _FPIEEE_EXCEPTION_FLAGS pointer, refreshed
for each field after its live control-word snapshot, restores all original loads,
registers and writes. These variables hold real native field/control values; no
unused temporary, forced register, assembly, opcode data or compiler option is added.
Artifacts: build/crt-fp-bridge-c-trials.py/.json/.log, -enable-trials.py/.json/.log,
-enable-refine.py/.json/.log and -c-differences.asm.

Every existing named type, header, SDK/payload/layout assertion, qualifier and data
object remains. Two additional nonbacking assertions check the four-byte SDK flag
view and Cause/Enable/Status offsets4/8/12. Public signatures and record storage do
not change. All three unedited owner functions retain complete tuples. No original
region, comparison rule, binding, profile or unrelated source is modified.

Keep native cause priority and low-bit handling, all88 record bytes including
untouched128-bit payload tails, reserved bits, padding and operand2, live mask/status
loads and raw FP clearing. Each enable field reloads control before locating and
updating its record view. The local exception code stays uninitialized when no low
cause bit is present. The real RaiseException import receives flags0/count1 and the
address of the live record-pointer argument; after resumption read handler edits.
Enable bits clear masks only. Precision restoration deliberately clears rounding
bits0C00 rather than precision bits0300; invalid precision selectors leave it alone.
Copy result high then low with original reload/alias/fault order. No guard, record
zeroing, default code, repaired rounding or new IEEE arithmetic policy is introduced.

Focused build46dd21eda05d42c6b5520e02b77dda4e matches all four complete owner functions:
187+232+876+704=1999 unique original code bytes. Require full completion protecting
all752 prior matches,264 tests, fidelity/database/export checks, append-only histories,
normal actual-index rebuilding gate and fresh production linking/code/data audits.
Preserve all20 native relative network starts and171 linker-fill bytes. This is
relocation-aware function equality, not original absolute placement or exact EXE.

The native diagnostic uses real KERNEL32 RaiseException delivery and continuation
through SetUnhandledExceptionFilter. The initial independent SDK-only smoke is
build/crt-fp-bridge-seh-smoke.log. The component observer links every complete fresh
production object and calls the bridge16384 times across32 low causes, eight masks,
four input rounding/precision values and four handler scripts. Seven live hardware
status-generation inputs and eight raw binary64 high-word patterns cycle through
cases, including signed zeros, subnormals, infinities and signaling/quiet NaNs.
Independent integer/byte oracles check the full pre/post88-byte record, packet code/
flags/count/pointer, return control/result, four saved registers and x87 TOP/clearing.
Handler scripts edit record fields and live control storage. Zero-cause cases seed
the untouched exception-code stack word to one known history; production remains
uninitialized. The first native fixture incorrectly seeded ESI; the authenticated
474E15 load reads native entry ESP-4 (caller pre-CALL ESP-8). Retain that failed
fixture receipt in the first native build before correcting the input seed. The final
pointer build/crt-fp-bridge-native-final.json binds unique source/object/image/map/
command hashes and freshly verified root/raw-helper bodies. Probe entry, oracle
and ABI adapter never enter the production link. No service or production helper
is replaced and no original instructions execute in this observer.

This does not prove every alias/fault interleaving, arbitrary uninitialized history,
unmasked hardware traps, native original execution or game acceptance. Other
functions, original absolute layout, two clean identical builds and byte-for-byte
executable equality remain unfinished.
