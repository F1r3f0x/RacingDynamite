> Historical reference: the active workflow is now [byte matching](workflow.md). Old behavioral completion commands and port instructions below are superseded.

# Ignition Master Decompilation Plan (Windows Target)

## Windows race loading-screen presentation, 2026-11-05

The loading-screen routine now copies and composites the original track and
loading graphics, and race font consumers share the resource initializer's
font-ID storage. See [loading-screen evidence](ghidra/windows_race_loading_screen.md).
Further track loading and race execution remain open.

## Windows track asset loading, 2026-11-05

The stage-one track asset parent now loads its original files, configures the
display and dispatches its children in the authenticated order. See
[track asset evidence](ghidra/windows_race_track_assets.md). Five child bodies
remain unresolved and native race completion is open.

## Windows race settings initialization, 2026-11-05

The stage-one saved-settings loader and track-name resolver now use their
authenticated Windows behavior and share the loaded settings and mutable
standings table with existing consumers. See [race settings evidence](ghidra/windows_race_saved_settings.md).
Native race startup and playable execution remain open.

## Windows scene textured variants, 2026-11-05

Four dispatch wrappers and their shared triangle packet emitter now use the
original clip, winding, material, depth interpolation and bucket behavior. See
[scene evidence](ghidra/windows_lisa_scene_textured_variants.md). Native menu
presentation and representative races remain open.

## Windows multiplayer setup dialog, 2026-11-04

The setup dialog root, procedure and closely coupled control/session helpers
now use the original Windows call and state behavior. Provider initialization,
session creation, hosting, joining and session enumeration are reconstructed;
executable resource integration remains open. An authenticated resource-object
builder and standalone native loader probe are described in [resource evidence](ghidra/windows_native_resources.md).
The production dialog's single-player command now also has a native Wine
component contract; see [dialog evidence](ghidra/windows_network_dialog.md).
These component comparisons do not prove native interactive menus.

## Windows scene billboard dispatch, 2026-11-04

Two scene billboard emitters now construct their original packets and depth
bucket links using the existing track and race shade-pointer owners. See
[billboard evidence](ghidra/windows_lisa_billboard.md). Native application and
race acceptance remain open.

## Provisional native CRT initializer bridge, 2026-11-04

The executable startup module orders the adapted original precision step before
the real menu model constructor. A bounded native fixture tests both the mapped
original precision helper and the constructor allocation. See [startup evidence](ghidra/windows_crt_startup_bridge.md).
The whole game still has unresolved link and startup dependencies.


## Windows clipped flat-triangle dispatch, 2026-11-04

Two scene triangle handlers now use the original clipping, winding, packet and
depth-bucket behavior. See [scene evidence](ghidra/windows_lisa_flat_scene_triangles.md).
Other scene and executable dependencies remain open; native menus and races are
not established by component comparisons.


## Windows scene line packet variants, 2026-11-04

Two additional two-vertex dispatch targets now produce their original packet
layouts and use existing depth buckets. See [scene evidence](ghidra/windows_lisa_line_variants.md).
Component results do not prove native startup, menus or playable races.


## Windows scene line and shaded-point dispatch, 2026-11-04

Two additional scene handlers emit native line and shaded-point packets into
the existing depth buckets. The shade pointer is owned once and still awaits
the real track loader. See [scene evidence](ghidra/windows_lisa_line_shaded_handlers.md).
Native startup, menus and races remain unproven.


## Windows scene stop and point dispatch, 2026-11-04

The shared scene dispatch now has production stop and point handlers, reusing
its existing polygon, packet and depth-bucket state. See [scene evidence](ghidra/windows_lisa_basic_scene_handlers.md).
Other scene handlers and native executable startup remain open. Component
differential checks do not establish interactive menus or playable races.


## Direct Windows sprite publisher, 2026-11-04

The existing x87 sprite request publisher now has a directly compiled owner;
the shared validation build connects it to the reconstructed submission path.
See [sprite integration evidence](ghidra/windows_graphics_sprite_module.md).
The executable still has unresolved startup and scene dependencies; native
input, presentation, interactive menus, audio and races remain unproven.


## Direct Windows graphics resource modules, 2026-11-04

The existing sprite resources, primitive initialization and sine initializer
now compile from production modules. Their shared state and separate x87 build
settings remain in place. See [resource evidence](ghidra/windows_graphics_resources_module.md).
The native sprite draw remains extracted; executable startup, input, presentation,
audio, interactive menus and races are not yet proven.


## Direct Windows graphics dispatch module, 2026-11-04

The native backend selector, sprite dispatch slots/installers and graphics
lifecycle wrappers now compile as one production module. Both actual startup
callers use this boundary. See [dispatch evidence](ghidra/windows_graphics_dispatch_module.md).
The remaining sprite resource/primitive bodies still use extracted graphics
source, and real executable startup, OS input, menus, audio and races remain
unproven. Component diagnostics and workflow certification are separate.


## Direct Windows font module integration, 2026-11-04

Seven existing font routines and their single registry now occupy a directly
compiled production module rather than the DOS-contaminated extracted graphics
source. Startup's system-font caller, parser, file/memory and graphics dispatch
interfaces remain explicit. See [font module evidence](ghidra/windows_font_module.md).
Managed component diagnostics are distinct from workflow certification and do
not establish a native game window or interactive menu. The graphics primitive,
sprite and dispatch owners still require direct integration; startup/runtime,
DEV-016, audio and playable races remain open.


## Menu frame, background and lobby integration, 2026-11-03

Production9FB0/B820/CEC0 now implement the actual frame/background/lobby chain.
The contract retains263 historical mixed-page background cases and adds50
coherent page/widget cases,75 frame cases and explicit lobby defined-state,
mutation and consumer checks. DEV-017 records96 raw private-tail differences;
it is not a zero-fill fix. See [frame evidence](ghidra/windows_menu_frame.md).
Native component diagnostics execute real file/font/configuration/assets and
controller/frame bodies:64,000 pixels match, and a queued menu key changes1,304
pixels identically. They do not demonstrate OS input, a game window, complete
startup or playable races. Full-suite completion and staged certification remain
separate requirements. Continue actual startup/presentation/input and remaining
scene/race dependencies after this increment is certified; DEV-016 remains open.


## Menu network state and dispatcher integration, 2026-11-03

Production menu routines D3D0/D5C0/D7A0/E0A0 implement readiness and race packets.
The dispatcher now passes the actual race-owned contiguous mode/phase state.
Focused production checks pass five packet/readiness collections and 140 actual
caller comparisons. See [network evidence](ghidra/windows_menu_network_state.md).
Completion gates remain required. Transport and other dispatcher dependencies
are modeled; native startup, interactive menus and whole-game acceptance remain
open. Continue frame/background9FB0/B820, pointer-layout fidelity and remaining
scene/startup dependencies. Dispatcher DEV-016 remains unresolved.


## CDP background decoder integration, 2026-11-03

The menu CDP wrapper now calls the recovered EAX-register decoder at RVA
`0x99ABC`. The original file-backed data-section body was absent from FPO; its
authenticated 217-byte extent adds one candidate to the inventory. Production
comparison passes 302 pairs, including the actual caller and preserved registers,
zero-count runs, frame wrap and output/stream aliases. Full gates remain pending.
See [CDP evidence](ghidra/windows_menu_cdp.md). Native CDP asset playback is not
certified. Continue frame/background integration, pointer-layout fidelity and
remaining scene/network/dispatcher dependencies toward interactive menus.

## Visibility and panorama integration, 2026-11-03

The scene now calls production visibility48E70 and matrix4B340; the camera
projection path calls panorama4A3D0 and its rotated-object child4AE20. Initial
production and registered comparisons pass all twelve collections, including
actual scene to raster pixels. A native diagnostic also passes132 real car
preview frames through the actual viewport/panorama path; full completion gates
remain required.
See [visibility evidence](ghidra/windows_lisa_scene_visibility.md).
Next integrate frame/background9FB0/B820 and network tickCEC0, resolve dispatcher
DEV-016, and demonstrate native interactive menus. Remaining polygon handlers,
private-history/physical-adjacency limits and whole-game acceptance stay open.


## Menu model and scene pipeline integration, 2026-11-03

Production menu/Lisa now contain the recovered model bridge C5A0 and scene
pipeline 466D0/48990/49E70/4A900/4B480/4BB90/4C1F0. Focused comparisons include
actual transformed polygon production, shared vertex/draw storage, the model to
spatial/scene/camera chain, and packet consumption by the same-build rasterizer.
See [scope and evidence](ghidra/windows_lisa_scene_pipeline.md). The registered contract passes fourteen case collections and authenticates
all eight original extents and24 initialized handler pointers. Native interactive
menus and playable-game acceptance remain open.

Remaining menu dependencies: frame/background 9FB0/B820, visibility 48E70,
panorama 4A3D0, other scene polygon handlers, network tick CEC0, and dispatcher
DEV-016. Signed opcode out-of-range physical aliases remain uncertified. The visibility path also depends on camera matrix4B340. Continue these dependencies
and the live frame caller after the integrated increment passes completion gates.


## Frontend caller and state integration, 2026-11-03

The native frame bridge now calls the actual game-state dispatcher; menu and
dispatcher calls use existing network/race/log implementations. The menu
initializer explicitly returns the asset initializer result consumed by the
dispatcher. Six race-ordering cells have one production owner, and the dispatcher
shares the existing active-vehicle index. See [binding evidence](ghidra/windows_frontend_caller_bindings.md).
The caller contract compares174 production/original pairs across these paths.
OS, presentation, audio, dialog/COM and race-load boundaries remain modeled;
DEV-016 is still unresolved. Native startup, interactive menus and whole-game
acceptance remain open. Next finish frame/background9FB0/B820 and model/scene
presentation dependencies rather than treating these component DLLs as a game.


## Menu configuration and record display, 2026-11-02

RVA `0x4A60` now builds the original writable localized page/resource graph,
loads shared settings and initializes real preview/page controls. RVA `0xC1E0`
draws the shared track records through the existing drawing/format interfaces.
Configuration passes 32 differential pairs, including actual controls/page-key
calls; record display passes378 pairs including mutated shared rank/key digits and
ordered accesses. Static validation checks
1499 resource regions and3486 relocations. See [configuration evidence](ghidra/windows_menu_configuration.md)
and [record-display evidence](ghidra/windows_menu_record_display.md).
File/heap/Gfx and drawing boundaries remain modeled. Frame/background callbacks
`0x9FB0`/`0xB820`, model/scene rendering, native interactive menus, dispatcher
DEV-016 and whole-game acceptance remain open.


## Live menu page-key callback, 2026-11-02

RVA `0x9610` now handles page actions, network confirmation, key conflicts,
language/car availability and intro setup in the production menu module.
One shared startup table and one car/network block preserve original aliases.
948 direct differential pairs and234 actual controls-to-callback pairs pass
state, ordered public accesses, child calls and ABI checks. See
[page-key evidence](ghidra/windows_menu_page_key.md). Direct child APIs and
selected caller boundaries remain modeled; native menus are not demonstrated.
Configuration `0x4A60`, frame/background `0x9FB0`/`0xB820`, model/scene rendering
and dispatcher DEV-016 remain next. No playable-game acceptance is claimed.

## Menu controls and real preview caller, 2026-11-02

RVA0x10D80 now executes native menu actions, editors, numeric changes and
selection transitions through the existing real children; caller0x109D0 invokes
it directly. Original scan-text bytes and incoming numeric-cache behavior are
preserved. The focused contract passes1284 control pairs,3 repeated-stack calls,
9 faults and80 real-caller pairs. See [control evidence](ghidra/windows_menu_controls.md).
Gfx/user callbacks are modeled; native private-stack histories and interactive
menus remain unproven. Next reconstruct live key callback0x9610 and configuration
0x4A60, then frame/background parents0x9FB0/0xB820 and model/scene presentation.
DEV-016 and whole-game startup, input, audio/music and races remain open.

## Menu model spatial movement, 2026-11-02

RVA 0x46F30 now updates existing Lisa object positions and spatial lists with
original bounds, access order and missing-list faults. The full production
module passes 1,012 differential cases. See [spatial update evidence](ghidra/windows_lisa_spatial_update.md).
Menu model parent RVA 0xC5A0, scene root RVA 0x466D0, live menu parents and
control stack semantics remain pending. No new native or playable acceptance.

## Menu page drawing integration, 2026-11-02

RVA 0x10AF0 now draws the actual page widgets using the existing runtime,
widget helper and sprite-position child. RVA 0x11960 preserves original
access order and wrapping coordinate arithmetic. Original writable key-name
pools and pointer aliases are reconstructed. Production differential checks
pass 1148 synthetic and 494 actual-page cases across 145 unique initialized
pages, with Font/Gfx dispatch modeled. See [drawing evidence](ghidra/windows_menu_page_drawing.md).
Live parents RVA 0xB820/0x9FB0 and configuration RVA 0x4A60 remain pending;
control RVA 0x10D80's uninitialized cache and dispatcher DEV-016 remain open.
No native interactive-menu or playable-game acceptance is established.

## Menu page transition integration, 2026-11-02

RVA 0x11640 now connects the actual preview initializer to page transitions,
widget refresh and state saves. One packed runtime preserves the original
editor/history overflow aliases. Initializer RVA 0x10930 uses the original
Crt_New policy and publication order; RVA 0x11520 preserves load/store order.
457 transition and 48 initializer differential cases pass against production
C89 with real child bodies; heap, graphics and user callbacks remain modeled.
See [page evidence](ghidra/windows_menu_page_transitions.md). Next integrate
page drawing RVA 0x10AF0 and controls RVA 0x10D80, preserving the latter's
observed uninitialized numeric-state bug, then configuration and page callbacks.
Native startup/interactive menus, DEV-016 and whole-game acceptance remain open.

## Menu widget sprite refresh, 2026-11-02

RVA 0x11B40 now rebuilds primary, numeric and editor widget sprite requests in
the existing menu module. Its 189 differential cases preserve access order,
request aliases and pre-bounds faults; the graphics child is modeled. Next
recover page transitions RVA 0x11640 and controls RVA 0x10D80 to connect actual
menu interaction. Native menus, dispatcher DEV-016 and whole-game acceptance
remain unresolved.

## Track and car MSH loading, 2026-11-01

RVA 0x19BD0 loads the track and car MSH buffers and owns their pointers. Its
track pointer feeds the reconstructed stage-three model-group initializer.
The track-assets parent RVA 0x18DD0, real file composition, weather-state
adjacency, native startup, menus and races remain unproven.

## Track model groups, 2026-11-01

RVA 0x20090 scans PLC type-250 entries and invokes the real group routines on
the MSH records. Three integrated comparisons use empty meshes and a modeled
heap; resource loading, nonempty geometry, native execution and the weather
initializer's adjacent-state alias remain unresolved. Next connect the real
MSH producer and recover weather initialization RVA 0x1CEA0.

## Race timing reset, 2026-11-01

RVA 0x1F8F0 resets racer timing and captures the selected track-result time and
frame timestamp; its track-results producer and consumer remain unmigrated.
The weather initializer RVA 0x1CEA0 needs an exact shared data binding: its
weather-audio array can overwrite adjacent HUD and game-state globals for
counts above two, so the original alias must be retained. Dispatcher DEV-016
and native startup, menus, audio and races remain unproven.

## Race spatial sound request, 2026-11-01

Windows RVA 0x3E710 computes the race/cinematic listener attenuation and calls
the existing audio request root with a nine-slot ABI. Its 624 differential
cases model the audio boundary; nine more execute the real request and sample
lookup with synthetic audio state. Audible output, weather initializer RVA
0x1CEA0, dispatcher DEV-016 and native startup, menus and races remain unproven.
Next recover the weather initializer and connect its existing child routines.

## Lisa dynamic-object grid insertion, 2026-11-01

Windows RVA 0x46EB0 now copies descriptor state and inserts an object into the
existing Lisa spatial grid, retaining signed truncation, wrapped indexing and
write order. The weather initializer RVA 0x1CEA0, dispatcher DEV-016 and native
startup, menus, audio and races remain unresolved. Next recover the weather
initializer and its audio dependency while preserving the real object chain.

## Race scenery-object initialization, 2026-11-01

Windows RVA 0x1CD70 now calls the skid initializer from stage three, allocates
200 scenery descriptors, clears the original shared particle entries and calls
the Lisa constructor. The final helper RVA 0x1CEA0 remains unreconstructed.
The component checks model child boundaries; six integrated cases execute the
real scenery, skid and Lisa bodies with modeled allocation and tail boundaries.
DEV-016 and native startup, menus, audio and race acceptance remain unresolved.
Next recover the tail helper and connect further stage-three dependencies.

## Race skid-object initialization, 2026-11-01

Windows RVA 0x1CE20 allocates 700 descriptors, creates their Lisa objects and
owns the `0xC4`-stride skid geometry array. The caller RVA 0x1CD70 and skid-mark
producer remain unreconstructed. The component contract models child boundaries
and also exercises the real root-to-Lisa constructor chain with a modeled
allocator. DEV-016 and whole-game acceptance remain unresolved. Next reconstruct
the caller and the remaining object initialization stages.


## Direct Windows dispatcher module, 2026-11-01

The existing Windows dispatcher RVA 0x172B0 and its state now live in the
directly compiled `decomp/src/game_state.c` module. The platform component
contract compiles that whole module with modeled dependencies; DEV-016 remains
an unresolved mismatch on an inactive-menu, stack-dependent transition. Native
startup, interactive menus, audio and representative races remain unproven.
Next resolve DEV-016 and connect the dispatcher and loading stages to their
real startup, menu and race dependencies.

## Race vehicle configuration initialization, 2026-11-01

The Windows race-loading dependency RVA 0x1E740 initializes the per-racer
configuration and camera state, including FCOS/FSIN behavior. The dispatcher
and race module now share one owner for VA 0x005532B0. See
[vehicle configuration evidence](ghidra/windows_race_init_vehicle_configs.md).
The focused contract checks 64 original/C emulation cases, including masked x87
control modes, allocator-side count changes and a fatal-allocation prefix.
Full completion, fidelity/export and staged gates remain required. The working
inventory contains 521 reconstructed / 558 pending of 1,079 candidates; native
startup, interactive menus, presentation, music and representative races have
not yet been demonstrated in a reconstructed executable. The dispatcher also has an unresolved stack-dependent selection branch (DEV-016).
Next recover that branch and migrate the extracted dispatcher to a directly
compiled production module, then resolve race-load dependencies and integrate
the real startup-to-race path.

## CRT delete and multiplayer transport primitives, 2026-10-31

The MenuTick resource-release wrapper `Crt_Delete` (`RVA 0x694C0`) and seven
Windows DirectPlay transport/enumeration routines (`Network_PollPlayers` at
`0x59E80`, `Network_GetConstantTwo` at `0x5A130`, `Network_Send` at `0x5A140`,
`Network_Receive` at `0x5A1F0`, `Network_HandleSystemMessage` at `0x5A2B0`,
`Network_ResolveSenderSlot` at `0x5A310`, and `Network_EnumPlayersCallback` at
`0x5ACD0`) are now reconstructed in `decomp/src/crt_heap.c` and
`decomp/src/network.c`; see [CRT heap evidence](ghidra/windows_crt_heap_policy.md)
and [network evidence](ghidra/windows_network_shutdown.md). Focused x86 emulation
compares 36 original/C `Crt_Delete` pairs (plus 25 Wine pairs) and 569 original/C
pairs across all eight `network.c` routines (including 13 callback/null-pointer
fault prefixes). After recording, 510 reconstructed / 569 pending of 1,079
incomplete candidates. Actual DirectPlay transport, MenuTick, dispatcher,
startup, interactive menus, presentation, audio/music and races remain unproven.
Next reconstruct `Menu_SyncMultiplayerTransition` (`RVA 0xD200`) and `Menu_Tick`
(`RVA 0x2C00`), then continue the game-state dispatcher (`RVA 0x172B0`).

## Multiplayer session shutdown, 2026-10-31

The dispatcher dependency RVA 0x59E10 now reproduces the Windows session
cleanup and its live COM pointer reloads in the network owner; see
[network shutdown evidence](ghidra/windows_network_shutdown.md). Focused x86
emulation compares 168 original/C cases with modeled COM methods, including
eight callback-induced fault prefixes. Full completion, fidelity/export and
staged gates remain required. After recording, 502 reconstructed / 577 pending
of 1,079 incomplete candidates. Actual DirectPlay, MenuTick, dispatcher, startup,
interactive menus, presentation, audio/music and races remain unproven. Next
recover the MenuTick network exchange and its real send/receive dependencies,
then continue the dispatcher toward authentic startup.

