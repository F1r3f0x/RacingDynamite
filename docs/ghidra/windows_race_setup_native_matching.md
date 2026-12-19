# Native race setup, weather and torque reconstruction

The complete existing Windows owners are:

| RVA | Owner | Native bytes | Original routine SHA-256 |
| --- | --- | ---: | --- |
| 1FE60 | race_state_reset.c | 556 | 1c1a75ab9973675ad85deb102ead2ca893f2b605c13db0eea11acc31b1687afe |
| 196A0 | race_ai_setup.c | 547 | 54dcf5466ac4d15212137747bb5e5f7a91e19b455d3928fd2f5167178d3c6c8a |
| 34580 | race_weather_bounds.c | 703 | 5065ac8fda911b620a9f3c990a45114d8db3a7db04759f31540770b672c92425 |
| 1CEA0 | weather_init.c | 740 | 95299fc76be86c2405f70a5c75eaa05ef9d5a4d0e0f4f691d962e873b6ac760e |
| 11DC0 | race_torque_builder.c | 734 | 7128dc1f9d8227488075e248d008e57f4934a9be93abdceea1fc7b7a1c8f91be |

An identity-first read-only Ghidra session authenticates all complete bodies and
incoming-reference neighborhoods:3856 bytes in20 responses. Evidence is retained
in `build/race-setup-native/original-evidence.json`, SHA-256
`467b43702913b3d7b96fc7f44f3fa335504f3624b28348afd0445c8eba366a70`.
The target remains the915968-byte Windows executable, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
No original binary, asset or Ghidra project is modified.

## Weather in the C port

[Weather setup](../../decomp/src/weather_init.c) reads the track three
times. With a stable track index, 0 selects type 1, 4 selects type 2 and 1
selects type 3. The other tracks leave type zero. Types 1 and 2 allocate
two 40,000-byte meshes even with a single viewport. Neither mesh contributes
to the allocation total. The function charges 288 bytes per viewport using
the count read after descriptor allocation, which can differ from the count
used for the request.

Each viewport starts with nine objects at the **first racer's** coordinates,
truncated toward zero by the CRT. Viewport one uses the second mesh. Type 1
requests sound sample zero, type 3 requests sample two without allocating
meshes and type 2 makes no sound request here. The second sound test reads
the live type again, even after the first request.

[The comparison](../../tests/race_setup/setup_cases.py) covers failures,
changing counts, a change of sound type during a request and both error
messages. The exit and fatal calls return under test. Continuing past the
two-camera limit is a probe of the error path. [The native check](../../tests/race_setup/caller.c)
enters through scenery setup and checks all 18 type-2 objects, including
the mesh pointers, positions and grid chain. It does not exercise playback,
weather animation, asynchronous changes or real memory exhaustion.

## Race reset in C

[The reset](../../decomp/src/race_state_reset.c) writes the low half of the
race timer early and completes the value −1.0 after resetting the music
volume. Saved positions are cleared only for mode zero and saved word
`+0xf3` equal to zero. The original trusts a positive racer count. With nine
racers it clears a ninth word beyond the eight known entries. Two other
player arrays always get eight zeroes each.

Mode 2 requests 302,400 bytes for the recording buffer. It rereads the
published pointer between reading and updating the byte count, then checks
that pointer for failure. A fresh mode read selects the mode 3 position
of racer count minus one, including wraparound at zero. HUD timers are set
to 100 in pairs ten words apart. Joystick zero is always enabled after a
successful reset. Joystick one is enabled only when both player device
codes are 1 or 3. A different first code skips the second player read.

[The comparison](../../tests/race_phase/reset_cases.py) observes individual
word accesses, count boundaries, changed state during allocation, a returning
fatal handler and missing player data through the first fault. The
[native fixture](../../tests/race_phase/reset.c) uses the real pool and tests
three modes. It checks the linked stage-three call and invokes the reset
directly. The tests assume forward string operations and do not establish
safe bounds for corrupt counts or exercise physical joystick input.

## Historical native schedules and preserved behavior

Reset retains all original partial/interleaved DWORD writes, including the delayed
high word of the timer and interleaved zero halves of independent doubles. Its
three REP STOSD operations inherit DF and live counts. Allocation accounting,
publication before allocation failure, mode-specific state, timer pair writes and
both joystick-selection exits retain their original order and unchecked behavior.
The three saved registers are EBX/ESI/EDI; no EBP save or local allocation is added.

### AI model assignment in the C port

[AI setup](../../decomp/src/race_ai_setup.c) saves up to eight reservations
from types 0 and 2. Each type 1 racer consumes one primary preference.
On a conflict the shared alternate cursor starts at slot 5 (zero-based)
and each replacement is checked against all reservations. AI choices never
become reservations. With style 0, a human in model 1 and seven AI drivers,
the first and sixth AI drivers both get model 6.

All model assignments precede the three-letter names. The last pass clears
non-AI rank adjustments and writes each AI rank adjustment before setting
the model's sixth tuning value to `style * 0.19 + 0.4`.
The [review](../../tracking/behavior/0x196a0.json) compares ordered writes
and formatting arguments across all four styles. Its [native vehicle setup
test](../../tests/ai_setup/caller.c) uses the real formatter and checks
the result at the first missing mesh. The original unchecked indices remain.
The tests exclude overflows, invalid pointers and exact fault frames.

