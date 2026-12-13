# Windows timed DirectInput initialization matching

Target standard IGN_WIN.EXE SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner complete decomp/src/input.c; original filename unknown. Baselineeb96f14:
732 relocation-aware matches,352 differences,zero blockers. Affected complete
region Input_InitTimedNative55C60/436. Retained preflight and fresh read-only
Ghidra identity/instructions/callers are in build/input-timed-initialization-
preflight.log and -ghidra.json/-ghidra.log. get_program_info authenticates first.

First353 bytes implement the same GUID/property, five HRESULT0-only setup calls,
Acquire signed-result publication, three inherited-DF REP resets and interleaved
256 byte/DWORD/byte clears as55AC0. Preserve live pointer/window reloads, leaked
or unwritten outputs, failure return0 without cleanup, and Acquire failure
continuation. Normal initialization, shutdown, reinitialization and timer callback
remain complete established matches, with their old bugs and qualifiers intact.

The tail reads delay/interval/clock before publishing delay, then reads period
from the late caller slot. It publishes interval,period,epoch and active1 before
calling timeSetEvent(period,period,callback,0,TIME_PERIODIC). Both period arguments
use the same cached value, with no clamping. Return0 leaves active1 and storesID0;
nonzero IDs return1. API mutations of period/active survive; returned ID alone
is stored after restoring EDI. The CMP/SBB/ADD/INC boolean and partial fault order
are preserved. No cleanup, CLD, defaults or timer policy repair is introduced.

Original455DE2 pushes456160, the complete19-byte callback at456160 with RET20;
its authenticated entry and existing stdcall definition bind the exact COFF label
_Input_TimerCallbackNative@20. Original455DFE calls IAT64C474, authenticated by
the existing import recipe as WINMM timeSetEvent. The new explicit callback name
correspondence resolves decoration only, without new storage or a thunk. All
old correspondences and both original timer COMMON definitions are retained.

Sixteen complete-unit C forms emit446/450 bytes, with declaration permutations,
code-free read/loop barriers and boolean-return forms; none matches436. Their
commands, real logs, objects and strict full-range results are retained in
build/input-timed-initialization-c-trials.json. The documented symbolic exception
uses named SDK types and offsetof/sizeof constants. A private56-byte frame view
asserts property4,GUID24,return40,period44,delay48,interval52. It emits no storage.
No copied opcodes, byte directives, artificial padding, range trimming, weakened
comparison, guessed address, new API or production fixture is introduced.

Require complete queue preservation, focused comparisons, required tests and
fidelity/database/export checks, normal actual-index staged gate, source/code/data
preservation audits and fresh production-link/layout checks. Existing4152 semantic
keyboard data bytes and257 pointer relocations remain unchanged. Controlled paired
execution with compiled external COM/timer inputs is diagnostic, not real timer
or native game acceptance. Original executable section placement,352 differing
functions before this batch,46 unreviewed functions and exact image equality
remain unfinished.
