# Windows stage-three scenery object initialization

The authenticated `IGN_WIN.EXE` SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
with image base `0x00400000`. Local Ghidra MCP identifies the caller at VA
`0x0041CD70`, RVA `0x1CD70`. Its 167-byte FPO extent has record
`(167, 0, 0, 771)` and SHA-256
`a29491bed5b486d79fc659b3c2a83b3b6061237f2166a57ce75ce08123388f9b`.
Windows stage three calls it at VA `0x00418C74`.

The root calls `Race_InitSkidObjects` first, allocates `0x1900` bytes, publishes
the descriptor pointer at VA `0x0054F994`, updates the wrapping allocation
counter and invokes the fatal handler on allocation failure. It then creates
200 Lisa objects. For each it clears the first DWORD in the corresponding
100-byte scenery particle record at VA `0x005DB040`, uses the corresponding
`0x320`-byte mesh record at VA `0x00528800`, and passes
`(void *)1, 0, 0, 0xffffffff, 0`. A child return of -1 logs the exact Windows error
text and exits with status 1. After each successful child call the pointer is
reloaded and checked for NULL. After all 200 objects the root calls
[weather initialization](windows_race_setup_native_matching.md#weather-in-the-c-port).

The 200 geometry records end at VA `0x0054F900`, the existing track-COL pointer;
the 200 particle records end at `0x005DFE60`. `SceneryParticle` was previously
used by legacy FX code, with one 20,000-byte placeholder backing in globals.c.
The shared type now has one backing in the race module. Only its 100-byte stride
and first DWORD reset are established here; other legacy field meanings are not
promoted as Windows evidence. The geometry record retains an existing Lisa mesh
prefix with an opaque tail. Out-of-range adjacency and aliases are not certified.

## C port evidence

[The comparison](../../tests/race_setup/setup_cases.py) changes the pool
during skid setup, redirects the descriptor base during construction and
clears it during a later call. A null result from the allocator is published
and charged before the fatal call. If the controlled fatal handler returns
and leaves the pointer null, the constructor still receives the slot offset.
The loop checks the base again after each call. The controlled exit also
returns so the test can observe the rest of the loop. Real process recovery
is outside this test.

[The native check](../../tests/race_setup/caller.c) uses a real pool, 700
skid objects, 200 scenery objects and two groups of nine weather objects.
It checks that the first word of every particle is zero and that the next
word keeps its sentinel. It covers one track and a single grid cell.

## Earlier component checks

Eight original/C component cases model the skid, allocator, Lisa, logging,
exit and final-helper boundaries. They cover all 200 calls and clear-before-call
ordering, pointer rebasing, allocation failure and creation-failure prefixes,
including a child changing the live descriptor pointer to NULL. Six additional
cases run the original scenery root, original skid root and original Lisa
constructor against all three corresponding compiled production bodies. They
compare complete descriptor blocks, 900 42-byte object records, slot table and
all particle records, including object exhaustion in each stage and the second
allocation failing. Image-specific mesh pointers are normalized only after their
targets are checked. Allocation, logging, exit and the still unreconstructed
`0x1CEA0` helper remain modeled in the integrated cases.

These bounded emulation checks do not certify native startup, interactive menus,
sound/music, real pool allocation or a race in a rebuilt game executable.
