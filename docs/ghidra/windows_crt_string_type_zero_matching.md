# String-type wrapper zero comparison

Owner crt_locale, complete production decomp/src/crt_locale.c. Scope is the
six-argument cdecl __crtGetStringTypeA at RVA72870/291 bytes. The existing
mbtowc73060/259 is inspected but remains unchanged and different. Original source
filenames/TU boundaries remain unknown. Authenticated Windows image SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first readonly Ghidra bytes and xrefs are retained in
build/crt-locale-zero-ghidra.json. Independent complete instructions/call windows
are in build/crt-locale-zero-original.json: the classification caller is _isctype
at46F9BC; the unchanged multibyte converter has _input caller47028F. The complete
145-byte classifier is decoded separately and executes in the paired component.
No inventory boundary, symbol correspondence or comparison mapping changes.

The previous291-byte C wrapper differs in two bytes at offsetAB: native CMP
EBX,ESI compares the explicit code page with the zero buffer pointer, while the
compiler emits TEST EBX,EBX. Thirty full-TU typed integer/pointer/zero-expression
and initializer-order C candidates remain different. Thirty-two further existing
declaration/order/register and meaningful-name variants also fail. Exact commands,
complete sources, objects and comparisons are in build/crt-locale-zero-candidates
and build/crt-locale-zero-context-candidates. All preserve the other three bodies;
none is installed. No dead declaration or runtime side effect is added to force C.

The documented symbolic assembly exception retains the complete native register,
stack, compare, probe/cache and cleanup schedule. It calls the real imported NLS
functions and source calloc/free, using existing global names and types. There is
no byte emission, padding, instruction blob, hard-coded API target, flag/profile
change or comparison relaxation. All291 bytes and actual relocations match. The
other three locale function tuples, data, semantic classification initializer,
16-bit wchar_t/four-byte pointer assertions and all other headers remain unchanged.

Behavior is preserved: probe ANSI first, then Unicode; failed probes return0
without establishing a cache. Backend2 defaults a zero locale and forwards ANSI
arguments. Backend1 defaults a zero code page, sizes with conversion flags9,
uses calloc(2, required), converts with flags1, classifies the actual converted
count, and calls free even after NULL/allocation/conversion failure. Unexpected
nonzero backends are stored twice and returned unchanged. No new argument
validation, count cap, allocation overflow guard, error assignment or fallback is
added. The comparison exception does not claim a previous C return-value bug.

Fresh /tmp/probe-crt-locale-zero.py compares original and source executions for
288 cases:244 normal returns and44 faults, with full ordered memory accesses,
faults, GPR/EIP/EFLAGS, x87, stack and data equality. It executes five actual code
functions from three complete units: wrapper291, classifier145, calloc148, free79
and __sbh_find_block81. There are258 wrapper entries,72 classifier entries,
83 calloc entries,75 free entries and52 small-block lookup entries. All244 normal
results and471 modeled API argument sets have independent oracles. The previous
source executes the different instruction in95 cases; this is an instruction
trace difference, not a claim of95 behavioral failures.

The component loads13 actual compiled data records,2618 bytes:2614 authenticated
file-backed bytes plus the four-byte loader-zero heap handle. The latter is
checked against the original section's virtual/raw bounds, not file bytes beyond
its payload. Three actual data DIR32 references resolve. Fixture state explicitly
sets the existing small-block threshold to0 and heap handle to a declared service
handle, retaining default zero new-mode and the empty self-linked small-block
head. Real calloc/free/lookup execute; small-block allocation is outside scope.

Five explicit Windows API boundary fixtures provide GetStringTypeA/W,
MultiByteToWideChar, HeapAlloc and HeapFree returns, writes, stdcall cleanup and
volatile-register clobbers. Cases include lazy probes, unexpected backends,
negative counts, failed sizing/allocation/conversion/classification, unsigned
allocation arithmetic, classifier byte/lead-byte paths, live parameter/global
mutations and guarded source-side reads. API fixtures are not native NLS/heap
implementations. No original-code fallback exists in the source lane.

The fresh native fixture builds a whole59-unit source CRT archive with pinned
CL/LINK and no default CRT. It remains blocked at _Menu_InitModelDataThunk and
_WinMain@16, so the real NLS/heap fixture does not execute. No native API, game or
executable-layout pass is claimed. Full and actual-index comparison must preserve
all541 prior matches and add only72870:542 matches/486 differences/one blocker
among1029 reconstructed. Production linking and exact executable equality remain
unfinished; the four-byte mbtowc comparison difference is still outstanding.
