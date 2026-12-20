# Complete-owner file and RGB scheduling exclusions

Baseline `91f64c7597a7992dc80db777f0b4693d7033ee56` has803 source functions,
730 relocation-aware matches,73 differences and zero comparison blockers.
Matched forms are315 C/C++ without assembly,24 hybrid and391 assembly bodies.
This batch adopts **no production source, header, frontend, owner, data, address,
range, frame, comparison or source-form change**. It supplies measured exclusions;
different and assembly-backed functions remain unfinished reconstruction.

## Scope and authenticated evidence

| Owner / complete source under decomp/src/ | Routine | RVA /bytes |
| --- | --- | --- |
| track_placements / track_placements.c | Race_LoadTrackPlacements | 19A90 /315 |
| race / race.c | Race_LoadMeshFiles | 19BD0 /320 |
| graphics_resources / graphics_resources.c | Gfx_LoadTgaImageResource | 633A0 /479 |
| color / color.c | Color_InterpolateRGB | 2850 /76 |

Preflights declare these complete owners, target RVAs and files. Original SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first, read-only Ghidra sessions retain19 responses, including11 memory
reads independently checked against the PE. Complete bodies, the track-asset
parent and real caller windows are included; no analysis changes are saved.

| original-evidence.json directory under build/ | SHA256 |
| --- | --- |
| file-owner-co-location-evidence | 47d03f9128709864e508c4f92cd6696b2854343e91d22e9c098cd3960db36867 |
| tga-header-schedule-evidence | f9e08094c1d7bbf1b590a9bec23c332833968ef4efcad07b8cb6cf2c76e89386 |
| color-interpolate-c-evidence | cddf9cc43feb115f5d0bc60f7690d2db8b3e3430cb875b8ca1aac403ca51b212 |

## PLC/MSH translation-unit hypothesis

Both existing owners use `/TC /O2 /Gy /Z7 /G5`. Native loaders keep the file
descriptor in ESI and size in EDI; current C reverses them, leaving18 differences
in each equal-sized extent. Adjacency and similar operations motivate co-location
controls; they do not prove an original compiland boundary or language.

Six controls compile **both entire current units** together, placing PLC first,
last or before MSH, with existing empty barriers retained or removed. Retained
barriers leave315/320 bytes and18 differences. Removing them emits331/336 bytes.
Four last/before-MSH controls preserve all75 race matches and complete ordered
non-code storage, but improve neither loader.

The two PLC-first controls change compiler-pooled string-contribution order.
The strict ordered-storage check rejects private-identity transfer; the emitted
Race_FormatLapTime also lacks its `$T30217` correspondence. Their74 matched,
30 different,one blocked diagnostics are not preservation passes. No guessed
alias, storage normalization or ownership change is adopted. Further work needs
a new hypothesis beyond size types, counter barriers and these TU combinations.

## TGA pointer and byte-extension hypothesis

Native code reloads the file-pointer slot during header processing and after
descriptor calls. It reads unsigned bytes0,7,6,5 and13,12,15,14 in that order,
publishes stride before height and uses signed division of the wrapped palette
product by8. The current469-byte C body mostly caches a byte pointer.

Sixteen complete-owner controls test a volatile file-pointer slot, captured or
direct byte accesses, snapshots at native phase boundaries, ordinary/volatile
byte views and byte/word ID-length extension. All remain different from479 bytes.
All99 graphics-owner matches and complete ordered non-code storage survive.
The earlier qualification/reload trials in windows_resource_color_helpers.md
remain historical; their cited temporary directory is unavailable here, so its
receipts are not reused as fresh proof.

Failure returns, format rejection/free, unsigned byte reads, unchecked allocation,
packed live parameter-field reloads and optional list append stay protected.
Repeated slot loads alone do not recover the entire native schedule. No candidate
supplies production code or establishes native image-loader equivalence.

## RGB interpolation and C++ hypothesis

Native interpolation captures a wrapping inverse, retains alpha in its caller
word, reads the second RGB byte before the first, advances its counter before
signed division by256 and publishes three DWORDs. No clamp or overflow repair is
introduced. The established76-byte assembly reference remains in production.

Thirty valid C controls test ordinary/volatile alpha, for/preincrement loops,
scoped products, signed/unsigned counters and inverse, real initialization and
declaration order, definition placement and meaningful input/output captures.
Every interpolation body remains76 bytes with9..29 differences. The closest
nine-byte result still exchanges ESI/EDI and changes entry scheduling. Every
candidate also regresses matched155-byte Color_FindNearestColor by nine bytes.

Three complete `/TP` controls retain explicit C linkage: the unedited assembly
baseline and two C candidates. They compile without invented mappings and retain
complete storage. The baseline preserves13 of14 matches, regressing nearest-color
search to171 bytes; C candidates have16 interpolation differences and retain12
matches. No frontend/linkage change is adopted. Historical language remains
unknown; these failures do not establish original handwritten assembly.

The first pointer-capture generator shadows pointer names with inner scalar
products: eight variants fail C2109 and two are redundant valid controls. Those
ten variants are excluded from the fresh55-control count. Corrected pointer
names compile separately. Generator mistakes are not language limitations.

## Retention and next constraints

Complete sources, commands, source/object hashes, logs and reports remain under:

| Directory under build/ | Valid complete controls |
| --- | ---: |
| file-owner-co-location-controls | 6 |
| tga-header-schedule-controls | 10 |
| tga-direct-header-controls | 6 |
| color-interpolate-c-controls | 12 |
| color-interpolate-init-controls | 8 |
| color-interpolate-cpp-controls | 3 |
| color-interpolate-capture-controls-v2 | 10 |

`build/file-color-schedule-exclusions/control-audit.json` binds55 controls and
independently repeats all2772 strict whole-function/region comparisons. No donor,
padding, dummy declaration, new assembly, instruction patch or weaker comparison
is introduced. Prior assembly remains protected; vendor runtime remains external.

Fresh completion, bounded20-case calibration, required tests, fidelity/exports,
production linking, complete code/data/frame/assertion retention and normal staged
and commit gates remain mandatory. Expected match/source-form changes are zero;
no blocker is resolved by a rejected trial. Baseline, control, review and final
receipts live under the same batch directory. Original layout, metadata, remaining
differences/high-level recovery, two clean identical builds, native smoke checks
and literal executable equality remain unfinished. These are finite exclusions,
not impossibility proofs.