## Shared menu timer cells, 2026-10-31

Four qword timer cells used by MenuTick at VA 0x004BE560, 0x004BE598,
0x004BE5A8 and 0x004BE850 now share their original low/high word storage.
The existing initializer RVA 0x3E80 is covered by five original/C emulated
asset fixtures with explicit qword adjacency and zero checks. See
[menu timer evidence](ghidra/windows_menu_timer_storage.md). Full completion,
fidelity/export and staged gates are required; no MenuTick execution or native
game acceptance is claimed. Inventory remains 501 reconstructed / 578 pending
of 1,079 candidates. Next recover MenuTick RVA 0x2C00 and its remaining network,
conversion and frontend dependencies, then dispatcher RVA 0x172B0.

## Windows CRT random stream, 2026-10-31

The original seed setter RVA 0x694D0 and generator RVA 0x694E0 now share the
verified initialized state at VA 0x004BB08C. The game scalar helper RVA 0x46180
calls this stream. Focused x86 emulation compares 128 seed pairs and 2,048 steps,
including 512 calls through the actual scalar helper; see
[CRT random evidence](ghidra/windows_crt_random.md). Full completion, fidelity,
export and staged gates remain required. After recording, 501 reconstructed and
578 pending of 1,079 incomplete candidates; native whole-game acceptance remains
open. Next recover MenuTick RVA 0x2C00, its networking dependencies and dispatcher
RVA 0x172B0, then integrate real startup and interactive menus.

## Menu scene resources and CRT policy, 2026-10-31

The standard Windows root RVA 0xCA60 (VA 0x0040CA60) initializes the actual
menu scene resources, camera and eleven car objects. Its model constructor
RVA 0x2980 and root call the recovered CRT policy at RVAs 0x69420, 0x694B0 and
0x6AE60. The raw heap uses the explicit DEV-015 boundary; the original private
allocator remains open. See [resource evidence](ghidra/windows_menu_resources.md)
and [CRT evidence](ghidra/windows_crt_heap_policy.md).

Focused diagnostics compare 100 original/C root emulation pairs and 21/314/114
CRT pairs; Wine executes three paired resource profiles and 1,124 paired script
frames with audio disabled. The normal complete-suite, fidelity, export and
staged gates remain required. Compilation, component differential and bounded
Wine execution do not establish instruction equality or a playable game.
After recording, 499 of 1,079 inventoried candidates are reconstructed and 580
remain pending. Next recover MenuTick RVA 0x2C00 and dispatcher RVA 0x172B0,
including real startup, input, presentation, audio/music and race integration.

## Persistent menu settings integration, 2026-10-31

MenuTick writes the complete 0x597-byte settings block at VA 0x004BF580.
The existing menu fields now share that verified packed storage; the default
initializer RVA 0xC810 also restores the original zero store at VA 0x004BF5BC.
The apply and restore routines are RVAs 0x4800 and 0x4740. The focused contract
compares 96/270/99 emulated pairs, including three fault prefixes, and 96/270/96
Wine pairs with 462 complete real-file readbacks. See
[settings evidence](ghidra/windows_menu_settings.md). These are component checks,
not startup, interactive menu, or game acceptance. Full renewal and staged gates
are required for this increment. Next recover resource initializer RVA 0xCA60 and
its CRT allocation policy, then MenuTick RVA 0x2C00 and dispatcher RVA 0x172B0.

## Resumed Windows lookup/cache increment, 2026-10-31

Work continues on `decomp` from `b66ca48`, which restored the complete Linux
component-validation workflow without changing game bodies. The protected stash
retains the later menu-resource/CRT/settings work; its database must not replace
the freshly renewed store. This increment restores only lookup/cache RVA48620
(VA448620), its existing Lisa RGB64 backing and actual CRT dependencies.
Fresh local Ghidra identity/body and PE/FPO/hash checks corroborate the original
packed768-byte checksum, trusted low16-hex disk cache and complete nearest-palette
generation. Cache collisions, first-index ties and ignored I/O failures remain.
See [lookup evidence](ghidra/windows_lisa_texture_lookup.md).

Focused validation passes46 complete original/C emulation pairs and20 paired
real-file cases, including exhaustive table oracles. The shared ordered-call
contract and76 guard tests pass. Working counts are495 reconstructed/584 pending
of1079 incomplete candidates; the accepted export remains494/585 until this
increment passes the full127-contract, fidelity/export and staged gates.
Compilation, differential emulation and bounded Wine execution remain distinct
from raw/instruction/linked equivalence and playable-game acceptance.

Next finish this isolated increment's normal gates and commit, then recover CA60
and its CRT allocation prerequisites from the stash. Continue MenuTick2C00 and
the actual172B0 dispatcher toward authentic startup and interactive menus.
Rendering/input/audio/music and representative races still require demonstration
in a reconstructed Windows executable; no harness or DLL fulfills that goal.

## Texture producer checkpoint and machine transfer, 2026-10-30

The goal is paused for a machine move. Preserve the whole workspace, original
assets and ignored immutable validation artifacts as described in
[machine transfer](machine_transfer.md). The pending texture producer47280 and
expansion475C0 now have direct C89 bodies, typed84-byte binding/20-byte cache,
existing ownership/touch registration and the original13131313 control value.
Original zero-key cache hits and early output writes are retained. See
[producer evidence](ghidra/windows_lisa_texture_producer.md).

The focused contract checks complete heap/cache/planes, independent pixel models,
selected OOM/divide prefixes and real native CRT/engine/filter/cleanup integration.
Native60/72 pairs cover eleven profiles in twelve FP modes. Full126/fidelity/
export/staged gates are required for this commit. After recording:494 reconstructed
/585 pending of1,079 incomplete candidates, bounded native161. Raw/instruction/
linked matching remains0. Original toolchain/Win95 and whole-game acceptance remain
open; this is not a playable rebuilt game. Faulting private x87 scratch differs
and is outside returned ABI/public-memory proof; native OOM/aliases/traps remain
unproven.

When resumed, recover48620 lookup/cache andCA60 menu resources, thenMenuTick2C00
and actual172B0 game-state dispatcher to reach real startup/interactive menus.
Complete rendering/input/audio/music and representative races still require
native acceptance in the rebuilt standard Windows executable.

## Windows texture-filter leaves, 2026-10-30

Actual leaves47FB0/481F0 now use one verified zero-initialized RGB64 lookup at
VA4CDD18, typed four-byte palettes and original row-feedback/neighbor branches.
The lower-edge interior-right sample's row-zero bug is retained and distinguished
by an independent pixel oracle. Mutable incoming pointer slots and live source/
output/palette/lookup aliases are checked. See [filter evidence](ghidra/windows_lisa_texture_filters.md).

The two roots pass117/166 emulated pairs (17/18 faults),100/148 independent full
state oracles, and684/1128 native pairs including full256x256 images in twelve FP
modes. Full125/fidelity/export/staged gates are required. After recording:492
reconstructed /587 pending of1,079 incomplete candidates; bounded native159.
Raw/instruction/linked equality, original compiler/Windows95 compatibility,
native arbitrary faults/private-stack/concurrent states and whole-game startup/
interactive menus/input/presentation/audio/music/audibility/races remain open.

Next recover475C0 and parent47280, then initializerCA60/frontend orchestration;
48620 table initialization/cache is also pending for race textures. Supplied
lookup fixtures do not stand in for game initialization. The rebuilt playable
standard Windows game remains the goal and is not yet available.

## Windows dynamic-object constructor, 2026-10-30

The seven-slot constructor at RVA46D90 now uses verified42-byte Lisa records,
32-byte caller descriptors and existing free-slot ownership. It preserves the
FFFFFFFF exhaustion sentinel, ordered live copies, lowWORD options, signed-wrapped
L1 filter, actual x87 radius and signed64-to-low32 conversion semantics. The old
nine-argument DOS prototype is removed. See [constructor evidence](ghidra/windows_lisa_dynamic_object.md).

The contract compares2,028 emulated pairs including216 guard faults,43 descriptor
aliases and twelve masked FP modes;1,788 real Windows pairs compare complete64KiB
arenas and the actual original conversion helper. Independent explicit-record,
empty and3-4-5 oracles pass. Full124/fidelity/export/staged gates are required.
After recording:490 reconstructed /589 pending of1,079 incomplete candidates;
bounded native coverage157. No raw/instruction/linked equality or original compiler
identity is established. Native faults, arbitrary aliases/traps/concurrency,
whole-game startup/menus/input/presentation/music/audibility/races remain open.

Next recover texture preparation47280 and children475C0/47FB0/481F0, then resource
initializerCA60 and authentic frontend orchestration; link and validate the rebuilt
standard Windows game. The goal remains incomplete.

## Authentic Windows script-player frame and resources, 2026-10-30

The exact DEFAULT.PSQ/TEST.PFM Windows assets were recovered read-only from the
bundled disc whose IGN_WIN.EXE matches the primary target. Installed2 variants
have209 frames; the exact Windows files have1,124 frames/24 sequences. Copies
remain under build/runtime and originals are untouched.

A paired native contract executes actual file/texture/shade/model loading, pool
reload/destruction, rasterizer setup and the complete script-frame audio/producer/
bridge/Lisa path. All71,936,000 frame bytes match; independent full PFM/texture/
shade/descriptor/sequence and first-frame real PCM/cursor oracles pass.26 roles
have actual watched entries. See [frame evidence](ghidra/windows_menu_script_player.md).

This is320x200 offscreen scripted-scene integration under explicit host lifecycle
and scratch storage. CA60/3D children, whole frontend/input/presentation/event loop,
music/audibility and playable races remain open. Full123/fidelity/export/staged
gates are required. Counts remain489 reconstructed /590 pending of1,079 incomplete
candidates. Original compiler/Win95/raw/instruction/linked and arbitrary fault/
alias/concurrent/other-mode fidelity remain unproven. Next reconstruct the actual
resource/frontend orchestration and link the authentic rebuilt executable.

## Real directory and multiformat sound banks, 2026-10-30

Actual original/rebuilt CRT directory/file APIs drive complete game bank, group
and WAV/PAT/XI/RW8 loading. Nine samples across four groups match every PCM byte,
all64 envelope bins and metadata through repeated loading/cleanup. RVA58E00 now
uses exact first-dot extension parsing, propagates loader failure, and closes
failed searches before returning1. Raw586A0 tests the saved fd, retaining fd0
rejection and empty-file divide faults. Original failed-loader search-handle
leakage is retained and observed with real process handle counts.
See [bank evidence](ghidra/windows_audio_banks_native.md).

The modeled verifier adds nine edge cases (147 trials total) and actual per-root
counts. Existing device streaming remains separately validated. Full122/fidelity/
export/staged gates are required. Counts remain489 reconstructed /590 pending of
1,079 incomplete candidates. Original compiler/Win95/raw/instruction/linked,
arbitrary malformed/overflow/alias/concurrent states and whole-game acceptance
remain open. Next connect the real script-player audio/producer/renderer frame,
then native startup/menu/render/input/audio/representative races.

## Native loaded WAV, banks and request lifetime, 2026-10-30

A new paired native contract executes 20 existing C89 audio roots with actual
old-CRT bootstrap/OS file access on the original and real modern msvcrt on the
rebuilt side. Two canonical WAVs pass every PCM byte, all64 envelope bins and
metadata. Real bank allocation/store/get/release, requests and generation reuse
execute; the first game-loaded sample reaches the actual mixer and DirectSound
buffer with independent byte readback, advancing cursors and teardown.
See [loaded-sample evidence](ghidra/windows_audio_loaded_samples.md).

Source behavior is unchanged. Counts remain489 reconstructed /590 pending of
1,079 incomplete inventoried candidates. Native evidence extends bounded coverage;
full121-contract/audit/export/staged gates are required for completion. Old private
CRT and modern CRT objects remain separate. Original compiler/Win95/raw/instruction/
linked equality, invalid group-reset scan, arbitrary faults/aliases/concurrency,
directory/PAT/XI/RW8 real loaders and complete frame/music/audibility/game acceptance
remain open. Next close real directory/bank loading and script-player frame, then
native startup/menus/rendering/input/audio/representative-race acceptance.

## Real audio callback and native PCM submission, 2026-10-30

The authentic callback now has a complete original/C89 contract through real
lock/pool/reclaim/sort/clear/process/private voice mixing/conversion/unlock,
with no successful game-child substitutes.116 paired emulated/native roots
compare whole1MiB arenas, selected full pool/lock/mixer state and ordered PCM
at every unlock. Sixteen roles have actual entries and selected native hardware
counts; four additional priority oracles and12 masked x87 modes supplement them.
The original256-voice sentinel/live-score alias is explicit in one2048-byte
private workspace, with wrapping score math retained under DEV-014.

Separate actual device observations use original WAV fixtures and real callback
submission, byte-for-byte readback against an independent PCM oracle, advancing
playback cursors and real teardown in both original/rebuilt images. Fresh device
counts are recorded separately from modeled API cases; no all-silence substitute.
See [stream evidence](ghidra/windows_audio_stream.md). Host fixture decoding is
explicit; original game loader/bank/resource lifetime and complete frame/music/
audibility/game acceptance remain open. Full120/audit/export/staged gates are
required for completion. Counts remain489 reconstructed /590 pending of1,079;
original compiler/Win95/raw/instruction/linked fidelity is still unproven.

Next execute actual sample loader/bank/lifetime and the real script-player frame,
then close full startup/menu/render/input/audio/representative-race acceptance.

## Authentic DirectSound initialization, 2026-10-30

The real1531-byte initializer at RVA67920 replaces the unavailable audio
boundary. Typed original16-byte PCM/20-byte descriptors and buffer caps/96-byte
device caps preserve both six-format primary/exclusive paths, partial-failure
ownership, wrapping latency and ignored playback results. The original HWND
continues to use its surface-owned backing. See
[initializer evidence](ghidra/windows_audio_directsound_init.md).

346 controlled original/C emulator and native scenarios,345 real teardown calls
and independent return/latency oracles cover negotiation, API failures and edge
latencies. Native hardware entries, stack/nonvolatile ABI and12 masked x87 modes
are checked. Separate actual host DirectSound tests succeeded in both images:
primary22050Hz16-bitmono,32768-byte buffer,tick220,lead1320,followed by teardown.
These device observations do not establish submitted PCM, streaming or audibility.
Full119-contract renewal, fidelity/export/staged gates are required for completion.

After recording:489 reconstructed /590 pending of1,079 incomplete inventoried
candidates. Original compiler/Win95/raw/instruction/linked and arbitrary alias/
concurrency/fault-state fidelity remain open under DEV-013. Next connect actual
locked spans through the complete mixer and sample lifetime, then the real menu
script-player frame and native whole-game startup/menus/render/input/audio/races.
All whole-game acceptance remains open.

## Real public/private voice mixing, 2026-10-30

The existing audio module now executes the actual wrapper65DD0, private kernel
68EE8, chunk68FDE and pipelined row69035. One12-byte binding and32-byte scratch
replace false linker adjacency assumptions. Verified voice14 loop state replaces
old panning/loop labels; the virtualized caller67180 now uses the correct14
counter, and the real table constructor retains WORD publication widths.
See [complete voice evidence](ghidra/windows_audio_voice_mixer.md).

341 original/C emulated and native roots,29 access/division faults,154,994
ordered events,182 independent PCM/position oracles and four real constructors
cover all raw8-bit samples, looping/negative counts, private division/packed
carry/prefetch quirks and live alias mutations. Twelve masked x87 modes and
1,357 selected native hardware entries supplement whole1MiB/64-byte state
comparison. Existing1,461 audio-unit trials and the central call graph pass.
Full118 renewal/audit/export/staged gates are required before completion.

After recording:488 reconstructed /591 pending of1,079 incomplete inventoried
candidates, including three newly identified non-FPO private routines. Counts
include runtime/unknown candidates and do not measure game playability.
DEV-012 keeps original behavior; original compiler/Win95/raw/instruction/linked
and image/concurrency/private fault-context limits remain explicit. Next close
actual DirectSound initialization/streaming, loaded sample lifetime and the real
script-player frame, then native whole-game startup/menus/render/input/audio/
representative races. No component proof satisfies those acceptance items.

## Real mixer output conversion, 2026-10-30

`Audio_ConvertScratchToOutput` RVA66150 now fills real PCM buffers in the
existing C89 audio module. It replaces an unavailable mixer dependency while
retaining all eight formats/64 routes, wrapping sums, stereo source reloads,
mono silence-fill widths and unsupported-format success-with-no-output behavior.
See [complete output evidence](ghidra/windows_audio_output.md).

The1262-case contract compares the original and rebuilt leaf across full1MiB
arenas and33 state bytes,224 faults,539,096 ordered events and654 independent
PCM oracle cases, including two65536-sample vectors and12 masked x87 settings.
Fresh native paired execution and all117 contracts are required for completion;
ADAPTED DEV-011 uses the explicit Win32 access binding. After recording:
484 reconstructed /592 pending out of1,076 incomplete inventoried candidates,
with original compiler/Win95/raw/instruction/linked equality still unproven.

Next close actual voice mixing/private dispatcher468EE8 and DirectSound
initialization/streaming, then the real script-player frame and resource loading.
Whole-game startup, menus, rendering, input, audible audio and representative
races remain open. Original assets and architecture remain preserved.

## Serialized menu frame command producer, 2026-10-30

`Menu_BuildScriptFrameCommands` at RVA `0x10440` now expands the authentic
serialized frame records into the existing Lisa packets in the menu module.
It replaces the unavailable producer and reconnects `Menu_RenderScriptPlayerFrame`
to the real implementation. No assets, replacement widgets or renderer are added.
See [the producer contract](ghidra/windows_menu_script_commands.md).

The1193 executable bytes /337 instructions sit inside a1241-byte FPO extent
with compiler tables.669 original/C comparisons cover all256 tags, six emitters,
one skip, signed/wrapped indices, stale packet gaps, aliases and25 access faults;
632 independent packet-oracle cases and nine real bridge/hub consumer cases
supplement62,714 ordered events. Native paired execution and the full116-contract
workflow are required before completion. Modern compiler/CRT, adjacent-image
lookup identities and actual resource/audio/full-frame orchestration remain
explicit limits. No raw/instruction/linked equality or playable-game claim follows.

After recording this feature:483 reconstructed /593 pending out of1,076 incomplete
inventoried candidates, including runtime/unknown routines. Next integrate the
actual script-player frame and resource/audio prerequisites. Native whole-game
startup, menus, presentation, input, audio and representative races remain open.

## Real scene-reset rendering chain, 2026-10-30

The actual `Race_SceneReset` RVA `0x3E6D0` now executes through the real race
bridge, command hub and viewport-clear renderer in65 original/C89 emulated
and native root pairs. This exposed and corrected cached buffer pointers in
the earlier reconstruction: live global reloads and named volatile DWORD
publications now retain original image-cell alias faults and store prefixes.
No original clear bug is repaired or guarded away. See
[the complete chain evidence](ghidra/windows_lisa_scene_reset.md).

Scope includes19 faults,407,910 ordered events,57 actual bridge/hub entries
and51 clear entries, full shared state and1MiB arena, an independent clear/
metadata oracle, all12 canonical masked x87 modes,320x200/640x480 viewports
and persistent same-worker followups. The original context initializer is
checked. Whole production modules compile directly; discarded link boundaries,
modern Clang/GCC/CRT and symbolic-pointer normalization remain explicit.
The full registry now has115 contracts; fidelity/export/staged gates remain
required. Function counts stay482 reconstructed /594 pending of1,076 incomplete
candidates: this improves an existing routine's implementation and evidence,
rather than inventing a new function or a playability percentage.

Next recover the real menu script-frame packet producer at RVA10440 and
continue actual scene/loading/frame orchestration. Native whole-game startup,
menus, presentation, input, audio and representative races remain open, as do
original compiler/Win95 compatibility and raw/instruction/linked equality.

## Public raster entry bridges, 2026-10-29

The actual menu/race cdecl bridges at RVAs `0xC720` and `0x38030` now call
the complete Lisa hub from their existing C89 modules. Script-frame and
scene-reset producers pass the one shared32-byte context directly. Weak
unavailable bridge bodies are removed; no replacement rendering is introduced.
See [the complete evidence](ghidra/windows_lisa_dispatch.md).

