# Compiler-generated native close post

Baseline13c3a65d has733 relocation-aware matches and70 differences, with333
C/C++-only,21 hybrid and379 assembly-backed matches. Game_PostClose12530/21
now uses the direct C call PostMessageA(g_nativeWindow, WM_CLOSE, 0, 0) in the
same complete platform owner. The selected C frontend, existing /G5 profile,
headers, declarations, original extent, imports and caller ABI are unchanged.
Historical source language and original translation-unit boundaries remain unknown.

Fresh identity-first read-only/discard Ghidra evidence is retained in
build/platform-post-close-cpp-current-context/original-evidence.json:4 responses,
SHA2561a5d1701f4a0b8748533c191c63f912fc479fa87a585bc461c1043bfa6565d3b.
The complete21-byte body has SHA256
a4273cc806e5f6887cc388279cff7dd3c3d31bda16354480f1552d4b351d5939;
the complete390-byte WinMain and direct call4121E8 are independently authenticated.
The native FPO record is(0x12530,21,0,0,0x106):one saved register and6-byte prologue.

Fourteen valid complete-owner/leaf C/C++ controls compile. The selected complete
C owner retains every code/reference tuple, complete data/public identity and
all unrelated raw frames; only Game_PostClose's raw FPO becomes the natural
original106 instead of the naked body's zero. C++ leaves also match, but the
whole C++ owner regresses five existing matches and changes public/frame state.
It is not adopted. Current paired C/C++ /G3 controls emit19 bytes; the existing
/G5 conditions emit21. Historical8acb797 had no platform CPU override. Earlier
failed C trials do not establish original assembly.

The plain C call naturally emits the original EBX save before the volatile HWND
read, original four pushes, imported call, restore and return. It adds no unused
local, padding, assembly barrier, new declaration, helper, data or address binding.
The compiler-generated instructions and references equal the protected assembly
reference, retained in Git. Known fault order, ignored API result and all state
remain intact. The calibration corpus retains all22 prior cases and adds this
23rd case across the same14 owners. Its bounded limit is23; a24th case is rejected.
All fingerprints, complete extents, C/C++-only requirements and comparisons remain.

Focused production comparison, fresh calibration, full preservation/completion,
required tests, audits/exports, production link, clean reproduction, Wine smoke
and normal actual-index/commit gates qualify adoption. This improves high-level
source recovery and native frame metadata; original layout and literal executable
equality remain unfinished.

## Historical discovery and assembly reference

The following records describe the earlier assembly adoption and its old scope.
Those implementations and behavioral receipts remain historical; the current
source is the compiler-generated C body described above.

### Native close-post frame and volatile read order

Baseline8acb797:639 relocation-aware function matches,425 differences and one
blocker among1065 reconstructed functions. Existing owner platform retains the
complete decomp/src/platform.c. Scope is Game_PostClose RVA12530/21 bytes.
All other platform functions, owned state, headers, assertions, profile and
mappings remain protected. Original source filename is unknown; the old
annotation's platform.c was a reconstruction filename, not authenticated provenance.
Target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Fresh identity-first read-only Ghidra records in
build/platform-post-close-ghidra.json/log authenticate all21 bytes, the sole
reported WinMain caller4121E8 and its argument window, and the4-byte window cell
at4C539C. The existing PostMessageA stdcall4 IAT correspondence64C3DC agrees
with the original import recipe and indirect operand. No new address is added.
The window cell lies in the writable non-executable PE section's virtual tail;
its initial zeroes are supplied by the loader, not file-backed payload bytes.
The existing source COMMON has exactly four bytes and remains unchanged.

## Complete-unit compiler trials and documented exception

The original saves EBX before reading the volatile HWND into EAX, then pushes
LPARAM0, WPARAM0, WM_CLOSE16 and the saved handle, calls the actual imported API,
restores EBX and returns. The prior19-byte C body omits EBX preservation and
pushes its first outgoing zero before loading HWND. Those stack writes and read
order are observable at protected-memory faults; they are not unused layout
padding. API success/failure is not checked in the original.

Eight complete-unit C forms are retained in
build/platform-post-close-candidates/result.json: direct/void-cast calls,
local/const/register/volatile HWND forms, a discarded BOOL local and named zero
arguments. Seven emit19 bytes, the volatile-local form33; none matches21.
Some rejected forms also rename compiler-private sibling references or affect
other scheduling; their individual strict results are retained and they are not
installed. Ordinary symbolic inline assembly emits24 bytes with compiler
preservation/return code. The naked semantic body emits21 and preserves every
other platform function tuple and all owned data. Compiler commands, sources,
object hashes, logs and comparisons bind the trials to pinned VC4.2 and complete
translation units. Existing compiler options are unchanged.

The assembly exception preserves the real saved-register/frame effects and
volatile-read/API ordering. It uses g_nativeWindow, WM_CLOSE and PostMessageA
symbols, with no opcode array, emit escape, fabricated address, synthetic filler,
range truncation, comparator exception or replacement helper. Historical EXACT
annotations describe behavioral intent; the complete strict result establishes
a relocation-aware function match, not original executable layout.

## Fresh bounded execution

/tmp/probe-platform-post-close.py executes original, new source and the prior
C body separately, mapping only each actual complete body and source-owned window
state. The source lane cannot fall back to original code. PostMessageA is the one
explicit stdcall4 boundary model; no real window message or native API execution
is claimed. The144 cases include72 returns and72 expected guarded faults.
All nine original/source instruction starts execute. Full GPRs, flags, physical
x87 state, stack bytes, ordered accesses, window state, API arguments and fault
events agree. There are96 independent API argument checks and72 independent
return/register/flags/state oracles. Cases vary raw handles, BOOL results, DF,
x87 state, protected window/IAT/frame/return/saved-register memory and API-boundary
stops. Callback-time window changes survive without a second handle read.

The deliberate EBX-clobber fixture is an adversarial boundary observation outside
the normal WINAPI callee-save contract; it does not assert that User32 violates
that contract. The original and new wrapper still restore the saved value.
All144 prior C machine snapshots differ, including24 fault-outcome differences
and12 protected-window write-prefix differences. These are retained negative
comparisons, not old success receipts. The existing COMMON's loader-zero origin
is checked through PE virtual/raw section bounds before use as fixture state.

Fresh reports bind manifest, actual object, prior object and probe hashes.
Full workflow/staged gates must preserve639 prior matches and101 unrelated
runtime units, keep all old history, and export SQLite, SQL, inventory, registry
and both dashboards together. This adds21 matched bytes. The unreconstructed
race storage/roots, shared CRT core schedule, LISA mapping, complete native game
acceptance, production link/layout and byte-identical executable remain unfinished.
