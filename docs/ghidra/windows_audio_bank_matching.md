# Windows audio sample-bank correspondence

Owner: audio module, complete production audio.c, existing audio.h types.
Declared RVAs: 0x58260, 0x58280, 0x58cb0, 0x58d20, 0x58d80, 0x59330,
0x59380, 0x593f0, 0x59450, 0x594d0. Authentic Windows target SHA-256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Project-local Ghidra get_program_info verifies that identity before disassembling
all nine entries and inspecting their callers. Complete authenticated PE/FPO
extents independently confirm the original instructions. No layout assertion,
code extent, original asset, compiler flag or comparison rule is changed.

## Shared root table

At VA00458260, the original initializer saves EDI, clears EAX, loads EDI with
0050f528, sets ECX to 8 and executes REP STOSD, then returns 0050f528 in EAX.
It clears exactly eight four-byte root pointers, matching the existing named
SoundSample ***g_soundSampleBanks[8]. The full 32-byte span lies in the
loader-zeroed virtual tail of PE .data. This is an observed table extent and
operand correspondence, not inferred storage from a neighboring symbol.

The same base appears in free-all at 00458286, bank teardown at 00458cc1,
group teardown at 00458d3b, entry teardown at 00458da8, lookup at 00459334,
store at 00459386, bank reset at 004593f7 and group reset at 00459457.
The scale-four indexing/LEA operands address the same eight-root hierarchy.
Bank reset requests 0x200 bytes and clears 128 group pointers. Group reset
requests 0x40 bytes and clears 16 sample pointers. These sizes and pointer
levels agree with existing source types; no new aggregate packing is assumed.

## Retained behavior and bugs

The original initializer unconditionally clears roots without freeing prior
allocations. Free-all skips null roots and ignores child return values. The
bounded group/entry release routines retain their signed range checks and return
zero for invalid indices or missing hierarchy members, clear the selected pointer
only after successful child release, and otherwise return one. Lookup and store
keep their original unchecked indices. Store retains the cached bank/group slots
across its allocation/free calls and replaces an existing sample as observed.

Group reset still ignores failure of the preliminary bank-reset call. Its
existing-group cleanup scans 128 pointers despite allocating only 16 in the
new-group path; the final clear is only 16 pointers. This original overrun bug is
preserved, not repaired. Allocation/teardown behavior is not certified by merely
matching its caller; the entire production link and native assets/audio remain
unfinished.

The separate group-teardown entry at RVA594d0 was also declared and inspected,
with successful program-identity/disassembly/xref requests. All ten functions
use ordinary caller-cleanup stack arguments and preserve the original registers.

## Original caller evidence

A scan decoded from every authenticated inventory range start corroborates all
Ghidra caller xrefs. InitSoundSystem calls bank initialization at 004577ba and
stores EAX at 0050ed44; it calls free-all at 0045785b, and sound shutdown does so
at 004578ef. Free-all and bank loading call bank teardown at 00458290/00459182.
Group loading calls group teardown at 00458e5b. Menu callbacks call entry teardown
at 00402f6d/00409b8e. These callers are inspected; their source is unchanged.

PlaySoundRequest pushes its three request indices, calls lookup at 004579e0,
removes 12 bytes and tests the returned pointer. PAT/XI/raw/WAV loaders call store
at 00458497/00458673/004587a2/00458c5c with four arguments and remove 16 bytes;
the PAT path tests the boolean result and frees its sample on failure. Store
calls bank/group reset at 00459393/004593b4; group reset also calls bank reset
at 00459464. Bank teardown, group teardown and bank reset call the separate
sample-group destructor at 00458ce3/00458d58/0045942b.

## Complete comparisons and C teardown recovery

The single root-table binding resolves the complete unchanged COMDATs for init
(22 bytes), free-all (38), group release (89), entry release (113), lookup (40),
store (107), bank reset (93) and group reset (115). Every original instruction
and relocation operand in those entire sections agrees. No source edit to
these eight functions is needed, including the reset-group overrun behavior.

Bank teardown was 98 emitted bytes against 97 original. Group teardown had the
same 53-byte extent but 14 differing bytes. Explicit pointer cursors and countdown
locals recover the observed traversal directly in C: bank teardown counts down
128 group slots, frees its captured bank and clears the captured root slot last;
group teardown counts down 16 sample slots and frees the captured group last.
The range/null checks, ignored child results and ascending order remain.

The first explicit-loop candidate reduced bank teardown to 97 bytes with six
register-operand differences and group teardown to five differing bytes. Local
declaration ordering controls the pinned compiler's allocation: bank EBP,
root-slot ESI, cursor EBX, count EDI; group ESI, cursor EBX, count EDI. Reordering
only those declarations recovers all 97 and 53 bytes. This documents compiler
scheduling/dataflow recovery, not historical source spelling or a new ABI.
Both complete functions now match without assembly, altered flags or byte patches.
A final focused compilation of the complete audio TU checks all ten together.

All existing matches must remain through the full 27-TU/588-function workflow
and the actual staged rebuild. These relocation-aware function matches do not
prove a completed heap/mixer/DirectSound implementation, native audio playback,
original data placement, production link or byte-identical executable.
