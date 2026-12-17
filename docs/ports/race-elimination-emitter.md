# Elimination particle emission

RVA44890 is the complete elimination emitter in `decomp/src/race.c`, with the
existing `void __cdecl(int32_t racer_index)` interface. Its real particle gateway
caller pushes the index at43432C, calls at43432D and removes four argument bytes.
The gateway enters this path in mode3 when the racer reset count matches, the
secondary race timer is negative and four status/finish fields are zero.
These are function and bounded caller facts; Elimination race progression has
not been observed in a whole-game control for this port.

The function attempts two type1 publications unconditionally, then uses a ninth
normalized random sample to select an optional third. The original signed64
conversion of sample*2 is tested through its low32 bits. A masked14-bit sample
below8192 selects the third packet. Two packets consume9 CRT draws; three consume13.
Every attempt reuses the same100-byte shared scratch record. Publisher rejection
does not stop subsequent attempts or undo RNG consumption.

Coordinates, velocity and angles retain signed64 truncation followed by the
low32 bits. Masked nonfinite coordinate conversions therefore retain the
original low word zero. Racer offsets multiply18508 modulo32bits. Each packet
caches its position/X-velocity base; Z velocity and frame input reload the live
root. One later reload, before offset44 publication, caches all three final
angles. Primary packets store Y velocity before X; the optional packet stores
X before Y. The nine original binary64 cells are authenticated byte for byte.

| Packet offset, hexadecimal | First two packets | Optional packet |
|---|---|---|
|0x24|7|5|
|0x2C|512|307|
|0x30|0x3E800|0x25800|
|0x34|-6144|4096|
|0x38|Frame table4982A8|Frame table498118|
|0x44|Truncate(random*30-15)|Truncate(random*50-25)|
|0x58|14|25|

These shared record names do not establish additional type1 consumer semantics.
Stores end at offset88. The last two DWORDs at92/96 retain incoming contents,
including controlled publisher changes between emissions. No tail reset, index
check, coordinate repair or extra RNG call is added.

The [older rejected C reassociation](../ghidra/windows_race_elimination_effect.md)
changed the seed25/velocity2^54 conversion result. The new C retains the original
first published X-velocity low word `FFFFFE07` at CW037F with no incoming live
x87 values. Both axes, signs, adjacent binary64 values and both particle-count
paths are included in the expanded controls.
[Retained specific regression observation](../../build/race-elimination-next/legacy-known-value-review-v1.json)

The reviewed contract passes8,184 identical-input original/C comparisons:
7,944 returns and240 first faults, across three masked precisions, four rounding
modes, zero/two live x87 values and sticky controls. It checks complete supplied
image/RAM state, ordered public reads/writes, RNG/FTOL/publisher entries and
arguments, all100 packet bytes, normal ABI and defined floating state. Cases
include extreme/nonfinite values, wrapped indices, readonly scratch, bad roots,
live-root changes and publisher effect/return scripts. Original-only controls
independently check packet fields, count/draw selection, velocity store order,
tail retention and nonfinite low words. The real normalized RNG and FTOL execute
in the model; CRT and publisher boundaries are controlled. Original CRT code and
seed storage are separately authenticated against the pinned library.

Native controls pass2,304 original/C scenario pairs. Of these,768 execute one
complete real gateway frame with valid racer states and an initially empty pool.
The remaining1,536 call the complete emitter directly on valid full type9 pools
that reject publication, or type2 pools that replace the earliest slots. These
are separate provider/error-path controls. Every native case uses the real
normalized RNG, pinned CRT RNG/seed and FTOL, and unchanged complete publisher.
Only the reference gateway phase changes the target CALL displacement; the
continuation remains executable. The full pool, scratch, racers, notifications,
roots/configuration, original priority table, full32-bit CRT seed and next draw
are observed. The primary offset58 mutation14->13 changes4,152 model final states
and fails the first native candidate case with exit181.

