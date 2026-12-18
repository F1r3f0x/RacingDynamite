# Authentic Windows WinMM joystick initialization

Target: standard `Ignition/Ignition/IGN_WIN.EXE`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Preferred image base `0x00400000`; addresses below distinguish VA from RVA.
Ghidra HTTP inspection assumes the user-selected authentic program. Local PE,
FPO, instructions, data and import checks independently corroborate these facts.

| Routine | RVA | VA | Extent | SHA-256 |
| --- | --- | --- | --- | --- |
| Joystick_InitDevices | 0x596A0 | 0x004596A0 | 885 bytes | 511253aa7f271bccc68dd5d54bd9f370b1b10d579a0f405d20e716af3806ad15 |
| Joystick_ShutdownDevices | 0x59D30 | 0x00459D30 | 3 bytes | 4bc724f3b1d0caf4fe369c18cba3102e6c4ea057f63fe1587e3973134a7f755e |

FPO tuples are `(885,2,0,779)` and `(3,0,0,0)`. Both entries take no arguments,
use plain RET and preserve ordinary cdecl saved registers. Initialization returns1;
the cleanup boundary returns0 and touches no state. The existing Audio_ShutdownSound
body is moved, retaining independent Windows provenance; it was not actual sound
cleanup. Names and module paths are reconstruction choices; original symbols and
translation-unit filenames remain unknown.

## SDK and state ownership

Initializer loads IAT VA `0x0064C464` into ESI at VA `0x00459736`, then calls it
at VAs `0x0045973D` and `0x004598A3`. The authentic import is WinMM
`joyGetDevCapsA`, with stdcall12 parameters device0/1, one shared output pointer,
and byte count404. It is not the inherited Audio_InitSound boundary. The game
resource initializer (`0x17EA0`) and cleanup (`0x20B70`) now call joystick-named
entry points. DirectInput keyboard ownership/ABI stays separate.

| State | Original VA | Verified layout |
| --- | --- | --- |
| Device records | 0x004BA9F0 | two68-byte records, ends at the following button mask table |
| Capability buffer | 0x0050F5A8 | one404-byte JOYCAPSA reused by both calls |
| Position buffers | 0x0050F740 | two52-byte JOYINFOEX records |
| Normalization | 0x0050F548 | six rows of two doubles, R/X/Y/Z/U/V; device columns interleaved |
| Read-only span | 0x0047AEE0 | IEEE double200.0 |

Each device has present/enabled/query-mode/button-count DWORDs, six signed percent
axis WORDs, a POV WORD, capability WORD,32 button bytes (also eight clearing
DWORDs), max-buttons WORD and an untouched reserved WORD. Polling consumer
`0x59A20` corroborates field roles: query_mode1 selects flags0x8FF; capability bits
gate additional axes/POV and the configured button count controls byte output.
SDK and private field widths/offsets have independent compile-time assertions.

## Behavior and preserved details

Both position sizes are written before record initialization. Records clear present,
enabled, axes/POV and button DWORDs, set button_count4 and query_mode1, but retain
capability/max/reserved words. API calls happen in device order even after failure.
Success copies low16 bits of wCaps and wMaxButtons (not wNumButtons), publishes
present1/enabled0, and writes scales X/Y/Z/R/U/V as200/(unsigned maximum-minus-minimum).
The two original unrolled success paths have distinct interleaved field read/store
orders; the C code preserves both. This difference was caught by the actual oracle,
not hidden by final-state-only comparison. Device0 enabled ends1 unconditionally.
Failed devices retain old scale/capability/max bytes; equal or inverted ranges are
not repaired. Cleanup is the authentic no-op. No behavior fix or deviation is added.

## Windows C port of the initializer

The [review](../../tracking/behavior/0x596a0.json) and
[comparison](../../tests/joystick_init/run.py) cover both outcomes at each
WinMM call, including a successful second probe after the first fails.
Slot zero ends enabled even when neither device is present. The [native
caller](../../tests/joystick_init/caller.c) checks this independently.
The seven cases compare ordered capability reads, shared writes and calls,
including reversed, equal and high unsigned endpoints with masked x87
exceptions. They do not establish physical joystick input, partial driver
writes, other rounding modes or gameplay. The compiler shares a calibration
loop across slots. The code sizes and experiments below describe earlier builds.

