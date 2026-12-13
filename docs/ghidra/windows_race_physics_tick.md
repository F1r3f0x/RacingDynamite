# Complete per-racer physics tick

Direct owner `race_physics_tick` covers the complete9258-byte root at RVA24570.
The authenticated original has2167 instruction starts and15 direct callees, all
already sourced. Its sole caller422756 passes one signed racer index. Identity-
first read-only/discard Ghidra transcripts are retained in
`build/race-physics-tick-ghidra.json` and `build/race-physics-tick-data-ghidra.json`.
Original source filename, language and translation-unit boundaries are unknown.
Original code SHA256 is
`d1c6cac135cbc30761ba7660d81ae4b69d587775587f7b743d4968c5f97df321`.
The default pinned profile emits the entire9258-byte isolated COMDAT with451
verified references. No owner-specific compiler override is needed.

## Original frame and access/private-x87 exception

The consumed frame is536 bytes: scalar work0, first ray pointer8, impact12,
ground16, terrain event24, support count28, source/cursor32, scratch36,
diagonal sums40/48, tilt work56, three fallback heights64, wheel offset88,
four heights92, side sums124/132, Z/scalar140, temporary offset148,
packet pointer152, racer-word offset156, packet cursor160, racer offset164,
wheel/racer offset168, X172, four64-byte packets180 and record text100 bytes436.
The packet area is reused as scalar/integer work later. Its views describe
observed native offsets, not independently initialized objects or safe bounds.
All2167 instruction starts have consistent propagated ESP depth when retaining
the post-exit cleanup. Ordinary execution cannot reach the cleanup at42663B
because its preceding real exit does not return; the full extent retains it.

This body uses a documented original-evidence symbolic assembly exception for
the complete frame/access/flag/private-x87 schedule. Extended FCOS/FSIN wheel
equations, FTOL inputs and private ASIN/FMOD operands remain in their native
physical x87 order. The compiler's C long double is binary64, asserted in the
header. Ordinary C value arguments/spills do not express those private operands.
The concrete whole-C frame/fault limitations measured in
`windows_race_collision_leaf.md` and `windows_race_player_hud.md` also apply to
this observed native access schedule. No whole-C candidate or C match of this
root is claimed. Source names actual production callees and canonical C data;
it contains no copied opcode arrays, emits, invented padding or added guards.
Native scheduled NOPs and the post-exit cleanup are preserved as instructions.

## Behavior and canonical storage

Four rotated wheel rays feed suspension planes and material/event decisions.
The first wheel also performs the special ground/nearby vehicle queries.
Checkpoint/lap/finish transitions, record notifications, support/fallback rays,
previous-packet reuse, traction, pitch/roll/ground transitions, impact particles,
transformation mesh/wheel restoration, shared sound cooldown and final tracking
publication retain their original order and repeated live reads. Undefined
language values leave native record text untouched. Unbounded mesh counts and
REP copies retain native overflow and incoming-direction behavior.

Language and unaligned track-record values remain interiors of the existing
packed1431-byte game-saved-settings copy at6393A0. All particle writes use the
canonical100-byte scratch639330. Existing wheel/mesh/object/racer/camera views
remain canonical. The exact old two-word track-best-time definition54F9B0 becomes
a typed extern in the whole shared-zero backing. The other new zero label is
the signed transformation sound cooldown619300. No separate state buffers or
invented allocation capacities are added.

Thirty-five binary64 constants, the observed12 model-grip values,30 material
values,44 AI style/rank values and the complete192-byte localized record-message
span are semantic C initializers. All numeric approximations and original
spellings, including STRECHENREKORD, are retained. Four style-grip doubles at
492A08 overlap the existing score view: the fourth high word is the existing
`g_ghostSavePointWords[0]` at492A24. A rejected standalone prefix produced a real
four-byte compiler alignment gap before the old score array. The retained
ghost-save owner instead defines one packed numeric `RaceGhostStyleScores`:
four double grip values followed by eight integer scores,64 bytes total.
The nine-word score view starts at28, including the last double's high word.
Its former C array name remains a source macro view; its old address mapping
remains a documented original view, with no separate COFF backing definition.
The existing ghost/results code rebinds exactly13 DIR32 operands to the new
canonical span plus the asserted28-byte offset. All original instruction bytes
after verified relocation resolution remain identical, and both full functions
retain their matches. Their raw COFF addends/target names change deliberately.

`tools/ghost_scores_storage.py` authenticates the whole writable64-byte numeric
span, absence of pointer relocations/duplicate storage, all14 native consumer
references (including the new physics reader), and their exact DIR32 addends.
Full completion and the actual-index gate require this compiled-data check.
Nine adversarial tests reject the observed alignment gap, altered grip/rank0,
wrong section flags, duplicate storage, pointer data, stale manifests and changed
native addends. There are42 new address correspondences, two new zero labels and
1188 new initialized bytes. All36 pre-existing score bytes are preserved.

## Current validation scope

295 paired physics fixtures pass:283 returns,11 memory faults and one modeled
fatal-exit boundary. Four actual source functions run: physics, FTOL, normalized
RNG and CRT RNG. Thirteen explicit boundaries model the world/query/mesh/audio/
notification/particle/log/format/exit services and private ASIN/FMOD behavior.
The math boundaries decode extended inputs but return binary64 model results;
this is not acceptance of the actual CRT math closure. The production function
still calls the actual sourced entries with the original private x87 operands.
The source lane clears original executable pages and has no original-code fallback.

Coverage observes2146 of2167 physics starts, all16 FTOL and12 CRT RNG starts,
and17 of20 normalized RNG starts. The21 unobserved parent starts are retained;
the post-exit cleanup is unreachable under ordinary real-exit execution. No
claim of exhaustive physics branch or full-game execution is made. There are
673 independent ABI/grip/cooldown/finish oracles. Material/vehicle triggers,
lap/checkpoint/record languages, both human and AI grip paths, fallback/tilt,
mesh transformations, live callbacks, protected state/frame/arguments and six
x87 control words are covered. Memory, events, GPR/flags/ESP, x87, stack and
normalized PCs agree within the stated boundary models.43 typed compiled-data
records totaling1294 bytes authenticate, including the complete style/score span.

The existing218-case results-UI regression still agrees in its complete compared
scope. The existing75-case ghost-save probe retains its prior observations,
including62 private-register differences and one normal x87 difference involving
the already-different teardown closure. Those are not upgraded to matches or
hidden; the complete ghost-save root itself remains a strict796-byte match.
The regression scripts only change the typed-data producer binding to the new
64-byte canonical span; all old fixtures/oracles remain intact.

Different/blocked results remain unfinished. Full queue, existing-match,
shared-data, export and actual-index checks are required before committing.
No complete link, original absolute layout, exact executable equality or full
native-game acceptance is claimed.
