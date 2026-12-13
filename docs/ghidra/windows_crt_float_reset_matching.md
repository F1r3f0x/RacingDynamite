# Native floating reset and saved exception context

Authenticated IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline29d20af:273 relocation-aware matches,419 different,1 blocked among693
reconstructed functions and1084 candidates. Existing crt_float_env owner and
complete production decomp/src/crt_float_env.c; typed crt_float_reset.h uses the
pinned Win32 SDK. Target RVA71380/48 bytes. Existing six x87 matches and protected
startup __setdefaultprecision RVA6bbd0/19 bytes remain independent requirements.
All original extents, fingerprints and assertions are retained.

Read-only Ghidra get_program_info precedes function inspection in
build/crt-float-reset-ghidra.json. The project lacks a function object at471380;
raw read_memory/get_xrefs_to fallback after get_program_info is retained in
-raw-ghidra.json for the complete48-byte range and4-byte global. Independent
full original instructions and two inventoried direct caller contexts are in
-original.txt and -callers.json. Native cdecl void _fpreset agrees with pinned
FLOAT.H. Original source filenames/debug symbols remain unknown.

The initialized .data pointer at4bbf48 contains four zero bytes. The original
exception filter46e1f0 (existing Crt_FilterStartupException correspondence) saves
its old value at46e233, installs the second exception-information argument at
46e23d and restores the old value at46e339. Reset captures this pointer once at
471381 before resetting hardware and calling the actual __setdefaultprecision
46bbd0. These four references and nearby instructions are in
build/crt-float-reset-global-refs.json. The source backing is shared, not a null-only
substitute. The later exception-filter reconstruction documented in
windows_crt_exception_matching.md now owns that same cell with its actual
save/install/restore producer; the x87 consumer retains its original typed extern
and code. The earlier build/data reports below remain historical evidence.

The native saved-context access is EXCEPTION_POINTERS.ContextRecord at offset4,
CONTEXT.ContextFlags at0 and CONTEXT.FloatSave at1ch. StatusWord and TagWord are
DWORD fields at context offsets20h/24h. Pinned SDK structure/field sizes and offsets
are asserted, including204-byte CONTEXT,112-byte FLOATING_SAVE_AREA and the exact
CONTEXT_FLOATING_POINT10008h flag. SDK types add no invented layout or padding.
They are declared after existing converters to preserve their declaration history
while compiling the whole production TU. Complete SDK sizes identify the ABI;
the original instructions independently establish only the fields accessed here.

FNINIT is the documented hardware-instruction exception; using waiting FINIT
would change pending-exception behavior. All pointer/mask/field work is C. Reset
calls source-built __setdefaultprecision, then, for nonnull captured information
and any set bit in ContextFlags&10008h, writes StatusWord=0 and TagWord=0000ffffh.
The architecture bit alone therefore triggers repair; do not require the entire
mask to equal10008h. There is no extra ContextRecord null guard, no saved control
word update, no zeroing unrelated context/register fields and no invented unwind
cleanup. No raw opcodes, address guesses, function slicing, padding or relaxed
comparison. Function matches do not prove final linking or executable equality.

The first complete-TU report076826888b344a1ebb2aaab6ca97cdfe matches _fpreset's
entire48-byte extent and preserves all six established x87 matches. The C local
FloatSave pointer naturally emits the native final ADD EAX,1ch after both stores;
there is no fabricated incidental return or extra volatile write. Full4-byte
initialized writable COFF backing agrees with the original zero pointer, recorded
in build/crt-float-reset-data.json. This establishes an address correspondence
and initial data, not the unimplemented filter's runtime lifecycle.

## Raw-word backend

The same module owns raw _statfp RVA75570/17 bytes, _clrfp75590/18 and _ctrlfp
755b0/50. Preflight, seven successful read-only Ghidra requests, complete original
instructions and19 inventoried direct caller contexts are retained separately in
build/crt-float-raw-ghidra.json, -original.txt and -callers.json. These private
semantic names follow the existing inventory; they are not public FLOAT.H APIs.
crt_float_raw.h asserts signed-word/result widths. All hardware accesses use the
same narrow documented assembly exception as the existing x87 wrappers.

The status functions return the raw signed16-bit word extended to EAX, unlike
public abstract _statusfp/_clearfp. _statfp waits; _clrfp captures without waiting,
clears exceptions without waiting and returns the captured word. _ctrlfp waits
to capture the old control word, computes a low16-bit masked replacement, always
loads it and returns the old signed word. It does not return a new abstract mask.
The32-bit C formals preserve ignored upper halves by truncating only the replacement
assignment. The first unsigned16 prototype has the full50-byte extent but four
CX-versus-AX operand differences; unsigned32 formals recover the native encoding.
This is compiler/ABI evidence for the accepted candidate, not recovered debug types.

Report3e246a1765b04a66ba465937032b7928 matches all four additions (133 bytes) and
all six established x87 matches. Only the preexisting65-byte _control87 remains
different by12 bytes. Argument-type probes are retained in
build/crt-float-reset-raw-probes.json. Entire production TUs and whole COMDATs are
compared; no ranges, assertions, opcodes or relocation comparisons are weakened.

## Integration limit

The source-built reset driver in build/crt-float-reset-native compiles with all
SDK layout assertions. It links both the complete new x87 object and the complete
production startup object, using only kernel32 and no substitute precision helper.
The link fails on23 transitive dependencies, including Crt_FilterStartupException,
the floating dispatch callbacks, exception handlers and WinMain. Some dependencies
already have other production units; this two-object attempt is not a complete
production link or proof that all23 are unimplemented. result.json and link.log
retain exact unresolved symbols, and executed=false. No reset/context/hardware
runtime pass is claimed; full source linking and native execution remain required.

An earlier diagnostic executable was inadvertently replaced by the initial failed
link. It was rebuilt from its preserved production object/driver, and its own link
timestamp recovered against the previously recorded SHA256, restoring the exact
historical artifact and original result. This touches only the diagnostic archive,
never IGN_WIN.EXE or production object/comparison bytes. The restoration record is
in build/crt-float-env-native-restore-records/restoration.json; new attempts use
separate output directories. No historical runtime receipt certifies this batch.
