# Menu page-key processing

`Menu_ProcessPageKey` (RVA `0x9610`, 2,272 original bytes) is the live page
callback used by menu controls. The complete readable C definition remains in
[menu.c](../../decomp/src/menu.c). It takes a scan byte and signed action byte
in two cdecl DWORD slots and returns `0x441` to consume an event. Its
[behavioral record](../../tracking/behavior/0x9610.json) binds the
[replay](../../tests/menu_page_key/run.py), source snapshot and retained evidence.
Use `python tools/port_status.py` for live qualified counts.

Cheats run first. Credit time is tested high word then low word, ignoring the
sign of zero. Nonzero credit time is compared with 1080, then cleared. At or
above the threshold the callback sets dirty state and consumes the event.
A masked credit NaN clears and continues. A masked preview NaN instead takes
the palette/audio suppression path, just like a positive time below 1278.
That path captures the palette pointer before resetting the timer, resolves
two voice handles, publishes each, zeroes frequency only for nonnull handles
and silences output. Ordinary C return helpers preserve the live floating
left operand and original comparison order. Earlier unreviewed C got both
NaN decisions wrong and reordered public pointer reads.

The remaining paths preserve network confirmation gates, paired settings,
action/error sounds, six language tables, car exclusions/clamps, the intro
loader or scene initialization, page enable flags and duplicate key detection.
Page two uses `low16(selection) XOR 1`. Duplicate binding searches use the
current page's count for both pages, skipping the selection only on its own
page. Filename pointers are reread after allocation; null allocations still
reach the read API. The two intro clears each write exactly 16,000 DWORDs.
The original data values, child arguments and execution order are checked by
[independent controls](../../tests/menu_page_key/original_controls.py).

The four signed exclusion bytes are 10, 9, 6 and 1. Malformed larger counts
continue directly into the incoming return address, scan/action slots and
caller bytes. They are not arbitrary private local history: the original
array ends immediately before its return address. C retains those unchecked
signed-byte reads relative to the scan argument's address. Negative counts
produce zero available cars. The modeled matrix poisons argument high bytes,
varies caller bytes and checks one protected caller-stack boundary fault.
It does not certify arbitrary native caller histories or exception recovery.

The original pointer copy and both frame clears inherit DF. The existing
reviewed ordinary C `memcmp` direction probe selects forward/backward DWORD
strides; the second clear checks direction again after child calls. A DF1
model case compares every backward access and final byte. Native cases use
DF0. No assembly, instruction byte blob or replacement implementation enters
the production body.

The page-six delay compares signed integer time against the independent
readonly binary64 200 at original VA `0x4791A8`. C owns that eight-byte cell
separately from the existing 1080/1278 pair at `0x479190/0x479198`; the gap is
not incorporated into either object. The native audit verifies actual readonly
sections and exact values. A C return helper retains FILD/FCOMP behavior,
including defined floating status, rather than substituting integer comparison.

The [model](../../tests/menu_page_key/oracle.py) covers 693 repeated-original/C
cases: all 25 pages, signed actions, six languages, exceptional timers, all 24
masked floating profiles with zero/two live values, stateful child effects,
file/allocation errors, borrowed caller bytes, DF1 and three protected faults.
It compares every supplied state byte, shared access/call order, defined FP
state, result, cdecl stack/argument words and saved registers. Child APIs are
controlled services with caller-saved register poisoning.

The [native fixture](../../tests/menu_page_key/caller.c) executes the complete
current production `Menu_ProcessControls`, including its actual indirect
callback and `0x441` comparison, for 4,128 original/repeated-original/C cases.
These bounded credit, network, duplicate-binding and zero-action scenarios use
real input consumption, snapshots, cheats/matcher, sound and distance helpers,
an empty character queue and disabled audio. The hybrid parent's incoming
cache is preserved but not consumed on these paths; that parent stays open.
The complete original callback is independently relocated, including its
six-entry dispatch table. The locked runtime's real operator-new wrapper is
authenticated. Native linking preserves raw compiler objects and separately
audits the existing canonical `_Crt_New` import spelling change without
altering code, data, relocation sites or guards. The dirty-state mutation
one-to-two must fail both model and native checks.

Native file/scene/loading paths, DF1, allocation failure, malformed exclusion
reads and arbitrary stack/code aliases remain outside native coverage.
Controlled effects do not establish concurrency/MMIO behavior. Unmasked traps,
exception recovery, exhaustive assets, full menu/gameplay, timing and pixel/
audio fidelity are excluded. Earlier model fixtures without an explicitly
empty x87 tag are retained as partial diagnostics; current fixtures explicitly
initialize the tag/status. [Whole-game coverage](../game_smoke.md) predates these
input changes and is reported separately.