Each bridge passes103 emulated/native roots through the actual hub and all14
handler bodies, with all23 slots, mixed lists, errors and protected-memory
faults. Combined scope:58 faults,292 row entries,206 hub entries and1,183,698
ordered events, shared state and the whole1MiB arena. Whole menu/race/Lisa
modules compile directly; the focused Clang/GCC binding and discarded
nonreturning link boundaries are explicit provisional tooling, not an original
compiler or Win95 compatibility claim. Full114 contracts, fidelity/export and
staged gates are required. After recording:482 reconstructed /594 pending
of1,076 incomplete candidates including runtime/unknown routines; not a
playability percentage.

Next validate the real producer paths and actual scene/reset/loading/frame
orchestration through these entry bridges. Native whole-game startup, menus,
presentation, input, audio and representative races remain open, alongside
original compiler and raw/instruction/linked equality. Preserve original
assets and the existing renderer/menu architecture throughout integration.

## Complete raster command hub, 2026-10-29

RVA `0x4F0E9` now composes all14 reconstructed drawing handlers through the
complete23-way command table in the existing C89 Lisa module. Its authentic
250-byte/81-instruction extent includes error and local wrapper paths;
independent helper/padding/external threaded bodies are excluded. Real mixed
lists retain current/initial context publications, clipping, early error
returns, unchecked null faults and self-modifying list behavior.
See [the full contract](ghidra/windows_lisa_dispatch.md).

Focused proof covers103 emulated/native roots,29 faults,146 actual row calls,
all23 slots and all14 actual handler paths, including mixed/permuted lists and
320x200/640x480 viewports. Shared state and the whole1MiB arena compare;
DEV-007/009 typed ABI/semantic table and DEV-008 modern CRT limitations remain.
The registry has113 contracts and completion requires fresh applicable proof,
fidelity audit, synchronized exports and staged gate. After hub recording:
480 reconstructed /596 pending out of1,076 incomplete inventoried candidates,
including runtime/unknown routines. This is not a playability percentage.

Next reconstruct/validate the actual menu/race32-byte entry bridges against
this real hub, then scene/frame orchestration. Native whole-game startup,
menus, presentation, input, audio and representative races remain unverified.
Original compiler, instruction/linked equality and Win95 runtime remain open.

## Perspective triangle parent and wrapper, 2026-10-29

The actual629-byte phase parent `0x51470` and64-byte packet wrapper `0x516F0`
are reconstructed in the existing C89 Lisa module. They compose the real
sorter, gradient and row, retaining signed/fractional clipping, transient
state, raw float copies, zero-height lower endpoint behavior and opcode21-only
lookup reads. Same-thread two-triangle cases preserve shared data and floating
environment. See [the complete contract](ghidra/windows_lisa_perspective_parents.md).

Focused coverage is145 parent and122 wrapper roots,7/19 access faults,
2,298,235 arena/publication/child-entry events and432 row entries. All584
selected state bytes and the1MiB arena compare. Constructor checkpoints add
267 state/control pairs and23,229 publication events. Twelve no-row x87 modes
with independent SSE exposed/corrected the earlier combined-control query;
real UCRT `__control87_2` now reads x87 alone. The initializer's87 original
public writes, including scratch counters/divisors, are restored.

The registry now has112 contracts. Final completion requires fresh applicable
execution, fidelity audit, exports/check and staged gate. After recording the
two functions, counts are479 reconstructed and597 pending out of1,076
incomplete candidates, including runtime/unknown routines. This is not a
playability percentage. Original compiler, instruction/linked equality,
Win95 compatibility and private CRT/SSE reset equivalence remain unproven;
the modern UCRT binding is a provisional validation dependency.

Next reconstruct the complete threaded dispatcher/bridges and actual scene/frame
flow. Native whole-game startup, menus, presentation, input, audio and races
remain open; these triangle contracts do not certify a playable game.

## Complete perspective rows, 2026-10-29

The authentic disjoint row at RVA `0x537DC` is implemented in the existing
C89 Lisa module:3285 bytes/876 original instructions across the two recorded
ranges, excluding initializer `0x53C33`. Shared scratch now has one four-byte
integer/float union view. The original16-pixel correction blocks, packed U/V
carry, clipping, prefetches, opaque stores and composited lookup order remain.
See [the implementation contract](ghidra/windows_lisa_perspective_rows.md).

Focused validation covers732 emulated/native pairs,35 protected-memory faults,
144 actual sorter/gradient producer pairs,568 selected state bytes and the whole
1MiB arena. Emulation checks313,006 ordered arena/publication events. Native
checks final canonical CW/status/tags and records the CRT's extra MXCSR reset
as a limitation. Opaque rows restore PC24; composited rows restore PC64.
DEV-007 covers C/private temporaries; DEV-008 covers real CRT reset/control.
Original compiler, raw/instruction/linked equality, private CRT/SSE equivalence,
unmasked/pending trap timing and arbitrary module aliases remain unverified.

The full registry now has111 contracts; completion requires their fresh
applicable execution, fidelity audit, synchronized exports and staged gate.
After recording the row, the inventory has477 reconstructed functions and599
pending out of1,076 candidates. Inventory remains incomplete and includes
runtime/unknown routines; these counts are not a playability percentage.

Next reconstruct real parent/wrapper `0x51470/516F0`, then complete dispatcher
and bridges, scene/frame flow and native whole-game acceptance. Startup, menus,
presentation, input, audio and representative races remain open.

## Disjoint perspective-row provenance, 2026-10-29

Tracking schema3 now represents explicit code ranges, preserving existing
contiguous fingerprints and verification history. The perspective row entry
`0x537DC` owns1111 bytes at `0x537DC` and2174 at `0x53CC8`, with876 reachable
instructions. The149-byte initializer at `0x53C33` between them remains its
own reconstructed function. Coverage excludes that gap; the row is analyzed
only, with no C/native parity claim. See [the evidence](ghidra/windows_lisa_perspective_rows.md).

The schema upgrade preserves all existing IDs, hashes, result rows and
milestones. Range manifests bind addresses/sizes/content; stale routine hashes
invalidate results, and the staged gate checks exported ranges against SQLite.
The inventory now includes1,076 candidates:476 reconstructed and600 not yet
reconstructed. The pending count grows because this previously unlisted row
entry is now recorded. Inventory remains incomplete and includes runtime/unknown
routines; it is not a playability percentage.

Continue the real row renderer with floating-point/control and packed sampler
behavior, then parent/wrapper and dispatcher/bridges. Original compiler and
instruction/linked equality remain unknown. Native whole-game startup, menus,
presentation, input, audio and races remain open.

## Perspective gradients, 2026-10-29

The actual zero-argument x87 gradient helper at RVA `0x50F90` is reconstructed
in C89 (847 bytes,221 instructions). It reuses committed sorter backing and
retains wrapped integer lengths, ordered depth/UV publications, the binary64
reciprocal spill, extended intermediates and stale horizontal-edge scale fields.
DEV-007 covers the C/private-temporary representation. See
[the complete contract](ghidra/windows_lisa_perspective_gradients.md).

481 differential roots pass (41,698 ordered events, one write fault), plus481
native Windows pairs across12 precision/rounding modes.84 cases run the actual
sorter first. Zero-depth NaN bits, signed/wrapping extremes and persistent
state compare exactly. The provisional compiler requires extended long-double
support; original compiler, instruction/linked equality, unmasked FP trap timing
and private FP status remain unverified. Whole-game acceptance remains open.

The active inventory has476 reconstructed functions and599 not yet reconstructed
out of1,075 candidates. Inventory is incomplete and includes runtime/unknown
routines; counts are not a playability percentage. Next recover the real
perspective row renderer `0x537DC`, parent/wrapper `0x51470/516F0`, then the
complete dispatcher/bridges and scene/frame/game acceptance.

## Perspective triangle sorting, 2026-10-29

The real cdecl sort/copy helper for commands20/21 is reconstructed at
RVA `0x512E0` (388 bytes,106 instructions), with84-byte sorted/integer work
and the20-byte current perspective vertex. The original all-equal-Y index-zero
prefix/header reads and exact publication order are preserved under DEV-007.
No gradient/row/parent substitute is introduced. See
[the evidence and validation](ghidra/windows_lisa_perspective_sort.md).

Focused validation passes322 differential roots (17,608 ordered events,17
access faults) and324 native Windows pairs (19 access faults), including
permutations, ties, signed/fractional extremes and prefix/page faults. The
active inventory has475 reconstructed functions and600 not yet reconstructed
out of1,075 candidates; inventory remains incomplete and includes runtime and
unclassified routines. These counts do not measure whole-game completion.

Next reconstruct the actual perspective gradient `0x50F90`, row renderer
`0x537DC`, parent/wrapper `0x51470/516F0`, then the dispatcher and bridges.
Original compiler and instruction/linked equality remain unknown. Native
whole-game startup, menus, presentation, input, audio and races remain open.

## Flat and shaded triangle commands, 2026-10-29

Opcodes15/16 and their actual packed row renderer are reconstructed in C89
at RVAs `0x50693`, `0x52ECB` and `0x535AB` (4,531 original bytes). Typed six-byte
X accumulator aliases preserve overlapping WORD/DWORD access. Original split
edges, reciprocal index differences, stale zero-width shade steps, clipping,
carry-dependent shade output and flat store widths/order remain intact.
DEV-007 adapts private ESI and threaded return interfaces.

Focused checks pass494 differential roots per parent and54 row roots, with
11 access faults and one divide fault across the group. Native Windows passes
497/494/54 pairs with14 access faults and one divide fault, actual CRT/table
initialization and real children. See [the feature contract](ghidra/windows_lisa_basic_triangles.md).
This is component validation. Original compiler and raw/instruction/linked
matching remain unknown; native whole-game startup, menus, rendering/presentation,
input, audio and representative races remain open.

Next reconstruct perspective textured commands20/21 and their real dependencies,
then validate the complete dispatcher/bridges and scene/reset/loading/frame flow.

## Interpolated shade and lookup lines, 2026-10-29

Commands12/13 now have complete C89 bodies at RVAs `0x549A3`/`0x4F1FB`,
covering 6,592 original bytes and all40 computed paths. Each retains its own
clip/interpolation backing, signed shade-step division, partial-word wrapping
and palette or destination-lookup pixel order. Width-step B/C and existing
line-role tables are shared; quad state is not duplicated or overwritten.
DEV-007/DEV-009 record the private-interface and continuation representations.

Each routine passes 560 differential roots and 563 native pairs, including
integer/access faults and all six clipping entries. Native CRT/table setup,
real hub breakpoints and persistent family/neighbor state are checked. See
[the complete family contract](ghidra/windows_lisa_attribute_lines.md) for scope,
including out-of-table and compiler limits. This is component validation;
whole-game native startup, menus, presentation, input, audio and representative
races remain open, with no raw/instruction/linked match or original compiler proof.

Continue triangle commands15/16 and20/21, then the full dispatcher and bridges,
scene/reset/loading/frame integration, and native race acceptance.

## Flat palette line command, 2026-10-29

Opcode11 now has its complete 2,242-byte original command reconstructed as
C89 at RVA `0x51747`, including all20 computed continuation paths. It retains
the original clipping, inclusive increments, 16-bit divisions/counts and
ordered byte/WORD output stores. Existing width-step A and raster backing
are shared; typed input and semantic selectors are DEV-007/DEV-009 adaptations.

Focused validation passes 517 differential roots (54,313 ordered events,
nine access faults and two divide faults) and 518 native pairs (ten access
faults and two divide faults), with real CRT/table setup and hardware hub
observation. See [the full contract](ghidra/windows_lisa_flat_line.md).
This does not establish a playable game or instruction/linked equality.

Continue attribute lines12/13, triangle commands15/16 and20/21, then the
complete dispatcher/bridges and scene/reset/loading/frame integration.
Native whole-game startup, menus, presentation, input, audio and representative
races remain open, as do original compiler identity and toolchain fidelity.

## Transformed composited quad, 2026-10-29

Opcode 7 now has a complete C89 handler at RVA `0x55648` (631 original bytes).
It owns the authenticated 56-byte corner work and 64-byte temporary command,
uses signed fixed-point product extraction with wrapping words, preserves
publication/read order and calls the real composited triangle parent twice.
The original temporary opcode remains untouched. DEV-007 adapts the private
ESI input; original compiler and instruction/linked equality remain unknown.

Focused checks pass 104 differential roots with 67,216 ordered events and
12 memory faults, plus 106 native pairs with 14 faults. Native CRT/table
initialization and actual triangle children execute; caller workspace layout
is a fixture. See [the contract](ghidra/windows_lisa_quad.md) for exact scope.
Whole-game native startup, menus, rendering/presentation, input, audio and
representative races remain open. This is not a playable rebuilt game.

Continue real handlers 11/12/13/15/16/20/21, then the complete dispatcher and
both public bridges, scene/reset/loading/frame integration and native races.

## Dispatcher draft review and entry bridges, 2026-10-29

The two public32-byte entry bridges at RVAs0xC720 and0x38030 are now
independently authenticated and tracked as analysis only. Both pass one cdecl
context argument to the private ESI dispatcher and return its EAX status.
Ghidra's guessed fastcall signatures are not accepted as ABI evidence.
See [the entry evidence](ghidra/windows_lisa_dispatch.md).

The unfinished local dispatcher draft has been preserved in a disposable
review backup and removed from production wiring. It rejected eight valid
original opcodes and added unsupported success guards. It has no execution
proof and is not a rebuilt dispatcher. The committed shared context and all
verified handler bodies remain available. Continue the missing handler
closure, then validate the full kernel and both bridges. Whole-game native
startup, menus, rendering, input, audio and races remain open; original
compiler and instruction/linked equality remain unestablished.

## Shared raster context, 2026-10-29

Menu and race now use one checked 32-byte raster context at VA `0x00498730`,
including the actual shared framebuffer cell and original initialized bounds.
The menu write at `0x0049CA34` uses Lisa's existing right-clip backing. The
menu and race contracts exercise affected writers with modeled dispatcher
boundaries; this does not reconstruct or execute the dispatcher. See
[the dispatcher entry analysis](ghidra/windows_lisa_dispatch.md).

Next recover the remaining command handlers and compose the actual dispatcher,
then integrate scene initialization, frame presentation and native race flow.
The compiler is provisional; instruction/linked equality and whole-game native
startup, menus, rendering, input, audio and representative races remain open.

## Raster command dispatcher entry analysis, 2026-10-29

The private dispatcher at RVA `0x4F0E9` is now inventoried with an unknown
complete extent. Its authenticated entry, 23 table targets, context copies,
clip computations and command-list loop are documented in
[the dispatcher entry analysis](ghidra/windows_lisa_dispatch.md). This is
static analysis only, with no reconstructed dispatcher or runtime proof.

The later shared-context feature above resolves the duplicated context and clip
backing. Continue recovering handler contracts and the authentic dispatcher.
Original compiler identity and instruction/linked equality remain unresolved;
startup, presentation, input, audio and representative race acceptance remain
open and no playable rebuilt game is established.

## Threaded point-command reconstruction, 2026-10-25

The complete opcode1 palette point at RVA50630 (82bytes) and opcode2 lookup
point at53790 (76bytes) now have directly compiled Lisa C89 bodies. They retain
signed8.8 inclusive clipping in distinct49CA1C..28 storage, precise byte reads,
real row-table/frame addressing and palette/destination lookup rules. DEV-007
adapts private threaded inputs without inventing a blend or dispatcher. See
[the complete point contract](ghidra/windows_lisa_point_commands.md).

832 differential roots pass5,992 ordered data/state accesses and11 memory
faults;834 native original/C pairs pass13 real faults. Two hardware-only
cross-page Y reads expose a measured Unicorn2.1.4 protection gap. Native checks
use actual CRT/raster initialization and observe the authentic continuation
through hardware breakpoints, without code patches or assembly. Full100-suite
completion, fidelity/export and commit gates still apply. Original compiler and
instruction/linked equality remain unresolved.

Continue closing the remaining real command handlers and complete23-way kernel.
Before integration, unify existing menu-owned32-byte context cells498730..74C
(including active framebuffer498734) and the duplicated clip49CA34 alias; renew
affected menu/race/resource contracts. The authentic cdecl wrappers40C720 and
438030 both supply ESI to the kernel. Scene/reset/loading/frame integration and
all whole-game startup/menu/rendering/input/audio/race acceptance remain open.

## Destination-lookup triangle reconstruction, 2026-10-25

The complete opcode19 group now has C89 bodies in the existing Lisa owner:
parent RVA54604, row renderer547C8 and edge helpers548C0/54926, totaling904
original bytes. These transform existing destination pixels through the
original lookup pipeline. Typed DEV-007 interfaces share the actual viewport,
pitch and row-table state; signed ordering/ties, partial stores, clipping,
overflow-aware comparisons and original zero-count/divide faults are retained.
See [the complete dependency contract](ghidra/windows_lisa_lookup_triangle.md).

Focused checks pass288 original/C differential roots with3,675,282 ordered
accesses and288 native pairs, including seven memory faults and five integer
faults. Full320x200/640x480 contexts, real native CRT/table initialization and
actual child bodies are exercised. Shared99-suite completion, fidelity/export
and staged gates remain required. No instruction/linked equality or original
compiler identification is claimed.

Continue closing the authentic23-way command dispatcher and remaining handlers,
then connect reset/scene/graphics initialization and race loading/frame parents.
Whole-game startup, menus, rendering/presentation, input, audio and representative
native race acceptance remain open. There is no playable rebuilt game yet.

## Threaded viewport-clear reconstruction, 2026-10-25

The authentic raster command0 at RVA `0x54548` now has its complete187-byte
behavior in the existing Lisa module. It writes real viewport pixels through
original lookup/color rules,16-pixel blocks and byte tails; live counters and
zero-count overrun behavior are preserved. Existing rasterizer pitch is reused,
and original integer viewport cells remain distinct from copied clip bounds.
The private threaded interface uses DEV-007's disjoint typed cursor, with all
six normal outputs retained. See [the clear contract](ghidra/windows_lisa_clear_command.md).

Focused execution passes204 differential pairs with120,423 ordered events and
nine faults, plus205 native original/C pairs with ten real access violations.
Native validation observes the authentic continuation through a hardware
breakpoint on an owned worker; no original instruction patch or assembly shim.
Full320x200/640x480 clears, pixel alignment/tails, overlaps and original bugs
are covered. A measured Unicorn cross-page read gap has a separate native case.
Full shared verification, fidelity/export and commit gates still apply.

Next reconstruct the authentic23-way dispatcher and remaining command handlers,
then connect scene command reset/graphics initialization and race-loading/frame
parents. This is actual framebuffer reconstruction, with no claimed window
presentation or playable game. Whole-game startup, menus, rendering, input,
audio and representative native race acceptance remain open.

## Camera viewport projection reconstruction, 2026-10-25

The complete146-byte camera routine RVA `0x471E0` now has a direct C89 body
in the existing Lisa owner. It retains five projection/center stores, signed
width/height inputs, exact constant precision and operation order, signed64
truncation with low32 stores, and the captured camera-pointer behavior. Existing
camera storage and packing are shared. The actual original converter executes
in differential and native checks; no replacement converter is installed.
See [the camera contract](ghidra/windows_lisa_camera_viewport.md).

Focused verification passes3,648 differential cases (including24 pointer aliases
and72 fault prefixes) and3,552 paired native calls across twelve masked x87
precision/rounding combinations. Original compiler identity, instruction/linked
matching and full scene/graphics initialization remain unproven. Complete shared
verification, fidelity/export and staged gates still govern the separate commit.

Next reconstruct the command reset/dispatch and remaining graphics/scene setup
around RVA3E2A0, then race-loading/frame parents. These bounded camera results
leave startup, menus, rendering, input, audio and representative native races
open as whole-game acceptance requirements; there is no playable build yet.

## Native HUD resource backend validation, 2026-10-25

The HUD initializer RVA `0x1E990` and release RVA `0x20990` now pass paired
native execution through the real original/reconstructed sprite dispatch,
allocation, handle pool, image records and picture packing. Three sequential
layout cycles and six release calls compare all retained/untouched HUD cells,
normalized handle/free-list identities and every active image pixel row from
ten fixed-hash original pictures. The actual backend confirms one lost handle
per initialization, preserved as original behavior. Copies and a complete
experiment archive stay under `build/runtime/`; original assets are unchanged.
See [the native contract and provenance](ghidra/windows_hud_native.md).

This is a bounded native resource test: controlled source-pointer/dispatch and
mode prerequisites, actual original CRT heap bootstrap and real rebuilt CRT.
It does not execute a window, real file-loading/scene-init sequence, sprite
installer or rendering. DEV-010 and provisional toolchain limitations remain.
Shared completion registers this contract and must renew dependent evidence
before audit, synchronized exports and staged commit gates.

