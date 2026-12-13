# Windows joystick polling and live button limits

## Identity, ownership and boundaries

The authenticated Windows image has SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
and image base `0x00400000`. `Joystick_PollDevices` belongs to `joystick.c`,
RVA `0x59A20`, VA `0x00459A20`, complete FPO extent 775 bytes, code digest
`8a7179a943ed07028ea66b1c0b4526a7c885b1c2b95ee2b8eb744eb55a69e63e`.
It is a zero-argument cdecl function. The 2026-11-10 read-only Ghidra session
checked program identity before disassembly, decompilation and caller inspection;
`build/joystick-poll-current-ghidra.json` retains those responses. The session
closed without saving analysis changes.

Call instructions at `0x00402C26` (Menu_Tick) and `0x0044139D` (the joystick
vehicle-control parent) provide no stack arguments. The latter parent's complete
instructions are retained in `build/joystick-vehicle-original.txt`. Ghidra's
inferred register arguments for that parent/poller are not an ABI contract.
The WinMM boundary is the actual named `joyGetPosEx` IAT slot `0x0064C460`;
`_ftol` is the existing production CRT implementation at `0x0046950C`.

## Canonical data correspondences

| C storage | Original VA | Complete source view | Evidence |
|---|---|---|---|
| `g_joystickDevices` | `0x004BA9F0` | two 68-byte records | poller record cursor adds `0x44`; existing canonical storage |
| `g_joystickButtonMasks` | `0x004BAA78` | 32 DWORDs / 128 bytes | `459CA9` starts cursor, `459CAE` compares with `4BAAF8`, `459CC5` advances four bytes |
| `g_joystickScales` | `0x0050F548` | six rows of two doubles / 96 bytes | poller uses R/X/Y/Z/U/V bases `50F548/558/568/578/588/598` with device stride eight |
| `g_joystickCapabilities` | `0x0050F5A8` | Win32 JOYCAPSA / 404 bytes | initializer `459731` and `45989C` pass this buffer to joyGetDevCapsA; accesses match named Win32 offsets |
| `g_joystickPositions` | `0x0050F740` | two JOYINFOEX records / 104 bytes | initializer `4596A3..4596B4` walks 52-byte records through end `50F7A8`; poller uses flags base `50F744`, passes base minus four, advances `0x34` |

The four newly recorded correspondences bind existing joystick-owned definitions;
no duplicate allocation or guessed neighbouring arena is introduced. Existing
layout assertions remain. The mask initializer is numerically `1U << index` for
indices 0..31, checked against all 128 original data bytes. The immutable centering
constant is 100.0 at `0x0047AEE8`; initialization uses span 200.0 at `0x0047AEE0`.

## Polling behavior and native bug

The routine visits two devices, skipping records whose present or enabled DWORD
is zero. It publishes flags `0x8FF`, then zero if query_mode differs from one.
WinMM errors `0xA7`, `0x0B`, and 6 return 5000, 5010, and 5020 respectively;
other errors continue using position memory. Success returns one. The native
invalid-device branch returns two but is unreachable in the two-record traversal.

X and Y are always scaled, with Z/R/U/V conditional on capability bits 1/2/4/8.
The unsigned position is multiplied by its double scale, then 100 is subtracted.
The low signed 16 bits of `_ftol`'s result are stored before clamping to -100..100;
clamping before narrowing would change overflow behavior. Capability bit 16 copies
the low word of the POV DWORD.

The previous source replaced the button loop with an assumed one-or-six-button
iteration count. The actual instructions at `459C9A..459CD2` do the following:

1. Set the button index to zero and test signed `g_joystickDevices[0].button_count`.
2. Start a separate limit cursor at `0x004BA9FC`, irrespective of selected device.
3. Check the mask cursor is below `0x004BAAF8` (32 masks).
4. Read the live buttons DWORD and current mask; store the nonzero predicate as
   one byte in the selected device's button array.
5. Advance the limit cursor by 68, mask cursor by four, and index by one.
6. Read the next signed limit and continue only if it exceeds the new index.

Thus limits after the first two reads lie beyond the two declared device records,
sometimes aliasing the mask table. They must be read live, including the limit
read after button 31. The source uses a 32-bit address cursor for this unchecked
native traversal; it does not enlarge either array or infer an allocation size.
A fixed six-button result is insufficient even when ordinary initial data happens
to produce it. The original bug and the fixed 32-mask bound are both preserved.

## Validation and limitations

Pinned VC4.2 builds the entire production joystick translation unit. The focused
repaired object emits 664 bytes for this routine versus 775 original bytes;
the prior source emitted 674. Both are **different**, never relocation matches.
Other function extents and comparison rules are unchanged.

`/tmp/probe-joystick-poll.py` loads the complete compiled poller COMDAT and actual
production `_ftol`, resolving data references to the evidenced native addresses.
The source engine erases original executable sections. Its sole modeled service is
the WinMM `joyGetPosEx` stdcall boundary, recording arguments and supplying a return
code; it does not replace production game or CRT callees.

The paired run covers 641 cases: all stopping counts 0..32 for either/both devices
and four button patterns; all capability combinations; unsigned positions including
`0xFFFFFFFF`; present/enabled/query states; recognized and unrecognized errors;
six x87 control words; mutations of the next limit/mask after a button write; and
two interrupted access probes at a limit read/button write. Ordered game writes,
WinMM arguments, returns, interruption points, final device bytes and live limit
read sequences agree. The complete measured x87 register state also agrees in
all cases. Interrupted access probes are observation stops, not OS exception tests.
`build/joystick-poll-paired.log` records results. Re-running against the prior
actual-index object fails case 8: native stops after two buttons while the old
source writes six (`build/joystick-poll-old-shortcut-negative.log`).

This establishes a concrete behavior repair and data correspondences, not general
native hardware acceptance, production link layout, function byte equality or
whole-executable equality. The parent at RVA `0x41390` remains unsourced. Full-queue
completion, actual-index gate, audits and exports must retain every established
relocation-aware match; the production link remains incomplete.

## Centering and clamping the six axis results

All six FSUB instructions use the binary64 value 100.0 at VA 0x0047AEE8.
The HIGHLOW operands are at RVAs 0x59ABC, 0x59B07, 0x59B5B, 0x59BAF,
0x59C03 and 0x59C57. These are all image relocations to that address.
The preceding eight bytes hold the initializer's separate 200.0 span.

Each conversion calls the CRT integer conversion routine and publishes AX
to the corresponding device axis. The two signed comparisons use AX
directly. A value outside the interval [-100, 100] causes a second word
store of the corresponding bound. A value inside the interval leaves the
first store in place. The source now passes the narrowed value to an inline
store-and-clamp function so the comparisons preserve this access order.

## Complete device and button traversal

The machine loop starts the position cursor at the first dwFlags field and
advances it by 52 bytes. It advances the device field offset by 68 bytes
and the scale offset by eight. The scale offset selects WinMM device 0
or 1 and terminates the loop at 16. The original samples query mode before
publishing 0x8FF, then publishes zero in other modes. The position pointer
passed to WinMM is one DWORD before the flags cursor.

In the button loop the mask cursor is compared to its end before each
load. After the button write, the signed live limit is read from the next
device-sized interval, including on the final possible iteration. Keeping
the mask, limit address and button index separate preserves these accesses.
The VC4.2 C translation unit inlines the button loop and both axis stores
for each clamp. Complete extent comparisons cover all 775 bytes, including
the WinMM error returns, the invalid-device return and every relocation.
