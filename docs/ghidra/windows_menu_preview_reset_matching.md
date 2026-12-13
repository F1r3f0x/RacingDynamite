# Windows menu car-preview reset matching

Authenticated standard Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner: complete decomp/src/menu.c; original source filename unknown.
Baselinece74957:729 relocation-aware matches,355 differences,zero blockers.
Affected source region: resetCE90/47. Three inspected sprite wrappers remain
unchanged: B7A0/47,B7D0/66,11B10/47. Their complete source frame/schedule and
original internal NOP producer remain unresolved; no padding is inserted.

Fresh project-local read-only/discard Ghidra calls get_program_info before any
inspection, checks target identity, then reads all four complete bodies,
callers and the reset fields. Retained evidence: build/menu-preview-reset-ghidra.json
and -ghidra.log; preflight is build/menu-preview-reset-preflight.log.
The reset preserves EDI, zeroes EAX, loads the original23-word array63A470,
sets ECX23 and executes REP STOSD without CLD. It then zeroes ECX, restores EDI,
stores zero to63A458/63A464, minus1 to63A3DC, zero to63A45C and returns.
The opaque callback argument is ignored. Incoming DF is inherited; faults and
backward overwrites are observations to preserve, not conditions to repair.

Original operands at40CE93 (array address),40CEA2 (63A458),40CEA8 (63A464) and
40CEAE (63A3DC) independently bind the existing four C names. Selected index
63A45C at40CEB8 is already bound and remains unchanged. The count23 and original
DWORD write width agree with the existing volatile uint32_t[23] declaration;
no new capacity or game bound is introduced. All four views lie entirely within
the authenticated writable PE .data loader-zero tail, with original zero contents.
Exact existing volatile types become extern views of the existing canonical
zero-region producer, with no duplicate initialized definitions, added bytes or
changes to any old label. Original absolute placement and full executable layout
remain unfinished.

Six valid complete-menu C variants (existing indexed loop, two numeric memset
forms, pointer/end loop, countdown and shared local zero) all emit42 bytes.
Their commands, complete owner objects/logs/hashes, candidate bodies and honest
results are retained in build/menu-preview-reset-c-trials.json. The installed
symbolic exception preserves the complete47-byte register/REP/store/return
schedule with count derived from the existing array's sizeof. It introduces no
byte directives, copied code, padding, helper or comparator exception. Four exact
typed definitions become externs; the104 zero bytes at menu.data3520..3624 are
removed. Other data contents/relocations/public offsets are explicitly audited.
All669 old zero-region labels and numeric backing bytes remain, with four new
labels (673 total). Headers, original assertions, ranges and flags remain intact.

Paired emulation compares complete original and pinned source bodies, with raw
registers/flags, the seeded stack, original state-page contents and ordered access
traces. Independent oracles check all23 DWORD stores in DF order and all four
scalar publications, original ignored argument, registers/flags and partial fault
state. Both DF values are observations; backward REP can overwrite other shared
state and the original does not add CLD or range guards. No callee fixtures or
native menu/game acceptance is claimed.

Required completion, repository tests, fidelity/provenance/export, preservation,
production-link/layout and the normal actual-index staged gate must pass. Target
counts are730 relocation-aware matches,354 differences,zero blockers and174823
unique matched bytes. Original absolute layout, sprite-wrapper producers,
memmove inline tables and all remaining differences/unreviewed functions remain
unfinished. A relocation-aware function match is not exact executable equality.

Nine hybrid C-loop/assembly-boundary trials remain different: eight47-byte
forms put MOV EDI before XOR EAX; post-decrement produces59 bytes. Details are
build/menu-preview-reset-hybrid-trials.json. The full symbolic form matches;
no unused variables or artificial instructions are added to shape compiler IDs.
It changes private constant names and register allocation in unedited differing
routines. These effects are explicitly audited rather than described as unchanged.

The immutable pooled zero at readonly offset1080 keeps its authenticated original
VA479140 and current compiler name$T28650, whose existing correspondence remains.
The older$T28652 name now denotes offset1096 containing10.8 (9A99999999992540),
so its legacy zero-address correspondence is removed from the current config.
It cannot establish a current match or be guessed to a new original address.
Historical matching reports/configs remain append-only in their original state.
This retires one demonstrably stale private alias, not an original function
match: all729 established function matches are required to pass fresh comparison.
Readonly numeric bytes/positions remain intact. Original zero and current compiled
storage are independently checked; unknown private operands remain unfinished.
