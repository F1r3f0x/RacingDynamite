# Windows graphics pointer-table operations

The complete [graphics_table_walk.c owner](../../decomp/src/graphics_table_walk.c) contains two ordinary cdecl routines compiled with pinned VC4.2 `/TC`. Both used a C++ frontend during historical byte-matching work. Their algorithms are now qualified as C by original/candidate differential execution, independent mutations and native callers. This choice does not establish the historical language or translation unit.

## Finding the next occupied slot

`Gfx_NextOccupiedResourceId` (RVA `0x5F770`) reads signed capacity before rejecting a negative or exhausted current ID. It skips the current slot, searches upward for a nonzero raw word and returns its index, or `-1`. The bound is cached. The records pointer is read only if a subsequent index lies below that bound. Zero means an empty slot; `0xFFFFFFFF` is an occupied word.

The original has four direct wrappers for secondary, line, named and image resource tables. They pass the control and current ID, consume the signed result and clean eight argument bytes. The [native caller](../../tests/gfx_table_walk/caller.c) checks the C routine across all 256 eight-slot occupancy patterns, five signed capacities and current IDs from -2 through 9, then calls all four production wrappers. It checks that table and control storage stay unchanged.

The [differential contract](../../tests/gfx_table_walk/contract.py) has 209 iterator cases. It compares the return word, volatile data-read order, memory, preserved cdecl state and tested memory faults. Guarded fields verify that even a negative ID first reads capacity, while a missing subsequent slot avoids the records-pointer read. Extreme signed inputs, raw nonzero words, unaligned input and a wrapped x86 word address are included. Inverting the occupancy predicate is the failing control.

## Releasing a tracked pointer

`Gfx_FreeTrackedBytes` (RVA `0x5F5F0`) ignores null and unknown pointers. It scans the primitive-record table against a live signed capacity. On the first match it reloads the table pointer, clears that slot, calls raw CRT `free`, then reads the live signed cursor and lowers it to the released index if necessary. A duplicate later entry is left intact. It adds no pointer-validity or heap checks.

The release contract has 48 cases covering signed bounds/cursors, first duplicates, unknown/null pointers, aliases into the canonical control, declared free-service mutations, unaligned storage and guarded/faulting memory. The clear must precede `free`; cursor observation follows it. The failing control writes a nonzero word into the released slot. The native caller uses real allocated pointers and CRT free and checks duplicates, cursor updates, unknown pointers and nonpositive capacities. No direct game call to this routine was found in the authenticated code inventory; the native test is a representative caller, not evidence of an invented game call path.

## Evidence limits

[The runners](../../tests/gfx_table_walk/run.py) compile each function-scoped mutation in the same complete owner. Each contract requires a successful native candidate and a rejected mutation. The staged gate separately binds their fresh tested body and relocations to the complete production build.

Incoming stack arguments must be readable. The tests use initialized ordinary x86 RAM and preserve the existing data layout and 32-bit words. Concurrent/MMIO mutation, arbitrary private-stack/code aliases, exception register/unwind context, actual heap corruption/exhaustion and native crashes are outside coverage. Artificial free callbacks and control aliases are differential model fixtures; they do not claim valid native heap operations. Full resource loading, display output and gameplay remain open. Live qualification is available through `python tools/port_status.py --rva 0x5f770` and `--rva 0x5f5f0`.
