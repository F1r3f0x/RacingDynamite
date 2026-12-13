# Windows race vehicle configuration initialization

The authentic standard Windows `IGN_WIN.EXE` has SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
and preferred image base `0x00400000`. Local Ghidra 12.2 MCP identity and the
Windows instruction body were inspected. `Race_InitVehicleConfigs` begins at
RVA `0x1E740`, VA `0x0041E740`; its complete 589-byte FPO extent has record
`(589, 1, 0, 5138)` and SHA-256
`ad5bf4b2fdbb6c442bebcbe79b23996a42f33243cd0f557aecdcb0fc6d3204ed`.
The public routine has no stack arguments, restores nonvolatile registers and
returns without a meaningful value used by its caller. The original compiler
and source filename remain unknown.

The routine allocates `200 * racer_count` bytes through the existing pool
allocator and publishes the returned pointer. It reloads the racer count after
the allocator, adds the corresponding wrapped byte count to the existing
allocation counter, and invokes the fatal handler if the published pointer is
NULL. For each racer it initializes the 200-byte configuration using fields in
the existing 0x484C-byte racer record. It sets fixed distances, copies the two
angle words in original order and derives camera positions using x87 FCOS and
FSIN with extended intermediates. It finally resets six camera coordinates or
angles and the shared DWORD at VA `0x005532B0`. That cell has one production
owner in the race module and is also consumed by the dispatcher.

The reconstruction uses offset-checked C89 views of the 200-byte configuration
and the relevant racer prefix; the unclassified spans are retained. On the
provisional GCC/i686 validation compiler, function-specific math settings and
long-double builtins generate separate x87 FCOS and FSIN instructions. This is
behavioral compiler evidence, not original compiler identification or
instruction equivalence. Clang compiles this module for other native component
contracts, but this initializer is not validated under Clang; do not infer its
FCOS/FSIN behavior there. The allocator, fatal handler and caller are modeled
at explicit test boundaries.

`uv run python tools/verify_race.py` compiles the complete production race
module and compares 64 original/C root invocations. Cases include 0 through 6
racers, seeded untouched bytes and guards, twelve masked x87 precision/rounding
combinations, in-range and out-of-range trigonometric inputs, wrapped accounting,
allocator-side racer-count mutation in both directions and a fatal-allocation
prefix. The test compares the complete configured buffer and camera globals,
allocator arguments, accounting, saved registers on return and the x87 control
word, with independent fixed-field and guard assertions. Its fatal case stops at
the modeled fatal handler; it does not claim a normal return. The separate
platform verifier checks the dispatcher with its modeled shared-state boundary.

These are component emulation checks. Floating-point status flags, unmasked x87
exceptions, arbitrary aliases or concurrency, native allocation and actual race
initialization remain unproven. No byte, instruction or linked equality,
original compiler, native Windows or playable-game acceptance is claimed.

The later [native vehicle setup/visual/periodic evidence](windows_vehicle_effects_native.md)
supersedes the corresponding differing schedules and earlier private names/offsets.
It recovers the complete64-byte original configuration numeric view, including
25600.0 and other cells without direct reads. All earlier identities, other game
data and old assertions/guards remain. Earlier measurements are historical.
