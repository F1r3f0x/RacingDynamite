Current arithmetic/fault-state follow-up: [windows_color_arithmetic_matching.md](windows_color_arithmetic_matching.md). The experiments and counts below describe the earlier scheduling batch.

# Windows color processor scheduling

Owner color, complete production color.c. Original instructions and callers are
inspected after authenticated get_program_info in
build/color-small-arithmetic-next-ghidra.json. Scope includes the complete color
unit, beginning with small arithmetic RVAs2690,2810,2850,2940. The original RGB
average includes two NOP scheduling instructions; all complete bytes remain in
the comparison. Pinned-compiler processor settings are experiments, not historical
compiler identity or executable-equality claims. No source/header changes or
instruction data patches are used for this scheduling probe.

## Complete-unit scope and processor evidence

Affected color RVAs are2260,22B0,2320,23B0,2450,24E0,2690,26C0,2810,2850,28A0,
2940,46480 and464F0. All original instructions and inventoried direct-call contexts
are decoded from complete authenticated extents in each audited build's
color-original-entries-callers.json. Direct-call scans do not exclude computed
or non-inventoried consumers. Color_ClassifyPaletteBands calls the RGB average
for its brightness bands; shading and blend builders exercise the smaller
arithmetic/nearest-color dependencies. Race_InitTransparencyTable calls the
transparency builder. Named types, backing arrays and their assertions are retained.

build/color-processors-next.json records /G3, /G4, /G5 and /GB complete-TU trials.
Only /G5 reproduces all36 original RGB-average bytes, including compiler-emitted
NOPs at offsets0B and1B. Its SHA256 is
75564deff8a9ff4e84d0b67d8ef90c3c8e76a6efbd637e3deabc8421e3ec3a16.
There are no relocations, partial comparisons, added assembly or patched bytes.
The integer sum still reads green, blue then red and divides by signed3. The
original caller cleanup and full return-register computation are retained.

The /G5 override is limited to this complete color unit. It is experimental and
supported here by the complete leaf match, not proof of historical settings for
all functions. Thirteen other color routines remain different. Their generated
code may change scheduling/register allocation, but their comparisons remain
complete and no differing result is promoted. Trial inverse-alpha locals, pair
operand/counter types and transparency loop/condition forms are recorded in
build/color-small-forms-next.json and build/color-transparency-flow-next.json;
they add no matches and are restored. The retained transparency correction below
is independent semantic progress, not a claim of matching its remaining byte.

## Ordered transparency writes

The former ternary emits65,792 stores: for source0 it first writes0 then destination,
and for nonzero source it writes source once. The original instead always writes
destination first, then overwrites with source only when source is nonzero. Its
full trace contains130,816 stores in destination-major/source-minor order.

Explicit ordinary C assignment followed by the source-nonzero assignment restores
that complete ordered byte-write trace. Every address, size and value agrees with
the original; all65,536 final entries also agree. The candidate is46 bytes versus
45 original, so this function remains different. Register allocation, prologue and
fault-time flag placement are not certified. The public return type stays void;
no incidental return value is manufactured. No new capacity guard, shortened loop,
overlap repair or volatile/padding trick is introduced.

## Fresh validation and limits

Focused build/matching/e0a2589546e9401faa392a4dd41e0711 matches the RGB average and
records all13 other results as different. The audit checks every non-debug data
section, complete logical COMMON extent and directive against the baseline, plus
all77 other production units and802 code definitions. No data, callee mapping,
code-region boundary or layout assertion changes. Separate complete original and
compiled RGB-average emulators pass4,096 randomized input cases and three boundary
faults, including exact byte-read order, saved registers and stack cleanup. The
transparency audit compares all130,816 original/source writes and records the
old65,792-store trace as a negative comparison.

Native receipt under build/color-scheduling-native/
3bf4aac3ecda4a9092712e0d835b2200/result.json compares complete baseline and candidate
color objects. Both pass6,720 cases and produce identical1,232,340-byte traces
(SHA25637e754646554fad861f7db86312cc2938746787eb43bc345df6e85e2c94d1b06).
All14 complete functions execute, including real internal callees. Independent
arithmetic/alias/table/classification/nearest-color oracles check public results;
additional banded/shading pipeline state is compared to the actual baseline unit.
Endpoint blend tables exercise the complete65,536-entry builders. Pinned LINK uses
/NODEFAULTLIB and kernel32 only, with no substitute production helper or original
instruction blob. An initial fixture used the Windows SDK's reserved small macro
as a variable name and failed compilation; its log is retained. Only the corrected
fixture and successful receipt establish native evidence.

These checks run under Wine and do not certify arbitrary private fault state,
original native-binary differential execution, original data placement or whole-
game behavior. The thirteen different functions remain unfinished. Full completion
and the actual-index gate must preserve every established match, regenerate the
authoritative database/dashboard exports and retain the real production-link
limitations. Function matching is not exact executable equality.
