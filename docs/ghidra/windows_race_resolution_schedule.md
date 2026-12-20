# Resolution mode rereads and rain-factor arithmetic

This historical note describes an earlier build. The
[current C implementation and review](windows_race_resolution.md#4-reviewed-windows-behavior)
preserve the three mode checks and the original rain factors.

Owner: `race`, complete `decomp/src/race.c`. Affected code is
Race_ConfigureScreenResolution, RVA `0x3DEA0`, complete original extent 1021
bytes. Race_PlaySpatialSound, RVA `0x3E710`, has an unchanged 680-byte source
body and receives one qualified contextual private-symbol rename. No code
region, layout assertion, compiler flag or comparison rule is removed.

## Authenticated instructions and callers

Identity-first Ghidra inspections in the separate disposable project read the
complete resolution routine, its callers and callees in the preceding data
batch. The follow-up rereads the complete routine, all 673 original spatial
bytes, the 16-byte rain pair and the independent eight-byte timer; it queries
both roots and the mode cell. Every returned byte agrees with the authenticated
original, and sessions discard analysis changes. Scratch transcripts are
`/tmp/ignition-race-remaining-evidence.json` and
`/tmp/ignition-race-resolution-evidence.json`.

Complete original resolution SHA-256:
`f25471b9ac8afed02e38c8a081182f3b0f3aa2b3e5f55672fa25ff17e2ebbc48`.
The spatial root retains its existing independent authenticated hash and full
range; see `windows_race_spatial_numeric.md`.

## Three independent mode paths

The original reads the DWORD at VA `0x552FC0` separately for the 320x200,
640x480 and 800x600 paths. After a successful palette call in either of the
first two paths, normal return reaches the next mode read. It does not skip
the later mode tests because an earlier one was taken.

The previous C captured `g_gameResolutionMode` once and used an if/else chain.
The adopted C retains the existing `mode` local but reloads the volatile setting
before each of three independent if statements. This preserves the original
possibility that a called service changes the setting between tests. Failed
rebuilds still report the existing error and return zero; no new bounds,
validation, fallback or return convention is introduced.

The compiled-data guard checks three real DWORD loads and three actual palette
calls. Starting at the normal return from each of the first two palette calls,
it follows straight-line code and unconditional jumps to require the next mode
read before any conditional, call or return. The same check authenticates the
native control paths. This is a narrow dependency check, not certification of
the complete differing function.

## Six ordered x87 multiplies

The original readonly numeric pair is:

| Relative offset | VA | Type/value |
| --- | --- | --- |
| 0 | `0x47A830` | double 0.02 |
| 8 | `0x47A838` | double 0.5 |

All 16 bytes are file-backed, read-only and non-code; they contain no base
fixups. A whole-image HIGHLOW census finds exactly six references into the pair.
Each rain path executes FMUL m64 with offset zero, then FMUL m64 with offset
eight. The native instruction pairs are `0x43DFB9`/`0x43DFC0`,
`0x43E0ED`/`0x43E0F4`, and `0x43E222`/`0x43E229`. There is no intervening
floating operation, spill or control transfer between a pair's multiplies.

The previous C expression folded these operands to one 0.01 constant and a
shared one-multiply tail. No original address was assigned to that folded value.
The new private C array `kResolutionRainFactors[2]` initializes the actual two
doubles. Its `const volatile` element reads and two separate full expressions
retain the six memory operations in native order. `factor` remains an ordinary
C double local: the compiler keeps the intermediate on the x87 stack, with no
binary64 spill between the two multiplies. The native signed divide by two,
original palette arguments and unchecked data accesses remain intact.

`tools/race_resolution_numeric.py` checks the complete initialized pair inside
ordinary pointer-free readonly storage, both zero/eight DIR32 addends, exact
FMUL precision, six-read order and absence of intervening floating/control
operations. Every fresh complete production owner and pinned input/object hash
is required. The source remains different, and both function-match and exact
executable-certification fields stay false.

## Contextual symbol and layout evidence

The new array's COFF name is
`?kResolutionRainFactors@?1??Race_ConfigureScreenResolution@@9@9`, qualified to
VA `0x47A830`. It supplies sixteen source-built numeric bytes; it does not copy
instruction bytes or add a runtime metadata object. The source readonly
contribution grows from 3536 to 3544 bytes as the old eight-byte folded constant
is replaced by the sixteen-byte pair.

The spatial function's offset-eight DIR32 reference changes spelling from
`$T30234` to `$T30231`. Both complete source definitions contain double 120.0;
the authenticated original FCOMP addresses VA `0x47A860`. The instruction body,
reference offset, type and zero addend remain identical. The private spatial
numeric guard now names the actual current symbol. No foreign complete owner
references that name. The historical binding is retained for its prior context.
The timer's original adjacency to the spatial quartet remains outside the
qualification, as before.

Only one other reference spelling changes: the first switch-table label in
Race_UpdateSceneryParticles. It remains a LABEL-class definition at the same offset in the same
complete code section, with the same encoded branch/table bytes. It is not
promoted to a guessed original global address. All other 104 complete race code
bodies and their resolved identities are unchanged. All established matches
remain protected by the full fresh comparison.

Production linking derives the entire readonly contribution's base from two
independent public race-data anchors, verifies all 3544 compiled bytes and checks
the six actual linked numeric operands. It also retains the existing spatial
numeric proof. Relative pair layout is recovered; original absolute placement
and complete readonly ordering remain unfinished.

## Controlled trials and remaining differences

The initial two-scalar trial retained only a shared two-read tail and changed
25 other differing race bodies. Three independent branches restore three
numeric paths. A single private array preserves all 104 other bodies, but one
combined expression reverses the factors' memory order. Reversing its written
operands does not fix the emitted order. Separate full expressions do, without
assembly or a forced spill. A local typedef trial perturbs unrelated scheduling
and is rejected; all existing assertions are retained. A trailing type-only
assertion renames additional private constants without improving the code and
is also rejected. The compiled guard verifies the actual sixteen-byte layout.

Per-function floating consistency and whole-unit `/Op` trials introduce spills
or additional changes and are not adopted. No pragma or processor override is
added. Commands, complete source trials, objects and reports remain under
`build/race-resolution-{numeric,fp,shape,reverse,sequenced}-trials/`.

The adopted complete resolution body grows from 891 to 975 bytes against 1021
original, reducing the extent gap from 130 to 46 bytes. Stack cleanup,
instruction scheduling and other remaining differences still prevent a
relocation-aware match. No comparison is shortened or normalized to hide them.
Native complete-game acceptance and exact executable equality remain unfinished.

The 975-byte result above describes commit `6b12397c`. The subsequent
[configuration/dimension reread batch](windows_race_resolution_config_reads.md)
restores the remaining pointer access pattern and fresh post-dispatch dimensions;
its 1020-byte result also remains different.
