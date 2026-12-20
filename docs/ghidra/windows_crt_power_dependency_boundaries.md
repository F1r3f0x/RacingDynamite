# CRT power dependency boundaries and shared one return

Baseline35816425:860 relocation-aware matches,249 differences,zero blockers,
21 unreviewed entries. Target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

## Dependency discovery

Identity-first discard-only Ghidra inspection of complete resource parents
5E760/284,5E880/412,5EB40/849,5F030/853 and63CD0/3760 exposes a real call to
46A9A2. It is absent from the prior inventory. Ghidra's inferred fastcall integer
parameter is not its actual interface:the entry loads EDX with a descriptor and
tail-jumps to the existing x87 two-argument dispatcher. The resource render path
also passes a96-byte secondary record and44-byte camera descriptor by value.
Its shared packet,node,bucket and lightmap storage overlaps other known state;
no standalone replacement buffers or guessed capacities are introduced.

The full rendering pipeline is not installed in this batch. It requires the
newly identified pow/log/exp kernels and original Pentium division workaround.
Those source bodies remain unfinished;there is no substitute pow,forced feature
flag,library-object production link or native rendering/math acceptance claim.

## Locked-library identity

The pinned LIBC.LIB is authenticated against the toolchain lock. Eight identity-
first raw reads authenticate5160 bytes against the original PE. Four complete
archive components resolve all their real DIR32/REL32 operands and reproduce the
original code/data in full,not selected prefixes:

| Member | Code | Data | Original bases |
|---|---:|---:|---|
|i386/87ctran.asm|68|0|46A980|
|i386/87tran.asm|519|244|470930,4BC5A0|
|i386/87disp.asm|458|45|46D1A0,4BBD20|
|i386/adj_fdiv.asm|3467|352|46D370,4BBD50|

All member hashes,source names,symbols,relocations and anchors are retained in
build/power-dependency-boundaries-authentication.json. Existing source-owned
trandisp/FPREM ranges and numeric cells independently anchor their sections.
The startup-owned FDIV feature is4BB09C;its value and initialization remain.
Archive bytes are inspection evidence only and are never installed as source
instructions or replacement production objects.

Twelve disjoint code candidates add2655 previously untracked code bytes. They
include the eight complete public/private pow/log/log10/exp entries,the full
519-byte assembler math section,the complete2054-byte division-helper prefix
ending after safe_fdivr and before the existing FPREM owner,and two seven-byte
shared returns. Code groups have multiple private entries,not an invented normal
C interface. No established code range changes or overlaps a new candidate.
The remaining source producers must compare whole declared regions,including
internal branches/tables;no region may be truncated to a convenient return.

| Entry | RVA | Bytes |
|---|---|---:|
|pow|0x6a980|10|
|log|0x6a98a|10|
|log10|0x6a994|7|
|exp|0x6a99b|7|
|_CIpow|0x6a9a2|10|
|_CIlog|0x6a9ac|10|
|_CIlog10|0x6a9b6|7|
|_CIexp|0x6a9bd|7|
|Crt_IntrinsicReturnSecondDomain|0x6d29d|7|
|Crt_PowerLogRegion|0x70930|519|
|Crt_FdivDispatchRegion|0x6d370|2054|
|Crt_IntrinsicReturnOne|0x6d2ab|7|

The four mutable math descriptors occupy176 bytes within the244-byte data
component. Its power descriptor has sixteen targets and the unary descriptors
four each. All real targets,including borrowed interior handlers,are proven
from member symbols and original instructions. This boundary evidence does not
emit those descriptors or claim a current source-built math kernel.

## Shared positive-one return

Existing owner crt_fmod owns the shared zero/NaN/indefinite returns. New complete
Crt_IntrinsicReturnOne at6D2AB has exactly seven original instruction bytes.
The archive exports rtonepop at offset267 and rtonenpop at269;the next export
starts274. Whole-section identity plus two real power-section jumps prove its
extent and live use. Entry+2 is a genuine private alias,not a separate invented
function or another counted match.

The original is hand-written assembly with an x87-only contract. The full entry
pops two x87 operands,loads positive1 and returns through the existing caller
frame. Entry+2 pops one operand then loads1. No integer register,stack argument,
EFLAGS or DF is changed. An ordinary C return1 does not consume the inherited
x87 inputs or express the private entry. Use symbolic naked assembly for those
operations,with no copied opcode data,emit directive,filler or helper model.
All existing headers/types/layout assertions remain. Original dense zero/one
placement motivates alignment-one for the new whole COMDAT;actual placement
must be checked in the production link. Unmatched neighboring layout remains
unfinished and does not change individual function comparisons.

