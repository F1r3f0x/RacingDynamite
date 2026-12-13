# Windows buffered keyboard polling matching

Target standard IGN_WIN.EXE SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner complete decomp/src/input.c; original source filename unknown. Baseline
c35c5e6:733 relocation-aware matches,351 differences,zero blockers. Complete
region Input_PollNative55EF0/376. Fresh read-only Ghidra authenticates identity
first and inspects full polling instructions and callers; retained evidence is
build/input-poll-ghidra.json/-ghidra.log and -preflight.log. Existing historical
polling notes are behavioral history, not current byte-match certification.

The original allocates516 local bytes for count plus32 sixteen-byte SDK records,
saves EBX/ESI/EDI/EBP and publishes count32 between saved-register pushes. It
walks256 repeat counters by pointer while indexing held/event bytes. Only held1
updates counters. Subtract epoch, add live clock and delay+interval wrap32; compare
signed and subtract one live interval at threshold. Keep every volatile access.

GetDeviceData uses the live device,16-byte records,count pointer and flags0.
Exact8007001E clears acquired, reloads the device and calls Acquire. Nonnegative
Acquire publishes1. Both outcomes return without epoch update or records.
HRESULT0/1 process signed-positive count; other results skip records then publish
live clock to epoch. No count clamp, acquired guard or failure cleanup is added.

Press writes held1, sets edge/latch only on zero latch, and press event only on
zero repeat counter. Execute the real matched dispatch wrapper, then reread/mask
the record offset before the real matched character insertion. Release preserves
the original push/store order for held/edge/latch/event/counter and dispatches0.
The count is reloaded after each callback, and record advance precedes index
increment. Preserve callback mutation, mirrored character ring, byte-map sentinels,
signed arithmetic and inherited DF. Timer callback remains the real19-byte wrapper.

Sixteen complete-unit C trials vary pointer walking, local declaration order,
record/index sequencing and code-free barriers. Eight emit375 bytes, four374 and
four376; none agrees with the complete original instructions/references. Retained
commands/logs/objects and strict results are in build/input-poll-c-trials.json.
The documented symbolic exception uses named SDK layouts and sizeof/offsetof.
A private532-byte saved/local frame asserts count16 and records20 without storage.
Original516-byte local area and all vtable/record/array constants derive from types.
No copied bytes, directives, padding, trimmed ranges, weakened comparisons, new
address bindings, production API fixtures, CLD or behavior repairs are introduced.

Retain all733 established matches, existing types/qualifiers/assertions, runtime
data/COMMONs and old correspondences. Require complete queue comparison, required
tests/fidelity/database/export checks, normal actual-index gate, preservation and
fresh production-link/layout audits. Controlled paired execution uses complete
source-built production polling/dispatch/queue/timer functions with compiled
external SDK/client inputs. It is not native DirectInput/timer or game acceptance.
Original absolute layout, other differing/unreviewed functions and exact executable
equality remain unfinished.
