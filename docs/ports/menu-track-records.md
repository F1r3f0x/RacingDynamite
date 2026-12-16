# Menu track-record rendering

`Menu_DrawTrackRecords` (RVA `0xC1E0`) configures the records framebuffer,
builds its background and draws five rank/name/time rows. Its complete C
implementation stays in [menu.c](../../decomp/src/menu.c), with the existing
void cdecl declaration, storage and build inputs. The
[behavioral record](../../tracking/behavior/0xc1e0.json) binds the
[replay](../../tests/menu_records/run.py) and retained proof. Use
`python tools/port_status.py` for qualified progress.

Both actual frame callers discard incidental EAX; this is a void routine.
The initial resolution selects width and height before the scratch buffer is
captured and passed to `Gfx_ConfigureDispatch`. It then reads the game's color
lookup and record mode before publishing the lookup. Mode zero selects kind
zero; every other value selects kind one. That choice remains fixed across
child calls. The original duplicates the two branches; C shares their common
work without changing that choice or introducing guards.

It clears the background list and appends fifteen nodes: three at each of
Y=77,96,115,134,153, with X/width pairs (39,15), (81,45), (153,102).
Each node stores `y/19`, `y%19-12` and flag one. Before drawing the background,
it rereads resolution, scratch buffer and width in that order.

Each of five rows draws the borrowed rank string at X=59, the selected name at
116 and formatted time at 217. Rank pointers alias the existing writable key
label storage; C creates no replacement strings. Records retain seven tracks,
two kinds and a sixty-byte layout: five four-byte names followed by five
binary64 times. Track indexing and address calculations retain 32-bit wrapping
and unchecked indices. C uses the existing record types and sizes.

For each rank, it reads system-font slot two twice before setting the first
font's alignment to one. The second font ID is passed to drawing. Name drawing
captures its font before rereading track. Time drawing again captures font,
then track, then reads the high time word before the low word. Raw time bits
reach the formatter without a new floating operation, including the tested
exceptional encodings. The text call keeps its captured font across the
formatter. Finally it rereads the font slot and clears that font's alignment.
A child can therefore leave an earlier font's alignment set when it changes
the live slot; that behavior is retained.

On exit, it publishes the menu lookup, then rereads resolution, width, height
and main framebuffer before restoring graphics configuration. Child return
codes are ignored. Volatile local captures preserve shared-state phases under
the pinned VC4.2 `/TC /G5` build. Earlier unreviewed C matched ordinary final
states while reordering reads/publications; supplied state changes exposed
different draw-child lookup/font arguments.
[Private first differences and revisit record](../../build/menu-records-next/partial-and-revisit-v1.json).
These supplied effects do not establish native concurrent or MMIO behavior.

The [oracle](../../tests/menu_records/oracle.py) executes the complete original,
repeated original and complete-owner C with identical inputs. It compares all
mapped game data, supplied RAM, ordered shared accesses and child arguments,
return stack, saved registers, DF and defined x87 state. Cases cover all tracks,
both kinds and negative mode, three ordinary resolutions/fonts, controlled
child/read/store effects, exceptional time bits across masked FP modes/stacks,
unchecked wrapping indices, ignored child errors and protected output faults: 371 cases, 369 returns and two faults. All 369
returning cases detect the column mutation.
[Independent controls](../../tests/menu_records/original_controls.py) verify
node values, exact row/column/string/time arguments, lookup restoration, live
font/track phases, retained alignment and fault prefixes. The scoped mutation
moves the name column from 116 to 117.

The [native fixture](../../tests/menu_records/caller.c) exercises both actual
no-argument CALLs in the complete authenticated current `Menu_DrawPageFrame`.
It redirects their target operands to the authenticated 819-byte reference
with 68 independently recovered fixups, then restores them for C. A temporary
RET at each continuation isolates the calls; earlier routing and continuation
are excluded. There are 864 original/repeated-original/C scenarios: two tracks,
three mode values, three fonts and both CALLs across 24 masked precision,
rounding and live-stack states. Actual CRT allocation, background, font,
formatter and graphics dispatch/rendering functions execute with bounded
synthetic tiles and glyph data. It compares full scratch/main buffers,
settings/fonts/formatted text, background-node payload/order/topology, selected
render state, stack guards, ABI and defined FP state. Heap node addresses and
FP address metadata are normalized or excluded; normal rendering must change
the scratch buffer and leave the main buffer untouched.

This accepts the record renderer only. Its frame parent remains unfinished.
Native fixtures use bounded generated data, not every authentic font, asset,
resolution or menu route. Native DF1 execution, malformed-string/index exceptions, allocation
failure, arbitrary stack/code aliases, unmasked traps, concurrency/MMIO,
exception recovery, timing/pixel/audio fidelity and complete game equivalence
remain outside the contract. The separately reviewed whole-game run on
`955703d` predates this correction; see [game smoke coverage](../game_smoke.md).
