# Native resolution configuration

This historical note describes an earlier build. The
[current C implementation and review](windows_race_resolution.md#4-reviewed-windows-behavior)
preserve the three mode checks and the original rain factors.

The existing race.c owner reconstructs the complete int32_t(void) cdecl function
at RVA3DEA0,1021 bytes. The authenticated IGN_WIN.EXE remains915968 bytes, base400000,
SHA-2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The body SHA-256 is f25471b9ac8afed02e38c8a081182f3b0f3aa2b3e5f55672fa25ff17e2ebbc48.

Identity-first read-only Ghidra results are retained in
build/resource-setup-next/original-evidence.json, SHA-256
4da797443e60607c6a82ffef63ec8180c1aa06f7b86c81db72007877a28e24b7.
All3267 recorded bytes were reauthenticated against the original PE before adoption.
Incoming calls are418CF8,420E1E,420FC7,421012 and438A7E. Their recorded caller
windows agree with the original. The original instructions are retained as readable
disassembly in build/resource-setup-next/3dea0-original.txt.

## Compiler controls and exception

Complete production race.c compiles under pinned VC4.2. Ordinary C emits1020 bytes
with default flags,963 with /O1 and1361 with /Og-. None matches. The first C loop
uses a different register allocation and pointer-add schedule. Commands, sources,
object hashes and whole-extent comparisons are retained in
build/resource-setup-next/c-controls/results.json. Default and /O1 symbolic native
trials each match all1021 bytes with verified references. Their actual complete
owners and results are in build/resource-setup-next/resolution-trials.

The adopted documented assembly exception uses real named callees, data symbols,
internal control labels and existing typed config fields. No opcode payload,
emit directive, manufactured padding, address guess, comparison change or modern
compiler is used. Existing RaceVehicleConfig definitions and every assertion move
earlier in the same owner so both initializers share them; no duplicate type or
storage is introduced. The original NOP instructions remain at their actual sites.

## Preserved behavior, frame and data

The320/640/800 paths remain independent mode reads; callback mutation can enter a
later path. Every native config-pointer reload and live racer-count read remains.
The200-byte config cursor uses existing offsetof fields58/5C/60, with original
high/low binary64 word stores and advanced-cursor negative displacements.
The weather predicates, signed rain half with truncation toward zero, FILD and
ordered m64 multiplications by0.02 and0.5 retain original x87 precision. The
existing16-byte volatile numeric pair and all prior numeric/state checks remain.

The borrowed stack view has four saved registers, one local DWORD and return
address:24 bytes total,20-byte fixed frame, rain_half at16. Outgoing palette fade
arguments are a separate28-byte cdecl view with the binary64 factor at16. A CFG
stack proof verifies every merge and all four balanced returns; recorded in
build/resource-setup-next/resolution-stack-proof.json. The FPO row is
(3DEA0,1021,1,0,140F), derived from the original entry and every exit. The mandatory
native-frame registry verifies all four return ends106/413/722/1021 and binds only
the qualified compiler debug payload. Original DF-dependent REP clears, fresh
post-dispatch dimensions, scene initialization, timer-result discard, zero return
and all three graphics-failure returns remain.

The original writable32-byte error string at4989DC has seven push references:
operand RVAs18541/18594/185E8 in platform Game_SetDisplayResolution,
18FB7 in race Race_LoadTrackAssets, and3DEE8/3E01B/3E150 in this function.
One ordinary C char array g_graphicsModeErrorText owns that exact text and NUL.
All consumers use the canonical name; compiler-pooled duplicates are retired.
The strengthened resolution guard requires its sole writable pointer-free owner,
all seven source consumers and actual linked bytes/ownership. No original text,
numeric cell or opaque zero cell is discarded. Default LIBC/OLDNAMES remain pinned.

Relocation-aware function equality does not certify exact executable equality.
Complete original layout and remaining differing dependencies remain unfinished.


## Preserving the existing C math matches

The first full gate rejected a changed x87 addition order in the previously matched
64-byte heading routine29280. No regression was accepted. Reordering the two final
C helpers restored either heading or easing but did not restore both together.
Complete race.c placement and C expression controls are retained in the heading-
placement, easing-placement and heading-c-refinement directories under the batch.
No failed placement, volatile cast, empty-assembly barrier or renamed body is adopted.

The unchanged43-byte C easing helper358E0 now has its own complete production owner,
race_easing.c, and retains its public header. The201 sample entries and both readonly
scales stay in their existing canonical race.c data owner. A complete-owner trial
of unchanged C independently matches43 bytes; race.c without that later definition
restores heading64 and resolution1021 together. The source/recipe/database ownership
change introduces no assembly into either math helper and no duplicate old body.
Full production compilation and the staged gate must preserve both existing matches.
Original source-file organization remains unknown. Trials and hashes are in
build/resource-setup-next/math-owner-trials and separate-easing-trial.

The integrated split changes the seven actual private names to30203/30205/30254/
30294/30295/30296/30360. Their full3588-byte contribution, offsets and every
consumer site are unchanged; resolution-private-proof.json binds each old/new
identity. The spatial-sound timer guard also names the actual30360 definition,
retaining its120.0 value, original47A860 identity and all operand checks. The first
full integration attempts fail closed until these bindings are qualified; no stale
private name is retained as a workaround.
