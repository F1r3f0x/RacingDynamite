# Viewport dimension types and live read lifetimes

For the current C owners see the [camera](windows_lisa_camera_viewport.md)
and [scene](windows_race_graphics_scene.md) reviews. This note describes
historical instruction matching.

This is partial source reconstruction, not a new function match. The complete
Race_InitGraphicsScene at RVA3E2A0 remains different from the authenticated
1015-byte original. The selected complete-owner C candidate has1021 bytes.
Compiler flags, frontend, SDK paths and translation-unit ownership stay unchanged.
The historical language and original declaration qualifiers remain unknown.

## Ownership and original evidence

The shared dimension declarations belong to platform.h/platform.c, with consistent
retained declarations in game_state.c and screenshot.c and the zero-fill recipe.
Race_InitGraphicsScene, Race_DrawLoadingScreen and Race_DrawPauseMenu belong to race.c;
Game_StateDispatcher and Race_InitSceneAndCars retain their complete existing
game_state.c and race_scene_init.c owners. No function is moved or split.

The affected consumers are RVAs172B0,18650,1B470,383B0 and3E2A0. Source-context
identity changes additionally affect the otherwise byte-identical spatial body
3E710 and switch dispatcher34190.

Identity-first Ghidra sessions read every complete affected consumer, incoming
references and actual caller windows. All bytes agree with the authenticated
Windows target7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The sessions discard analysis changes. The retained receipts are:

- build/race-graphics-live-viewport-20261129/authentication.json
- build/race-graphics-dimension-type-20261129/native-dependency-evidence/authentication.json
- build/race-graphics-call-dimensions-20261129/spatial-context-evidence/authentication.json

Their adjacent original-evidence.json files retain the actual responses, including
the40-byte spatial numeric span. Complete fingerprints and PE-backed checks bind
the receipts; an address is never inferred from an initializer alone.

## Recover the observed reads

The old graphics C cached four half-dimensions outside each player loop, one
player pointer for all four stores, and one configuration base for the entire
split-screen loop. The original reloads dimensions and the player base at each
field store. It loads the configuration base three times; the third snapshot
serves both the+64 and+60 copies. The replacement C expresses those lifetimes,
retaining signed truncating division, unchecked indices, original field offsets
and the unconditional second-player rectangle writes in the split-screen path.

The camera call reads height before width independently in each branch. Both
rasterizer calls receive newly read dimensions, including after Race_SceneReset.
The previous width/height cache across these unknown callees is removed. Error
paths, both rasterizer calls, command/surface binding and projection scaling remain.

The two canonical dimension objects now use ordinary signed32-bit declarations
consistently in all headers/sources and in the existing zero-fill declaration
recipe. No storage, alias, address or layout is added. The VC4.2 controls show
that the previous volatile object declarations force GPR/stack copies before
integer-to-x87 conversion; ordinary objects permit the original memory FILD family.
This selects a reconstruction type hypothesis; it does not prove an original type.

The following static operand counts include all complete paths, not one dynamic
execution. They diagnose particular read lifetimes and never certify a function:

| Graphics operand | Original | Previous C | Selected C |
|---|---:|---:|---:|
| Width |14|9|14|
| Height |13|6|12|
| Camera width |7|3|7|
| Camera height |7|3|7|
| Player base |12|3|12|
| Configuration base |3|1|3|

One height read remains missing: VC4.2 keeps an integer height value on the x87
stack across two conversions. Original height has two memory FILD operands;
the candidate has one. Original branch-local scale-index loading, loop operand
order/register allocation and prologue scheduling also remain different. The
natural local allocation changes from six words to the original one word, while
the candidate frame flags1412 still differ from original140F. No frame producer,
padding, assertion or comparator is changed to hide these differences.

The declaration-only control changes four other already-different C bodies:

| Consumer RVA | Original extent | Previous C | Ordinary dimension C |
|---|---:|---:|---:|
| Game_StateDispatcher172B0 |2664|2690|2676|
| Race_DrawLoadingScreen |1027|1040|1030|
| Race_InitSceneAndCars1B470 |6396|5975|5969|
| Race_DrawPauseMenu383B0 |1228|1187|1181|

Every row remains unfinished. Extent proximity is not a byte-comparison score;
some extent gaps grow even as the observed dimension counts improve. All four
retain their local/argument counts and frame flags. The original operand census
and both actual source objects are recorded in
build/race-graphics-dimension-type-20261129/affected-dimension-census.json.

## Qualify contextual identities

The extra source call renames the private120-second spatial timer from$T30351
to$T30352. Both complete objects define the same static eight-byte120.0 cell at
offset3296 in the same3316-byte readonly contribution, whose SHA-256 remains
b21d1ea24742bbb00a87c4c2f03533e35cce5577b394d865b05c91ef99a62b59.
The entire680-byte spatial body is identical; its only reference-name change is
the zero-addend DIR32 qword FCOMP at offset8. The authenticated original operand
addresses VA47A860. No foreign complete owner defines the new private name.

The current PRIVATE binding in race_native_assets follows the new actual name;
the old global correspondence remains historical. All13 spatial numeric operands,
original40-byte numeric values, complete source backing, independent linked anchors
and foreign-reference checks remain mandatory. This restores no absolute layout
and grants no spatial function match.

The matched496-byte dispatcher34190 only renames its switch table label from
$L30483 to$L30484. Both are LABEL-class6 definitions at offset452 in the same
complete owning code section. All bytes, offsets and other references remain.
The existing complete-extent local-label rule resolves it; no global alias is added.

## Bounded trials and qualification

Three hypotheses use seven target-owner compilations including controls: two
loop-lifetime trials, three all67-owner type/control builds, and two paired call
read trials. All source/header paths remain canonical. Each full control preserves
804 complete physical bodies. The full type variants retain all733 established
matches, all backing, public identities and code flags; the paired race variants
retain all75 race-owner matches and complete backing/publics. Candidate source
snapshots are reachable under refs/candidates/race-graphics-*-20261129.

Actual commands, objects, logs, unsuccessful variants and immutable packets remain
in the three build/race-graphics-*-20261129 directories. Their review.json files
record exact scope, preservation and retry conditions. The earlier dispatcher
C/C++/sentinel exclusions remain in build/game-state-frontend-20261129/review.json;
none of those source proposals was adopted.

Adoption requires fresh full completion, calibration, tests, linked audits, exports,
the actual-index check and normal commit hook. Recorded final proof belongs at
build/viewport-dimension-adoption-20261129/final-proof.json. No experimental result
is imported as canonical progress. There are zero new function matches or source
form conversions in this batch; executable equality remains unfinished.

Rotate after these three match hypotheses. Retry the graphics root when a distinct
source-expression/FP-CSE or access-view mechanism can account for the remaining
height read, branch-local index lifetime and integer loop scheduling. Preserve the
accepted C work and all earlier matching assembly references; different does not
mean abandoned.