The focused comparison and full reconstruction queue accept the complete seven-
byte function. All860 prior matches remain;861 now relocation-match,249 remain
different and zero are blocked. The inventory grows1130 to1142 candidates. The
12 new candidates contain2655 previously untracked code bytes;one is reconstructed
and11 are analyzed but unsourced. Unreviewed entries therefore grow21 to32. Unique
matched code grows204134 to204141 bytes. These are honest inventory changes,not
completion of the pow/log/exp,FDIV or resource rendering dependencies.

All1112 old C function bodies remain unchanged. Of their compiled code/reference
tuples,1098 remain physically identical,nine differ only in equivalent private
reference names,and five already-different instruction bodies change compiler
context. All457 non-debug non-code contributions retain every initialized byte,
logical size,flag and normalized reference. No storage,assertion,comparison rule,
helper implementation or producer is replaced. The code-order list adds only the
one seven-byte whole function,leaving all1112 old rows unchanged.

The declaration changes two private numeric names in the complete race owner.
Fresh identity-first Ghidra reads authenticate its complete114-byte lap formatter
and16 numeric bytes at47A950. Both original FMUL operands and the complete readonly
COFF contribution agree. The two cells retain values1/60 and100,section4 offsets
7680/7688 and original VAs47A950/47A958. Names change$T30052 to$T30053 and$T30054
to$T30055. All other121 owners in both builds lack references to those names.
Only the two name/evidence bindings change;no address or numeric value changes.

The actual-index gate and production-link audit must retain all1113 complete
source bodies,122 code owners,126 translation units,four numeric producers,five
metadata objects and114 original imports. The retained layout graph keeps every
prior assertion and adds the14-byte dense zero/one prefix,including the real+2
alias. The unsourced domain handler and neighboring absolute placement remain
unfinished. Original file equality is not established.

A separate native observer calls the actual production return at both entries.
Its312 normal cases cover12 masked x87 control words,two DF states and all valid
seeded stack depths through seven. It checks exact positive-one and retained80-bit
stack values,TOP/tags/control/status,all integer registers,EFLAGS,ESP and four
caller canaries. It does not claim unmasked faults,invalid depths or device/game
execution. All prior native selectors and750 terminal scenarios are retained;
the cumulative normal-case count is17303437 after the312-case addition. The
receipt binds fresh literal hook objects,production link/layout and native runs.
All349 repository tests and required fidelity/database/export checks are required
before acceptance. New inventory coverage is not new source coverage;relocation-
aware function matches are separate from exact executable equality.

## Unchanged-source compiler context

Complete original ranges and callers for all14 affected race functions were
inspected in a fresh identity-first discard-only session. Each remains in its
prior match/different state;only the new CRT return changes source coverage.

| RVA | Function | Original | Prior | Current | Change |
|---|---|---:|---:|---:|---|

|0x407c0|Race_FormatLapTime|114|114|114|private references only|
|0x40c90|Race_RecalculateStandings|1066|1057|1057|private references only|
|0x38210|Race_DrawTransitionWave|413|424|424|private references only|
|0x3e2a0|Race_InitGraphicsScene|1015|878|878|private references only|
|0x3dea0|Race_ConfigureScreenResolution|1021|894|894|private references only|
|0x3d410|Race_UpdateIntroCamera|297|190|190|private references only|
|0x3edf0|Race_UpdateWrongWayWarning|311|297|297|private references only|
|0x18a60|Race_DrawLoadingProgress|257|251|251|private references only|
|0x3e710|Race_PlaySpatialSound|673|680|680|private references only|
|0x34840|Race_UpdateWeatherGeometry|2818|2986|2986|compiler instructions|
|0x34190|Race_UpdateSceneryParticles|496|524|524|compiler instructions|
|0x44890|Race_SpawnEliminationParticles|898|992|990|compiler instructions|
|0x2acb0|Race_SpawnEnvironmentalParticles|2322|2423|2423|compiler instructions|
|0x32040|Race_UpdateWreckParticle|2927|3181|3187|compiler instructions|
