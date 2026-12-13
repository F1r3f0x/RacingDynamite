# Scene initialization data foundation

Baseline2deb877 has640 relocation-aware matches,430 differences and one blocked
function among1071 reconstructed entries. This batch adds no function body.
The6396-byte Race_InitSceneAndCars entry at RVA1B470 remains analyzed/unsourced.
Its future direct owner is race_scene_init; existing complete race, platform,
lisa and renderer translation units retain their functions and default flags.

## Authenticated evidence

Read-only identity-first Ghidra sessions are retained in
build/race-scene-root-ghidra.json, build/race-scene-root-data-ghidra.json and
build/race-scene-storage-ghidra.json. All reads are at most4096 bytes. The target
SHA256 is7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The1557-instruction complete root decode is retained in
build/race-scene-root-instructions.json and agrees with its entire PE extent.
The caller window at418C10 includes the call at418C30 in sub_00418BE0.
All17 direct callees already have complete source owners. No Ghidra program
changes, original assets, instruction copies or comparator changes are involved.

The following source labels come from actual root operands and fresh xrefs.
All thirteen addresses fall inside the authenticated shared loader-zero region;
their typed externs replace independent storage where it previously existed.

| VA | Canonical label | Original root evidence |
|---|---|---|
|525E68|g_raceSetting525E68|read41B486 before camera field store|
|63C5C8|g_lisaTextureSheets|pointer loads41B4C6/41B50D/41B572/41B5A0|
|527F78|g_raceSetting527F78|mode reads41B4F6/41B537|
|563C80|g_raceHudLayoutSelectorTable|24 DWORD writes41B5D5..41B668; indexed read41B687|
|527F2C|g_raceHudFontLayoutIndex527F2C|stores6/7 at41B679/41B696|
|54F9D4|g_ActiveFontColor|indexed HUD result store41B68E|
|54F9B8|g_sceneLensFlareCount54F9B8|zero41B730, increment41BAE8, allocation reads|
|553460|g_sceneLensFlareDescriptors553460|pointer store41BF9C and live reloads|
|639940|g_sceneCarNameMeshes639940|base41C401;60-byte per-racer walk|
|552F80|g_sceneArrowMesh552F80|numeric stores from41CA20 and mesh arguments41CB30/41CC22|
|525E64|g_pGameColorLookup|read41CC8C|
|63F2D8|g_spriteRenderLookup|lookup publication41CC9C/41CD0B|
|563D98|g_scenePostInitState563D98|zero41CD2F|

The HUD table is writable and initially96 zero bytes. Its old const initializer
was a historical component workaround, not original loader behavior. Keep the
established24-element view, now backed by the shared zero producer, without a
new bounds check. The root still needs source before its runtime initialization
is available in a complete game. Race_SelectHudLayout RVA1F3A0 is not promoted
from its existing adapted annotation by this storage correction. Earlier HUD
documents describe historical validation and are superseded on this point.

The seven scalar/pointer definitions formerly supplied28 independent zero bytes;
the old HUD initializer supplied96 readonly bytes. Those definitions are removed.
The existing592 shared labels and full1634848-byte region remain intact; the
thirteen new labels give605. The two mesh walks prove addressing and stores,
not allocation capacities: both new mesh declarations are incomplete byte views.

## Initialized flare/projection/path relationship

The original flare argument at41C097 is498448. Its twelve-DWORD prefix is:

    1,1,0,0,0,7,0,0,0,16384,16384,0

The following original cells are live projection scales498478/49847C, both
initially6553500, followed by the seven track intervals at498480:

    6,20,2,4,12,9,12

The former source projection initializers were incorrectly zero. The full known
84-byte span is authenticated directly, including live field xrefs. A normal
Lisa serialized polygon view extends into these neighboring live cells; an
independent guessed mesh allocation would lose this relationship.

Keep four canonical ordinary C data definitions in one initialized writable
race.c contribution. No duplicate backing or renamed projection/path aliases
are introduced. tools/scene_flare_storage.py regenerates all21 numeric words,
authenticates the original bytes and four address correspondences, and requires
the actual complete compiled race object to hold the fields in one writable
non-code section at offsets0/48/52/56. Every byte and absence of relocations are
checked. Other complete owners cannot define these fields. The full manifest,
inputs, compiler lock and object hashes bind this check in completion and the
actual-index gate. Incorrect adjacency or a missing component fails closed.
This known data span does not assert a mesh allocation end or final absolute
executable placement. Existing layout assertions and full-function comparisons
remain in force. Complete linking, native game acceptance and exact executable
equality remain unfinished.