Next close the authentic race-loading, viewport/scene and frame dependencies,
then integrate native presentation and the remaining game systems. Startup,
menus, rendering, input, audio and representative races remain unfulfilled as
whole-game acceptance; this feature does not claim a playable rebuilt game.

## Windows HUD resource lifecycle reconstruction, 2026-10-25

The complete initializer RVA `0x1E990` (2574 bytes) and graphics cleanup
RVA `0x20990` (467 bytes) now have C89 bodies in the race owner. Initialization
submits98 requests and retains97 handles; release submits97 requests without
clearing the pointer globals. The original overwritten return is preserved.
Existing credit-icon and resource-picture storage is shared rather than copied.
Focused verification passes618 original/C roots, including12 init and24 release
roots and repeated cleanup. Graphics dispatch is a modeled request/return
boundary; actual allocation, packing, rendering and native lifecycle remain open.
See [the complete body contracts](ghidra/windows_race_hud_lifecycle.md).

This composition exposed an earlier selector-data error: actual scene-init
instructions populate24 entries, not the32 entries assumed by the old fixture.
The synthetic fourth row is removed. Actual execution of the155-byte original
fragment checks all24 values and an untouched32-byte tail. Selector1F3A0 and
initializer1E990 are ADAPTED under DEV-010 because the C table is still seeded
before runtime; original scene-init timing and out-of-window state are unproven.
The full scene initializer1B470 is not reconstructed or validated by this fragment.

Next close authentic race-loading/frame/scene dependencies and integrate the real
graphics resource backend. Startup, menus, rendering, input, audio and representative
native races remain the full acceptance requirements. Full shared verification,
freshness/export checks and staged gates are required before this feature's commit.

## Shared unit-random validation integration, 2026-10-25

The existing `Random_GetUnitFloat` contract at RVA `0x46180` is registered in
shared completion. It executes the real direct-C89 build, 355 original/C cases
and 32,768-value arithmetic sweep rather than relying on an earlier standalone
result. The production helper and its CRT/logging boundaries are unchanged.
The shared driver is a hashed input of other memory/font/file contracts, so
completion renews the affected evidence before fidelity/export and commit gates.
See [the contract and limits](ghidra/windows_random_unit_float.md).

Next recover the authentic HUD initializer at RVA `0x1E990` and its real resource
lifetime, then close race loading and frame/scene dependencies. A playable
native executable and all whole-game acceptance items remain unproven; these
validation changes do not narrow that objective.

## Windows resolution-dependent HUD asset reconstruction, 2026-10-25

`Race_RebuildHudAssets` at VA `0x0041F410` (RVA `0x1F410`, 1233-byte
FPO body) is called at four sites from `Input_ProcessRaceHotkeys` after accepted
graphics-resolution and screen-size changes. Its C89 body selects one of three
recovered source/table/pitch sets and submits the same 37 descriptor/handle
requests in order. Twelve original-versus-C trials across all three modes
passed with request, handle-slot and ABI parity. The verifier models the
graphics dispatcher as a request-capture boundary; allocation, the paired
initializer at RVA `0x1E990`, rendered output and native HUD behavior remain
unvalidated. See [the routine evidence and limits](ghidra/windows_race_rebuild_hud_assets.md).

Integration review strengthened each layout's contract with distinct handles,
null failures and mixed returns, checking the 23 retained return values and
untouched/ignored-return slots independently. The focused race suite passed 590
trials. The race contract is now registered in shared completion; the earlier
inherited run without that registration was interrupted and is not a pass.
The final registered suite and fidelity/export checks pass: 437 reconstructed
routines have fresh compilation/emulation records, with 62 bounded native
routine records. This feature's HUD behavior remains component emulation.
Ownership, tracking and workflow guards pass 9, 13 and 26 tests respectively.
Final roadmap edits require actual clipped-builder evidence renewal because
that contract includes these documents; staged gates and hooks still apply.

Next register the existing standalone unit-random contract in shared completion
(its 355 paired cases and 32,768-value arithmetic sweep were renewed separately
for this integration), then reconstruct the paired HUD initializer at RVA
`0x1E990`. Original-only observations across its three valid layouts issue 98
graphics requests with 97 retained handles, including an overwritten return;
this is evidence for recovery, not C/native validation. Complete race loading,
frame/scene orchestration and native whole-game acceptance remain required.

## Windows race standings reconstruction, 2026-10-25

`Race_RecalculateStandings` at VA `0x00440C90` (RVA `0x40C90`, 1066-byte FPO
body) has authenticated local bytes and bounded Ghidra callers from race input
and collision resolution. Production C89 in the race module reproduces progress
ordering, finished-racer time ordering and special-order overrides. Its focused
contract passed 96 standings cases as part of 578 differential race-suite
trials. See [the standings reconstruction evidence](ghidra/windows_race_recalculate_standings.md).

The partial Windows record view contains a four-byte-aligned binary64 at
`+0x3A4`, represented as two DWORDs so the C89 compiler does not alter its
offset. Wider meanings for the gate at `+0x378`, field lifecycle at `+0x3A0`,
the adjustment at `+0x608`, and several global initialization paths remain
open. The fallback table is verified as `[0,1,2,3,4,5,6,7]`. Do not use the
stale DOS `VehicleState` labels as Windows structure evidence. Native race
integration and full game behavior remain unvalidated.

## Windows screenshot-to-TGA helper, 2026-10-24

`Screenshot_SaveTGA` at VA `0x00446040` (RVA `0x46040`, 317-byte FPO body)
is reconstructed in a new direct `screenshot` module. It preserves the
`IGN%d.TGA` sequence, 18-byte TGA header, reversed 24-bit track palette,
indexed framebuffer copy, allocation/write sizes and pool/file call order.
Five original-versus-C Unicorn cases compare exact output and ABI effects,
including zero-area output and ignored file-write failures. Evidence:
[TGA routine and boundaries](ghidra/windows_screenshot_tga.md).

This does not exercise a native filesystem write, hotkey integration, or a
rebuilt game. The original compiler and linked instruction equality remain
unknown. Whole-game startup, menus, rendering, input, audio and representative
races through results/menu return remain open.

## Windows shared unit-random helper, 2026-10-24

The Ghidra helper `FUN_00446180` at RVA `0x46180` is reconstructed as
`Random_GetUnitFloat` in a new direct `random` module. The helper consumes one
CRT random result, applies the exact 14-bit mask and `1/16384` scale, and
preserves its diagnostic path. Differential validation covers 355 paired
calls, all 12 masked x87 precision/rounding modes at edge values, and an
independent sweep of all 32,768 legal CRT results. See
[provenance and boundaries](ghidra/windows_random_unit_float.md).

The RNG seed transition, native execution through game callers, and original
compiler/instruction equality remain open. This component does not validate
menus, startup or playable races.

## Windows race HUD layout selection, 2026-10-24

`Race_SelectHudLayout` at VA `0x0041F3A0` (RVA `0x1F3A0`, 107 bytes) is
reconstructed in the `race` module. It preserves the 32-way selector-table
lookup, compact/standard/wide coordinate pointer choice, layout index and
resolution-dependent HUD font index. The authentic scene initializer's table
and `6`/`7` writes were independently confirmed in Ghidra; its full scene
behavior remains outside this feature. See [HUD selector evidence and
limits](ghidra/windows_race_hud_layout.md).

This focused feature does not validate an integrated HUD frame or playable
race. The original compiler and linked instruction equality remain unknown.
Startup, menus, rendering, input, audio and representative races still need
native whole-game validation.

## Windows frame-delta timer reconstruction, 2026-10-24

`Timer_GetDeltaTime` at VA `0x00420C00` (RVA `0x20C00`, 263-byte FPO extent)
is reconstructed in the existing `platform` module. Its frame-rate accounting
state is platform-owned; pause and multiplayer state remain race-owned. The
implementation preserves the signed tick conversion, thresholded frame-rate
updates, paused multiplayer elapsed-time accounting, race-time write and
authentic binary64 cap constant. See [timer provenance and validation scope](ghidra/windows_timer_get_delta_time.md).

The focused platform verifier passes 2,291 original-versus-C differential
trials, including timer return and state parity. This is not a native paired
timer probe or a playable-game result. The original compiler and linked
instruction equality remain unknown. Startup, menus, rendering, input, audio
and representative races still require complete native Windows validation.
Continue from the authenticated race hotkey and game-state call chain; the
hotkey handler at RVA `0x20EB0` remains analysis-only, with unresolved
dependencies documented in [its evidence](ghidra/windows_input_process_race_hotkeys.md).

## Windows game state dispatcher analysis, 2026-10-24

The active Ghidra program identifies `Game_StateDispatcher` at VA `0x004172B0`
(RVA `0x172B0`); the local authenticated PE contains the complete FPO extent
`0xA68` bytes (2664), digest
`cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614997f2`, and FPO
record `(2664, 28, 0, 5136)`. Its caller is `App_FrameTick` at `0x00412230`.
Ghidra xrefs show dispatcher calls to `Race_DrawPauseMenu` at `0x00417C1B` and
`0x00417C6D`, to `Race_DrawConfirmDialog` at three sites, and to
`Input_ProcessRaceHotkeys` at two sites. Intro/menu/load/race state fields are
partly named and address-backed. See [dispatcher evidence and limits](ghidra/windows_game_state_dispatcher.md).

This is an analysis record only: no Windows body has replaced the DOS-derived
`Game_StateDispatcher` in `decomp/src/main.c`, no dispatcher test contract exists,
and no full game binary is produced. A `game_state` module now declares the
intended direct owner before reconstruction. The next bounded implementation
candidate is `Input_ProcessRaceHotkeys` at VA `0x00420EB0` (RVA `0x20EB0`),
which owns pause selection/input transitions but has nontrivial audio, display,
race and menu-state dependencies to recover before implementation. Nine of its
fourteen direct call targets now have independent reconstructed component
contracts, including the screenshot serializer, random helper and audio path.
Three game callees remain unidentified (`0x1F410`, `0x3DEA0`, `0x3E2A0` RVA);
standings at `0x40C90` is analyzed but not implemented, and
the handler's race/menu global layouts remain unresolved. See the synchronized
[hotkey dependency map](ghidra/windows_input_process_race_hotkeys.md). Do not
promote the handler past analysis until those ownership and caller boundaries
are recovered.

## In-race pause menu renderer, 2026-10-24

`Race_DrawPauseMenu` at VA `0x004383B0` (RVA `0x383B0`, 1228 bytes,
FPO `1228/7/0/5139`, cdecl) is reconstructed in the race module. It draws the
localized four-option pause overlay, restart availability state, CD-track text,
championship credit sprites and shaded 320x100 composite using the original
menu/font/graphics interfaces. Thirty randomized original-versus-C Unicorn
trials passed with byte-for-byte backbuffer equality and checked call/state/ABI
parity. See [routine provenance and contract](ghidra/windows_race_draw_pause_menu.md).

The full active workflow completed for this feature at snapshot
`0e2e2ff3a2d1135ec0976d5f64cb15c8094c0ead17a40fa2b24cfc0ca588321f` with 431
fresh compilation and differential-emulation records and 62 bounded native
component records. Those native records concern scoped dependencies and do not
show the pause menu running in a rebuilt game. Startup, menu navigation/rendering,
input, audio and representative races in a playable native reconstruction remain
unverified; the original compiler and linked instruction equality are unknown.

Next recover and validate the pause-state/input caller chain, then connect the
verified renderer and existing menu/frame/scene dependencies to a real Windows
executable. Preserve the original menu and graphics paths; component differential
parity is not native whole-game parity.

## Lisa edge helper analysis, 2026-10-20

Seven previously absent helpers at RVAs0x24E000,0x24E200,0x24E240,0x24E470,
0x24E4E0,0x24E790 and0x24EA00 now have independently fingerprinted complete
reachable bodies, bounded call relationships, state layouts and ABI contracts.
The helpers are file-backed in the PE `code` section, which lacks the execute
flag; static evidence does not establish whether startup changes its protection.
The left-edge emitter at0x24E470 is reconstructed and passes170 differential
and50 native component comparisons, including a paired page-crossing fault.
Packet emitter0x24E4E0 is reconstructed and passes197 differential cases,
including two live state aliases and an ordered partial-write fault; native
packet execution remains unvalidated. Edge-step initializers0x24E790/0x24EA00
pass195/193 differential cases respectively, including state-aliasing edges
and signed divide-overflow prefixes; neither has a native paired probe. No
whole-game execution result is claimed. See
[Lisa geometry-to-span evidence](ghidra/windows_lisa_edge_geometry.md).

Gradient initialization0x24E000 is now reconstructed in the production Lisa
module and passes322 comparisons over the authentic176-byte raster state,
ordered writes, and division faults; it has no paired native probe. Textured
builder0x24E200 is also reconstructed and passes197 differential cases over
workspace/state writes, faults and aliases, with no paired native probe. Left-
only builder0x24E240 is reconstructed and passes197 differential cases over
ordered headers, integer-X output, aliases, faults and guard behavior; it has
no paired native probe. The right-boundary clip leaf RVA0x24E74B is reconstructed
and passes275 differential cases, including a partial-write access fault; its
viewport-bound initialization and caller remain unreconstructed, and it has no
paired native probe. The viewport clipper RVA0x24E530 now passes308 differential
cases over edges, bounds, gradients, continuation state and ordered writes,
including65 matched divide/interrupt exits; it has no paired native probe.
Clipped textured wrapper RVA0x24E270 is now reconstructed in the Lisa owner. Its
311-case full-body Unicorn differential covers early rejection, clipping,
continuation emission, state/workspace aliases and34 matched faults (32 divide,
2 interrupt-hook exits); the wrapper has no paired native probe. Next
authenticate the clipped-left sibling at RVA0x24E380 before reconstructing the
geometry parents and complete scene traversal. Native startup/menu/render/
input/audio/race acceptance, original compiler identity and linked instruction
equality remain open.

## Native composited-span reconstruction, 2026-10-20

The complete232-byte Windows body at RVA0x558C0 is reconstructed in direct C89,
sharing the opaque leaf's authentic packet/cursor/sampler state and adding only
its caller-supplied lookup pointer4BA580. No alpha/lighting formula is invented.
Pipelined right-to-left destination/texture/table reads and delayed byte stores,
wrapped width/count/fraction behavior and DH counter output are retained.

Actual focused execution passes539 comparisons,72 overlaps,5 faults,2 persistent
followups and103,096 exact ordered external-memory events. Actual native Win32
execution passes260 original/C pairs,32 overlaps and3 independently asserted
access violations, using real relocated code and the own-thread context harness.
The existing opaque sibling still passes512 differential and252 native span/
251 dispatcher pairs. New shared-host compositor mode never calls the opaque
initializer. Original assets and unrelated source remain preserved. See
[provenance, contract and limitations](ghidra/windows_lisa_composited_spans.md).

Full368-routine renewal, fidelity audit/export/check and affected-RVA result
checks pass at snapshot
`1fdb2578a3733682248cb6d56a5646619eaa3db5e39117d6d62d873056631664`, with368 fresh compilation/emulation and61 bounded native routine
records. Nine ownership,13 tracking and3 independent-PE guards pass; final
staged gates and tracked hooks apply to the separate commit.
Geometry-to-span helper analysis is summarized at the top of this plan. The
three complete geometry parent routines at RVAs0x4FF60,0x52050 and0x52800 are
still absent from the FPO inventory and require independent extent, ABI, state
and dependency recovery before implementation. Original compiler/linked
instruction matching and whole-game startup, menus, rendering, input, audio and
representative races remain unproven.


## Native opaque-span reconstruction, 2026-10-20

The complete Windows body at RVA0x559A8 now has direct C89 source in Lisa,
with verified12-byte packets and explicit private cursor inputs/outputs.
Initializer0x52770 installs semantic internal continuations consumed by the
complete body, replacing unusable literal original-image addresses (DEV-009).
The table shape and four untouched gap words remain authentic. Original
wrapping/carry, grouped writes, last-row prefetch and zero-table fault remain.
Original compiler/source filename and raw/linked instruction equality are open.

Actual focused execution passes512 original/C comparisons,48 overlap cases,
4 faults,2 persistent followups and36,166 ordered external-memory events.
Actual native Win32 execution passes252 paired span cases,24 overlaps and3
access violations, plus251 actual initialized-dispatch pairs. Native own-thread
contexts supply the real original register ABI without assembly; complete
buffer bytes and six normal-return outputs agree. PE and rebuilt DLL relocation
are exercised. Allocation guard1 is a declared boundary; parent geometry and
whole-scene/window/game behavior are not certified. See
[complete evidence and supported commands](ghidra/windows_lisa_opaque_spans.md).

The full367-routine workflow and final focused/native evidence renewal pass.
Fidelity audit/export/check and affected-RVA result checks pass at snapshot
`eb9041f4760c4c57d6027a4fb30f47bb3d7bc87eab8087e5c6659fd04d14a6b0`, with367 fresh compilation/emulation and60 bounded native routine
records. Nine ownership,13 tracking and3 independent-PE guards pass. Staged
checks and tracked hooks apply to the separate commit. Existing newer menu/FP/
audio/input work and all original assets are retained.

Next authenticate complete parents at preliminary RVAs0x52050/0x52800 and their
actual edge generator call at0x24E200, then close real scene traversal/opcode
consumers and menu/frame dependencies. These entries are absent from the active
FPO inventory; do not infer their extents or names from adjacent labels.
After the real dependency closure links, validate the native executable with
actual CRT constructors and original assets. Startup, original menus, rendered
menu/race frames, controls/focus, music/effects and representative races through
finish/results/menu return all remain required whole-game acceptance.

Earlier dated entries are historical; the literal-address defect described
below is superseded by this actual consumer and its native tests.

## Rasterizer control repair and current integration, 2026-10-20

The primary checkout includes newer menu features through `906b9eb`, with366
reconstructed routines. Those commits and their source are retained. Review of
rasterizer implementation `8e38620` reproduced a nondefault-CW mismatch: input
077f saved037f and selected007f instead of saving077f/selecting047f. DEV-008
now uses real CRT control87 queries/precision changes and canonical raw encoding;
DEV-007 records private C interfaces and explicit wrapping for three width leaves.
Affected RVAs:0x53C33,0x4F070,0x3E6A0,0x51730,0x5498C,0x4F1E4,
and retained banner0x5B4F0 (module-level declaration gate; one actual emulation root).

Actual focused emulation covers12 canonical masked precision/rounding modes
through the perspective body and both initializer roots; width/dimension cases
include signed extremes. Actual paired native execution through original cdecl
wrapper402BE0 and the rebuilt initializer compares all six FP fields byte-for-byte
and preserved caller control mode in12 cases. Existing native lifecycle36 init,
36 grid and72 cleanup pairs remain covered. Shared helper-call validation now
requires three ordered control87 calls. The full366-routine workflow passes. After the ownership declaration changed
renderer evidence inputs,20 affected real contracts renewed151 records. Final
fidelity audit/export/check and affected-RVA result checks pass at snapshot
`bc585702e86fc051d907d74caf43be22547ddc73fb88a3187a3dd9faae99653f`, with366 fresh compilation/emulation records and58 bounded native
routine records. Nine ownership,13 tracking and3 independent-PE guards pass.
Final staged checks and tracked commit hooks are required.

The current rasterizer dispatch table still holds literal original-image code
addresses. This is a concrete native integration defect, independent of passing
FP state tests. Native whole-game startup, menus, rendering, input, audio and
representative races all remain open. Original compiler/production ABI bridge,
complete CRT integration and instruction equality remain unresolved.

Priority queue after this repair:
1. Authenticate and reconstruct the complete opaque textured-span body at
   preliminary RVA0x559A8 with its eight internal continuations and16 direct
   callers, then replace dispatch literals with real C operations. Retain packed
   fraction carry, grouped store/access order and actual register outputs.
2. Connect verified menu/frame/scene dependencies into a real executable and
   recover any missing consumers, preserving original widgets and pipelines.
3. Integrate verified CRT floating/stream/game constructors and native platform,
   input, audio and asset initialization; no success-returning substitutes.
4. Execute and document original/rebuilt startup, menu navigation and representative
   races including rendering, controls, audio, finish/results and menu return.

See [the detailed correction and limits](ghidra/windows_rasterizer_initialization.md).
Earlier dated entries retain their historical validation scope.

## Rasterizer startup dependency analysis, 2026-10-19

