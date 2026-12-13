# Runtime dialog register and callback reconstruction

Owner crt_runtime_error, complete production decomp/src/crt_runtime_error.c.
Scope __crtMessageBoxA RVA72240/146 bytes; its real _NMSG_WRITE caller is
6F240/502 bytes. Original source/TU boundaries remain unknown. Authenticated
Windows SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first readonly Ghidra reads/xrefs are in build/crt-runtime-dialog-ghidra.json.
Independent complete original instructions and full502-byte caller instructions,
including call46F3D4, are in build/crt-runtime-dialog-original.json.

The previous C emits146 bytes with nine register operand differences: it keeps
the loaded module in EBX and the cached GetProcAddress target in EDI. Native code
uses EDI for the module and EBX for the resolver across all three lookups. Eight
complete-TU C declaration/register/scope variants reproduce those differences.
Eight further explicit typed-resolver C variants differ at10 or18 bytes. All
objects, exact commands and comparisons remain in build/crt-runtime-dialog-candidates
and build/crt-runtime-dialog-resolver-candidates. No C trial is installed.

The symbolic assembly exception retains the evidenced registers, live cache
reads, real imported calls and original branch/return order. It uses no numeric
instruction encoding, padding, byte insertion or compiler/profile override. The
LoadLibraryA call is an indirect IAT call; GetProcAddress is read once after the
first name push and retained across subsequent lookups. Existing local type
declarations remain, without runtime storage. The entire146-byte isolated COMDAT
and all verified references match. Four sibling function bodies/references and
all runtime data in this complete five-function unit are preserved.

Behavior remains deliberately unchanged: failed library/MessageBox resolution
returns0 and retries on later calls; a loaded module is never freed. The other
two callbacks resolve only after MessageBoxA succeeds. Cached callbacks remain
optional, popup lookup requires a nonzero active window, and the MessageBoxA
cache is reread for the final call. No synchronization, NULL callback guard,
argument copy, errno update or failure recovery is added.

Fresh paired component evidence in /tmp/probe-crt-runtime-dialog.py executes the
complete new source functions146/502 with their actual33 compiled initialized
data records,936 bytes and19 resolved data references. It compares against the
authenticated originals and the previous source object, with no original code
fallback in the source lane. All220 cases agree in ordered reads/writes, faults,
GPRs/EIP/EFLAGS, x87 state, stack and data:178 normal cases and42 faults. There
are354 dialog entries,40 real caller entries,842 explicitly modeled API/callback
calls with independent argument/result checks, and280 direct-return oracles.
The prior source exposes66 service-entry register differences and four fault
register differences. Caller coverage includes all18 messages,252 suppression,
unknown codes, the native code0 NULL-text alias, and short/fallback program paths.
Long-name strncpy and console WriteFile paths are outside this component scope.

The six API boundary fixtures are LoadLibraryA, GetProcAddress, GetActiveWindow,
GetLastActivePopup, MessageBoxA and GetModuleFileNameA. They explicitly provide
returns, stdcall cleanup, volatile-register clobbers and declared cache/argument
mutations. They are fixture models, not native loader/window/API implementations.
Fresh whole-CRT native fixture linking archives all59 complete CRT objects but
fails at _Menu_InitModelDataThunk and _WinMain@16. No native executable runs;
that receipt is blocked_link, never a native dialog validation pass.

Full and actual-index rebuilding must preserve all540 prior matches and add
only72240, giving541 matches/487 differences/one blocker among1029 reconstructed.
Fresh production linking and layout remain unfinished. A relocation-aware
function match is not byte-for-byte executable equality or game certification.