The review excludes arbitrary native invalid/interleaved recovery, private
exception/stack/register context, unmasked traps, subsequent type1 updates,
rendering/audio and whole-game fidelity. Malformed priorities that reach the
publisher's private uninitialized work word were outside the emitter review.
The native pool cases use the original table. Revisit that dependency with a
real game configuration reaching it or a concrete original/C difference. An
applicable original/qualified whole-game pair is required after this particle
milestone before further affected work; the reviewed Championship pair on
c23cf predates the quad and emitter changes.

The [reviewed contract](../../tracking/behavior/0x44890.json),
[retained verdict](../../build/race-elimination-next/review-verdict-v2.json),
[source snapshot](../../build/race-elimination-next/formal-source-v2.json) and
[full formal result](../../build/race-elimination/cd0e2066d65c468684a5898ad8c16aee/result.json)
bind the assumptions, inputs, providers and coverage limits. Private build proofs
remain at their recorded paths. Promotion requires the fresh actual-index
production link and complete accepted-contract replay. Live progress comes from
`python tools/port_status.py`.

## Publishing a particle at RVA 0x34380

The emitter ignores the returned slot. A sound path in another producer
checks for rejection before drawing a random number. The
[publisher](../../decomp/src/race.c) tests types
1, 2 and 8 against the leader's X and Z coordinates. Each wrapped distance
must be below 3,500. Split screen adds a second chance at 2,500, even when
the first test fails. The leader address stays fixed across conversions.
The second view reloads the racer base for each coordinate. Either view
admits distant particles at 120 seconds or later. NaN fails that test.
Only the leader path checks the additional override for a value of one.

The first empty slot wins. A full pool keeps the earliest strict minimum
and replaces it only for a higher incoming priority. Every stock priority
is below 100. With a modified table where none falls below 100, the original
instead uses the last leader delta or an uninitialized stack word. The
signed upper bound admits negative slots. In the controlled slot −1 case
the function writes 100 bytes before the pool and returns the rejection
value. The 25 forward word copies also propagate earlier stores into later
reads when the destination overlaps the source.

The [review](../../tracking/behavior/0x34380.json) and
[differential cases](../../tests/race_publisher/run.py) cover those
artificial inputs on pinned x86. The [native emitter](../../tests/race_publisher/caller.c)
uses the stock table. These tests do not establish that gameplay can reach
the stale slot, or cover later particle updates, rendering or race progression.

## Tire smoke at RVA 0x33f90

The vehicle-effects dispatcher calls this producer last. A valid surface
at racer offset `0x158` wins even if it suppresses smoke. Only values
outside 0–39 cause a read at `0x15c`. Tags 4, 14 and 24 permit smoke
when speed exceeds 20 and the word at `0x270` is zero.

The producer reads speed twice more, multiplies the two values by each
other and by 0.001, then rounds to binary64 before drawing. It returns
if the draw times 70 reaches that threshold. At speed 175 and a draw of
7168/16384, nearest rounding rejects equality at 30.625. Rounding upward
admits the same draw in the [x87 fixtures](../../tests/race_tire_smoke/run.py).
A NaN at the initial speed gate stops the effect. Injecting NaN only
after that gate instead lets the unordered probability comparison pass.

On success the producer reloads the active index, writes type 1, then
reloads the racer pointer. Three more draws set vertical velocity, size
and growth. The publisher receives all 100 scratch bytes, including the
unchanged final eight. Rejection by the pool leaves the draws consumed.

The [review](../../tracking/behavior/0x33f90.json) covers controlled
memory changes and first faults in emulation. The [native dispatcher
test](../../tests/race_tire_smoke/caller.c) runs all four effects with
the earlier emitters inactive. Neither establishes live interference,
visible smoke or race progression. The [earlier instruction study](../ghidra/windows_race_tire_smoke_schedule.md)
describes the historical assembly version.