Authenticated the register-ABI initializer at RVA0x4F070 and its nine callbacks,
plus the duplicate cdecl bridge0x3E6A0. Seven absent non-FPO candidates are now
explicitly inventoried from complete CFGs, relocated table entries and callers.
All eleven are analyzed game routines with evidence/ABI and no custom source or
new execution results. Ghidra's Audio_LoadAssets label for0x3E6A0 is contradicted
by its actual rasterizer wrapper instructions. See the
[rasterizer initialization contract](ghidra/windows_rasterizer_initialization.md).

Analysis-only completion, fidelity audit and export/check pass in the actual
primary checkout at snapshot `aced4c21810d9711b504f2aa0eef6313a2586c2b36836b146f5edf74d2b11a6e`. Existing331 compilation/emulation and57
bounded native records remain current; they do not validate these new contracts.
The isolated checkout's transferred primary result records fail its local
artifact freshness check; its attempted analysis completion was not accepted.
No stale records were promoted or copied to bypass that check. Integration uses
explicit eleven-record metadata updates against the current primary database.

Next implement this complete callback closure with reviewed state ownership,
private register-interface adaptation, original allocation failure behavior,
relocation-derived address encoding and x87 precision/rounding preservation.
Internal code-label consumer interfaces still require recovery. Playable game
startup/menu/render/input/audio/representative race acceptance remains open.

## Primary-checkout lifecycle validation refresh, 2026-10-19

Feature `a389606` is integrated into the primary checkout. Its actual local full
workflow passes at snapshot
`c3d5c384ac1314bb016f8fa31be8246578ee9f787c83245b4ba38c42eaa08e14`.
All331 reconstructed routines have fresh passing compilation and differential
emulation records;57 routines have bounded native component records. These are
locally regenerated artifacts, not copied worktree results. Affected RVAs are
0x468D0,0x46C30,0x46CA0,0x5B4F0 and0x3B10. No source or original asset changes.

Next recover rasterizer initializer0x4F070 and its nine real callbacks, including
register-interface adaptation, shared allocations, table state and x87 control.
The native executable/startup/menu/render/input/audio/race acceptance remains
open. Original compiler, complete ABI bridge and instruction equality remain
unresolved. Earlier snapshots below retain their original worktree scope.

## Windows scene-storage lifecycle reconstruction, 2026-10-19

The isolated `codex/windows-menu-lifecycle` feature replaces the superseded DOS
Lisa implementation in place with the complete direct C89 Windows lifecycle at
RVAs0x468D0/0x46C30/0x46CA0 and retained banner0x5B4F0. Typed camera/ownership/
spatial state is recovered independently; unclassified settings/object payload
remain opaque. The verified menu camera field is named screen_center_x at the
same offset under Menu_InitDisplayMode0x3B10. No original asset is changed.

Actual focused coverage is175 initializer,186 cleanup,38 spatial and one banner
root comparisons with explicit CRT models. Actual native execution adds36 init,
36 grid and72 cleanup pairs across12 masked x87 modes, executing the original
CRT heap and rebuilt system CRT. Complete sine/camera bytes, zeroed arenas,
verified allocated-object graph identities and sentinels/cleanup are checked.
There is no native banner/stdio, scene renderer or game acceptance claim.

Full renewal and final focused/native evidence renewal, fidelity audit and
export/check pass at snapshot
`9cfb6b2d2a73fb1c51e588baef24b0b22063426fdd934daf23de31b78c2ca146`, with331 fresh compilation/emulation
routines and57 bounded native records. The banner raw-byte result is different;
original compiler/flags/packing directive and instruction equality remain
unestablished. Nine ownership,13 tracking and3 independent-PE guards pass.
Menu suite1,958 comparisons now record actual per-routine counts (6 display-mode
roots). Staged policy gates and tracked hooks apply to the separate commit.
See [lifecycle evidence](ghidra/windows_lisa_lifecycle.md).

Next reconstruct the actual menu/frame/renderer closure. Preliminary instruction
inspection identifies register-ABI rasterizer initialization at0x4F070, missing
from the FPO-seeded inventory; its complete extent/callback ownership must be
independently authenticated before adding it. Source C must adapt verified
private register interfaces without handwritten assembly or invented success.
A playable executable and native startup/menus/render/input/audio/races remain
required. Earlier dated entries below are historical.

## Startup dependency integration, 2026-10-19

Main checkout now retains triangle feature `0545724` and all 328 reconstructed
routines, with fresh compilation/emulation and 54 bounded native records. Verified
CRT analysis from `b0e0565` was applied by two explicit metadata updates, preserving
the newer store and every existing result. RVAs `0x69570` and `0x6A6A0` remain
analyzed CRT with no custom source or execution result. Analysis-only completion,
fidelity audit and export/check pass at snapshot
`9fcb1ec9591d035960e0d56c6a2681078021e9cb137b3b9dad95fdb962a7071d`.

[The initializer contract](ghidra/windows_crt_startup.md) establishes floating
setup, stream initialization and menu-model construction before WinMain. The
original compiler and production runtime bridge are unresolved. Next reconstruct
the actual menu/frame/scene lifecycle and link a real executable. Native startup,
menus, rendering, input, audio and representative races remain unverified at the
whole-game level. Staged gates and tracked hooks apply to this integration commit.


## Triangle lightmap setup validation, 2026-10-19

The inherited unfinished routine at RVA `0x650B0` now has verified direct C89
source, typed mesh/vertex layout and exact output checks. The draft's1e-4 quad
tolerance concealed a one-bit difference. Explicit original float spills and
unspilled x87 values, plus compiler settings that prohibit reassociation and
reciprocal transforms, resolve the observed differences. Actual focused recording
passes960 exact triangle/quad comparisons in12 masked x87 precision/round modes,
including zero, collinear, repeated, tiny and large triangles. Existing17 math
helper contracts retain their documented numeric tolerances. No native rendered
triangle or playable game is certified. Full renewal and final focused evidence
renewal, fidelity audit and export/check pass at snapshot
`e028f092e93d21445c75ae7ce08e633be6c4a638f490dacbd95561d2d02d4154`, with 328 fresh compilation/emulation
routines and 54 bounded native records. Staged policy gates and tracked hooks
apply to the feature commit; see [evidence](ghidra/windows_math3d_triangle_setup.md).

The baseline before this feature has327 reconstructed routines. Separate CRT initializer
analysis is underway in the isolated checkout; do not overwrite this store with
an older database during integration. Real executable startup/runtime wiring,
frame/menu orchestration and native whole-game acceptance remain open. Earlier
dated entries below are historical and must not be read as current priorities.


## WinMM joystick startup reconstruction, 2026-10-16

RVA `0x596A0` is joystick capability/scale initialization, not the inherited sound
label. A dedicated direct C89 [joystick module](ghidra/windows_joystick.md) now
implements it and owns the migrated no-op cleanup at `0x59D30`. Game resource
initialization/cleanup call the correctly named entries. The original two device
success paths have distinct ordered capability reads/stores, retained in source.

Focused verification passes960 initializer and80 cleanup comparisons with48
persistent followups, exact state/access/call traces and12 masked x87 control
modes. Native checks pass24 real WinMM initialization pairs (this host has no
attached devices),336 separate controlled-API native x87 pairs, and360 cleanup
pairs. Hardware-success/polling and whole-game input acceptance remain open.
Platform lifecycle tests retain2,220 comparisons; five CD routines have precise
27/30/40/30/30 counts. Shared imports/cache/provenance and fixture guards include
the joystick module. Full final-input renewal, fidelity audit and exports pass at
snapshot `12896dd5ddf9169f99dc5be63f3828203beefa4f89065173e302a5c33cbd9c7b`,
with241 fresh compilation/emulation routines and 54 bounded native results.
The separate feature commit requires the staged gate and tracked hooks.
Original compiler identity, instruction
equality, unmasked FP/FPSW behavior, real frame/audio/CRT integration and all native
whole-game acceptance items remain open.

## Primary checkout validation after startup integration

Main checkout `C:/Stuff/Proyects/RacingDynamite` now contains commit `d071a82`.
Its actual local DLLs, native probes and result artifacts have been regenerated
and validated; no copied isolated artifacts are used as a substitute. Final
metadata/export snapshot is `7820ba0be0952380dca2b90605b13407c6534b5da0e348e7d0affac8256e5fc5`, with240 fresh
compilation/emulation routines and52 bounded native results. Reviewed RVAs are
`0x120A0`, `0x18130`, `0x18500`, `0x56180` and `0x17EA0`. Direct coverage remains
114 WinMain cases including24 alternate bases,8 native GUID prefix pairs,531
resource cases,270 display-mode cases,510 font initializer cases plus20 lifecycle
followups, and4 resource-orchestration cases. Audit/export/check pass; final
staged provenance and tracked hooks are required for the renewal commit.

Next reconstruct WinMM joystick setup at `0x596A0` and correct the inherited
sound label, then close actual frame, DirectSound and CRT initializer dependencies.
A DirectSoundCreate import thunk at VA `0x004787A2` has a verified call at
VA `0x004679E2` inside candidate `0x67920`; this is a preliminary lead, not a
reconstructed audio driver. Joystick state/capability layout and API evidence are
being recovered separately. Original compiler/instruction equality and all native
whole-game acceptance items remain open. Older dated notes below are historical.

## Startup integration from the newer primary inventory, 2026-10-16

Integration branch `codex/windows-startup-integration` now starts at main-checkout
commit `e21728a`, retaining all240 reconstructed records and the completed file
rename feature. It combines startup work from `f67d8bb` and `81cbfa4` without
replacing the newer database. One direct `Game_InitFonts` implementation now
resides in resources.c, retaining the primary public name; the obsolete DOS
loader and duplicate asset globals are removed. Shared, platform, and font-chain
builds link the resource module with explicit dependency boundaries.

Reviewed RVAs are `0x120A0`, `0x18130`, `0x18500`, `0x56180` and the resource
orchestrator dependency `0x17EA0`. Resolution mode is captured once, matching the
original load. Platform results count each routine's actual root comparisons;
resource coverage adds the stronger531-case caller/real dependency-chain contract.
Success/no-op harness dependencies are changed to nonreturning interception
boundaries. Unimplemented frame and sound initialization are still open game
requirements and cannot be used as successful native implementations.

An alternate-base probe exposed an inherited optimization bug: PE constructors
reused mutable instances and mapped bytes stayed cached after relocation.
Removing those global PE/mapping caches restores independent parsing/relocation.
Synthetic PE tests reproduce two failures before the fix and all three pass
afterwards. A real native probe passes eight paired WinMain registration-failure
calls with the rebuilt DLL relocated to `0x72070000`; this is supplemental focused
evidence, not a full final-input result or native game startup. Full registered renewal and fidelity/export checks pass for all240 reconstructed
routines, with52 bounded native results. Final metadata/export snapshot is
`84e4a256f7eb21b7a4b1a713740f79279be406a29e27a04c0ff1dc258b861ff6` (the completed verifier handoff before notes
was `69208407688d69a7`). Specific reviewed results are114 WinMain
comparisons including24 alternate-base cases,8 native GUID prefix pairs,531
resource comparisons,270 resolution comparisons,510 font initializer comparisons
plus20 persistent lifecycle followups, and4 resource-orchestrator comparisons.
The staged provenance gate and tracked-hook integration commit remain required.
This current validation state supersedes historical isolated status notes below. Original compiler identity, instruction
equality, diagnostic storage extent, CRT initializer integration and every native
whole-game acceptance item remain open.

Additional binary review identifies legacy `Audio_InitSound` harness target
VA `0x004596A0` as WinMM joystick capability/scale initialization, not sound. Its
authenticated import is joyGetDevCapsA at IAT VA `0x0064C464`; devices0/1 share a
404-byte capability buffer. The initializer remains a modeled boundary until a
separate input-owned feature corrects the name and reconstructs its behavior.
Do not treat that boundary as recovered sound. Actual frame/audio/CRT initializer
closure and original assets in native execution remain required.


## Integration takeover, 2026-10-16

The user explicitly transferred current-checkout integration ownership to this
chat and confirmed no other writer is active. HEAD at takeover was `6e666ec`.
Pending File_Rename source/header and SQLite state are preserved by a transactional
backup under `build/workflow/integration-takeover-20261016`. Its inherited
reconstructed record lacked a body/evidence/result; authenticated RVA `0x57680`
now has a C89 implementation and575 focused original/C comparisons, with CRT
rename modeled. Full renewal/audit/export/check passes at snapshot
`644f9e73a95f`:240 routines have fresh compilation/emulation and51 have bounded
native evidence. This wrapper has no native result. The separate commit requires
the staged provenance gate and tracked hooks. Unchanged File_GetStreamSize
(`0x575F0`) is included because its scanned declaration context changed; its310
comparisons remain current. All9 ownership and13 tracking guards pass after
repairing the inherited color-module fixture.

Isolated startup commits `f67d8bb` (relocatable application GUID) and `81cbfa4`
(system resource module, 531 comparisons including27 real dependency-chain cases)
await integration with newer main-checkout startup/menu work. Isolated snapshot
`15a8e4486eea` has192 compilation/emulation and52 bounded native records; those
counts do not describe this checkout. Retain this checkout's newer inventory and
resolve one resource owner/implementation, then renew actual final inputs. Review
the zero-allocator's DWORD/trailing-byte write order beyond its intercepted memset
contract. All native whole-game acceptance items and original toolchain identity
remain open.


## Diagnostic logging integration review (2026-10-15)

[Logging evidence](ghidra/windows_log.md), RVAs `0x5B550/0x5B590/0x5B5C0`,
repairs the pending direct C89 module and its case accounting. Focused original/C
checks pass 16 initializer, 4 shutdown and 283 variadic logging calls, with exact
flag values, captured/live stream behavior and ordered effects. Formatting and
I/O remain explicit CRT models; no native logging or game claim. Shared-builder
provenance now includes audio/menu/log source and headers; 13 tracking tests pass.
Full renewal/audit/export/commit pending. HEAD `7a1687b` already contains newer
startup, lifecycle, resource, CD audio and menu work; older next-step notes below
are historical, not a current completion ledger. Continue full transformed-sprite
access fidelity and real startup/menu dependency closure after this feature.

See the [playable acceptance roadmap](windows_playable_roadmap.md) for remaining
whole-game milestones and explicit toolchain/fidelity limits.

## Sprite submission adapter reconstruction (2026-10-14)

[Submission evidence](ghidra/windows_sprite_submit.md), RVA `0x57370`, reconstructs
`Gfx_SubmitSpriteRequest` in `decomp/src/renderer.c`. Resolves the former adapter
analysis blocker by connecting descriptor lookup (`0x612E0`) and packet preparation
to `Gfx_RasterizeSpritePacket` (`0x65BB5`) via the documented `DEV-007` typed C interface.
264 differential trials pass (168 exhaustive lookup permutations with post-lookup perturbation
hooks, 32 transformed sprite delegations, and 64 valid full-pipeline blits with byte-for-byte
framebuffer pixel matching).
Next in sprite pipeline: `0x57250` (`Gfx_SpriteDrawListNative`), then remaining triangle rasterizers
and native startup/menus/input/audio/race validation.

## Sprite packet integration review (2026-10-14)

[Packet evidence](ghidra/windows_sprite_packet.md), RVA `0x65BB5`, repairs the
pending scalar draft using authenticated source-offset bits, signed dimensions,
clipping exits and descending pipelined pixel writes in production C89.
Focused 352 comparisons pass, including eight real faults and ordered reads,
stores and overlapping source/frame buffers. Full workflow and commit pending.
Transformed delegation remains an explicit test boundary; next close the complete
packet-to-triangle path and native sprite frames, then native startup/menu/input/
audio/races. Original compiler identity and playable game remain unresolved.
Astra owns shared harness/SQLite/exports integration by user-authorized coordination;
Sol released mutation ownership. Preserve unrelated work and original assets.

## Complete ordinary/clipped triangle parents (2026-10-14)

[Parent evidence](ghidra/windows_triangle_parents.md), RVAs0x5CA50/0x5D170,
closes real renderer helpers and borrowed verified workspace storage in C89.
Focused1,139 comparisons/530followups/9faults pass; all earlier312ordinary and
60clipped fixtures retained. Native48paired parent calls match complete frame,
edge and shared-state bytes using real configure/clip helpers. Loader/NX and
caller-owned workspace boundaries remain explicit. Full122renewal/audit/exports
pass at snapshot `c0ae71a8e923`, with51scopednative records and48guardtests.
LF/index gates/hooks follow.
Next realsprite/workspace/startup integration and nativegame menus/input/audio/
races; original compiler remains unresolved and playablegoal stays active.

## Direct viewport and state routines (2026-10-14)

[Viewport evidence](ghidra/windows_viewport_setters.md), six RVAs0x56F40/50/60,
0x57020,0x57110/70, closes real sprite configuration and triangle viewport writes.
Production is directly compiled renderer C89; shared harness links real module
and removes duplicate viewport backing. Focused2,448 comparisons pass, including
14pointer faults and1,792followups; strict shared call-identity audit passes.
Paired native viewport448calls compare records/all16state objects.
Full120 renewal/audit/exports pass at snapshot `d76b20a59751`, with49 scoped
native records and48 guardtests. LF/index gates/hooks follow. Gradient commit `a1b6590` passed full114 renewal at
snapshot `168c99a0c897`; older pending text is corrected. Continue nativeviewport,
wholetriangle/directworkspace/sprite integration; playablegame/toolchain stay open.

## Triangle gradients and correction tables (2026-10-13)

[Gradient evidence](ghidra/windows_triangle_gradients.md), RVA0x24EA80,
reconstructs complete runtime-free C89 gradients and correction table output.
Verified48byte vertex and32byte scratch backings close real edge dependencies.
Focused2,260 differential calls pass, with516 actualdividefaults and872followups.
Full renewal/snapshot/gates pending; no nativegradient/game claim. Continue
wholetriangle parents, realviewport setters, directworkspace migration and
nativeframes. Original toolchain and playablegame validation remain open.

## Ordinary edge wrappers (2026-10-13)

[Ordinary edge evidence](ghidra/windows_ordinary_edges.md), RVAs0x24EC00/0x24EC40,
closes actual initializer/emitter dependencies in readable production C89.
Focused1,282 differential calls pass, with422 actual faults,568 packet/output
aliases and430 persistent followups. Full113 renewal/audit/exports pass at
snapshot `3e7c31572473`; all48 guard tests pass. LF/index gates/hooks follow.
Next reconstruct authenticated gradients, then complete triangle/sprite/native
frames. Native game validation and original toolchain remain unresolved.

## Clipped edge wrappers (2026-10-13)

[Wrapper evidence](ghidra/windows_edge_wrappers.md), RVAs 0x24EFA0/0x24F0C0,
closes real splitter/initializer/clamp/emitter dependencies in direct C89 renderer.
JE-only zero checks preserve negative headers and mandatory first records.
Focused 1,284 differential calls include 420 faults, 568 packet/output aliases
and 432 persistent followups. Full111 renewal/audit/exports pass at snapshot
`bdf9392387ee`; all48 guard tests pass. LF/index gates/hooks follow. No native
wrapper/game proof is claimed. Continue ordinary wrappers, gradients and complete
triangle/sprite/native frames; original toolchain and playable game remain open.

## Full edge splitter and viewport backing (2026-10-13)

[Splitter evidence](ghidra/windows_edge_splitter.md), RVA0x24F270, reconstructs
complete top/bottom/right clipping and split effects in direct C89 renderer.
Verified36byte viewport and20byte saved-end state replace isolated right backing.
Runtime-free unsigned division/high products retain authentic faults, ordered
reloads and the live second-right/special-quotient path. Focused858 differential
calls, 177 faults, 340 aliases and340 followups pass; clamp1028 stillpasses.
Full109 renewal/audit/exports pass at snapshot `721d387ecc1d`, with43existing
scoped native records; LF/index gates/hooks follow. No new native splitter/parent proof. Nextclose actual clipped-edge wrapper dependencies, then
gradients/wholetriangle/sprite/nativeframes. Toolchain and playable startup/menu/
input/audio/representative races remainunresolved; persistentgoal staysactive.

## Runtime-free edge increments and first samples (2026-10-13)

[Step evidence](ghidra/windows_edge_steps.md), RVA 0x24F4D0, reconstructs
the complete initializer and verified32byte shared state in direct C89 renderer.
Paired-word arithmetic removes missing wide-runtime callees while preserving
original peculiar numerators, dy65/dy3 adjustments and actual IDIV faults.
Focused1,314 differential calls, 740 faults, 605 aliases and 287 followups pass;
416 emitter comparisons and existing span/slope native checks pass separately.
Full108 renewal/audit/exports pass at snapshot `0bfc0061763a`, with 43 existing
scoped native records; LF/index gates/hooks follow. No new native initializer/
parent proof is claimed. Continue actual clipped-edge splitter/wrappers
and gradients/triangle/sprite integration; original toolchain and playable game
startup/menu/render/input/audio/race validation remain open.

