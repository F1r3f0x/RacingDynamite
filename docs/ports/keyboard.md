# Windows keyboard setup, polling and race input

The [input implementation](../../decomp/src/input.c) uses the game's
[DirectInput 3 ABI](../../decomp/include/input_directinput.h). The older
[initialization](../ghidra/windows_input_initialization_matching.md) and
[polling](../ghidra/windows_input_poll_matching.md) notes describe the
historical instruction comparisons.

## Opening the keyboard

Both initializers use the same setup sequence. Creation, keyboard selection,
format, cooperative level and buffer setup each require a zero result. A
failure leaves any previously published interfaces in place. Acquisition
works differently. The game sets the acquired flag to one, clears it on a
negative result and continues initializing the keyboard in either case.

After resetting the mirrored character queue and the event and held arrays,
the game clears the edge byte, repeat counter and latch byte **for each key**
before moving to the next. The repeat clock comes from the last frame time.
Ordinary setup clears the timer flag and ID. Timed setup saves the period,
selects timed mode and requests a periodic callback with that same period as
its resolution. A zero ID reports failure but does not undo timed mode.

The display-mode callback calls reinitialization twice. A nonzero active flag
selects timed setup. The wrapper always returns one, even after setup fails.
[Startup and Alt+Enter](../ghidra/windows_input_lifecycle.md) still call the
ordinary initializer without pushing its two timing arguments. The values
depend on the caller's stack. There are no fixed defaults in this port.

### Startup timing caveat

In [the platform code](../../decomp/src/platform.c), the first timing slot
at startup contains the address immediately after the call from WinMain to
Game_InitSubsystems. A Canada run observed `0x41217a` in the original and
`0x411b4a` in the reviewed build. The preceding port build already used
`0x411b4a`. The second slot held `0x26ff40` in these runs. Rebuilding or
changing the caller can change the numbers.

With those pairs the repeat thresholds are 6,824,122 and 6,822,538 clock
units respectively. At a counter of 6,822,538 only the second pair triggers.
With either pair supplied identically, the original and C routines gave
the same counter and event immediately before and at both thresholds.
A controlled clock probe supplied the elapsed values directly.
The [poll comparison](../../tests/keyboard/keyboard.py) checks the underlying
signed threshold and wrapping arithmetic. The [window procedure test](../../tests/window_proc/contract.py)
covers the separate Alt+Enter call. Recheck the startup stack inputs if
the platform callers change or an in-game repeat consumer is identified.

## Polling and dispatch

Only held bytes equal to one advance repeat counters. Arithmetic wraps at 32
bits and the threshold comparison is signed. Reaching the threshold subtracts
one live interval, even if a long frame spans several intervals. Losing input
with result `0x8007001e` causes an acquisition attempt on the current device.
Neither outcome advances the epoch. Other failures skip the records and
publish the latest frame time.

Results zero and one allow records. The game asks for 32 and trusts the
signed returned count. The press callback receives the low byte of the scan
code. The character queue then uses the low byte of a **second** read of
the same record. A callback can change which character enters the queue.
A release clears held, edge, latch, repeat event and counter before dispatch.

During race input, any nonzero pause flag sends four zero controls without
reading the player. Otherwise the signed device word at offset eight in the
76-byte record selects joystick processing when positive. [Keyboard vehicle controls](../ghidra/windows_keyboard_vehicle_controls.md#keyboard-controls-in-the-c-port)
still run afterward, including if joystick processing changes the pause flag.

## Evidence and limits

[Setup comparisons](../../tests/keyboard/device.py) cover individual setup
failures, null interfaces, replaced devices, clock changes and failed timer
creation. [Polling and dispatch comparisons](../../tests/keyboard/keyboard.py)
exercise changing records and counts, repeat thresholds, reacquisition,
both reinitialization branches and wrapped player offsets. The comparisons
control external calls and stop at the first modeled fault.

[The native fixture](../../tests/keyboard/caller.c) opens an invisible window,
runs real ordinary and timed setup through reinitialization and shuts down the
timer. It then supplies controlled device records to the real timer callback.
Changing scan code 30 to 32 inside the press callback queues D while the
release still clears key 30. A paused race dispatch checks the real control
cache up to an intentional missing-racer read. The two display callback sites
are checked in the linked image. This does not test a full screen toggle,
hardware joystick input, asynchronous timer races, corrupt counts beyond
the buffer, or particular values of omitted arguments.
