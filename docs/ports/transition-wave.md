# Transition waves, viewport leader and intro camera

These reviews describe behavior on the authenticated Windows image and
the pinned VC4.2 C frontend. They supersede historical byte-match status.
The review objects identify the source snapshot, production link and
immutable differential evidence:

- [Menu_DrawTransitionWave](../../tracking/behavior/0x43f0.json), menu.c
- [Race_DrawTransitionWave](../../tracking/behavior/0x38210.json), race.c
- [Race_UpdateLeader](../../tracking/behavior/0x38050.json), race.c
- [Race_UpdateIntroCamera](../../tracking/behavior/0x3d410.json), race.c

## Framebuffer behavior

The [wave oracle](../../tests/transition_wave/oracle.py) authenticates the
two extents, five call sites, coefficient arrays, screen dimensions and
relevant runtime helpers. Both functions use signed width / 320 and the
same gradient row pitch of 800. At each contributing pixel, apply the
8-bit lighting value as the high lookup byte and the old color as the
low byte. The scaling, x87 order and memory traffic are **not** identical.

- Menu updates audio first. It overwrites its incoming double argument slot
  with the scaled radius. It reads the current mode, framebuffer, gradient
  and row dimensions inside the pixel loop. Moving the scaled argument to
  a plain local lost an observable caller-stack write in an early trial.
- Race takes an integer; the factor of four wraps before x87 conversion.
  It advances the running byte offset even past a skipped row. It obtains
  the gradient pointer at row granularity, while width and the blend-table
  pointer can change during a row. The division by height precedes the
  width multiplication here, unlike the menu order.

The 77 menu and 61 race examples compare ordered reads and writes of
shared data, helper calls and arguments, mapped final state, x87 state,
caller argument bytes and the first invalid access (5 and 3 fault cases).
They include signed bounds, changing pointers and dimensions, alias cases,
selected non-finite inputs and masked control-word variants. The negative
changes the lookup origin from 400 to 401. It changes final state in 49
menu and 36 race examples. No replacement is expected on inactive rows.

There are 16 additional full-buffer comparisons per function without
per-access tracing. [Native checks](../../tests/transition_wave/run_common.py)
validate three Menu_Tick and two viewport windows, their direct targets,
helpers and coefficients. [The driver](../../tests/transition_wave/caller.c)
copies only the checked call, argument and cleanup sequences, fixing
relative displacements. It exercises 48 menu and 32 race frame checks.
Native checksums were measured from the original-byte owner on the same
runtime as the candidate. At 640x480, progress 25, extended precision, both
native routines produced CRC32 1395524009 versus 503955249 in emulation.
At 53-bit precision native race produced 2490615190 versus 2459273857
in emulation. The native menu matched the emulator in this latter case.
Each result agrees **within** its execution environment; cross-environment
equality, perceptual equivalence and active audio mixing are not inferred.

## Leader selection

[Frame cases](../../tests/transition_wave/focus.py) check the signed minimum
in ordinary modes and strict maximum above 1 in mode 3. Ties retain the
earliest qualifying racer. The +0x528 word gates the rank read at +0x39c,
and the count is live on every loop test. Mode 3 falls back to count + 1
when the threshold never changes. The return is a rank, not a racer index.
The old leader is replaced only after incrementing the timer past 20.
An unchanged leader clears the timer.

When no racer improves the threshold, the original **uses the incoming
word at entry ESP-4**. It can reset the timer, advance it, or publish that
stale value. The volatile local deliberately reproduces this one pinned
compiler behavior; it is not a portable initialized C value. The viewport
call at 0x4372e8 stores the rank and takes its fallback when count minus
rank equals -1, clearing the camera-angle state and leader, not the timer.
The 210 instrumented cases include six faults, signed wrap, different
incoming words, aliasing and full 23-update sequences. The >19 mutation
changes eight results. The native driver performs 48 updates through the
actual 52-byte viewport window. Only its call relocation and the outgoing
taken branch are redirected, the latter to stop after the window. Native
no-winner checks do not assume a particular stale timer outcome.

## Intro camera

The authenticated image has no E8/E9 direct edge or HIGHLOW relocation
to 0x43d410. The compiled native caller is a **fixture**, not a recovered
game edge. A stable finite clock must satisfy 30 < t < 120. The first
unordered comparison exits. A changed, unordered second sample instead
passes the original C0 test. The two timer reads and the separate active
index accesses therefore matter. Both smoothed axes use cosine. The
heading payload is copied high dword first from +0xfc, then low from
+0xf8, with no arithmetic on either word. The 163 cases include nine
faults, changing pools and indices, repeated updates, rounding modes and
non-finite values. Copying the low word twice changes 134 results.
[Native checks](../../tests/transition_wave/run_focus.py) verify the
compiled caller, linked coefficients, both precisions and 56 scenarios.

All four candidate probes must exit zero and their scoped negative probes
must fail at the precisely expected step with exit 181. None of these
fixtures establishes reachability of unobserved paths, native invalid
address behavior, unmasked exceptions, race-free concurrent modification,
arbitrary private stack aliasing or whole-game fidelity. Integration runs
are reported independently in [game smoke](../game_smoke.md).
