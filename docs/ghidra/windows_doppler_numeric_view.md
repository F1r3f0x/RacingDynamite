# Complete original Doppler numeric view

This is a historical byte-matching/native-frame record. The dynamic-source
volume updater now has a [complete C behavioral contract](../ports/race-dynamic-volume.md).
Its original data values and bugs remain; the physical stack/instruction and
match-count requirements below describe the retained earlier implementation.
Live progress comes from `python tools/port_status.py`.

Race owns the existing681-byte consumer at RVA2AA00 and the observed56-byte
readonly numeric view at VA479F30. No historical source object boundary or data
liveness claim is inferred. The accepted baseline26bcc3f8 has727 relocation-aware
matches,76 differences and0 blockers across803 source functions, with266013 matched
code bytes. This data batch must preserve all of those matches.

## Authenticated data, instructions and callers

The target remains915968-byte IGN_WIN.EXE, image base400000, SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first read-only Ghidra inspection authenticates the whole data view,
complete updater, incoming call window and all seven data addresses. Its12 responses
are retained in build/doppler-original-data-next/original-evidence.json, SHA-256
30fd87eb433f3e66458b306b9a073693d5bc27eecede3246508dc8c0171f57c4.
All801 read bytes agree with the authenticated PE. The updater remains SHA-256
b57b73486d04d9c344e89e3e3ec94fd73fc08cef43a780cc179c1a6978a4bf6d.
Its sole recorded direct caller is4342A6 in particle gateway434190. No target,
assets or Ghidra analysis changes are saved.

| Offset | Original VA | Semantic value / observed bytes | Direct numeric operands |
|---:|---|---|---|
|0|479F30|120.0 finish delay|42AA5E|
|8|479F38|1500.0 radius|42AB5E,42ABFF|
|16|479F40|1/1500 scale|42AB64,42AC05|
|24|479F48|1.0 unit|none found|
|32|479F50|eight opaque zero bytes|none found|
|40|479F58|0.75 gain|42AC4C|
|48|479F60|65536.0 volume scale|42AC52,42AC77|

The whole view's SHA-256 is
33adde97dc60d5ea03b42c3d0d42a237de77f26d14a442c352de4c8e5e31e1c2.
All HIGHLOW references into the span are enumerated, with instruction and qword
operand checks. The unit/zero cells remain required even without direct references;
computed or indirect reads are not excluded by that observation. The following
3.0 cell at479F68 belongs outside this observed view and is untouched.

## Ordinary C producer and unchanged instructions

RaceDopplerNumericView regenerates the56 bytes with ordinary C constants and one
opaque zero array. Two retained size/offset assertions require56 bytes, eight-byte
doubles and all original field positions. The previous five separate C double
objects become their fields in g_raceDopplerNumbers. Existing original named
address correspondences remain as historical identities; the canonical root at
479F30 and real addends0/8/16/40/48 establish actual source operands.

Five preprocessor aliases exist only around the updater. Its source function body,
ABI, native frame, instructions and branches remain unchanged. Only eight DIR32
source references bind the canonical root instead of five independent symbols.
Original/source/linked reference checks require all eight sites, addends and qword
operations. The full681-byte comparator remains strict; no prefix, mask, original
instruction producer, executable patch, runtime stub or modern compiler is added.
Default LIBC/OLDNAMES remain pinned and contribute no source-match count.

The original wrapping distance squares, FSQRT behavior, real voice/conversion calls,
resolver-before-gate order, cached/live roots, first-listener clamp, unordered second
listener replacement and track4 ordered volume overwrites remain in the existing
native body. No extra data read, floating calculation, volume/frequency write,
capacity assumption or corrected behavior is introduced.

## Complete source contribution and old-data preservation

The previous3572-byte readonly contribution has SHA-256
0a741c7ed48ee962cf4932e514655bcc0304b9bc70fc76fe22af85e3888b250b.
The new3588-byte contribution has SHA-256
96cb8824a789874a0ff7c4d63725420c33fd99fe52e58efb9908b70a165fc417.
It is exactly old[0:2312], binary64 1.0, eight zero bytes, old[2312:]. No old byte
is removed. The canonical source root is2288; the first three existing values stay
there, gain/fixed move from2312/2320 to2328/2336, and later source data offsets
increase by16. Every other public value/type and every other non-code contribution
remain. The complete64-byte configuration view at source136 is unchanged.

Seven private numeric definitions keep their actual names, storage classes, values
and original identities while their source positions increase by16. The complete
source contribution and actual field definitions are checked, not a masked/prefix
subset. Evidence with real complete-owner manifests, object hashes and full insertion
proof is build/doppler-original-data-next/private-proof.json.

| Actual private label | Source offset, old → new | Original VA |
|---|---:|---|
| `$T30212` | 3504 → 3520 | 0x47a950 |
| `$T30214` | 3512 → 3528 | 0x47a958 |
| `$T30263` | 3520 → 3536 | 0x47a9b8 |
| `$T30303` | 3528 → 3544 | 0x47a848 |
| `$T30304` | 3536 → 3552 | 0x47a850 |
| `$T30305` | 3544 → 3560 | 0x47a858 |
| `$T30372` | 3552 → 3568 | 0x47a860 |

The earlier source-only12-byte compiler trailer is not the original layout. Its
rejection remains: the authentic1.0 and eight following zeros now belong to this
canonical view with proven spacing and original address. An extra anonymous copy
at the end of the contribution cannot replace or duplicate the56-byte producer.
All earlier source, frame, numeric, data, import, resource and library checks remain.

## Mandatory source and linked validation

The existing native-asset checks require the sole race owner, all3588 contribution
bytes, the full56-byte original/source span, exact field offsets, readonly flags,
pointer absence, no duplicate old backing, all eight actual DIR32 operands and the
complete matching updater. Configuration checks retain their old defaults and
whole64-byte scope; shared low-level helpers accept only the complete static view
selected by their mandatory caller. The twelve existing native frames remain.

Production linking requires actual race.obj ownership of both the numeric root and
updater, all56 linked bytes and exactly the eight expected actual HIGHLOW operands.
Missing unused fields, reordered values, writable backing, pointer relocations,
wrong owners, missing/extra references and changed field addends fail closed.
New negative fixtures mutate both cells without direct reads and the real linked
operand/data bytes; fixtures are never compiled or linked into production.

Focused production comparison matches the complete updater and preserves the
configuration/easing/heading matches. All20 asset tests pass. Full completion,
all tests, fidelity/export audits, fresh production linking and the normal staged
gate remain required. Expected function totals stay727 matches,76 differences and
0 blockers across803 work items; numeric bytes add no synthetic function progress.
Actual reports remain authoritative.

Complete original absolute layout, remaining source schedules and non-code metadata,
native game acceptance, two clean identical builds and exact executable equality
remain unfinished. Relocation-aware function matches and linked data retention do
not certify the whole image.
