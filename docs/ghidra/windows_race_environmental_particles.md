# Environmental particle producer at RVA2ACB0

Owner race, complete decomp/src/race.c. Authenticated Windows SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Native extent2322 bytes; no-argument gateway call4342B4. Identity-first read-only
Ghidra instructions/decompilation/xrefs and data/caller records are retained in
build/race-environmental-particles-ghidra.json and -data-ghidra.json. Only native
instructions establish behavior; the existing Ghidra smoke/dust annotation is
not an authenticated historical source label.

Consumed records have descriptor/kind/timer at0/4/8 with12-byte stride. Own only
the loader-zero pointer cell563C68, published by scene setup at41BF5A; no list
capacity/backing is inferred. Reuse canonical count563D78, settings563BE0/553084,
game mode527F6C, POS pointer553064,32-byte descriptors at54F908,100-byte scratch
639330 and the mutable smoke UV table497FF8/row9 at498088. Recover the existing
setting563BE0 correspondence without allocating duplicate storage. Fourteen
readonly binary64 operands479F68..479FD0 are numerically initialized as
3,2,100,250,150,.5,1024,1,4,9,10,40,15,75.

The initial descriptor/kind snapshot chooses a branch. Kinds0/1 require setting
563BE0==1, then use a random3+2 timer threshold. The cached-kind357 test is retained
even though the preceding path admitted only0/1. Fresh kind0/-46 sets variant0;
fresh kind1 sets variant1. The -46 jitter path is reached only after a live kind
change in this first branch. A kind change to another value can leave the variant
word uninitialized or retaining its prior-record value; do not initialize it.
Kinds6/-46 use the second smoke branch only with both settings==1. Kind2 is ignored.
Kind3 is gated by game mode2/POS[index]==-1 and uses random4+3 timing. Kinds8/9
use random10+10 / random15+15 thresholds and distinct coordinate/texture variants.
Counters, source/index arithmetic and fixed-coordinate shifts wrap32 bits.

Each publishing path preserves its native ordered scratch stores and untouched
last8 bytes, uses the actual shared publisher, and resets timer through a fresh
source-pointer read after that call. Counts stay live across iterations. No bounds,
allocation failure, sorting, timer overflow or null-pointer repair is added.

The existing setting correspondence is independently tied to its producer:
4193C7 loads saved-settings+117 (6394B7) and4193E4 stores that EAX to563BE0.
The original source's existing saved-settings assignment is unchanged. Fresh
ownership/settings Ghidra records are retained in
build/race-environmental-particles-{ownership,settings}-ghidra.json.

## Source refinement and assembly exceptions

The initial all-C candidate emits2356 bytes. Direct C coordinate operations
change physical x87 residue at case130 (kind8,timer10); retaining only those
six coordinate blocks emits2274 and reaches case879 (live kind change to-46),
where the remaining C jitter operations also change physical residue. Both
failed observations are retained in build/race-environmental-particles-initial-paired.log
and -position-paired.log. The nine scoped position/jitter x87 blocks preserve the
native RNG/multiply/FILD/extended operation/conversion order. They use named
numeric operands and actual callees, not copied instruction bytes. Other
arithmetic, comparisons, integer control and publication stores use C.

A shared integer FILD input word for fixed positions passes903 cases and reduces
forced coordinate spill slots; extending it to the cached jitter input instead
changes the kind3 bad-descriptor fault from offset4 to offset8. That form is
rejected, with the assertion retained in
build/race-environmental-particles-shared-fixed-jitter-input-paired.log.
The source retains separate kind8/9 branches, matching the native control-flow
ownership, and a shared tail. Workword and split trials are retained in
build/race-environmental-particles-{workword-trials,split-trial}.json.
The whole2415-byte source function remains different from2322 native bytes;
its frame/register allocation, instruction scheduling and exact caller-stack
word placement remain reconstruction work. No padding/extent comparison changes,
new headers, flag experiments or replacement production callees are used.

## Fresh component and limitations

The903-case component runs five actual source functions from four complete
production units: this producer, normalized RNG, CRT generator, private FTOL and
particle publisher. There are no callee models or original-code fallback. Execution
is restricted to the five actual function ranges; original executable code is
erased in the source engine. Ordered fixture writes, actual call sequences,
100-byte scratch publications, faults, final data and all eight physical x87
registers/control/status/tag agree, including43 memory-fault cases. All903 general
integer register/flags snapshots still differ; they are not certified equal.

Independent checks cover697 gate/emission/RNG/timer cases,530 complete scratch
publications and8 uninitialized/retained-variant cases. Fixtures cover every branch
and ignored kind, four-valued settings, game mode/POS flags, nonpositive/live counts,
wrapping timers, arbitrary descriptor indices and signed coordinate endpoints,
six x87 controls/nonempty stacks, partial/protected source records, bad POS or
descriptor pointers, protected scratch/pool, full pool/distance rejection, live
source/count/descriptor/kind changes and the otherwise dormant -46 jitter path.

The variant tests use four uniform caller-stack canaries and multi-record retention.
They prove the word was not initialized or reset per record in these fixtures;
they do not prove identity for arbitrary nonuniform caller-stack contents, frame
slots, concurrency or portable C uninitialized-value semantics. Source intentionally
uses the pinned compiler's uninitialized volatile local representation. Full CPU,
FIP/FDP, native game, list allocation/ownership and final executable layout are
unproved. Different results remain unfinished reconstruction.

Full and actual-index audits must preserve every504 prior match,81 existing race
bodies/references, all98 other runtime units, prior data/headers/profile flags.
Only a four-byte COMMON pointer and112 numeric readonly bytes are introduced;
the additional settings correspondence reuses existing storage. Fresh linking
must remove only_Race_SpawnEnvironmentalParticles from the previous13 unresolved roots, with no duplicate
definition or substitute helper. Required tests, fidelity/import/data checks,
current database/both dashboards and the normal staged rebuild remain mandatory.
No exact-function or executable-equality certification is claimed.
