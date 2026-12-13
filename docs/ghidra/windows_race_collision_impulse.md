# Windows collision impulse and float-bit sign dependency

Current reconstruction: the34-byte helper at29A10 is ordinary C with a float
parameter. The final section below supersedes the earlier integer-parameter
assembly exception; those experiments remain historical evidence.

Owner race, complete decomp/src/race.c. Authenticated Windows SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Fresh identity-first read-only records: build/race-collision-impulse-ghidra.json
and build/race-collision-sign-ghidra.json. No DOS source/signature is evidence.

The complete791-byte impulse292C0 has sole call429E2D from parent29A40 and calls
34-byte29A10 twice, at429325/429430. Both inputs are explicitly rounded binary32
values pushed as four-byte words, not floating-to-integer conversions. The leaf
contains twelve integer instructions and no x87 operations/calls/global references.
It compares the raw word unsigned to80000000: greater returns-1. Otherwise a signed
positive test returns1, and the remainder returns0. Thus80000000 (negative zero
for the actual float caller) returns0, positive zero returns0, positive nonzero
bit patterns including positive NaNs return1, negative nonzero patterns including
negative NaNs return-1. It is neither an ordinary signed-int signum at INT_MIN nor
an IEEE ordered float comparison. Ghidra's inherited standard-integer-signum comment
is contradicted by the authenticated operand and caller stores.

The source interface consumes uint32_t bits and returns int. Parent reconstruction
must preserve the caller's rounded float encoding, never cast that float to int.
The documented integer/fault-state assembly exception emits all34 native bytes
with no relocations and obtains a strict relocation_match. This is complete
function-object matching, not complete executable equality or parent certification.

## C trials and exception evidence

The plain C raw-word classifier emits29 bytes and caches its first argument load.
The component rejects it at case0 because native reads the argument twice before
returning zero. Volatile/alias/reversed-return/local-result C forms and scoped
optimizer variants emit different31/34/61/69-byte bodies or change instruction
choices. All seven prior race matches survive these complete-TU trials. Artifacts
are retained in build/race-collision-sign-{c,alias}-trials.json and their logs;
all trial settings are restored, with no compiler profile/header modification.

The volatile C form's two reads are memory comparisons rather than native MOV
EAX loads. Revoking the argument page after its first access (case12290) faults
with a different EAX; the original has already captured the input word. This
reproducible evidence justifies retaining the native argument reload, unsigned
threshold test, signed-positive test and zero-result flag effects in a readable
C-callable assembly exception. Pointer/word/float width assertions bind the stack
layout. No copied instruction-byte payload, padding, output patch or comparison
weakening is used. This is not a historical-source or compiler-option claim.

## Fresh bounded component

The12414-case component executes actual original/source code with no callee models
or original-code fallback. All ordered argument/return accesses, full32KiB stack
fixture, integer registers/flags/ESP and eight physical x87/control/status/tag
states agree. There are16 memory faults and12398 independent raw-bit result
checks,6270 completed second reads and36 argument-rewrite cases. The fixture
covers every sign/exponent with four representative fractions and four stack
alignments,4096 random words, both NaN signs/infinities/subnormals/zeros, six FP
controls and nonempty/full x87 stacks. Guarded/truncated first reads, revoked
second reads and replacements after the first load preserve the original two-test
semantics. The normal nonvolatile and scratch-register preservation is checked.
No EIP/FIP/FDP/OS exception delivery, parent impulse, native game, final link or
executable equality is certified. Fresh full/index checks must preserve504 prior
matches and all existing runtime code/data; only one function is added, with no
new global/data correspondence or storage.

## Concrete parent prerequisites

The consumed impulse packet spans52 bytes: binary64 position X/Z at0/8,
velocity X/Z at16/24, angular velocity at32; binary32 mass/inertia at40/44 and
shared output magnitude at48. This is a consumed view, not an inferred allocation.
The791 native bytes mix rounded float/double spills with extended x87 arithmetic,
hardware FPATAN/FSIN/FCOS/FSQRT and the actual FTOL private conversion.
Canonical contact center563C0C/601690 and angle54F90C already belong to race.
Full791-byte arithmetic/call contracts remain unsourced; no simplified impulse
or substituted math/FTOL body is admitted. Constants and layout still require
complete source admission and focused verification.

The raycast958-byte boundary and private kernels are recovered in
windows_race_raycast_boundary.md. Fresh xrefs of63A170 show the raycast's immediate
start/comparison references and indirect access through its cursor, but no capacity
producer or allocation. Adjacent symbols/zero-fill are insufficient to infer an
output arena. Raycast remains analyzed/source-null pending backing/layout evidence;
no guessed hit-array size or always-miss stub is introduced. Independent dependency
reconstruction continues instead.