## Historical verification and limits

`uv run tools/verify_joystick.py` compiles complete production joystick.c directly,
strict C89 using provisional GCC/LLD. It compares960 initializer and80 cleanup
executions against complete original routines, with48 persistent followups. Exact
owned bytes, ordered reads/stores/API calls, stdcall API argument identity/cleanup,
normal caller stack/saved registers, empty x87 stack and unchanged control word
are checked.12 masked precision/rounding modes cover zero/inverted/unsigned-high
ranges, success/failure pairs, partial capability writes and boundary mutations.
Independent layout/state/numeric assertions supplement exact differential equality.

`uv run tools/verify_joystick_native.py` runs a C89 Win32 child host against the
mapped HIGHLOW-relocated original and a loader-relocated production DLL.24 pairs
use real WinMM; this host detects no attached devices. A separate test-owned API
fixture phase runs336 initializer pairs on actual native x87, including successes
and degenerate ranges in12 modes; it is not hardware success.360 cleanup pairs
check zero return and unchanged complete state. Original API slots and floating
control are restored. No original file or asset is modified.

Native polling/axis/button input, connected hardware success, concurrency,
unmasked FP exceptions, FPSW/register equality, arbitrary native faults, instruction
matching and original compiler identity remain unverified. This is not startup,
menu, rendering, sound or race acceptance. Real shared links/caller contracts and
full renewal, fidelity audit and exports pass at snapshot
`12896dd5ddf9169f99dc5be63f3828203beefa4f89065173e302a5c33cbd9c7b`:241
fresh compilation/emulation routines and54 bounded native results. All nine
affected RVAs have fresh passing applicable contracts. The staged gate and tracked
hooks are required for the separate feature commit.

### Device initialization and calibration storage

The 885-byte initializer at RVA 0x596A0 calls WinMM separately for device
IDs 0 and 1. Each success path reads six unsigned axis ranges. All twelve
absolute memory operands for the reverse divides reference the same eight
read-only bytes at VA 0x0047AEE0, the binary64 encoding of 200.0. These
operands account for every HIGHLOW relocation to that address. The device
records receive six separate 16-bit axis clears before the first query.
On success the two devices publish capability flags and maximum button
counts in different orders.

The complete VC4.2 unit inlines both constant-device queries and emits all
twelve references to the named span. A fresh comparison of 960 initializations
covered partial capability writes, unsigned and degenerate ranges, repeated
initialization, driver mutations and twelve x87 precision/rounding modes.
Return values, final owned state, and ordered owned accesses and calls agreed
with the original. The previous implementation agreed on final state but
differed in access order in every case. A separate Wine comparison used
24 pairs of runs using real WinMM and 336 pairs with modeled device responses. It
compared 267,840 bytes of return values and device, capability, position and
scale records. The initializer still differs from the original machine code.

### x87 calibration instruction order

The initializer reserves eight bytes of stack at entry. It repeatedly
places an unsigned axis endpoint in the low DWORD of this slot, zeroes
the high DWORD and uses FILD to convert the resulting 64-bit integer.
The two endpoint loads feed FSUBP, FDIVR against the 200.0 span and a
binary64 store. Loads from the next axis overlap these calculations.
On device 1, the maximum button count, X maximum and V maximum have
observable ordering relative to stores to the device and scale arrays.

The WinMM capability record has one declaration in the joystick header.
The initializer uses volatile reads at those three device-1 access points.
This lets VC4.2 schedule the remaining capability reads across x87
operations without keeping volatile stack copies of the endpoints.
The complete translation unit now reserves the original eight bytes.
The record-clear loop walks signed byte offsets 0 and 68, keeping the
original absolute field operands and the eight-DWORD button clear.
The rebuilt routine is 885 bytes. All layout-normalized bytes before the
second successful query at offset 0x20D agree. The remaining differences
concern register allocation and instruction order at the start of that path.
