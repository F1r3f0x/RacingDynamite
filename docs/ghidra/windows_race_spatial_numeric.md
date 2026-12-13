# Windows spatial sound private numeric storage

Owner: `decomp/src/race.c`, `Race_PlaySpatialSound`, RVA `0x3E710`.
The authenticated Windows target SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The complete original consumer has 673 bytes, SHA-256
`bd0ebb9ee30780cc545b831f80df4a96fb526a4482c8266e07fd9a29cfe4ae23`.
Its FPO record describes six local dwords, nine argument dwords and no saved
registers. This batch restores data order and address identities; the consumer
remains different at 680 compiled bytes. No function match is claimed.

## Authenticated evidence

The project-local Ghidra MCP opened the separate `ghidra-work/projects` image,
called `get_program_info` first, read the complete consumer and 40 numeric bytes,
and inspected incoming calls, outgoing calls and the call sites at `0x41BEF0`
and `0x41D120`. The analysis was discarded. The raw receipt is retained at
`build/spatial-storage-trial/ghidra-evidence.json`; its requested byte ranges
are independently checked against the target. The original calls `_ftol` at
`0x46950C` and `Audio_PlaySoundRequest` at `0x4579B0`. Callers include the
call at `0x41BF08` and calls at `0x41D145` and `0x41D169`.

The original readonly numeric fields and complete HIGHLOW operand census are:

| Original VA | Ordinary C binary64 value | Numeric operand VAs |
|---|---|---|
| `0x47A860` | `120.0` (independent timer) | `0x43E718` |
| `0x47A868` | `0.0` | `0x43E822`, `0x43E906` |
| `0x47A870` | `0.8` | `0x43E7F6`, `0x43E800`, `0x43E8DA`, `0x43E8E4` |
| `0x47A878` | `1500.0` | `0x43E839`, `0x43E841`, `0x43E91D`, `0x43E925` |
| `0x47A880` | `1.0 / 1500.0` | `0x43E84B`, `0x43E92F` |

These thirteen references belong exclusively to the complete spatial consumer.
They are, respectively, one `fcomp`, two `fcom`, four `fmul`, two `fld` plus
two `fsubr`, and two `fmul` qword memory operands. There are no HIGHLOW targets
in the interior of a field, other consumers of this interval, or base fixups
within its initialized bytes. All storage is file-backed readonly non-code data.
`tools/spatial_sound_storage.py` rechecks this census, the full original code
hash and all semantic numeric values; original bytes are never emitted as a
production initializer.

## Source and pinned compiler

The complete pinned VC++ 4.2 race owner defines four function-private constants
with COFF names `?kSpatialZero@?1??Race_PlaySpatialSound@@9@9`,
`?kSpatialDistanceScale@?1??Race_PlaySpatialSound@@9@9`,
`?kSpatialRadius@?1??Race_PlaySpatialSound@@9@9` and
`?kSpatialAttenuation@?1??Race_PlaySpatialSound@@9@9`. The independent timer is
the compiler-private `$T30234`; its identity is requalified from its value and
the actual `fcomp` use on every complete build, rather than assumed from spelling.

Moving the existing distance-scale declaration between zero and radius restores
the four-field 32-byte original order. No expression, volatile qualifier,
instruction helper or arithmetic/control-flow statement changes. The compiler
places all four private fields at offsets 136/144/152/160 of one ordinary
3536-byte readonly contribution. The independent timer is at offset 3512;
its original adjacency to the other four fields is **not** restored by this batch.

The previous HEAD object and reordered complete owner have identical 680-byte
consumer bodies after resolving all actual relocations to original addresses:
SHA-256 `a70547c9839bba41807e5dbd1b4c8bd7be728ad029ed4ec96103b1fb43f46273`.
The diagnostic receipt is `build/spatial-storage-trial/consumer-invariance.json`.
This establishes source-to-source invariance, not a match against the 673-byte
original. Full-function trials changing request-stack scheduling and numeric
backing were rejected: they failed original instruction order or changed
established math matches. They are not installed in production sources.

## Build and linked storage checks

Completion and the actual-index gate bind all fresh complete owners, current
input hashes and compiler lock. They require all four private definitions,
their exact relative offsets and all 32 initialized bytes; they separately
check the eight-byte timer and all thirteen actual DIR32 qword memory uses.
Writable/code/COMDAT backing, incomplete storage, pointer relocations, foreign
labels and wrong numeric references fail closed. Existing function comparisons
are unchanged, including their complete-extent length requirement.

Production linking locates the readonly contribution independently from the
public data map anchors `_g_raceLoadingProgressFactor` (source offset 104) and
`_g_raceSmokeMinimumSpeed` (168). Both must be owned by `race.obj`, bracket the
32-byte span and imply the same contribution base. The gate checks the entire
3536-byte pointer-free readonly source contribution at that linked base,
including the separately placed timer. It adds no public alias, producer,
runtime helper, instruction patch or metadata object.

Original absolute placement, the complete spatial instruction schedule, full
game acceptance and exact executable equality remain unfinished. The five
new address bindings resolve previously missing identities inside a differing
function; they do not resolve five function-level blocked results (there were
zero compilation/comparison blockers at the preceding baseline).

## Stage3 complete-owner label refresh

The Stage3 loader reconstruction renumbers the unchanged120-second private timer
from `$T30231` to `$T30230`. Both complete source objects retain its exact
`0000000000005e40` initializer at readonly offset3520. The entire680-byte spatial
consumer is unchanged; only the zero-addend DIR32 target name at offset8 changes.
The original673-byte consumer and complete40-byte timer/numeric span were freshly
authenticated, along with incoming contexts (905 bytes), in
`build/race-stage3-native/spatial-timer-evidence.json`. All13 original/source
references, four field offsets, complete readonly backing and independent linked
anchors remain mandatory. The function remains different; no new spatial match
or absolute timer placement is claimed. See
[the complete-owner evidence](windows_race_load_stage3.md#remaining-generated-numeric-names).

The later [native vehicle setup/visual/periodic evidence](windows_vehicle_effects_native.md)
supersedes the corresponding differing schedules and earlier private names/offsets.
It recovers the complete64-byte original configuration numeric view, including
25600.0 and other cells without direct reads. All earlier identities, other game
data and old assertions/guards remain. Earlier measurements are historical.

The later [complete Doppler numeric-view evidence](windows_doppler_numeric_view.md)
recovers the original1.0 and opaque zeros in their authenticated56-byte span and
preserves the existing updater match. It supersedes earlier source private offsets;
all old values and the configuration view remain. The unmapped compiler trailer
cannot substitute for the canonical original layout. Earlier results are historical.