## Current raw-sign C recheck

The menu-sign recovery batch separately reauthenticates the34-byte raw-word helper
and reported callers: `build/sign-bits-c-evidence/original-evidence.json`, SHA256
`1a160fb1a0c401b339b135c9a801d621a61dd20d5eac3b11db30563d3f1f4cd9`.
Five complete-race-owner C controls preserve the unsigned80000000 threshold and
signed-positive result, varying cached versus explicit volatile argument reads,
a real second-read local and branch direction. Cached C emits26 bytes; the other
forms29 versus34 original. All74 sibling matches and complete storage remain.
The native MOV/reload/TEST/branch producer is not recovered. Production assembly,
its native code and all assertions remain intact; no source-form gain is claimed.
`build/sign-bits-c-controls/report.json` retains full comparisons and artifacts.

## Rounded binary32 parameter recovery

Fresh identity-first original instructions and callers are retained in
`build/float-sign-c-complete-evidence/original-evidence.json`, SHA256
`b726a2efe174cfd1422cc0baaf9eca9962c6007261ff6dcbfbb81d49dc6089ce`.
All seven memory reads agree with the authenticated PE. The complete791-byte
caller292C0 rounds each argument to binary32 before pushing its four-byte word
at429325/429430. A float parameter is therefore a supported source-type hypothesis;
the older uint32 parameter was a reconstruction choice, not original type evidence.
Neither this type recovery nor the /TC frontend proves historical C rather than C++.

With the pinned VC4.2 /TC /O2 /Gy /Z7 /G5 profile, ordinary early-return predicates
`val < 0.0f` and `val > 0.0f` produce all34 original bytes. The compiler lowers
these zero comparisons to integer tests, including both EAX argument loads, the
unsigned80000000 threshold, signed-positive test and native return/flag behavior.
There are no x87 operations, conversions, constants or relocations in the helper.
Consequently both signed NaNs retain their native bit-sign result and both zero
encodings return zero. This behavior depends on the pinned compiler's lowering;
portable IEEE ordered comparisons alone do not describe its NaN behavior. No
modern compiler fallback or new floating-point option is introduced.

`build/float-sign-c-controls/report.json` contains two independent ordinary-float
complete-owner builds and a volatile-parameter control. Each matches the34-byte
helper, preserves all75 race-owner matches and leaves29 functions different.
The complete ordered non-debug storage is unchanged. The two assembly callers
retain their code and four-byte cdecl ABI; no numeric uint32-to-float cast is added.
Existing word, pointer and float width assertions remain. The removed assembly is
recoverable from parent14c61f36, without a duplicate production archive.

Seven private readonly identities are renewed from actual definitions in the same
complete3588-byte contribution, SHA256
`96cb8824a789874a0ff7c4d63725420c33fd99fe52e58efb9908b70a165fc417`.
Old/new names, offsets and authenticated VAs are:

| Old name | Current name | Section offset | Original VA |
| --- | --- | ---: | ---: |
| $T30203 | $T30201 | 3520 | 0x47A950 |
| $T30205 | $T30203 | 3528 | 0x47A958 |
| $T30254 | $T30252 | 3536 | 0x47A9B8 |
| $T30294 | $T30292 | 3544 | 0x47A848 |
| $T30295 | $T30293 | 3552 | 0x47A850 |
| $T30296 | $T30294 | 3560 | 0x47A858 |
| $T30360 | $T30358 | 3568 | 0x47A860 |

The native-asset and spatial numeric guards retain all offsets, values, whole
section hashes and consumer requirements; only measured names change. A local
switch-label rename in34190 retains its actual code offset. Production comparison
rules stay strict and do not normalize instructions or ignore operands.

The unchanged hybrid source32040 receives a compiler-context change from3199 to
3193 bytes, still different from2927 native bytes. Its node absolute-value and
polygon-centroid integer scheduling/register assignments change; an equality CMP
reverses operands and one signed CMP/JG becomes reversed CMP/JL with the same
target. Branch-target block indices, x87 operations and external call order remain.
`build/float-sign-current-inspection/normalized-context.diff` documents these
differences; that diagnostic is not a byte-comparison acceptance rule. This function
remains unfinished, with no new behavioral or match claim. Full completion,
calibration, storage/frame audits, production link, tests and actual-index gates
are required for adoption. Function matches do not certify executable equality.
