# Complete command-line parser schedule

Baseline ff6711c has637 relocation-aware function matches,427 differences and
one blocker among1065 reconstructed functions. Existing owner crt_arguments
retains complete decomp/src/crt_arguments.c and unchanged header assertions.
Declared scope is parse_cmdline RVA6E6C0, complete466-byte extent. The matched
155-byte _setargv initializer, all owned state, callees, code ranges and verified
address correspondences remain unchanged. Target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

## Original evidence and compiler limitation

Fresh identity-first read-only Ghidra records are retained in
build/crt-arguments-schedule-ghidra.json/log. They authenticate all466 bytes,
decompilation, both direct callers46E65D and46E69D and their argument windows,
and all257 bytes of the shared multibyte table4BBF58. The callers are the actual
count and copy passes in _setargv. This batch adds no new address assumptions.

The former C parser emitted475 bytes. Thirty-two complete-unit C trials varied
shared count-only cursor advancement, explicit loop termination, register-qualified
parameters and local declaration order. Sixteen retain475 bytes and sixteen
emit469 bytes; none matches. Every trial preserves the exact _setargv function
bytes/references. Sources, compiler commands/hashes, objects and strict results
are retained in build/crt-arguments-schedule-candidates/result.json. Ordinary
inline-assembly schedules add compiler preservation and emit473 or472 bytes.

The documented exception uses semantic symbolic naked assembly for the native
read, write, register and branch schedule. Its complete466-byte COMDAT matches
through all four existing table DIR32 operands with their actual+1 addends.
Seven further array-address syntax trials are retained in
build/crt-arguments-address-candidates/result.json. The selected table[register+1]
form preserves both real register indexing and relocation. Three address forms
match, including the selected form; two forms compile incorrectly without the
register index, and two fail compilation. Those rejected forms are not executed
or installed. The initial assembly trial also had the missing-register form and
is only rejected compiler evidence, not behavioral equivalence evidence.
There are no copied opcode arrays, _emit directives, displacement patches,
additional instructions, synthetic alignment, helper stubs or changed options.

## Preserved behavior and fresh component checks

ESI advances the input, EAX advances optional output, ECX points at the byte
count, EDI carries quote state, EBP counts slashes, and EBX controls copying and
byte classification. Named source labels describe program-name scanning,
argument publication, slash emission, quoting, copying, counting and termination.
The original quoted program-name lead-byte advance still occurs only in the
copy pass. Delimiter replacement, two-byte handling, slash parity, double quotes,
counts including the terminal NULL vector slot, fault precedence and original
pointer/counter alias effects are preserved. No validation or behavior repair
is added. See windows_crt_arguments_matching.md for the historical recovery.

/tmp/probe-crt-arguments-schedule.py executes original and compiled source in
separate x86 engines, with all source references resolved to the established
table. There are no modeled callees or original-code fallback. Its19264 cases
cover every193 instruction start:19082 complete returns,182 expected faults,
1479 end-page inputs and44 special pointer/alias/read-only fixtures. The corpus
includes exhaustive short quote/slash/space/tab/high-byte inputs,2000 seeded
random strings, SBCS/DBCS count/copy passes and both DF settings. Full GPRs,
flags, x87 state, stack, ordered reads/writes, input/table immutability, all output
bytes and fault events agree. An independent byte/cursor interpreter verifies
all output-page bytes for19070 normal corpus cases. The32 special faults and
150 guarded corpus faults are retained, not ignored or treated as returns.
Fresh receipts bind manifest, object and probe hashes. A preliminary fixture
mapping crossed a page boundary; it was corrected before any execution result
was accepted.

The complete original466 bytes now relocation-match, adding466 matched bytes.
Full completion and the normal actual-index gate must preserve all637 prior
matches and all101 unrelated runtime units, export SQLite/SQL/inventory/registry
and both dashboards together, and retain historical matching evidence. The
production link still requires its real remaining game definitions; component
emulation does not establish native startup/game acceptance, original section
layout or exact executable equality. The separate LISA mapping blocker remains
unfinished.