## Right-endpoint edge clamp (2026-10-13)

[Clamp evidence](ghidra/windows_edge_clamp.md), RVA 0x24F489, reconstructs
the real mutable-packet clamp in direct C89 renderer.c. DEV-007 adapts ESI
to an explicit pointer; unsigned halfword products retain signed product bits
without 64bit types/runtime helpers. Exact initial guard access order and live
V-gradient/right reloads are preserved. Focused 1,028 differential calls,
512 followups, 40 diagnostic mutations and four faults pass. Full107 renewal/
audit/exports pass at snapshot `4d01660de828`, with 43 existing scoped native
records; LF/index gates/hooks follow. No new native clamp/parent proof is claimed. Continue real edge setup/gradient/clipping dependencies and
resolve wide division lowering; original toolchain/playable game remain open.

## Native cdecl triangle-edge slope (2026-10-13)

[Slope evidence](ghidra/windows_triangle_slope.md), RVA 0x5D7A0, reconstructs
the real four-word cdecl helper in the direct C89 renderer. Wrapped numerator/
denominator arithmetic, signed quotient and equal-Y sentinels remain authentic.
Focused 1,025 differential cases include a real original/C IDIV exception;
84 paired native normal calls pass. Full106 renewal/audit/exports pass at
snapshot `ba3d21e1a6d1`, with 43 scoped native records; LF/index gates/hooks follow.
Native SEH/unwinding and complete game/triangle
integration are unverified. Continue real edge setup, gradients and clipping
after the separate commit; original toolchain and playable-game validation stay open.
Current wide-division lowering lacks verified 32bit runtime helpers; the real
right-endpoint clamp is unblocked (signed product/shift links import-free).
See slope evidence for the concrete dependency diagnostics.

## Raw and corrected edge record emitters (2026-10-13)

[Emitter evidence](ghidra/windows_edge_emitters.md), RVAs 0x24F1E0/0x24F220,
reconstructs complete record generators in the direct C89 renderer module.
DEV-007 explicitly carries original register inputs/outputs in a typed cursor.
Raw low16 count wrapping and corrected signed32 behavior, live increment/table
reads and mandatory first records are preserved. Focused 408 differential calls,
192 followups, 64 aliases, ten faults and 298,822 records pass. Existing span
differential/native coverage passes separately; new native emitter/parent
execution is unverified. Full105 renewal/audit/exports pass at snapshot
`cb5157ea80c4`, with 42 existing scoped native records; LF/index gates/hooks follow.
Next pursue real cdecl slope and edge setup/gradient/clipping
dependencies; complete native playable game and original toolchain remain open.

## Texture span dependency closure (2026-10-13)

[Span evidence](ghidra/windows_texture_spans.md) reconstructs setup and both
compositing paths plus their wrappers in directly compiled renderer.c, RVAs
0x5C990/0x67F1C/0x5C9B0/0x67F42/0x5C9D0/0x67F97. DEV-007 documents
the explicit C interface replacing internal register inputs, with real complete
leaves and no assembly shim. Focused 896 differential calls, 74 faults and
64 paired native cases comparing 12,582,912 buffer bytes pass. Full 103-routine
renewal, audit and exports pass at snapshot `b30e9897223a`, with 42 scoped native
records. LF/index gates and tracked hooks follow. Continue
real edge/gradient/triangle dependencies after that commit; original viewport/
texture initialization and complete native playable game validation stay open.

## Surface constant bodies and configuration entry (2026-10-13)

[Evidence](ghidra/windows_surface_constants.md), RVAs 0x5C150/0x5C520/0x56C60,
closes the last surface-only fixture boundaries with directly compiled C89 bodies
and the real installed forwarding entry. Focused 2,049 differential calls and
72 paired native calls pass; return 2 is preserved without invented status meaning.
Full 97-routine renewal, audit and exports pass at snapshot `8dbcc3c631d3`,
with 36 scoped native records. LF/index gates and tracked hooks follow. Next close
the verified texture-span setup/wrapper/leaf graph in a direct renderer module,
with explicit internal C interfaces and documented register-ABI adaptation.
Complete native game startup/menu/render/input/audio/races and original toolchain
remain unresolved; the persistent playable-game goal stays active.

## Native byte-copy body and forwarding entry (2026-10-13)

[Byte-copy evidence](ghidra/windows_surface_copy.md), RVAs0x5C1D0/0x56B70,
uses real Lock/Unlock and verified byte units in full C89 surface.c. Original
instructions/helpers and24 native copies precede implementation. Focused1,334
comparisons,54 paired SDK copies and884,736 readback bytes pass, including forward
overlap, all four modes and original invalid-size prefixes. Full renewal, fidelity
audit and exports pass at snapshot `0d2549f92439`, with94 fresh compilation/emulation
and33 scoped native records. Strict symbolic link dependencies are extended without
an instruction-equality claim. LF/index, staged gates and hooks follow. Continue unblocked rendering/startup dependencies; native
playable startup/menu/input/audio/races and original toolchain remain unresolved.

## Native BltFast body and forwarding entry (2026-10-12)

[Blit evidence](ghidra/windows_surface_blit.md), RVAs0x5C160/0x56B30, now uses
real surface records and SDK BltFast in the directly compiled surface module.
Original FPO/instructions,9,990 original oracle cases and12 actual SDK copies
precede implementation. Focused20,002 comparisons and24 paired native copies,
98,304 destination pixels and96 inactive guards pass. Destination argument7=x,
argument8=y is independently observed. Full renewal, fidelity audit and exports
pass at snapshot `a62df57f1794`, with92 fresh compilation/emulation and31 scoped
native records. LF/index, staged gates and tracked hooks follow.
Continue real pixel copying and startup/rendering dependencies; production frames,
playable menu/input/audio/races and original toolchain remain unresolved.

## Direct surface module migration (2026-10-12)

[Migration evidence](ghidra/windows_surface_module.md) carries twelve unchanged
verified routines and their DirectDraw backing into full C89 `surface.c` /
`surface.h`. Platform backing and graphics entry wrappers retain their owners.
Local PE routine hashes, whole-module build/link and thirteen freshness tests pass.
Full renewal, fidelity audit and exports pass at snapshot `d17f20ac4617` with90 fresh
compilation/emulation and29 scoped native records. Native foreground preparation
now precedes authentic Acquire; bounded marker-specific prerequisite retries retain
all attempts and never retry behavioral failures. Final polling/timed probes each
passed first attempt; prior failed renewals remain documented. LF/index, staged
gates and tracked hooks are required before commit. Continue authentic
BltFast and pixel-copy behavior immediately afterward. Original toolchain and
playable startup/menu/audio/race validation remain open.

## Palette oracle mapped-source correction (2026-10-12)

The [palette verifier](ghidra/windows_surface_palette.md) now uses a mapped RGB
buffer and asserts72 normal copies and eight post-copy interface changes in both
images. Focused1,424 comparisons pass; the old0x5000 buffer lay outside the0x4000
arena, so its normal/mutation scope was overstated. Actual bank aliases and24 native
SDK updates were valid. Production bodies remain unchanged. Full renewal, fidelity audit and exports pass
at snapshot `c7c1048073f9` for 90 reconstructions and 29 scoped native records.
LF/index checks, staged gates and hooks follow. Continue directly compiled renderer subsystem work;
original toolchain and complete native game/menu/audio/race validation remain open.

## Module ownership and direct input compilation (2026-10-12)

[Input migration](ghidra/windows_input_module.md) moves thirteen verified Windows
routines into full production `input.c` / `input.h` without changing their bodies.
Ownership manifest/preflight/staged guards prevent silent catch-all placement,
source descriptions update module membership, and snapshot-local hashing retains
freshness while avoiding repeated file reads. The current procedure is in
[workflow](workflow.md); prior feature reports are in [workflow history](workflow_history.md).
Full renewal passes at snapshot `6b811d6c4e9a`: 90 compilation/emulation records,
29 scoped native records, 8,152 input comparisons and 52 guard/diagnostic tests.
Original source filenames/compiler, instruction equality, complete input/game
behavior and remaining module migrations stay open. A pre-existing palette oracle
coverage gap is explicitly documented in the migration evidence and is owned by
the rebuild chat for a separate validation repair after ownership release.

## Native palette body and installed entry (2026-10-12)

[Palette evidence](ghidra/windows_surface_palette.md), RVAs 0x5C6D0/0x56C40,
now uses real SDK SetEntries, a separately verified third entry bank and retained
flag bytes. Focused 1,376 comparisons, 24 actual paired SDK updates and 48 null guards
pass. The shared native host also preserves eight paired fullscreen presentation
flips; RVAs 0x5C4B0/0x56C90 receive renewed evidence. Full renewal, fidelity audit and exports pass for all 90 reconstructions, with
29 scoped native records, at snapshot `166b80e3a1ac`. Staged gates/hooks follow.
Next reconstruct real pixel blitting/copying/rendering and startup/window-message
dependencies. Palette object updates and test-owned frame fills do not complete
production rendering; playable menus/audio/races and original toolchain remain open.

## Native presentation body and installed entry (2026-10-12)

[Presentation evidence](ghidra/windows_surface_present.md), RVAs 0x5C4B0/0x56C90,
now uses real SDK GetCaps/Flip and actual installation. Focused 3,860 differential
comparisons, 72 native windowed rejection calls and eight actual paired fullscreen
flips with 2,457,600 primary-pixel checks pass. Preserve the ignored
GetCaps result, exact busy retry and live target/primary reloads. One mode/one
backbuffer uses test-owned SDK fills and checked display restoration; full production
rendering remains unverified. Full renewal, fidelity audit and exports pass for all 88 reconstructions, with
27 scoped native records, at snapshot `e607f844ec6e`. Staged gates/hooks follow. Next authenticate palette and
real rendering/startup/window-message dependencies. Original compiler and playable
menus/audio/races remain incomplete.

## Native surface Clear and installed-table entry (2026-10-12)

[Clear evidence](ghidra/windows_surface_clear.md), RVAs 0x5C3D0/0x56BB0,
now uses real production Lock/Unlock and authentic installation. Focused 2,996
comparisons and 16 actual paired bounded offscreen clears pass. Preserve the
observed DWORD-scaled SDK byte-pitch bug and original mode restoration. Full
renewal, fidelity audit and exports pass for all 86 reconstructions, with 25
scoped native records, at snapshot `21647812d76d`. Staged gates/hooks follow. Next reconstruct authentic presentation,
palette and real rendering/startup dependencies. Full-frame/native fault behavior,
original compiler and playable menus/audio/races remain unresolved.

## Native surface access (2026-10-12)

[Lock/Unlock](ghidra/windows_surface_access.md), RVAs 0x5C530/0x5C680,
now use real SDK calls with independently verified access fields in the 48-byte
record. Focused 1,920 comparisons and paired native primary/backbuffer mode tests
pass, including the original surface-field-address Unlock argument. Initializer
0x56A40 retains DWORD clearing order with named fields. Full renewal, audit and exports pass for all 84 reconstructions at snapshot
`af3bc931c777`, with 23 scoped native records. Staged gates/hooks follow. Failed Lock with absent descriptor outputs exposes original uninitialized
transients and remains unverified. Next authenticate Clear's pitch indexing and
real presentation/palette/rendering, then startup/WndProc/game dependencies.
The playable native game, original compiler/linker and full race/audio/menu proof
remain incomplete.

## Timed native input and state consumption (2026-10-12)

[Timed input](ghidra/windows_input_timed.md) reconstructs real timed setup,
shutdown entry, reinitialization and three state consumers at RVAs 0x55C60,
0x55EA0, 0x55EB0, 0x56070, 0x56080 and 0x560A0. Focused 6,448 comparisons
and paired native asynchronous timer/scan30 paths pass. Verified press-edge/latch
names replace opaque bindings in initialization 0x55AC0 and polling 0x55EF0.
Full renewal, fidelity audit and exports pass at snapshot `28f372557d7a` for all
82 reconstructions, with 21 scoped native records. Staged gates and hooks follow. Native teardown uses test-owned timer
quiescence; arbitrary concurrency remains open. Next continue authentic graphics
presentation/rendering and WndProc/startup dependencies. Queued-reader helpers,
no-push timing arguments, original compiler/linker and full game validation remain
unresolved. Completion still requires a playable native game with menus/audio/races.

## Buffered native keyboard input (2026-10-12)

[Polling and consumers](ghidra/windows_input_polling.md), RVAs0x55EF0/0x560C0/
0x560E0/0x56160, now execute real SDK buffered input, callbacks and mirrored
character-ring insertion. Focused1,166 differential comparisons and native paired
scan30 press/release paths pass, including synchronous timer callback ABI checks.
Initialization0x55AC0 retains its sixteen DWORD clears with corrected byte cursor
backing. Full workflow renewal, audit and exports pass at snapshot `ca2851cbbf7e` for all
76 reconstructions; fifteen have scoped native evidence. Commit gates follow.
Next authenticate
held/edge/repeat/queued-character consumers and timed setup/reinitialization, then
continue real WndProc/startup/game dependencies. Original toolchain, asynchronous
timing, full menus/render/audio/races and playable native game remain unresolved.

## Native DirectInput lifecycle (2026-10-10)

[Input lifecycle](ghidra/windows_input_lifecycle.md), RVAs0x55AC0/0x55E20,
now uses production C89 and real DirectInput/multimedia timer APIs. 272 differential
comparisons include 177 follow-ups, twelve faults and ten callback mutations.
Native paired windowed scenarios execute twelve setup/shutdown cycles plus two
empty shutdowns, including real timer cancellation. Original WndProc is a reference
boundary; native polling, timed initializer, full startup/game and original compiler
remain unverified. Full workflow renewal, audit and exports pass for all 72
reconstructed routines at snapshot `924c053b83b0`; eleven have scoped native evidence.
Next recover keyboard polling and its real character/event consumers, then actual
WinMain/WndProc/game dependencies. No-push startup/Alt-Enter timing arguments are
verified authentic caller behavior and remain an explicit reconstruction question.

## Graphics lifecycle entry points (2026-10-10)

Rebuild is committed as `34b7f6d`, snapshot `4a5be4c9cd9e`, with all 65 existing
reconstructions revalidated. The next dependency feature is
[graphics entry points](ghidra/windows_graphics_entry.md): RVAs 0x56BC0,
0x56BE0, 0x56BF0, 0x56F20 and 0x56F30, plus installer binding names at 0x56E60.
Authenticated C89 bodies compile using real surface dependencies. 525 differential
comparisons include 47 faults and 140 persistent follow-ups; four paired native
entry scenarios execute real surface installation and lifecycle bodies. The host
binds two real sprite leaves explicitly; allocating sprite installation remains
outside native scope. The full workflow renews all 70 reconstructed routines,
with 70 compilation/emulation records and nine scoped native records. Audit and
exports pass at snapshot `5ed35d7ce096`. The five new routine stages reflect
actual reconstruction evidence; no instruction equality is claimed.
Then recover real input shutdown and startup/WndProc dependencies. Input-init
arguments on Alt-Enter remain an explicit ABI question. Playable game completion
still requires native startup, menus, rendering, input, audio and race validation.

## Native surface rebuild (2026-10-10)

[Surface rebuild](ghidra/windows_surface_rebuild.md), RVA0x5BD70, now implements
actual SDK release/create/palette behavior with real initialization/restoration.
Historical Close is renamed Rebuild. 360 comparisons include164 follow-ups,
43 faults and22 executed mutations. Three paired native windowed scenarios execute
two rebuilds plus production shutdown, proving record clearing while primary/type1
interfaces remain alive outside records. Both palette buffers are tracked separately.
Original WndProc is a reference boundary; native full game/startup/fullscreen/palette
and original compiler/link configuration remain open. Next recover sprite shutdown
and real graphics/WinMain dependencies. The focused DLL/host are not the rebuilt game.

## Native graphics resource shutdown (2026-10-10)

[Resource shutdown](ghidra/windows_surface_shutdown.md), RVA 0x5C060, now uses
actual SDK Release methods with verified mode-conditioned bank ordering. The
historical Reset name is corrected to Shutdown. 384 differential comparisons
include 173 follow-ups, 51 faults, 18 executed mutations and shared interfaces.
Four paired native constructor/shutdown scenarios use real interfaces, including
type2 bank boundaries, and preserve stale clipper/markers/geometry/HWND behavior.
The original WndProc remains a reference boundary; native full game/startup,
fullscreen/palette branches and original compiler/link layout remain open.
Next reconstruct surface rebuild RVA0x5BD70 and its caller dependencies.

## Native surface constructor (2026-10-10)

[Surface constructor](ghidra/windows_surface_open.md), RVA 0x5B740, has real C89
Win32/GDI/DirectDraw behavior and real initialization/restoration dependencies.
242 differential comparisons include 108 persistent follow-ups, four interface
faults and 37 executed mutation calls. Four paired native scenarios pass actual
API/COM execution: missing class and windowed 0/1/4 backbuffers, using authenticated
original WndProc as a reference boundary. This does not certify a rebuilt WndProc
or native game startup. Width/height/depth fields and real stdcall import libraries
are independently verified. Native fullscreen/lost-device, complete game behavior
and original compiler/link layout remain open. Next reconstruct actual display
resource shutdown/rebuild and then input/WinMain dependencies. The focused DLL
and probe remain validation artifacts.

## Surface lifecycle dependencies (2026-10-09)

[Surface lifecycle](ghidra/windows_surface_lifecycle.md) now reconstructs record
initialization RVA 0x56A40, configure RVA 0x5B730 and restoration RVA 0x5C730.
The 48-byte record layout and real SDK IsLost/Restore calls are verified; eight
record words remain opaque. Focused contracts pass 48/48/1,160 comparisons,
including 108 object/vtable faults, 106 callback mutation calls and persistent
initialization/restoration. COM replies are modeled in emulation. Native
DirectDraw/window/game parity, instruction equality and original compiler/link
layout remain open. Next recover complete Open/Close/Reset and authentic
WinMain/WndProc dependencies. The focused DLL is not a playable game.

## Complete primitive initialization (2026-10-09)

[Primitive startup](ghidra/windows_primitive_startup.md) now has all eight real
C89 bodies: RVAs0x5E610,0x5F490,0x60740,0x607C0,0x5F640,0x5FA50,0x60B50,
0x63AB0. Full chain and leaf contracts pass247 comparisons including96 persistent
follow-ups,32 faults,18 aliases and12 mutations. Sine production executes native
Win32 with4096 values in twelve masked x87 modes; its native evidence is confined
to RVA0x60740. The full workflow renews59 reconstructed routines, retaining prior
coverage. Coherent controls and a packed37-byte default are verified independently.
GCC ordered x87 sin/cast compilation is provisional alongside current Clang/LLD;
original compiler/link layout remains unresolved. Native heap/whole startup,
menus/render/input/audio/races and unmasked/nonempty-x87/FPSW/fault-frame behavior
remain unverified. A focused DLL is not a playable game. Next recover native
surface initialization through its authentic Windows/DirectDraw dependencies.
Earlier entries are historical.


## Complete native sprite handle operation (2026-10-09)

[HandleOp](ghidra/windows_gfx_handleop.md), VA 0x0045C830 / RVA 0x5C830, now
executes production C89 with real ImageOp and all resource descendants. Its
150 comparisons include 75 persistent follow-ups, 15 packed calls, six aliases,
four CRT mutations and 14 faults. The full workflow renews all 51 reconstructed
routines among 1,028 candidates. Static freelist/pool/scratch/cursor bindings,
retained scratch tails and live origins after child calls are checked. Only CRT
heap boundaries are modeled in this focused contract. Next recover complete
primitive startup RVA 0x5E610 through its verified initialization dependency graph.
Native startup/menus/render/input/audio/races, original compiler/link layout,
instruction equality, arbitrary reentry and native fault frames/atomicity remain
open. This focused DLL is not a playable game. Earlier entries are historical.


## Complete native image operation (2026-10-09)

