# Range wrapper unordered gate: RVA 0x46390

The authenticated IGN_WIN.EXE SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The complete113-byte Math_WrapRange extent VA446390..446401 has SHA256
`ed8a35d7e7a37ebc74cb672c06c30d71549ced0825e3e1f7721c2c9d21a8b578`.
`build/scalar-nan-gate-next-ghidra.json` retains program identity, every original
instruction, decompilation and four caller references. Original direct calls are
VA4233D7/423490 in collision resolution and VA43EE5D/43EE88 in wrong-way heading.
`scalar_math` remains the complete production owner; original source is unknown.

## Correctness recovered before byte matching

Original VA4463D0 compares range against value and tests x87 status mask41.
Unordered enters the positive subtraction body once. The old C `while(val>=range)`
is ordered and returned finite1 for `(1,NaN)`, whereas the original returns NaN.
An explicit `range>val` early return is also optimized to the wrong unordered
predicate by this pinned compiler. A nested do-loop version fixes that result but
spills the positive accumulator to binary64 on every iteration. That loses the
original extended lifetime and was rejected. Previous assembly-gate experiments
also spilled accumulators and are not retained.

The source now classifies NaNs through the actual little-endian binary64 argument
words and performs the original subtraction once for unordered input before the
finite loop. This is target-specific C using the pinned compiler's DWORD aliasing
of its stack arguments, with explicit double/word size assertions. It adds no
helper, runtime dependency, assembly or bytes copied from original instructions.
Both arithmetic loops retain register-only accumulators across their backedges.
The new positive loop's15 instruction bytes equal original VA4463E7..4463F6,
including register operand order; this is a diagnostic subrange observation only.
The complete199-byte source body differs from the complete113-byte original;
no subrange or prefix is used to claim a function match.

The negative branch still exits without a positive normalization pass. Tiny
negative input may consequently return the positive range endpoint. Signed zero,
nontermination for some zero/negative/infinite ranges, and masked x87 behavior
are retained within the tested scope. Enabled floating exceptions remain unqualified:
extra gate/load/store scheduling can change trap locations. Negative-loop operand
scheduling and overall code layout remain different.

## Literal and prior-match protection

No initialized numeric data changes. Actual COFF literals remain at readonly
offsets48/56/64 with values0/360/6.2831853071796. Compiler-generated private names
change from `$T270/$T280/$T286` to `$T276/$T286/$T292`; the latter bind to original
VA47ADA8/47AD90/47ADA0 using the original comparison/addition operands and complete
compiled values. No other production unit defines or references any of these names.
The old `$T286` binding cannot be reused: it now denotes360, not the radians period.
Public data identities, offsets, readonly bytes and four other scalar function
bodies remain unchanged; only the authenticated private relocation names change.
All71 other complete units/795 definitions must retain identical runtime material.
Full completion and the actual-index gate protect all341 established matches.

## Component and native evidence

`build/scalar-nan-component/6339cc5e8bde426d86dfdc3a6dafa7eb/result.json` retains
3465 three-way original/previous/new cases and22645 checks. It compares extended
x87 return values, both argument words including original stack writes, masked
exception flags, control word, stack balance and nonvolatile registers. All260
previously differing terminating cases now agree. No remaining terminating-case
differences were observed. The230 nonterminating cases are bounded at50000
instructions; those observations do not prove arbitrary termination behavior.
The probe includes finite/inexact ranges, signed zeros, subnormals, infinities,
quiet/signaling NaN payloads/signs and masked control words027F/037F/077F/0B7F/0F7F.
There are no modeled service boundaries in this scalar component.

`build/scalar-nan-native/705d7c5d41a9427b8bd901fcfde2879b/result.json` retains a
pinned source-object native Wine probe with1186 vectors/2372 calls. Exact-rational
per-operation nearest-even53/64-bit expectations validate finite positive and
negative loops, including inexact0.1/0.3/radians ranges, the tiny-negative endpoint,
signed zero, infinity and quiet-NaN paths. All2372 output checks agree. The native
probe links the real complete scalar production object and explicit kernel32;
its link-marker cell is fixture metadata with no instruction references. It
contains no original executable instruction bytes or substitute scalar routines.

Component emulation/native scalar probes are scoped evidence, not all floating
exception/rounding/precision modes, arbitrary aliasing/concurrency, private history,
complete native game execution, production linking/layout or executable equality.
The function remains **different** and unfinished reconstruction.

## Rejected independent tuning

`build/radians-trials-next.json` retains complete-TU radians trials (named const,
negative subtraction, goto and expanded while forms); none recovers the original
93-byte body. A volatile period trial also worsens length and is discarded.
`build/mem-init-trials-next.json` retains memory-free initialization/volatile-view
trials; none improves the original register allocation. Both source routines were
restored. `build/weather-update-next-ghidra.json` identifies RVA1D190 as the5552-byte
car mesh unpacker called at418C03, correcting an initial weather-update assumption.
That function remains unsourced; no guessed prototype or partial body is added.
