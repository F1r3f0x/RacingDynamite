# Engine and menu startup: C behavior review

Use the [engine](../../tracking/behavior/0x468d0.json),
[asset](../../tracking/behavior/0x3e80.json),
[configuration](../../tracking/behavior/0x4a60.json) and
[scene](../../tracking/behavior/0xca60.json) reviews for source snapshots
and private receipts. Addresses below are retail Windows VAs. Machine
instruction schedules and historical matches are not acceptance criteria.

## Engine

[Original and C trials](../../tests/menu_setup/engine.py) cover the
complete 4468D0 entry used by menu setup at 4029FB and race setup at
41B481. Ten calls to calloc publish a 5,000-slot ownership vector followed
by nine owned allocations. The touch cursor counts DWORDs, not records:
bucket, sheet and sine entries record spans 6,800, 4,000 and 10,800 even
though the actual allocations are 24,800, 4,000 and 32,400 bytes. Only
the first 6,000 of the 6,200 bucket words are explicitly cleared. The
touch and owned cursors are unchecked. The owned count advances by nine
between slots three and four. The draw-command pointer snapshots the
vertex buffer before the last two allocations.

The bucket clear and owner writes can fault **before** the final null tests.
A failed submesh allocation alone does not reject initialization. The code
publishes the sine pointer repeatedly around the short-circuit checks.
Observing only final bytes hid a bucket-pointer reload after an intervening
publication in an early trial. Each camera position and zoom update uses
ordered DWORD stores. The 8,100 binary32 sine cells use the binary64
multipliers at 47ADC0 and 47ADC8, in that order, with the intermediate
kept in x87 precision on the pinned build. Cosine points 900 cells into
that same allocation. The emulator checks every output byte at the
three supported masked precision settings, four rounding modes, and
empty or one-live-value stacks. These observations do not specify other
math libraries or unmasked exceptions.

## Asset and configuration setup

[Asset and scene oracle](../../tests/menu_setup/oracle.py) and
[configuration oracle](../../tests/menu_setup/config.py) cover the retail
calls from 402BD4 and 404062. Eleven unguarded allocations include two
0xFB41 buffers and distinct 768-byte palettes. The explicitly initialized
black and white buffers are not the loaded palette, read at offset 8.
Five pictures skip 0x34E bytes. Surface restore precedes configuration.
The shared descriptor supplies logo, two system sprites, twelve 51×44
cells and the final car selection sprite. Handles can be zero. Callbacks
may replace the system picture between cells. Zeroing the flags and
writing the final sentinels precede the ignored delta-time result. On
normal return the initializer yields 1, not a handle.

The C configuration owner already existed. Matching final bytes was not
enough: speculative title reads, the saved player choice, repeated localized
selection reads, dimensions and audio needed the retail timing. The new
volatile locals preserve those snapshots. Each of six low flag bytes
guards eight groups; neighboring bytes survive. The tables and individual
page selections are republished on repeat. A one-byte 30 can pass the
zero-filled version check; the following 1,431-byte read starts at offset
zero again and a short read leaves prior/default bytes beyond it. The lap
count is a wrapping subtraction from three. The selected value is clamped
only from above using a signed comparison. Six sets of 25 localized
pointers are copied, selection zero on each first page is forced, and
item zero on page 15 receives the current player limit. The runtime
root is 481868, with 25 routes. The production-image check independently
validates 76,436 initialized bytes including 3,473 relocated pointers and
the 2,265 initializer field operands.

## Scene

Retail Menu_Tick reaches 40CA60 at 403756; the page-key handler also
calls it at 409B96. After the large workspaces, the first script size is
divided by four with truncation toward zero and converted back to bytes
for allocation. The requested read still uses the **full** length. The
model, placement and mesh allocations add a DWORD after the same truncation.
Texture storage has an extra 65,536 bytes; the aligned pointer goes into
sheet zero. The mipmap call uses 500, 0, 0, 64, 64, 100 followed by the
option and palette. Camera position is (1000, 1100, 800), target
(1000, 1000, 1000), roll zero, center signed width/2 and zoom 1. Each
position captures its base for both halves but the next field reloads
the camera pointer. Eleven object descriptors are positioned at the
target with zero parameters. The mesh offset is four times word 1 in
each five-word placement record after the leading count. The original
does not shorten the loop on an object failure or a short file read.

## What the checks cover

Each trial replays the authenticated original twice before comparing
the rebuilt code and one deliberately changed function on the same
inputs. The observers include mapped image and modeled heap accesses,
call order and arguments, final memory, fault prefixes and the defined
cdecl stack/register contract on returns. Deliberate poison, alias,
unmapped operand and intervening-change cases are controlled observations,
not a claim of safe handling of arbitrary corrupt inputs. Emulation
models allocation, file and callback boundaries; configuration executes
the real retail defaults and models preview. The scene read model limits
the synthesized payload per request to 4,096 bytes and does not model
allocator corruption.

The [linked fixture](../../tests/menu_setup/caller.c) runs real
Menu_InitMenuData and Menu_ProcessPageKey, including the actual allocator,
file functions, settings/defaults, preview, grid, dispatchers and model,
mipmap and object paths. Four synthetic startup profiles use a missing
file, a one-byte version, a rejected version and a complete version 30.
Page 21 action 6 exercises one synthetic scene without filtered textures.
Its texture file supplies only the probed first byte. Only the expected
surface, sprite and keyboard callbacks are supplied; audio is off.
[The runner](../../tests/menu_setup/run_common.py) checks the four direct
edges in every linked control, the independent and production bodies,
and a distinct failing observation for each mutation. No native allocation
failure, concurrent provider, arbitrary private-frame alias, complete race
setup, interactive game, audio or rendering fidelity conclusion follows.