[ImageOp](ghidra/windows_gfx_imageop.md), VA 0x00461360 / RVA 0x61360, now
executes production C89 with real growth/string/storage/release/allocation
helpers and coherent 16-byte image control. 361 differential comparisons include
204 persistent follow-ups, 16 faults, eight aliases, six boundary mutation calls,
16 packed calls and one bounded observation prefix. The full workflow renews
all 50 reconstructed routines among 1,028 candidates, including default
initialization RVA 0x611D0 and descriptor copying RVA 0x612E0 with the new backing.
Next authenticate native handle-operation RVA 0x5C830 and its caller dependencies.
CRT and primitive boundaries remain modeled; instruction equality, original
toolchain/link layout and native startup/menu/render/input/audio/race validation
remain open. Cross-page dword fault atomicity and arbitrary reentry are unverified.
This focused DLL is not a playable game. Earlier entries are historical.


## Generic pointer-table growth (2026-10-09)

[Table growth](ghidra/windows_gfx_pointer_table.md), VA 0x0045F560 / RVA
0x5F560, now executes production C89 through direct CRT malloc/free boundaries.
363 differential comparisons include 153 persistent follow-ups, 45 faults, 93
aliases, 15 boundary mutation calls, two zero-size mallocs and five bounded
copy prefixes. Seven static caller sites cover six distinct controls. Full
completion renews all 49 reconstructed routines among 1,028 candidates and
retains all prior coverage. Next recover coherent ImageOp control layout and
RVA 0x61360 with its real growth/string/storage/release dependencies.
CRT/primitive/callbacks remain modeled; whole caller integration, instruction
equality, original compiler/link layout and native heap/graphics/game/fault
parity remain unverified. No playable rebuilt executable is certified.
Earlier entries are historical.


## Graphics allocated-string copy (2026-10-09)

[Allocated-string copying](ghidra/windows_gfx_string.md), VA 0x00460480 /
RVA 0x60480, now executes production C89 with real Gfx_AllocBytes. 941
differential comparisons include 434 persistent follow-ups, seven faults, 226
alias calls and 65 allocation-boundary mutation calls. A cross-page dword store
is explicitly excluded for Unicorn partial-write behavior; native fault atomicity
is unobserved. Full completion renews all 48 reconstructed routines among 1,028
candidates and retains prior coverage. Next recover pointer-table growth RVA
0x5F560 and ImageOp's coherent global control-block layout before the caller.
CRT/primitive/callbacks remain modeled; instruction equality, original compiler/
link layout and native heap/graphics/game/fault parity remain unverified.
No playable rebuilt executable is certified. Earlier entries are historical.


## Sprite packing storage release (2026-10-09)

[Storage release](ghidra/windows_gfx_sprite_packing_release.md), VA 0x004618B0 /
RVA 0x618B0, now executes production C89 with real aligned/byte free helpers.
1,267 differential comparisons per binary include 603 persistent follow-ups,
24 faults, 74 alias calls, 35 CRT mutation calls and four bounded cycle prefixes.
Full completion renews all 47 reconstructed routines among 1,028 candidates and
retains prior coverage. Next authenticate ImageOp RVA 0x61360's name-copy/table-
growth dependencies, then reconstruct the complete native image operation.
CRT/primitive/callbacks remain modeled; instruction equality, original compiler/
link layout and native heap/graphics/game/fault parity remain unverified.
No playable rebuilt executable is certified. Earlier entries are historical.


## Graphics free dependencies (2026-10-09)

[Byte/aligned free](ghidra/windows_gfx_free.md), RVAs 0x5F8B0/0x61A60,
now execute production C89 through a real helper chain. 216/920 differential
comparisons include 144/608 persistent follow-ups and eight aligned-header
faults, retaining all existing coverage. Packing release RVA 0x618B0 is next,
then native ImageOp RVA 0x61360 with its independently authenticated dependencies.
Original compiler/link layout, instruction equality and native heap/graphics/
game/fault parity remain unverified; the CRT is modeled. The current build is
a focused validation DLL, not a playable rebuilt game. Earlier entries below
are historical.


## Sprite descriptor pixel leaf (2026-10-09)

[Pixel copying](ghidra/windows_gfx_sprite_pixels.md), VA 0x004612A0 / RVA
0x612A0, now has production C89 preserving pointer capture order, signed live
bounds, ordered byte/stride accesses, unsigned wrapping and forward overlap.
Fresh compilation and 659 differential comparisons include 376 persistent
follow-ups, 14 faults, 62 live-alias calls and ten wrapping calls. Full completion
renews all 43 reconstructed routines among 1,028 candidates and retains existing
packing/lifecycle/memory/font/file/backend coverage. Instruction equality,
original compiler/link layout and native graphics/game/fault parity remain
unverified. Storage RVA 0x61530 is the next separate production feature; both
callers remain unreconstructed. No playable rebuilt executable is certified.
Earlier milestone entries below are historical.


## Storage assignment and pixel-copy analysis (2026-10-09)

[Complete bounded contracts](ghidra/windows_gfx_sprite_packing_storage.md) for
storage RVA 0x61530 (350 bytes) and its pixel-copy leaf RVA 0x612A0 (61 bytes)
are independently authenticated with local FPO/hashes, full instructions,
relocations, Ghidra and callers. Thirty-two original-only hand-derived probes
corroborate insertion, live allocator mutations, bucket retry exits, snapshot/
pixel rewrites, forward overlap and faults; CRT malloc is modeled. Both stay
analysis-only with no new compilation/differential records. Next reconstruct
the pixel leaf, then storage with all real dependencies. Existing 42
reconstructed routines among 1,028 candidates retain current recorded evidence;
no source/verifier inputs changed or suites rerun for this analysis. Instruction
equality, original compiler/link layout and native parity remain unverified.
No playable rebuilt executable is certified. Earlier entries are historical.

## Sprite packing bucket insertion (2026-10-09)

[Bucket insertion](ghidra/windows_gfx_sprite_packing_buckets.md), VA 0x004616C0 /
RVA 0x616C0, now has production C89 with the verified eight-byte bucket view.
Real page/gap/link/allocation bodies preserve ordered copies/links, live rereads,
wrapping range/pixel/table arithmetic, exact arena aliases and unchecked failure
effects. 2,734 comparisons per binary include 1,140 persistent follow-ups, 127
faults and two externally bounded cycle prefixes. All prior packing/lifecycle/
memory/font/file/backend coverage remains. Inventory: 1,028 candidates, 42
reconstructed routines. Storage assignment RVA 0x61530 and release RVA 0x618B0
remain analysis-only; primitive/CRT/callbacks stay modeled. Instruction equality,
original compiler/link layout and native graphics/heap/game parity are unverified.
No playable rebuilt executable is certified. Earlier entries below are historical.


## Sprite packing gap search (2026-10-08)

[The bounded gap search](ghidra/windows_gfx_sprite_packing_gap.md), VA 0x00461870 /
RVA 0x61870, is reconstructed in production C89. Signed prefix/gap comparisons,
wrapping subtraction, three distinct returns and ordered read-only traversal
are preserved without invented request/pointer/cycle guards. 1,835 differential
comparisons per binary include 922 persistent follow-ups, 69 read faults and
two externally bounded nonreturning cycle prefixes. Both callers are statically
authenticated only. All prior allocation/page/link/reset/lifecycle/memory/font/
file/backend coverage remains. Inventory: 1,028 candidates, 41 reconstructed.
Instruction equality, original compiler/link layout and native graphics/heap/game
parity remain unverified. Primitive/CRT/callbacks are modeled; packing callers
and workspace renderers remain unreconstructed. No playable build is certified.


## Sprite packing page allocation (2026-10-08)

[Page allocation](ghidra/windows_gfx_sprite_packing_pages.md), RVA 0x617E0,
is reconstructed with both [real allocation helpers](ghidra/windows_gfx_alloc_aligned.md).
It retains ordered template copying, live head rereads, repair before publication,
incidental EAX and unchecked failure effects. 1,574 page comparisons include
816 persistent follow-ups, 134 real-dependency cases and six fault cases.
The 48/512 standalone helper comparisons and all prior lifecycle/memory/font/
file/backend suites remain. Inventory: 1,028 candidates, 40 reconstructed.
CRT heap is modeled; packing callers remain unreconstructed. Instruction
equality, original compiler/link layout and native graphics/heap/game parity
remain unverified. No playable rebuilt executable is certified.


## Graphics aligned allocation dependencies (2026-10-08)

[Allocation dependencies](ghidra/windows_gfx_alloc_aligned.md), RVAs
0x5F4A0/0x61840, now have readable production C89. The zero-size wrapper and
unsigned aligned allocator retain unchecked failure behavior and back-pointer
placement. 48/512 differential comparisons include 24/252 persistent repeats
and eight aligned-helper fault cases; CRT malloc is modeled. Prior suites
remain intact. Inventory: 1,028 candidates, 39 reconstructed routines.
Page allocation RVA 0x617E0 remains the next separate feature. Instruction
equality, original compiler/link layout and native heap/game parity are unverified.


## Sprite packing node links (2026-10-08)

[The link helper](ghidra/windows_gfx_sprite_packing_links.md), VA 0x00461690 /
RVA 0x61690, now has production C89 preserving its ordered two-to-four node
stores and incidental previous-pointer EAX. 864 standalone differential calls
per binary include all null/distinct/exact-alias configurations and 464
persistent follow-ups, including sixteen six-call relinking sequences. Node
reads, traversal and calls are absent. Both callers are inspected statically;
no packing-caller/startup integration is claimed. All prior coverage remains,
including 810 packing resets / 922 real bodies and 280 default initializers /
392 real bodies through the explicit modeled primitive driver. Full completion
renews compilation/emulation evidence for all 37 reconstructed routines among
1,028 candidates. Instruction equality, original compiler/link layout and native
graphics/heap/game parity remain unverified. Packing callers are unreconstructed;
primitive/CRT/callback boundaries remain modeled.

## Sprite packing state reset (2026-10-08)

[The packing reset](ghidra/windows_gfx_sprite_packing_reset.md), RVA 0x614D0,
now has production C89 with an independently recovered 24-byte node template,
257 opaque bucket pointers and separate page head. It preserves exact store
order and repeated orphaning without free. 810 standalone comparisons include
405 persistent repeats; 922 real executions per binary include 112 startups
through the explicitly modeled primitive driver. Default initialization executes
first. Four consumers have static ownership/layout analysis only; no consumer
production or native packing parity is claimed. All prior suites remain intact.
Inventory: 1,028 candidates, 36 reconstructed routines; instruction equality,
original compiler/link layout and native graphics/heap/game parity unverified.
Earlier milestone entries below are historical.


## Default sprite descriptor initialization (2026-10-08)

[The default initializer](ghidra/windows_gfx_default_descriptor.md), VA
0x004611D0 / RVA 0x611D0, now has production C89 and independent differential
coverage: 280 standalone comparisons (132 persistent repeats), exact eight
ordered stores/no reads, arbitrary nine-word tail preservation and EAX=0.
It executes 392 real bodies per binary, including 112 startups through an
explicitly modeled primitive driver. The real primitive initializer remains
unreconstructed and is not executed. Sixteen real helper/handle consumption
chains add coverage; existing standalone comparison counts and all prior suites
remain. Full completion renews compilation/emulation evidence for all 35
reconstructed routines; inventory remains 1,028 candidates. Instruction equality,
original compiler/link layout and native graphics/heap/game parity remain
unverified. CRT/callbacks remain modeled and workspace consumers unreconstructed.
Use `uv run python tools/workflow.py complete --rva 0x611D0` with an explicit
limitation. Earlier milestone entries below are historical.


Latest bounded feature (2026-10-08): [lazy sprite workspaces](ghidra/windows_gfx_sprite_workspaces.md)
at RVAs 0x5D840/0x5C9F0 are reconstructed with ten independently owned globals
and opaque heap buffers. Each has 167 standalone comparisons (83 persistent
repeats) and 757 real executions per binary through real sprite installation,
selector and 18 startups. Exact-zero guards, three immediate malloc stores,
all independent failures, skipped pointer preservation and reinitialization
consequences are preserved. Descriptor/handle/surface and all prior validation
remain. 1,028 candidates, 34 reconstructed routines; compilation/differential
evidence passes, instruction equality/original layout/native parity unverified.
Primitive startup and CRT/callback boundaries remain modeled. Four buffer
consumers are analyzed only; complete layout and renderer behavior remain unknown.
Next bounded candidate: default descriptor initialization RVA 0x611D0 (53 bytes),
whose seven-word writes and nine-word preservation have original-only evidence.
Earlier entries are historical.

Latest bounded feature (2026-10-08): [sprite handles and descriptor copy](ghidra/windows_gfx_sprite_handles.md)
at RVAs 0x5C7F0/0x612E0 are reconstructed with independently recovered storage
and seven-word default initialization (nine words preserved). 486 helper and
48 handle differential comparisons execute real bodies; helper also executes
through real sprite/surface installation, selector and 18 startups. All prior
validation is retained, plus 16 original-only default initializer checks.
Two sprite workspaces, primitive startup and CRT/callback boundaries remain
modeled. 1,028 candidates, 32 reconstructed routines; current compilation and
differential evidence, instruction equality/original layout/native parity
unverified. Next bounded candidates: lazy sprite workspaces at RVAs
0x5D840/0x5C9F0 with real allocation/failure contracts. Earlier entries are historical.

Latest bounded feature (2026-10-08): [sprite dispatch installation](ghidra/windows_gfx_sprite_dispatch.md)
at RVA 0x56E60 is reconstructed with sixteen typed production globals.
306 standalone sprite installers, 532 selectors and 18 startups execute both
real installers; 48 sprite consumer ABI and 43 downstream original-only cases
verify contracts. Surface/lifecycle coverage is retained. Three downstream sprite
initializers remain modeled. 1,028 candidates, 30 reconstructed routines; current
compilation/differential evidence, instruction equality/native parity unverified.
Next bounded candidate: Gfx_InitSpriteHandles, RVA 0x5C7F0, and its default
descriptor helper RVA 0x612E0. Earlier entries are historical.

Latest bounded feature (2026-10-08): [surface dispatch installation](ghidra/windows_gfx_surface_dispatch.md)
at RVA 0x5B690 is reconstructed in native geputget.c with fourteen independently
typed production globals. 266 standalone installers, 532 selectors and 18
integrated startups execute its real production body; 39 original-only consumer
ABI sinks check forwarding and caller cleanup. Fourteen targets and thirteen
consumers remain analyzed only, including newly inventoried RVA 0x5C1D0 (497
bytes): 1,028 candidates, 29 reconstructed routines. Primitive and sprite
initialization, CRT printf/heap and callbacks remain modeled. Strict C89 focused
compilation passes; raw prefixes differ. Instruction equality, original linked
layout and native graphics/game parity remain unverified. Next bounded candidate:
Gfx_InstallSpriteDispatch, RVA 0x56E60 (181 bytes). Earlier entries are historical.

Latest bounded feature (2026-10-08): [graphics backend selector](ghidra/windows_gfx_backend.md)
at RVA 0x56AF0 is reconstructed in native geputget.c, with zero calling two
initializers in order and returning 1, every nonzero value returning 2 without
effects. 572 standalone comparisons and 18 integrated startups execute its
production body. Coverage retains 306 banner / 266 reset / 112 startup / 519
shutdown comparisons and ten persistent lifecycle calls. Dispatch initializers
at RVAs 0x5B690/0x56E60 are independently analyzed only; primitive initialization,
both dispatch initializers, CRT printf/heap and callbacks remain modeled. Strict
C89 focused DLL compilation passes; raw prefixes differ. Instruction equality,
original compiler/link layout and native game parity remain unverified. Next
bounded candidate: Gfx_InstallSurfaceDispatch, RVA 0x5B690 (146 bytes).

Latest bounded feature (2026-10-08): [Lisa version banner](ghidra/windows_lisa_version.md)
at RVA 0x5B4F0 is reconstructed in native lisa3d.c with exact Windows format and
version bytes, two cdecl printf calls and unconditional zero return. 306 standalone
differential comparisons and 18 integrated startups execute the production body.
Coverage retains 266 reset / 112 startup / 519 shutdown comparisons and ten
persistent lifecycle calls. Two graphics dependencies, CRT printf/heap and handle
callbacks remain modeled. Strict C89 focused DLL compilation passes; raw prefixes
differ. Instruction equality, original compiler/link layout, native console/game
parity and playable rebuilding remain unverified. Next bounded candidate:
Gfx_SelectBackend at RVA 0x56AF0 (30 bytes).

Latest bounded feature (2026-10-08): [input callback reset](ghidra/windows_resource_reset.md)
at RVA 0x55AB0 is reconstructed in native geputget.c as Input_ResetCallbacks.
Its former Gfx_ResetResourceFlags name was provisional: consumers establish two
keyboard callback pointers, with two-argument caller-cleanup and zero-argument
interfaces. 266 standalone differential invocations pass, and the real reset now
executes through 18 integrated startups in the retained 112 startup / 519 shutdown
lifecycle suite, including ten persistent calls. Three startup dependencies, CRT
heap and handle callbacks remain modeled. Raw prefixes differ; original compiler,
instruction equality, native input/timer/graphics/heap/game parity and playable
rebuilding remain unverified. See evidence for static consumer provenance.

Latest bounded feature (2026-10-08): [memory-system lifecycle wrappers](ghidra/windows_mem_lifecycle.md)
at RVAs 0x5B170/0x5B1A0 are reconstructed in production C89 mem.c/mem.h.
112 startup and 519 shutdown differential invocations pass, including 94/74
isolated dependency contracts, real memory bodies, all 200 callback slots in both
passes, cross-phase mutations and ten persistent allocation/registration/lifecycle
calls. Startup has six dependencies (including four analysis-only boundaries),
ignores all results and always returns 1; teardown invokes handle callbacks before
pool destruction. CRT heap and callbacks remain modeled; instruction equality,
original compiler/link layout and native startup/graphics/heap/game parity are
unverified. No playable build is produced. See linked evidence for boundaries
at RVAs 0x5B4F0/0x55AB0/0x5E610/0x56AF0 and remaining limitations.

Latest bounded feature (2026-10-08): [Windows pool destruction and shutdown](ghidra/windows_mem_destroy.md)
at RVAs 0x5B080/0x5B140 are reconstructed in production C89 mem.c/mem.h.
504 destruction and 265 shutdown differential invocations pass, including
37 persistent invocations through all six real pool lifecycle bodies, allocation
failures, stale zero-size records, cached/live free-boundary mutations and ABI.
CRT heap remains modeled; raw prefixes differ. Instruction equality, original
linked layout and native heap/game parity are unverified. No playable build
is produced; Font_Load retains its pool fixture.

Latest bounded feature (2026-10-08): [Windows pool initialization and creation](ghidra/windows_mem_pools.md)
at RVAs 0x5AD50/0x5AD80 are reconstructed in production C89 mem.c/mem.h.
75 initializer and 745 creator differential invocations pass with complete
root/heap/image state, exact ordered accesses, name truncation/tail preservation,
all first-hole slots and malloc failures, ignored default failure and ABI.
Twelve persistent invocations include six real Mem_Alloc/Mem_Free calls through
an actually created pool. CRT malloc/free remain modeled; raw prefixes differ,
instruction equality, original linked layout and native heap/game parity are
unverified. Earlier pool-analysis notes below are historical. The existing
Font_Load verifier retains its pool fixture; no original assets were changed.


