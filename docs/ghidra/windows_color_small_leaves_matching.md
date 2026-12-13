# Scanline and palette-blend small leaves

Owner color; complete production unit decomp/src/color.c. Affected original
regions are scanline RVA22B0/112 bytes and palette blend RVA464F0/109 bytes.
Baseline542cf15 has532 relocation-aware matches,496 differences and one blocked
mapping among1029 reconstructed functions; all99 complete units compile.
Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first readonly Ghidra bytes/xrefs are retained in
build/color-small-leaves-ghidra.json/log. Independent complete instruction and
inventoried direct-caller inspection is in build/color-small-leaves-original.json.
There is no inventoried direct scanline caller; the three blend calls are in
Menu_Tick. This does not exclude indirect or non-inventoried consumers.

Fresh complete-unit scanline C experiments retain32 actual divisor/evaluation/
register/storage forms with the observed second-slot stride load. Eight have the
native112-byte length, but none matches all instructions. The exception preserves
native registers, caller reads, evaluation order and divide-fault state; no helper,
raw encoding, padding or profile change is used. Its typed32-byte borrowed frame
checks each saved register, return address and all three existing caller slots.
The original loads the second slot into EBX despite its current public name
unused. The first slot is not read. Keep initial signed0/divisor, repeated live
divisor reads, wrapping arithmetic, stride-register updates and both original exit
points. Do not fold the original intermediate A0000/B0000 expressions or remove
register updates that a fault observer can see. Public signatures stay intact.

Fresh complete-unit palette-blend C experiments retain48 actual pointer-view,
counter-scope, register and cached-factor forms. All have109 bytes, but none
agrees in native register scheduling. The documented register/access/fault-state
assembly exception retains the cached factor, copy-only path without source reads,
per-component target/source/source-reread order, wrapping product/truncation and
native counter/flag state before publication. The original NOP at446513
(offset35) is retained; the C candidates already emit it, and no alignment is added.
The typed36-byte borrowed frame verifies four saves, return address and the four
existing inputs. All previous frame assertions, headers, data and maps remain.

All
focused/full comparisons, actual-component/native checks, required tests/audits/
exports and the actual-index staged gate remain required. Original executable
link/layout/equality and native game acceptance remain unfinished reconstruction.


The298 paired cases execute both complete original leaves and both complete
source leaves from one full production unit, without substitute callees or
original-code fallback in the source lane. Ordered accesses/faults, general
registers/EIP/flags, complete64KiB stack/data and physical x87 state agree for220
returns,72 memory faults, three divide exceptions and three exact repeated-state
cycles. A cycle diagnostic stops only after the complete observed machine state
at the scanline backedge repeats, including all mapped mutable memory. These
fixed-memory cycles at divisor-65536 are not counted as successful returns or
bounded-prefix guesses; no guard is added to make the original return. This does
not establish behavior under asynchronous external state changes.

Independent checks cover98 scanline results, three initial-zero-divide contexts,
188 sequential mutable palette-storage/fault outcomes,13 cached-factor caller
aliases, four copy-path source omissions, five source-reread mutations and220
normal ABI checks. Inputs include negative/wrapping factors, malformed/guarded
pointers, readonly output/stack, input/output overlap, caller-slot and saved-register
corruption and private-source aliases. Prior source and rejected native-length C
controls differ in251 full states; prior C differs in60 fault states while public
storage outcomes remain equal. The reconstruction restores original machine and
fault behavior beyond those ordinary storage results.

Fresh pinned native source-unit executables invoke real Win32 exception dispatch
for zero scanline division and readonly output on interpolation/copy paths. Fixed
caller-register seeds avoid incidental register-value matches. Original role checks
observe scanline EBX=second slot and EDI untouched; interpolation uses ESI=source,
EDI=target, ECX=1; copying leaves ESI untouched and uses EDI=target, EAX=1. Candidate
fault offsets are18/98/36, with output still5A. Each freshly linked previous unit
is a negative control and fails those native-role predicates as expected. No
original instructions, substitute source functions or default CRT are linked.
This is native execution of source units under Wine, not of the original game or
proof of its exception-dispatch environment.

The complete14-function source-unit native fixture passes6720 ordinary arithmetic,
alias, classification, search and full pipeline cases with independent checks and
identical trace. All other12 color code/reference tuples, all non-code/COMMON
storage and the other98 production units remain unchanged. The exhaustive nearest
callee stays155 bytes with three unmasked SIB-byte differences; it remains the
one differing color routine. LISA mapping,12 link definitions, original executable
layout, two clean linked builds and native game acceptance remain open.
