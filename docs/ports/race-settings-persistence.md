# Race settings persistence

`Race_SaveSettings` (original RVA `0x225d0`, 172 bytes) conditionally exchanges saved
order words, then persists the complete packed settings object. The complete
original SHA-256 is
`57f9eaa98e4c07ff02ef184a61fa53f70cf65ac8b4e54461dfa05f27c5e1e2ff`.
Its existing `void __cdecl(void)` interface and `race_teardown.c` production owner
are retained. The C owner uses the measured pinned VC4.2 `/TC /O2 /Gy /Z7`
invocation with no processor override. Live progress comes from
`python tools/port_status.py`.

A nonzero game mode, initial racer count above one and network-state word equal
to two enable the exchanges. Each iteration draws two normalized random values
and converts their products through the real signed 64-bit FTOL helper, using
the low 32-bit indices. The first product uses the racer count cached before
its random call. The second uses a fresh count after its random call. Both
indexed words are read before the first store; a fresh count is captured
between the two stores and determines the next iteration. Duplicate indices
still cause two stores. Ordinary stable count `n` therefore makes `n`
transpositions and `2*n` draws. This is not a capacity declaration.

Order words start at settings offset `0x133`. Index scaling and iteration
increments retain 32-bit wrap; no new guard repairs malformed counts, indices
or aliases. Some large-count controls write mapped game data outside the
packed settings view before their later first invalid access.

Screen-size shadow and resolution are read in that order before either field
is published, to offsets `0x107` and `0x10b`. Both captured values use volatile
locals to preserve that schedule with the pinned optimizer. The full 1,431-byte
(`0x597`) object is passed to `File_Write` with the original shared 12-byte
`ign_win.btz` filename. The write result is ignored. No duplicate filename,
settings allocation, bounds check or failure cleanup is introduced.

The [behavioral record](../../tracking/behavior/0x225d0.json) binds the reviewed
source, fixtures and private evidence. Original-only controls repeat each
observation and independently compute the bounded exchanges, complete file
payload, draw/conversion counts and capture/publication order. The model uses
real original normalized RNG and locked FTOL code with explicit CRT-random and
file-service boundaries. Complete supplied memory, ordered shared accesses,
conversion operands, file arguments/payloads, defined FP and normal cdecl
stack/nonvolatile/DF guards are compared.

Two earlier C forms changed observable settings: one read resolution after the
screen store; another read it before the screen read. The retained callback
controls change the resolution cell after those points and distinguish the
file payloads. Both failures remain linked in the
[first partial verdict](../../build/race-settings-next/first-difference-v1.json)
and [second partial verdict](../../build/race-settings-next/first-difference-v2.json).
The reviewed C must pass those controls with the original schedule.

The native fixture executes the full production ghost/championship completion
caller at original RVA `0x222b0`, whose original persistence call is `0x4225bf`.
Only the reference-phase target CALL displacement changes; the C phase restores
it and executes normal cleanup/return. Real production normalized RNG, FTOL,
File_Write and pinned CRT rand/srand providers are independently bound to their
linked bodies and relocations. Mode-zero profiles also run bounded championship updates. Mode two uses the existing record-wrap flag to bypass
ghost allocation and serialization.

Each native phase starts with equivalent owned filesystem state and retains
its output under a separate directory. Successful files are compared with the
complete current settings and with the original phase. Existing-directory
controls retain that directory and return normally. Full settings, racer data,
scores, roots/configuration, full 32-bit CRT seed, next draw and defined FP are
compared. Counts describe scenario pairs, not measured target invocation counts.

Model interleavings, large indices and first faults are not native concurrency,
MMIO or recovery guarantees. Private temporary stack/register context, unmasked
traps, void EAX, file timestamps and other unspecified metadata are excluded.
The native caller does not exercise ghost serialization, teardown resource
release, short writes, arbitrary filesystem failures or complete game histories.
No multiplayer, exhaustive assets, pixel/timing/physics/audio or whole-game
fidelity verdict is implied. The separate Championship pair at `9544a83`
predates this port; see [integration coverage](../game_smoke.md).

The [reviewed result](../../build/race-settings/c93f2a45a0ab4713867e563840085cb7/result.json)
records all 4,560 comparisons, 4,464 mutation detections and 696 native original/C
scenario pairs. The successful variant retains 1,296 files of 1,431 bytes plus
96 existing-directory outcomes. The native mutation exits 181 at case 0, phase
2, field 12 after one completed original scenario. A fresh production gate is
required for promotion.