Latest bounded validation follow-up: [Font_Load](ghidra/windows_font_load.md#real-file-loader-integration-follow-up)
at VA 0x00456420 / RVA 0x56420 links complete production file.c and mem.c.
536 real-chain differential invocations execute File_LoadToMemory, its helpers,
Mem_Alloc, Font_Parse, lazy initialization/handle bookkeeping and Mem_Free;
333 isolated wrapper comparisons are retained (869 total). Full pool hierarchy,
CRT-entry state, transferred payload, leakage/error precedence, ABI and three
persistent allocation/free/reuse sequences are checked against independent
oracles. CRT I/O/heap and sprites remain modeled; pool creation is a fixture.
No production game body changed or new routine reconstructed. Instruction
matching and native filesystem/heap/game parity remain unverified. Full
geputget.c remains blocked by legacy dependencies. Pool initialization/creation
at RVAs 0x5AD50/0x5AD80 remain suitable bounded reconstruction candidates.

Latest bounded follow-up (2026-10-07): [File_LoadToMemory](ghidra/windows_file_load.md)
at VA 0x004574A0 / RVA 0x574A0 (230 bytes) is reconstructed in production C89 file.c/file.h.
240 differential executions pass against authentic PE instructions with real File_CheckReadable,
File_GetSize, File_GetStreamSize and Mem_Alloc execution, verifying error precedence
(2030, 2040, 2050, 2000, 2010), unclosed stream on short read, retained allocation on open
failure, position words [0, 0], and full ABI/register preservation. CRT I/O and malloc
are modeled; raw bytes differ and native filesystem/game parity is unverified.
Font_Load now executes the real file-loader chain as recorded above.

Latest bounded follow-up (2026-10-07): the [native file helpers](ghidra/windows_file_load.md)
at RVAs 0x575F0/0x57630/0x576B0 are reconstructed in production C89 file.c/file.h.
714 differential executions pass with real GetStreamSize through GetSize, exact
ordered CRT calls, cached signed size/position words, ignored seek/close failures,
null-stream forwarding, complete state snapshots and ABI. CRT I/O is modeled;
raw bytes differ and native filesystem/game parity is unverified. File_LoadToMemory
at RVA 0x574A0 is reconstructed with these real helpers and real Mem_Alloc.

Latest bounded follow-up (2026-10-07): [Mem_Alloc](ghidra/windows_mem_alloc.md)
at VA 0x0045AE10 / RVA 0x5AE10 (406 bytes) is reconstructed in production C89.
Its focused suite covers 800 differential invocations plus three real Mem_Free
round trips, exact lookahead reads beyond exhausted arrays, first-size-zero
selection, all allocation failures and retained partial hierarchy, zero-size
reuse and cached stores across modeled CRT mutations. CRT heap remains modeled;
instruction equality and native heap/game parity are unverified. Pool initialization
and creation at RVAs 0x5AD50/0x5AD80 were independently rechecked and are analyzed
only. [File_LoadToMemory and size/readability helpers](ghidra/windows_file_load.md)
at RVAs 0x574A0/0x575F0/0x57630/0x576B0 have bounded static analysis only, with
no production C or execution results. Next reconstruct those native file wrappers
and execute real Mem_Alloc through the loader before replacing Font_Load's file
boundary. Font_Load still models file loading; full geputget.c remains blocked.

Latest bounded follow-up (2026-10-07): [Mem_Free](ghidra/windows_mem_free.md)
at VA `0x0045B000` / RVA `0x5B000` (127 bytes) is reconstructed in mem.c,
with independently recovered pool/page/record types and 519 differential
executions checking exact read/write order, first-pointer matches regardless
of size, repeated/null/stale pointers and post-CRT size clearing. The real
routine now executes through Font_Load in 333 differential cases, including
six unregistered-buffer cases. Only CRT freeing, file loading and sprite
creation remain modeled at those boundaries. Raw bytes differ; instruction
equality, native heap/game parity and invalid hierarchy behavior are unverified.
Full geputget.c remains blocked by legacy dependencies.

Latest bounded follow-up (2026-10-07): [Font_Load](ghidra/windows_font_load.md)
at VA `0x00456420` / RVA `0x56420` (71 bytes) now has fresh extracted-production-C
compilation and 327 differential comparisons: 35 null-load, 260 real-parser
and 32 modeled-parser-return cases. The wrapper forwards both parser arguments,
frees a nonnull buffer even on parse failure, and preserves the parser result
across freeing. Real lazy font initialization and handle bookkeeping execute;
file I/O, freeing and sprite creation are modeled boundaries. The existing
C89 wrapper required no source change. Live Ghidra inspection corroborates
local authenticated instructions and 17 callers under the user-provided active
program assumption. Instruction equality, native resource management and native
game parity remain unverified. Full geputget.c remains blocked by legacy dependencies.

Latest bounded follow-up (2026-10-07): [Font_Parse](ghidra/windows_font_parse.md)
at VA `0x00456270` / RVA `0x56270` (429 bytes) now has extracted-production-C
differential coverage. All 260 cases pass with complete font/handle state,
ordered calls, descriptor fields 4..31, callback-boundary snapshots and ABI
equality. Real lazy initialization, handle allocation and registration execute;
sprite creation is modeled. The existing C89 parser required no source edit.
Only offset -1 means absent; other negative offsets form raw pointer dwords.
Descriptor word zero is uninitialized and excluded. Instruction equality,
native allocation and native game parity remain unverified.

Latest bounded follow-up (2026-10-07): [Font_InitSystem](ghidra/windows_font_init.md)
at VA `0x00456180` / RVA `0x56180` (134 bytes) is independently recovered and
verified against its existing C89 reconstruction. The expanded focused font DLL
executes real memory allocation, registration and release bodies: 510 initializer
differential comparisons and five persistent lifecycle round trips (20 routine
invocations) pass, retaining 123 unload and 71 shutdown comparisons. Only sprite
release is modeled. The initializer resets six header dwords per slot and ignores
allocation/registration failure. No instruction equality or native game parity is
claimed; full geputget.c remains blocked by legacy dependencies. Live Ghidra
inspection was attempted after user confirmation but sandbox access was denied.

Previous bounded follow-up (2026-10-07): handle cleanup callback `Font_Shutdown`
at RVA `0x56210` (83 bytes) and downstream font unloader `Font_Unload` at RVA `0x56470`
(88 bytes) are reconstructed and verified. Focused validation DLL in
`tools/verify_font_cleanup.py` executes 123 `Font_Unload` and 71 `Font_Shutdown`
differential emulation test cases against authentic `IGN_WIN.EXE` instructions
in Unicorn with exact call-argument, state-mutation, and ABI equality.
Full geputget.c compilation remains blocked by unmigrated DOS legacy dependencies.

Previous bounded follow-up (2026-10-07): [triangle clipping analysis](ghidra/windows_triangle.md)

recovers the complete clipping and splitting contract at RVA `0x24F270` (537 bytes),
both two-segment wrappers at RVAs `0x24EFA0` and `0x24F0C0` (282 bytes each), the
right-endpoint clamp helper RVA `0x24F489` (63 bytes), and left-clipped span behavior
at RVAs `0x5C9D0`/`0x67F97`. An independent unified clipped rendering oracle verifies
62 direct splitter cases, 16 direct wrapper cases, 312 unclipped triangle cases,
60 clipped triangle cases, and all 24 transformed sprite cases through both triangle
calls and outer return with exact framebuffer byte and memory access equality.
No production C, instruction equality, original-versus-C differential or native
rendering parity is claimed. Complete C reconstruction remains blocked on resolving
the register calling conventions (ESI edge packet, EBX output buffer, and outer ESI
sprite packet) without forbidden assembly.

Previous bounded follow-up (2026-10-07): [native rasterizer analysis](ghidra/windows_sprite_rasterizer.md)
corrects RVA `0x65BB5` from a 437-byte prefix to its complete 474-byte extent,
including the narrow-span tail. 704 original-only cases execute real untransformed
framebuffer writes through return; 72 execute the transformed path and RVA
`0x68C70` to its first triangle call. Both entries remain analyzed, with no
production-C or differential-validation result. Complete C integration is blocked
on the one-packet cdecl triangle routine RVA `0x5CA50` (1,813 bytes), whose effects
and live-scratch mutations must be recovered next. No native rendering parity is
claimed. Missing non-FPO entry candidates are imported without guessed extents.

Previous bounded follow-up (2026-10-07): the native sprite backend at RVA `0x571B0`
is reconstructed, following both font routines. The [sprite preparation adapter
analysis](ghidra/windows_sprite_adapter.md) independently corroborates RVA
`0x57370` and its descriptor lookup dependency `0x612E0`; 168 original-only
executions stop before the rasterizer. Reconstruction is blocked on the ESI
packet interface at VA `0x00465BB5`; compiled conventional C ABI diagnostics
do not establish that register contract. Both candidates remain analyzed without
adapter differential validation. Next recover that rasterizer's native effects
and transitive contracts before choosing a C integration boundary. Older
milestone next-step notes below are historical.

Milestone update, 2026-10-07: the [verified startup map](ghidra/windows_startup.md),
C89 `Mem_InitHandles` (`0x0045B1F0`) and its
[handle-ID consumer](ghidra/windows_handles.md) (`0x0045B1B0`) are complete within
a focused validation scope. The build/verification entry points cover both:
30 initializer and 377 consumer original-instruction versus compiled-C emulator
comparisons passed, with eight original-only negative-cursor checks. Modern
Clang is provisional, instruction matching is not claimed, and visual/native
startup remains unverified. The active Windows SQLite store now generates
[the inventory](tracking/windows_inventory.json), registry and treemap from one snapshot.

Decision date: 2026-10-07 (America/Santiago). The primary target is the standard
Windows release, `Ignition/Ignition/IGN_WIN.EXE`. The DOS release remains a
historical binary reference. The Windows reconstruction replaces the DOS
implementation in `decomp/`; a parallel DOS reconstruction is out of scope.
The [earlier DOS plan](tracking/dos_decomp_plan.md) is historical documentation,
not an implementation-preservation requirement. This supersedes the earlier
same-day decision to maintain separate DOS and Windows source trees.

## 1. Decompile first, port second

Phase A reconstructs readable, functionally faithful C89 from the authentic
Windows executable. Preserve native architecture, software rendering, UI,
simulation, platform interactions, and original quirks. Phase B modernizes verified
code into the C11/SDL2 port. Byte matching is a useful diagnostic and a secondary
goal; compiling successfully does not prove behavioral fidelity.

Start with standard Windows software rendering. 3dfx and other renderer variants
are deferred and require their own binary fingerprints and evidence. This decision
does not rename the current branch or change implementation/build tooling.

## 2. Verified local target identity

The machine-readable expected identity is [decomp/target.json](../decomp/target.json).
Verify it with `uv run python tools/decomp_doctor.py`; the diagnostic does not
certify Windows pipeline readiness. See [the tooling audit](tooling_audit.md).

| Property | Observed value |
| --- | --- |
| Path | `Ignition/Ignition/IGN_WIN.EXE` |
| Size | 915,968 bytes |
| SHA-256 | `7665E4E736BFD6C90790CEDBB27E2DE7E98A167374EB77933533C54EF0DC8782` |
| Format | PE32, x86 (`Machine 0x014c`, optional header `0x010b`) |
| Preferred image base | `0x00400000` |
| Entry RVA | `0x00069950` |
| Entry VA at preferred base | `0x00469950` |

These values were read directly from the local file and PE headers. The entry
point is not automatically `WinMain`. Compiler version, compiler flags, imports,
function inventory, and runtime behavior have not been established by this
documentation change. Recheck the fingerprint before using another regional or
patched executable; do not borrow addresses from `FUN_WIN.EXE` or another release.

Load the authentic PE into a separate Ghidra program and verify its image base,
section map, imports, relocations, and entry point. Record both the binary identity
and address convention (VA/RVA) with every symbol and initializer.

## 3. Migration boundaries and tracking

- Use `decomp/` for the Windows reconstruction and replace the existing DOS
  implementation in place. Its code, stubs, architecture assumptions, and status
  labels are untrusted; carry over a routine only after independent Windows
  instruction, data, ABI, and behavior validation.
- Retarget existing build and verification entry points, database, symbol maps,
  and dashboards in place. Remove obsolete DOS scaffolding during migration;
  do not maintain a parallel DOS source tree or DOS build compatibility. Git
  history preserves the superseded implementation for recovery.
- Historical DOS binary observations and format research may remain as labeled
  references. They do not constrain the Windows implementation or block removal
  of flawed DOS reconstruction code. Original game files remain protected.
- Identify the Windows compiler and ABI from executable evidence before selecting
  a vintage compiler. MSVC 4.2 is a research candidate, not a verified local fact;
  DOS Watcom flags and register calling conventions must not be assumed valid.
- Active SQLite tracking is now Windows schema v2, seeded with authentic FPO
  extents and the independently verified handle initializer. No DOS statuses are
  imported. JSON, function Markdown, SQL dump and dashboards share a generated
  snapshot. See [database guidance](../database/README.md) for commands and evidence
  semantics. FPO coverage is incomplete and most candidates remain unclassified.
- Do not assume legacy `0x004...` addresses or port annotations belong to this
  executable. Validate them before using them as Windows provenance.
- Never treat DOS completion counts, matching scores, or runtime checks as Windows
  completion. No Windows reconstruction progress is certified by this migration.

## 4. Active milestone sequence

1. **Establish the Windows baseline.** Verify the local binary fingerprint;
   assume the user has authentic `IGN_WIN.EXE` loaded and active in Ghidra per
   `AGENTS.md`. A missing identity endpoint does not block inspection. If MCP
   is not responding or reports no active program, prompt the user to open
   `IGN_WIN.EXE` with the MCP plugin enabled, then retry. Inventory
   sections, imports, strings, functions, CRT code, initializers, and ABI evidence.
   Run a disposable original copy in a documented Windows-compatible environment
   and record startup, language selector, loading, intro, and first menu. Record
   any wrapper/compatibility settings and distinguish their behavior from the game.
2. **Replace the DOS workspace and infrastructure in place.** Select a compiler
   using Windows evidence; rebuild `decomp/` and retarget the existing build,
   verification, tracking, and dashboard entry points. Reset active DOS progress
   and remove obsolete scaffolding. Isolate generated outputs from originals and
   link a minimal Windows executable without claiming gameplay parity.
3. **Validate a small reconstruction.** Recover a bounded asset loader/decoder or
   memory routine with verified inputs, outputs, data layout, and calling convention.
   Compare against the original before scaling up.
4. **Recover native startup and presentation.** Trace entry/CRT to application
   initialization; recover window/message handling, graphics/palette presentation,
   timing, input, audio initialization, language UI, menu layouts, and CDP playback.
   Resolve the first observed Windows divergence before proceeding.
5. **Reconstruct engine dependencies.** Recover memory/file I/O and asset formats,
   surface queries, Lisa3D rendering, game state, vehicle physics, AI, race rules,
   camera, HUD, and audio using the Windows call graph. DOS naming/module hints
   are candidates that need independent Windows validation.
6. **Validate the full game, then modernize.** Compare representative races,
   controls, timing, visuals, audio, results, and menu return; extend coverage to
   tracks/cars and supported multiplayer modes. Port verified code to C11/SDL2
   with documented deviations and authentic defaults.

## 5. Evidence and acceptance criteria

Every reconstructed function needs a verified Windows address, size, signature,
ABI, source/module association where supported, and explicit evidence status.
Recover initialized data, relocations, BSS extents, and structure packing from PE
evidence. Never infer equivalence from shared asset filenames alone.

Track separately: identified/named, analyzed, C reconstructed, instruction match,
linked binary match, and runtime validation. Report compiler/relocation differences
when interpreting matching scores. A future treemap can use verified byte sizes
for area and these evidence stages for color; existing dashboards are not yet a
Windows inventory.

The focused Windows build and differential harness cover the handle initializer
and handle-ID consumer;
the active provenance auditor and tracking exports cover the Windows inventory.
LE helpers, the legacy instruction comparator and DOS runtime staging remain
historical tools, not active Windows acceptance gates. DOS compatibility is not
a requirement. Broader routine/runtime contracts still need independent recovery.

## 6. Preservation and provenance

Never overwrite original files under `Ignition/`. Stage disposable runtime copies
and isolate generated outputs. Keep the DOS inventory, timer recovery, and DOSBox
baseline as evidence about `MAINDOS.EXE`, including their unresolved failures.
Use `IGN_WIN.EXE` in verified Windows `@original` annotations when replacing
functions. Remove obsolete DOS implementation annotations with the code they
describe; any historical evidence kept remains attached to its original binary.
Do not relabel DOS addresses or inherited completion claims as Windows evidence.

The DOS implementation preservation policy is superseded. The Windows tracking
store and bounded handle-init tooling are migrated; other source modules remain
unmigrated and may be replaced in place. Their presence is not a fidelity claim.

Related guidance: [agent instructions](../AGENTS.md), [roadmap](roadmap.md),
[fidelity strategy](tracking/fidelity_strategy.md), and [tools](../tools/README.md).

## Current tracking migration (2026-10-07)

Completed: active Windows database, 1,012 authentic FPO candidates, preserved
76-byte `Mem_InitHandles` reconstruction, fresh persisted 30-case differential
emulation evidence, generic provenance audit, synchronized exports and interactive
treemap. Results carry target/routine/source/artifact hashes, compiler context and
commands; stale evidence does not count. Compilation, reconstruction, byte equality,
emulation and native validation remain separate. Native playable milestones are
unverified. The adjacent consumer is now reconstructed with its signed boundary
and negative-address contract preserved; next recover its caller's downstream
bookkeeping routine at `0x0045B360` and continue
classifying/corroborating Windows candidate extents, including non-FPO routines.

## Handle-bookkeeping milestone (2026-10-07)

The [independently recovered bookkeeping routine](ghidra/windows_handle_bookkeeping.md)
at `0x0045B360` is reconstructed as `Mem_RegisterHandle` in the existing C89
memory module. The focused DLL/emulator now covers three routines (254 original
bytes), with 30 initializer, 377 consumer and 590 bookkeeping differential
comparisons, plus eight original-only negative-cursor checks. New coverage checks
all 200 registration slots, first-zero selection, ordered effects, disabled/full
states and three-routine integration. SQLite and its synchronized exports retain
separate compilation, raw-code and emulation evidence; no instruction equality,
native layout or gameplay claim is added. The next verified dependency is
`0x0045B240`, which tests status/flags and invokes stored callbacks; recover its
full lifecycle and callback ABI before reconstruction.

## Handle-shutdown milestone (2026-10-07)

`Mem_ShutdownHandles` at `0x0045B240` is reconstructed in the existing memory
module. [Independent shutdown evidence](ghidra/windows_handle_shutdown.md) records
its initialized-flag clear, two ordered 200-slot scans, exact status/flag equality,
status clear before callback, and one-dword caller-cleanup callback ABI. The
verifier retains 30/377/590 differential comparisons and eight original-only
negative-cursor checks, adding 531 shutdown comparisons with explicit callback
models, mutation/reentry checks and four-routine integration. Four routines cover
409 original bytes. Callback body semantics, native runtime, original compiler
identity and instruction equality remain unverified. Next recover ID-based release
at `0x0045B410`, directly called by the registered callback at `0x00456210`.

## Handle-ID release milestone (2026-10-07)

`Mem_ReleaseHandleId` at `0x0045B410` is reconstructed in the memory module.
[Independent release evidence](ghidra/windows_handle_release.md) records the
single ascending 200-slot scan, clearing every status==1 entry with a matching
raw dword ID, and returning 1 whenever enabled even without a match. It invokes
no callback and ignores class flags. The verifier adds 418 comparisons while
retaining 30/377/590/531 differential comparisons and eight original-only negative
cursor checks. Five routines cover 471 original bytes. Native layout/runtime,
instruction equality, callback bodies and compiler identity remain unverified.
The registered cleanup callback's next verified dependency is `0x00456470`, called
at `0x00456244`; recover that contract before implementing the callback itself.

## Handle cleanup & font unload milestone (2026-10-07)

The registered handle cleanup callback `Font_Shutdown` at `0x00456210` (83 bytes)
and its downstream font slot unloader `Font_Unload` at `0x00456470` (88 bytes)
are reconstructed and verified in `decomp/src/geputget.c`.
[Independent font unload evidence](ghidra/windows_font_unload.md) and
[font shutdown evidence](ghidra/windows_font_shutdown.md) record the 224-glyph
presence scan, `Gfx_SpriteOp(NULL, handle)` invocation, `FontSlot` Windows packing,
handle release via `Mem_ReleaseHandleId(g_fontSubsystemHandle)`, ascending 30-slot
active scan, and uninitialized error return `1020`.
`tools/verify_font_cleanup.py` compiles a focused validation DLL and passes
123 `Font_Unload` and 71 `Font_Shutdown` differential emulation executions against
authentic PE instructions, covering uninitialized, empty, full, and sparse active
configurations with exact call-argument, state-mutation, and ABI equality.
Integrated into `tools/verify_matching.py`. Native layout, instruction equality,
and unmigrated DOS subsystems remain unverified.

## Shared random utility and validation scheduling (2026-10-24)

`Random_GetUnitFloat` at RVA `0x46180` is reconstructed in the direct `random`
module; see [Windows random helper evidence](ghidra/windows_random_unit_float.md).
Its focused verifier passes 355 original-versus-C x87-return cases and sweeps all
32,768 modeled CRT results through independent arithmetic checks. This does not
reconstruct the CRT RNG seed or validate its in-game call sites.

The broad `verify_matching.py` catalog previously launched one process per logical
CPU even though its contracts share build artifact paths. Concurrent links could
fail with access-denied errors and leave recorded artifacts stale. The suite now
runs its in-process memory contract first and serializes the shared-output jobs.
This makes final artifact hashes stable at the cost of suite wall time. It is a
validation orchestration correction; it does not add gameplay fidelity evidence.