### Historical assembly evidence

Weather bounds retains six independent live type/track/vehicle tests and publication
for viewport0 or viewport1 only when split-screen equals one. The native CDQ/XOR/SUB
magnitude preserves INT_MIN wrapping. The packed racer field and its offset364 remain;
no full racer capacity or new backing is inferred. EBX is saved; both original return
paths retain their final clear publication before restoring it.

Weather initialization retains the repeated track/type/count loads, two unaccounted
40000-byte mesh allocations, descriptor accounting/publication/failure order, nine
objects per viewport, original viewport error behavior and all three real `_ftol`
conversions from the first racer for every viewport. Descriptor field writes, movement,
interleaved reset words and independent sound tests are unchanged. Exit still follows
the original log call; no new cleanup or success checks are added. The private x87
conversion declaration is genuinely used by the native calls.

Torque construction retains the first Y2 read before allocation/saves,76 local bytes,
wrapped segment/product arithmetic, exact x87 ordering and binary32 spills, three
real `_ftol` loops, low16 stores, unchecked lengths and terminal Y3 store. The existing
three explicit float definitions are unchanged. The borrowed132-byte view binds the
four saves, nineteen integer/float scratch words, return slot and all nine caller
argument words. Its union and argument assertions allocate no storage.

All old types, source data and layout assertions remain. The superseded C bodies,
RESET_WORD, four weather-bound macros and T_SUB/T_MUL are removed. The unused reset
string header is removed. There is no alternate runtime implementation or wrapper.

## Writable error text and callee correspondence

The original writable84-byte span atVA498F78 contains the48-byte unsupported-camera
message,33-byte object-creation failure message and three opaque zero bytes. The
existing pooled-symbol identities and original PUSH operands independently bind
those addresses; they are not guessed from candidate relocation positions. The
ordinary C aggregate `g_weatherErrorText` replaces the removed C body's pooled
strings. Its fields retain offsets0/48/81 and writable, pointer-free backing.
The new canonical correspondence points to498F78, with create failure at+48.
The full expected data SHA-256 is
`a767cf6037c21f985b3910e6edec1a0ec20cfbcfd35fa5f511ff6fbae99f8899`.

The mandatory guard checks the complete84-byte initialized contribution, its sole
source owner, writable/non-code flags, no pointer relocations and all three actual
DIR32 addends0/48/48. Every complete owner is checked for retired pooled definitions,
foreign backing and duplicate text payloads. Production linking checks the actual
owner/map address, all bytes/permissions, absence of HIGHLOW relocations and absence
of the retired pooled symbols. This recovers relative data identity, not its original
absolute placement in the whole image. No original instruction payload is a producer.

## Compiler evidence and complete producer

Four complete-owner pinned VC4.2 C controls cover the baseline, size optimization,
register scalar declarations and reversed scalar declarations. Their full extents
remain different:

| Routine | Baseline | Size | Register | Declaration order | Original |
| --- | ---: | ---: | ---: | ---: | ---: |
| Reset | 568 | 560 | 568 | 568 | 556 |
| AI | 533 | 515 | 533 | 533 | 547 |
| Bounds | 710 | 651 | 710 | 702 | 703 |
| Weather init | 683 | 661 | 683 | 683 | 740 |
| Torque | 669 | 550 | 669 | 664 | 734 |

The complete symbolic assembly exception uses named globals, actual relocation
addends, semantic labels, borrowed views and real callees. It needs no compiler/profile
override. Implicit REP STOSD operands and explicit x87 register pairs are ordinary
supported assembler syntax. There are no `_emit` directives, instruction arrays,
original code payloads, extra stubs, size padding or trimmed comparisons. Diagnostic
controls are in `build/race-setup-native/c-controls/` and the preceding ignored native
trials in `build/lisa-batch-native/next-race-setup-trials/`; only fresh production
builds and actual-index gates establish adopted matches.

## Mandatory frames and validation

`tools/race_setup_frames.py` requires all five complete source owners, full native
comparisons, independently decoded entries/every exit and original FPO rows:

| RVA | Local words | Argument words | Saves | Prologue bytes |
| --- | ---: | ---: | --- | ---: |
| 1FE60 | 0 | 0 | EBX,ESI,EDI | 15 |
| 196A0 | 12 | 0 | EBX,ESI,EDI,EBP | 16 |
| 34580 | 0 | 0 | EBX | 6 |
| 1CEA0 | 0 | 0 | EBX,ESI,EDI,EBP | 22 |
| 11DC0 | 19 | 9 | EBX,ESI,EDI,EBP | 14 |

Production binds only each qualified compiler FPO placeholder's local/flag fields on
complete-owner copies. Argument counts are checked, not rewritten. Code, data, symbols
and relocations remain intact. Generic linked game-code retention and frame audits
remain mandatory, alongside the dedicated actual linked native-frame and text checks.
Tests reject changed entries, either exit, publications, partial/foreign scopes,
compiler placeholders, original FPO rows, pointer operands, data flags/bytes/owners,
duplicate text, actual frames and linked text relocations.

Completion, full tests, fidelity/export audits, production linking and the normal
staged/commit gates remain required. Original absolute layout, native game/API/device
acceptance and exact executable equality are unfinished. Historical behavioral
annotations and vendor provenance do not establish source function or image equality.
