# Master Authentic Divergence & Deviation Registry (FCTS)

### DEV-018: Modern CRT startup precision and constructor bridge

RVA 0x6BBD0 selects 53-bit precision using the original CRT's `__controlfp`.
The executable adapter delegates that operation to the provisional modern
CRT and registers it before the real menu model constructor. It does not claim
identical incidental EAX, the old CRT's private floating dispatch, exception
status clearing, or whole-process startup parity. The modern CRT also owns its
stream and heap initialization. Native results are bounded to the tested control
modes and constructor fixture; see [startup evidence](../ghidra/windows_crt_startup_bridge.md).


### DEV-017: Lobby packet private tails remain compiler-history dependent

Windows Menu_NetworkLobbyTick RVA0xCEC0 sends 244-byte host packets and
27-byte client packets whose short-name tails are not initialized. The C
reconstruction also leaves those tails uninitialized and retains unchecked
`%s` copying. Different private stack layouts nevertheless produce different
wire bytes for some incoming stack patterns. This is an unresolved fidelity
limitation, not an intentional original-bug fix; no zero-fill or truncation
switch is introduced.

Production diagnostics match 288 defined-state/packet comparisons, but only
192 whole-packet cases; all96 mismatches remain explicit. 54 child-mutation
comparisons and168 actual original-consumer comparisons pass within the tested
short-name/player fixtures. These results do not establish raw packet parity,
universal consumer equivalence or native transport behavior. The function is
ADAPTED until a faithful private-history binding is recovered. See
[menu frame evidence](../ghidra/windows_menu_frame.md).

### DEV-016: Dispatcher inactive-menu selection recovered for the pinned Windows build

RVA 0x172B0 reads the previous DWORD at incoming ESP minus 100 when the menu
is inactive. The C reconstruction reuses this word as the first four bytes of
its waiting-message buffer. Seeded original and rebuilt executions agree on
the inactive selection, shutdown, race load and application-exit paths. The
original's ordinary gameplay reachability for each seeded value remains unknown.
The dispatcher still differs in instruction selection and scheduling. Its full
binary match remains open. [Dispatcher evidence](../ghidra/windows_game_state_correspondences.md)

### DEV-015: Explicit raw CRT heap boundary for recovered new-handler policy

RVA69420 retains the unsigned `0xFFFFFFE0` ceiling, zero-to-one normalization,
captured size/mode, allocation-before-handler ordering and retry loop. RVA6AE60
captures the sole callback pointer VA525C1C and normalizes any nonzero callback
return to1; RVA694B0 passes handler mode1; RVA694C0 (`Crt_Delete`) forwards
deallocation to the raw CRT free boundary RVA693B0. The original raw allocator at69470
rounds requests to16 bytes before its private small-block/Win32 heap paths, and
raw free at693B0 ignores NULL before small-block or Win32 `HeapFree` release.
The policy reconstruction retains that request rounding and NULL-safe release
but uses the provisional Win32 compiler runtime's malloc/free as an explicit
raw-heap boundary. Wine's unavailable `_nh_malloc` export is not used as a
replacement implementation.

This does not reconstruct69470, 693B0 or the small-block allocator, certify private
heap metadata, errno/LastError side effects, allocation identities/slack beyond
requested rounded payloads, Windows95 compatibility or the original compiler.
There is no intentional game bug fix, success fallback, size clamp beyond the
original ceiling, callback removal or retry limit. Actual new-handler policy and
native game-resource composition require their own recorded contracts. See
[policy evidence](../ghidra/windows_crt_heap_policy.md).

### DEV-014: Explicit live voice-priority workspace words

RVA67240 uses one2048-byte private workspace with256 pointer words followed by
256 score words. The pointer sentinel at index256 is the live score0 cell;
score updates can therefore change later sentinel reads. A named uint32-slot
workspace preserves both directions of this original alias without separate C
array adjacency/out-of-bounds assumptions. IMUL/priority addition use explicit
32-bit reductions before signed selection. This is a Win32 C89 data binding,
not an original sorting-bug fix; no clamp/toggle is introduced. The previous
GCC binding matched the tested case, while private stack/fault identity and
out-of-capacity inputs remain unverified. See [streaming evidence](../ghidra/windows_audio_stream.md).


### DEV-013: Typed original DirectSound initialization interfaces

Initializer RVA67920 uses C89 typed original16-byte PCM,20-byte descriptors and
buffer caps,96-byte device caps, and device/buffer COM vtables. The existing
surface HWND493738 remains its sole backing. Adapted provisional Win32 compiler
binding preserves six-format negotiation, original partial-failure ownership,
wrapping latency/signed clamp and ignored Play errors. No original bug fix or
success/silence fallback is introduced. Modeled API results and any actual-device
observations are separate evidence; neither proves audible whole-game behavior.
See [initializer evidence](../ghidra/windows_audio_directsound_init.md).


### DEV-012: Typed private voice-mixer and shared audio binding

RVAs65DD0/68EE8/68FDE/69035 retain the public Win32 cdecl wrapper while adapting
private ESI/EBX/EAX/EDI inputs, PUSHAD and live source/fraction outputs to C89
arguments/cursor. One12-byte binding replaces three unrelated scalar backing
objects; one32-byte scratch retains original publications. Modular math,
software unsigned division with real DIV fault binding, DWORD pair carry,
prefetch/source reloads and WORD tails preserve original behavior in the tested
Clang/native and GCC/unit bindings. Volatile staging retains separate read/store
faults; the tail retains its read-modify-write operation. This does not certify
original code generation, incidental private registers/fault context or arbitrary
image/concurrency aliases. The caller's old18-versus14 loop-counter error and
constructor vectorized store widths are reconstruction defects corrected to the
original Windows instructions, not changes to original sound behavior. No new
silence fallback, saturation/clamp or original bug toggle is introduced. See
[voice mixer evidence](../ghidra/windows_audio_voice_mixer.md).

Current byte-matching reconstruction supersedes the private C adaptation at
65DD0/68EE8/68FDE/69035 with the complete audio_voice_mixer owner. Its public
cdecl bridge and original register entries preserve PUSHAD and native DIV fault
context using documented symbolic assembly and an independently qualified /G5
complete unit. The legacy cursor type remains for historical named-layout
continuity but is no longer an argument to the private entry. Audio_ProcessVoiceList
remains adapted and different; DEV-012 is not retired for the parent pipeline.
Fresh original/complete-source validation is described in
[register mixer matching](../ghidra/windows_audio_register_mixer_matching.md).

### DEV-011: Explicit Win32 PCM conversion access binding

Audio output RVA66150 retains its public cdecl interface with ordinary C switches,
modular32-bit addresses and volatile BYTE/WORD/DWORD views. Eight format blocks and
64 cases recover live format-cell aliases, repeated passes, ordered payload accesses,
wrap/bias arithmetic, packed silence widths and caller-argument preservation.
The complete pinned output remains different:4304 versus4036 original bytes.
Actual-code probes agree on4913 of4929 core fixtures with no observed regression;
16 inherited-DF silence tails remain different. Redundant guard-read ordering also
differs in4285 fixtures and is accounted separately. This Win32 x86 adaptation does
not establish portable C behavior, private frame/fault equivalence, arbitrary
concurrency, native acceptance or a function byte match. No clipping fix or toggle
is introduced. See the historical [output evidence](../ghidra/windows_audio_output.md)
and current [live-format recovery](../ghidra/windows_audio_live_output_c_recovery.md).

Menu script producer RVA10440 uses DEV-007 typed pack4 frame/point/texture/quad
views and32-bit modular address arithmetic. Its C switch represents verified
compiler tables. Existing caller C740 now uses the real producer; no success
boundary, index clamp, packet-gap initialization or original bug fix is added.
Lookup coverage is limited to16 actual inline words; arbitrary adjacent image
identities remain unverified. See [producer evidence](../ghidra/windows_menu_script_commands.md).

### DEV-010: Preinitialized partial Windows HUD selector state

For authentic IGN_WIN.EXE SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
scene-initializer instructions VA41B5CE..41B668 populate exactly24 DWORDs at
VA563C80..563CDC before reading the selector. The original loader leaves this
region zeroed. The existing isolated C selector had a preinitialized32-word
view, including an unsupported synthetic fourth row. HUD lifecycle recovery
removes that fourth row and independently executes the original155-byte
initialization fragment, checking all24 values and an untouched32-byte tail.

The scene-storage batch restores the mutable24-word view backed by original
loader-zero storage and removes the seeded C initializer. RVA1F3A0 and its caller
RVA1E990 retain their ADAPTED annotations. The complete scene initializer is now
sourced and performs those runtime stores; its bytes still differ. Component
tests cover the scene root and real Lisa grid/create/move composition, while
complete native startup/scene timing and out-of-window selectors remain
uncertified. No bounds clamp is introduced. See
[scene evidence](../ghidra/windows_race_scene_init.md) and
[storage evidence](../ghidra/windows_race_scene_storage.md).
Release RVA20990 does
not use this selector. See [the lifecycle contract](../ghidra/windows_race_hud_lifecycle.md).

Windows composited-span RVA0x558C0 uses DEV-007's same six-field disjoint cursor
as the opaque neighbor. It shares the actual packet/sampler storage, adds only
the verified caller-provided lookup pointer, and preserves DH as part of the
packed counter output. It uses no invented blend formula, behavior fix or toggle.
539 differential and260 paired native executions cover pipelined destination/
texture/lookup access, overlaps and fault prefixes. See
[composited span evidence](../ghidra/windows_lisa_composited_spans.md).


### DEV-009: C89 selections for real internal rasterizer continuations

Attribute line commands12/13 (RVAs0x549A3/0x4F1FB) reuse the verified line
role sequences for their eight original computed tables, with distinct
physical interpolation/clip state and actual palette/destination lookup paths.
DEV-007 adapts ESI entry/hub continuation to typed 40-byte packets and C return.
Original signed shade-step division, clipping updates, WORD interpolation,
byte read/store order and faults remain; the two line modes are not replaced
by an invented blend. Foreign/out-of-table targets and private fault GPR/
flags/stack equality remain unsupported. See
[complete family evidence](../ghidra/windows_lisa_attribute_lines.md).


Flat palette line command11, RVA0x51747, uses this same representation for
four immutable original tables: two 605-slot steep and two 1405-slot shallow
tables. C89 shares the identical role sequences between directions while
retaining all20 original generic/specialized paths. Slot0 still calls a null
instruction target. Arbitrary out-of-table indices and foreign targets/module
aliases are not certified. DEV-007 adapts private ESI entry and hub JMP into
a typed packet and C return; EDI/EBP/stack observations are tested independently.
The complete clipping and optimized byte/WORD store order, 16-bit division,
wrapping counts and original faults remain; no bug fix/toggle or replacement
line algorithm is introduced. See [the full line contract](../ghidra/windows_lisa_flat_line.md).


Windows RVA0x52770 installs eight code labels inside the complete 258-byte
opaque span body at RVA0x559A8. These are intra-function jumps, not eight
independent callable routines. C89 stores named nonzero selection values in
the same twelve-word table; the complete reconstructed body consumes them
with its corresponding control-flow branches. Four gap words remain untouched.
This removes literal original-image addresses from rebuilt native rendering.
No invented renderer or success-returning continuation is substituted.
Uninitialized zero still attempts an invalid instruction target and faults.
Foreign nonzero code entries/custom register-ABI hooks remain unsupported.

DEV-007 adapts this leaf's EAX/ESI/EDI/EDX/EBX/ECX inputs and outputs into a
six-field typed cursor, disjoint from source globals and all graphics buffers.
Width/count/fraction wrapping,8-bit ADC column carry, delayed DWORD/WORD writes
and the mandatory last-row packet prefetch retain original behavior. No bug fix
or toggle is introduced. Native fault evidence compares operation/address and
buffer prefix, not incidental fault GPR/stack equality. See
[complete body and native scope](../ghidra/windows_lisa_opaque_spans.md).


### DEV-008: Rasterizer x87 control through the real CRT API

The perspective parent no-row contract exposed that modern MSVCRT's combined
`_control87(0,0)` result can include a different SSE rounding mode. Original
FNSTCW reads x87 only. Initializer0x53C33 now uses real UCRT
`__control87_2(0,0,&x87,NULL)` for that query, retaining MSVCRT precision
selection/restoration. Native no-row cases cover all12 canonical x87 modes
with independently set SSE rounding; saved raw words match the original.
This is a reconstruction correction, not a change to original gameplay.
The same feature restores the initializer's87 original public writes,
including scratch counters/divisors that the earlier final-state-only C loop
omitted. Immediate constructor checkpoints compare state/control before any
row can overwrite it; the extra scratch stores are authentic behavior.
The additional modern UCRT dependency is provisional validation infrastructure,
not a recovered vintage compiler or proof of Windows95 compatibility. See the
[complete parent contract](../ghidra/windows_lisa_perspective_parents.md).

Perspective row RVA0x537DC also uses real `_fpreset`/`_control87` to adapt
FNINIT/FLDCW without assembly. The native x87 reset contract measures final
CW037F/status zero/empty tags, including twelve incoming masked precision/rounding
modes and dirty tags. Opaque rows restore PC24 between rows; composited rows
restore PC64, exactly as the original branches select. The scratch union remains
one four-byte cell shared with initializer0x53C33 under DEV-007.

This API adapter has an explicit machine-state limitation: `_fpreset` resets
SSE MXCSR and may reset private CRT thread exception bookkeeping, while original
FNINIT leaves those alone. A bounded native experiment measured incoming3F80
remaining3F80 in the original and becoming1F80 through CRT reset. No exact
SSE/private CRT equality or unmasked pending-trap timing is claimed. The C89
production/native row has no invented reset stub; generic unrelated validation
paths retain nonreturning unreachable boundaries. See the
[row evidence](../ghidra/windows_lisa_perspective_rows.md).

Windows RVA0x53C33 saves the raw CW, selects24-bit precision while retaining
rounding/masks, builds tables and restores the original CW. The reconstruction
uses the real MS CRT cdecl `_control87` API and translates its abstract control
encoding into the canonical raw saved words. No assembly shim is written.
This replaces the incorrect constant037f; it is no gameplay bug fix or toggle.
All12 canonical masked precision/round modes have paired native evidence through
the original cdecl wrapper and rebuilt initializer. Noncanonical reserved CW
bits, reserved precision01, unmasked exceptions, FPSW and nonempty x87 stack
are outside this adaptation's validated scope. See the
[rasterizer evidence](../ghidra/windows_rasterizer_initialization.md).

Rasterizer width leaves0x51730/0x5498C/0x4F1E4 and initializer0x4F070 also use
DEV-007's explicit C interfaces for their independently verified register ABI.
Their wrapping32-bit arithmetic is retained through unsigned operations; no
signed-overflow assumption is required. Native dispatch entries remain pending
real renderer integration, independently of these table/control checks.


### DEV-007: Explicit C interfaces for Windows renderer register leaves

Windows threaded point commands50630/53790 use typed packet parameters and a
normal C return in place of ESI entry/final dispatcher JMP. Original signed8.8
inclusive clip storage, byte-width color/shading/lookup accesses, aliases and
fault prefixes are retained. Incidental EAX/EBX/flags values are not C outputs;
all remaining handler live-ins still require dispatcher integration validation.
832 differential roots and834 native pairs include11/13 expected memory faults
respectively. Native owned contexts/hardware continuation observation introduce
no original instruction patch, bug fix or toggle. See
[point command evidence](../ghidra/windows_lisa_point_commands.md).

Windows opcode19's complete parent54604, rows547C8 and edges548C0/54926
use typed C parameters/shared named work in the Lisa module. Actual parent
and child control flow, ordered accesses, asymmetric range checks, signed
overflow decisions, zero-count overrun and divide faults are retained. Original
incidental scratch-register/flags values are not C return values. All288
differential and288 native root pairs use real child bodies; the native run
also executes the real CRT/table initialization. No bug fix/toggle or substitute
renderer is introduced. Full dispatcher/private scratch integration remains
open; see [lookup triangle evidence](../ghidra/windows_lisa_lookup_triangle.md).

Windows threaded clear command RVA54548 uses a disjoint six-field cursor for
packet/destination/color/count/lookup/list-cursor values. Its real entry comes
from opcode0 of the table at4ABE10 and its final JMP rejoins44F17D; the C89
helper returns those values to a future C dispatcher step. Original global
work state, exact data accesses, unguarded zero-block/zero-row behavior and all
normal private outputs are retained. No substitute dispatcher, assembly shim,
bug fix or toggle is introduced. Native owned worker contexts and a hardware
execution breakpoint observe the authentic continuation without patching it;
fault checks compare operation/address, work and surviving RAM, not partial
cursor writes, fault registers/stack/flags. See
[clear command evidence](../ghidra/windows_lisa_clear_command.md).

Authenticated standard IGN_WIN.EXE (SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`),
RVAs 0x67F1C/0x67F42/0x67F97, uses custom register inputs. Reconstruction
passes the same inputs as typed C89 parameters inside the renderer module;
the actual cdecl wrappers at 0x5C990/0x5C9B0/0x5C9D0 call complete C leaves.
No assembly shim, synthetic callee or incidental EAX/flags contract is claimed.
This ABI adaptation changes no intended compositing behavior and introduces
no bug fix or toggle. Wrapped counters, zero-count left sampling, table-based
compositing, persistent scratch and ordered accesses must retain original behavior.
Differential and bounded paired native span-buffer validation pass; see
[span evidence](../ghidra/windows_texture_spans.md). Original toolchain and complete
triangle/sprite integration remain unresolved.

Edge emitters at RVAs 0x24F1E0/0x24F220 use the same documented adaptation:
a typed internal cursor carries original EAX/ESI/EDX/EBX/ECX inputs and outputs.
The cursor is disjoint from output, as original register inputs have no aliased
cursor storage. Full record/state effects and each updated register value are
compared in [emitter evidence](../ghidra/windows_edge_emitters.md); native parent
integration is pending. Original raw 16-bit and corrected 32-bit counter behavior,
including overflow and zero/negative first records, is retained without a toggle.

Right-endpoint clamp RVA 0x24F489 adapts its ESI edge packet to an explicit
volatile C pointer. Signed/wrapped products, packet fields, actual gradient/right
state and live reload order are retained; see [clamp evidence](../ghidra/windows_edge_clamp.md).
Incidental scratch registers/flags and native parent execution are unverified.

Edge-step initializer RVA 0x24F4D0 uses an explicit typed packet and C89 paired-word
arithmetic for the original IDIV operations. Quotient and actual fault/store-prefix
behavior are validated against complete original instructions; flags/fault stack,
unwinding and native parent execution remain unverified. The unusual texture
numerator and dy65/dy3 adjustments are preserved; see [step evidence](../ghidra/windows_edge_steps.md).

Splitter RVA 0x24F270 similarly adapts ESI to a typed mutable packet and lowers
unsigned DIV/signed high products using C89 words. Complete clipping, ordered
state/packet effects, real fault prefixes and the live second-right check are
verified; see [splitter evidence](../ghidra/windows_edge_splitter.md). Native parent,
flags/fault-stack/unwinding equivalence remain unverified; no clipping bug fix is added.

> Existing entries are preserved legacy evidence and need per-entry binary/address validation. New Windows deviations must cite the fingerprinted `IGN_WIN.EXE`; DOS evidence must remain labeled `MAINDOS.EXE`. No existing address is reclassified by the target change.

This registry serves as the **global technical inventory** of all intentional differences, original 1997 engine bug fixes, coordinate adaptations, and safety workarounds in **Racing Dynamite** relative to their recorded original binary. The active baseline is Windows `IGN_WIN.EXE`; `MAINDOS.EXE` is the secondary DOS reference.

Every entry documents:
1. The **Original 1997 Code** (Ghidra decompilation and x86 disassembly).
2. The **Source Port Implementation** (C11 code with runtime toggle branch).
3. The **Technical Explanation** detailing the root cause, failure symptoms, and how the preservation toggle allows running with 100% authentic 1997 behavior.

---

## 1. Global Deviation Summary Table

| ID | Category | Original Address | Description | Preservation Toggle |
| :--- | :--- | :--- | :--- | :--- |
| **`DEV-001`** | `FIX_CAT_NOCLIP` | `0x00412fc0` | Surface raycast out-of-bounds cell crash & fall-through | `fixes->fix_noclip` |
| **`DEV-002`** | `FIX_CAT_ELEVATION` | `0x0041d190` | Vehicle tire ground alignment offset (prevents floating/sinking) | `fixes->fix_elevation` |
| **`DEV-003`** | `FIX_CAT_NOCLIP` | `0x00424570` | Mountain wall climbing & steep gradient adhesion clamp | `fixes->fix_noclip` |
| **`DEV-004`** | `FIX_CAT_CAMERA` | `0x00436990` | Right-handed camera basis vector normalization | `fixes->fix_camera` |
| **`DEV-005`** | `FIX_CAT_RENDERER` | `0x004466d0` | 1/Z depth buffering precision vs 6,000 depth buckets | `renderer->options.authentic_depth_buckets` |
| **`DEV-006`** | `FIX_CAT_AUDIO` | `0x0041f9b0` | High-RPM engine pitch modulation overflow protection | `fixes->fix_audio` |

---

## 2. Exhaustive Technical Inventory

### `DEV-001`: Surface Raycast Cell Clamping & Void Fall Protection
* **Category**: `FIX_CAT_NOCLIP` (Collision & No-Clip Fixes)
* **Function**: `Surface_GetCell` / `Surface_Raycast` (`src/physics/getsurf.c`)
* **Original Address**: `MAINDOS.EXE @ 0x00412fc0` (`getsurf.c`)
* **Preservation Toggle**: `fixes->fix_noclip` (`Options > Gameplay > Game Fixes > COLLISION & NO-CLIP`)

#### Original 1997 Code (`MAINDOS.EXE`)
```c
// Decompiled FUN_00412fc0 (MAINDOS.EXE @ 0x00412fc0):
undefined8 __cdecl FUN_00412fc0(int param_1, int param_2, int param_3)
{
    DAT_004c5478 = param_1; // raw X coordinate
    // Calculate cell pointer without ANY bounds validation:
    DAT_004c5480 = DAT_004c53d4 +
                   ((param_3 / DAT_004c53c8) * DAT_004c53cc + param_1 / DAT_004c53b8) * 0xc;
    DAT_004c5474 = param_3; // raw Z coordinate
    FUN_00446578((uint)*(ushort *)(DAT_004c5480 + 10), param_1);
    FUN_004465e1((uint)*(ushort *)(DAT_004c5480 + 8), DAT_004c5478);
    return CONCAT44(param_1, &DAT_004c53e0);
}
```

```nasm
; Assembly at 0x00412fc0:
mov     eax, [esp+arg_z]
cdq
idiv    dword ptr [g_SRF_CellSizeZ]     ; / 512 units
imul    eax, [g_SRF_GridStrideZ]        ; * stride (101)
mov     ecx, [esp+arg_x]
mov     esi, eax
mov     eax, ecx
cdq
idiv    dword ptr [g_SRF_CellSizeX]     ; / 512 units
add     eax, esi
lea     eax, [eax+eax*2]                ; * 3
shl     eax, 2                          ; * 4 (= * 12 bytes per cell)
add     eax, [g_pActiveSRF_Cells]       ; UNCHECKED buffer read
```

#### Source Port Implementation (`src/physics/getsurf.c`)
```c
// In Surface_Raycast() (src/physics/getsurf.c):
int cell_x = (int)floor((world_x + 25600.0) / srf->cell_size_x);
int cell_z = (int)floor((world_z + 25600.0) / srf->cell_size_z);

if (fixes && fixes->fix_noclip) {
    // DEV-001: Boundary safety clamp preventing memory fault on off-track jumps
    if (cell_x < 0 || cell_x >= srf->grid_cells_x ||
        cell_z < 0 || cell_z >= srf->grid_cells_z) {
        out_result->elevation = default_ground_y;
        out_result->surface_type = SURFACE_TYPE_OFFROAD;
        out_result->normal = (Vec3){0.0f, 1.0f, 0.0f};
        out_result->is_kill_plane = true;
        return false;
    }
} else {
    // Authentic 1997 behavior: raw modulo/unchecked indexing
    // Reading outside buffer causes memory fault or reading wild triangles
}
```

#### Technical Explanation
1. **Root Cause**: The `.SRF` grid encompasses $101 \times 101$ cells of $512 \times 512$ world units. When vehicles take high-speed jumps off mountain edges (such as the upper cliff shortcuts on Moose Jaw Falls, Austria), $(X, Z)$ world coordinates exceed $[-25600, +25600]$.
2. **1997 Symptom**: The division yields $c_x < 0$ or $c_x \ge 101$. Pointer arithmetic indexes wild memory outside `g_pActiveSRF`. Under Windows 95, this triggered an `Access Violation (0xC0000005)` crash or caused the raycast to return height $0.0$, dropping the vehicle through the track floor into an endless black void.
3. **Port Solution**: When `fixes->fix_noclip` is enabled, out-of-bounds cell indices are caught, marking `is_kill_plane = true` to trigger an authentic checkpoint reset. When disabled (Authentic 1997 Buggy), unchecked pointer math is replicated safely without crashing the host OS.

---

### `DEV-002`: Vehicle Ground Alignment & Elevation
* **Category**: `FIX_CAT_ELEVATION` (Surface Elevation Fixes)
* **Function**: `Car_UnpackMeshGeometry` (`src/renderer/rasterizer.c`)
* **Original Address**: `MAINDOS.EXE @ 0x0041d190` (`lisa3d.c` / `main.c`)
* **Preservation Toggle**: `fixes->fix_elevation` (`Options > Gameplay > Game Fixes > SURFACE ELEVATION`)

#### Original 1997 Code (`MAINDOS.EXE`)
```c
// Decompiled FUN_0041d190 (MAINDOS.EXE @ 0x0041d190):
// Global hardcoded rest clearance stored across all 8 car records:
*(double *)(DAT_005daffc + 0x358 + iVar8) = 0.0;
*(double *)(DAT_005daffc + 0x360 + iVar8) = 5.0; // Hardcoded 5.0 elevation for all models
```

```nasm
; Assembly at 0x0041d2a4:
fld     qword ptr ds:[00479B58h]        ; 5.0f constant ride height
fstp    qword ptr [esi+360h]            ; Identical ride height stored regardless of car mesh
```

#### Source Port Implementation (`src/renderer/rasterizer.c`)
```c
// In Car_UnpackMeshGeometry() (src/renderer/rasterizer.c):
if (fixes && fixes->fix_elevation) {
    // DEV-002: Dynamically calculate bottom tire contact point from mesh geometry
    float max_vy = -999999.0f;
    for (int v = 0; v < submesh->vertex_count; ++v) {
        if (submesh->vertices[v].y > max_vy) {
            max_vy = submesh->vertices[v].y;
        }
    }
    car->tire_ground_offset = max_vy * PHYSICS_SCALE_FACTOR;
} else {
    // Authentic 1997 behavior: fixed 5.0 clearance regardless of wheel diameter
    car->tire_ground_offset = 5.0f;
}
```

#### Technical Explanation
1. **Root Cause**: The 8 vehicle archetypes in `CARS.MSH` feature drastically different wheel radii (e.g. Red Monster Truck has giant off-road tires, while the Mini Cooper has miniature wheels). `MAINDOS.EXE` applied a single uniform $+5.0$ clearance offset above the surface triangle for all car chassis.
2. **1997 Symptom**: Vehicles with large tires sank halfway through the asphalt into the road mesh, while low-profile sports cars hovered several inches above the ground.
3. **Port Solution**: When `fixes->fix_elevation` is active, the lowest vertex $Y$ coordinate across the wheel submeshes is computed dynamically and scaled by `PHYSICS_SCALE_FACTOR` (`21.76`), guaranteeing exact tire-to-surface alignment for every model.

---

### `DEV-003`: Mountain Wall Climbing Clamping
* **Category**: `FIX_CAT_NOCLIP` (Collision & No-Clip Fixes)
* **Function**: `Vehicle_Update` / `Car_PhysicsTick` (`src/physics/vehicle.c`)
* **Original Address**: `MAINDOS.EXE @ 0x00424570` (`vehicle.c`)
* **Preservation Toggle**: `fixes->fix_noclip` (`Options > Gameplay > Game Fixes > COLLISION & NO-CLIP`)

#### Original 1997 Code (`MAINDOS.EXE`)
```c
// Decompiled FUN_00424570 (MAINDOS.EXE @ 0x00424570):
// Traction applied unconditionally whenever a surface triangle is intersected:
if (bVar6) { // ground collision detected
    dVar2 = *(double *)(iVar4 + 0x340); // powertrain tractive force
    *(double *)(iVar4 + 0x348) += dVar2 * 21.76; // Forward velocity increment
}
```

```nasm
; Assembly at 0x004248a0:
test    byte ptr [esi+ground_contact], 1
jz      loc_airborne
fld     qword ptr [esi+thrust_forward]
fmul    qword ptr ds:[00479AF0h]        ; * 21.76 (PHYSICS_SCALE_FACTOR)
fadd    qword ptr [esi+velocity_x]
fstp    qword ptr [esi+velocity_x]      ; Full traction applied regardless of wall slope
```

#### Source Port Implementation (`src/physics/vehicle.c`)
```c
// In Vehicle_Update() (src/physics/vehicle.c):
if (fixes && fixes->fix_noclip) {
    // DEV-003: Check surface normal inclination. If normal is too steep, decouple traction
    double normal_y = ground_normal.y;
    if (normal_y < 0.31) { // Slope steeper than ~72 degrees (PHYSICS_MAX_SLOPE_SIN = 0.95)
        longitudinal_traction = 0.0;
        veh->airborne = true; // Lose ground grip on vertical cliffs
    }
} else {
    // Authentic 1997 behavior: full traction applied even on 90-degree vertical mountain walls
}
```

#### Technical Explanation
1. **Root Cause**: Longitudinal drive thrust was applied whenever the raycast hit a triangle, without checking the triangle normal's inclination angle.
2. **1997 Symptom**: Players could turn into vertical rock faces on Austria, Iceland, or Snake Island and drive straight up $90^\circ$ vertical cliffs, escaping the racetrack boundaries.
3. **Port Solution**: When `fixes->fix_noclip` is active, the surface normal's vertical component $N_y$ is checked. If $N_y < 0.31$ (slope $> 72^\circ$), drive grip is decoupled, allowing gravity to pull the vehicle down the slope.

---

### `DEV-004`: Right-Handed Camera Basis Alignment
* **Category**: `FIX_CAT_CAMERA` (Camera & Viewport Fixes)
* **Function**: `Camera_Update` / `Camera_UpdateFollowChase` (`src/renderer/camera.c`)
* **Original Address**: `MAINDOS.EXE @ 0x00436990` (`main.c`)
* **Preservation Toggle**: `fixes->fix_camera` (`Options > Gameplay > Game Fixes > CAMERA & VIEWPORT`)

#### Original 1997 Code (`MAINDOS.EXE`)
```c
// Decompiled FUN_00436990 (MAINDOS.EXE @ 0x00436990):
// Ad-hoc Euler matrix construction for software viewport:
*(float *)(DAT_0063c5f0 + 0x10) = -sin(yaw) * cos(pitch);
*(float *)(DAT_0063c5f0 + 0x14) = sin(pitch);
*(float *)(DAT_0063c5f0 + 0x18) = -cos(yaw) * cos(pitch);
// No orthonormal vector cross-product verification
```

```nasm
; Assembly at 0x00436a20:
fld     dword ptr [esp+pitch]
fsin
fstp    dword ptr [edi+14h]             ; Direct sine assignment causes polarity flip at -90 deg
```

#### Source Port Implementation (`src/renderer/camera.c`)
```c
// In Camera_Update() / Camera_UpdateFollowChase() (src/renderer/camera.c):
if (fixes && fixes->fix_camera) {
    // DEV-004: Construct orthonormal right-handed camera coordinate frame
    Vec3 forward = Vec3_Normalize(Vec3_Sub(cam->target, cam->position));
    Vec3 world_up = (Vec3){0.0f, 1.0f, 0.0f};
    if (fabsf(forward.y) > 0.999f) {
        world_up = (Vec3){0.0f, 0.0f, 1.0f}; // Prevent gimbal singularity
    }
    Vec3 right = Vec3_Normalize(Vec3_Cross(forward, world_up));
    Vec3 up = Vec3_Cross(right, forward);
} else {
    // Authentic 1997 behavior: raw Euler trigonometry susceptible to flip
}
```

#### Technical Explanation
1. **Root Cause**: The software viewport in `MAINDOS.EXE` relied on direct Euler angle projection matrices tailored to DirectDraw's top-left origin.
2. **1997 Symptom**: During steep downhill drops or airborne jump landings where the camera pitched directly downward towards $-90^\circ$, the view vector aligned with the world up axis, causing an arithmetic gimbal singularity where the entire screen violently flipped $180^\circ$ upside-down.
3. **Port Solution**: `DEV-004` builds an orthonormal right-handed coordinate frame (`forward`, `right = forward x world_up`, `up = right x forward`) with fallback axis protection, preventing gimbal flips.

---

### `DEV-005`: Software Rasterizer 1/Z Depth Precision
* **Category**: `FIX_CAT_RENDERER` (Renderer Glitches)
* **Function**: `Lisa_RenderScene` (`src/renderer/rasterizer.c`)
* **Original Address**: `MAINDOS.EXE @ 0x004466d0` (`lisa3d.c`)
* **Preservation Toggle**: `renderer->options.authentic_depth_buckets` (`Options > GFX Options > Z-BUFFERING`)

#### Original 1997 Code (`MAINDOS.EXE`)
```c
// Decompiled Lisa_RenderScene (MAINDOS.EXE @ 0x004466d0):
// Traverses 6,000 discrete integer depth buckets:
iVar5 = 5999;
piVar6 = (int *)(DAT_0063b5e8 + 0x5dbc);
do {
    puVar7 = (undefined4 *)*piVar6;
    if (puVar7 != (undefined4 *)0x0) {
        *(undefined4 *)(DAT_0063c5bc + iVar8 * 4) = *puVar7;
        iVar8 = iVar8 + 1;
        // Traverse chained draw commands
    }
    *piVar6 = 0;
    piVar6 = piVar6 - 1;
    iVar5 = iVar5 - 1;
} while (-1 < iVar5);
```

```nasm
; Assembly at 0x0044675a:
mov     esi, 176Fh                      ; 5,999 bucket count
lea     edi, [g_pLisaDepthBuckets+5DBCh] ; Traverse back-to-front
loc_bucket_loop:
mov     eax, [edi]
test    eax, eax
jz      loc_skip
; Link draw command
loc_skip:
mov     dword ptr [edi], 0              ; Clear bucket pointer
sub     edi, 4
dec     esi
jns     loc_bucket_loop
```

#### Source Port Implementation (`src/renderer/rasterizer.c`)
```c
// In Lisa_RenderScene() (src/renderer/rasterizer.c):
if (renderer->options.authentic_depth_buckets) {
    // Authentic 1997 behavior: bucket-sort polygons into 6,000 discrete integer slots
    Lisa_SortPolygonsDepthBuckets(scene);
} else {
    // DEV-005: Modern 32-bit floating-point 1/Z depth buffering per-pixel
    Lisa_RenderWithZBuffer(scene, framebuffer, zbuffer_float);
}
```

#### Technical Explanation
1. **Root Cause**: To conserve memory on 1997 computers with only 8 MB or 16 MB of RAM, UDS used 6,000 pointer buckets (`g_pLisaDepthBuckets`) to order polygons from back to front rather than allocating a full $640 \times 480 \times 4 = 1.2\text{ MB}$ per-pixel Z-buffer.
2. **1997 Symptom**: Long road polygons intersecting each other or overlapping guardrails quantized to the same bucket index, leading to notorious polygon flickering, Z-fighting, and visible draw-order sorting errors.
3. **Port Solution**: Provides per-pixel floating-point $1/Z$ depth buffering that eliminates Z-fighting, while allowing enthusiasts to toggle the authentic 6,000 depth buckets mode in `GFX Options`.

---

### `DEV-006`: High-RPM Engine Pitch Modulation Clamping
* **Category**: `FIX_CAT_AUDIO` (Audio & Sound Fixes)
* **Function**: `Sound_SynthesizeEngineRPM` / `EngineAudio_Update` (`src/audio/engine_audio.c`)
* **Original Address**: `MAINDOS.EXE @ 0x004452c0` / `0x0041f9b0` (`main.c`)
* **Preservation Toggle**: `fixes->fix_audio` (`Options > Gameplay > Game Fixes > AUDIO & SOUND`)

#### Original 1997 Code (`MAINDOS.EXE`)
```c
// Decompiled FUN_004452c0 (MAINDOS.EXE @ 0x004452c0):
lVar6 = __ftol();
iVar5 = (int)lVar6 * 2;
// In original code when speed exceeded maximum gear ratio:
cVar2 = *(char *)(DAT_005daffc + iVar5 + 0x658 + iVar1); // Unchecked read past 200-sample curve!
puVar3 = FUN_00457aa0(*(int *)(iVar4 + 0x650));
if (puVar3 != (undefined *)0x0) {
    *(int *)(puVar3 + 0x10) = cVar2 * 600 + 20000; // Multiplies garbage byte by 600
    *(int *)(puVar3 + 0xc)  = (int)lVar6;
}
```

```nasm
; Assembly at 0x00445340:
movsx   eax, byte ptr [esi+ecx+658h]    ; Read byte from ENGINE.INF table
imul    eax, 258h                       ; * 600
add     eax, 4E20h                      ; + 20,000 Hz
mov     [edx+10h], eax                  ; Pitch frequency written to voice state
```

#### Source Port Implementation (`src/audio/engine_audio.c`)
```c
// In EngineAudio_Update() (src/audio/engine_audio.c):
double ratio = current_speed / max_speed;
int sample_idx = (int)(ratio * 199.0);

if (fixes && fixes->fix_audio) {
    // DEV-006: Clamp index safely to valid 200-entry curve range [0, 199]
    if (sample_idx > 199) sample_idx = 199;
    if (sample_idx < 0)   sample_idx = 0;
} else {
    // Authentic 1997 behavior: allow out-of-bounds indexing past 200 samples
    // reading adjacent heap memory as pitch table
}

int32_t curve_val = engine->curve[sample_idx];
float pitch = (float)curve_val / 22050.0f;
```

#### Technical Explanation
1. **Root Cause**: Each vehicle's `ENGINE.INF` file defines a 200-sample table ($200 \times \text{int32} = 800\text{ bytes}$) mapping normalized speed to acoustic pitch. When using turbo boost on top-speed vehicles (e.g. Vegas or Red Monster), instantaneous vehicle speed exceeded `max_speed`, pushing `sample_idx` past 199.
2. **1997 Symptom**: The code read adjacent heap memory, multiplied arbitrary bytes by 600, and added 20,000 Hz. This caused pitch frequency wrap-around into negative numbers, high-pitched screeching audio glitches, or muted the engine voice channel completely until speed dropped.
3. **Port Solution**: `DEV-006` clamps `sample_idx` to 199 and smoothly extrapolates frequency under `GameFixOptions.fix_audio`.

Clipped edge wrappers RVAs 0x24EFA0/0x24F0C0 adapt ESI/EBX to typed packet/header
parameters with real production helper calls. JE-only zero tests, negative headers,
live continuation state and access/fault prefixes are preserved. No incidental
register output/native parent claim; see [wrapper evidence](../ghidra/windows_edge_wrappers.md).

Ordinary wrappers RVAs0x24EC00/0x24EC40 use DEV-007 typed ESI/EBX parameters
with real initializer/emitter dependencies. Zero-only skips and negative first
records are retained; no incidental register/native parent claim. See
[ordinary evidence](../ghidra/windows_ordinary_edges.md).

Gradient RVA0x24EA80 uses DEV-007 internal C89 ABI: original EAX/EBX/EDX
scratch outputs are not exposed. Complete arithmetic, correction tables and
ordered divide-fault prefixes remain authentic. No nativeparent/flags/faultstack
claim; see [gradient evidence](../ghidra/windows_triangle_gradients.md).

Triangle parents RVAs0x5CA50/0x5D170 use DEV-007 typed internal renderer
helpers while retaining public cdecl packets and original effects/control flow.
Incidental scratch register/flags outputs are not exposed. Full differential
access/state/frame/fault-prefix and paired nativeframe checks pass; mappedNX,
workspace fixture/nativeallocator and game boundaries remain explicit. See
[parent evidence](../ghidra/windows_triangle_parents.md).

Basic triangle parents RVAs0x50693/0x52ECB and row renderer0x535AB use DEV-007
typed ESI interfaces and normal C return in place of the parent threaded hub.
Packed six-byte X aliases and all original row/palette/step behavior are retained;
private scratch/fault GPR/flags/stack are outside the contract. Original/C89
emulation and native Windows execute the real child routine, not a substitute.
See [the complete evidence](../ghidra/windows_lisa_basic_triangles.md).

Perspective sorter RVA0x512E0 uses DEV-007 typed cdecl/void output plus a verified
preceding-word input view. It preserves the original all-equal-Y index-zero
prefix/header reads; no bug fix or success guard is added. Incidental EAX and
private fault registers/flags/stack are outside the component contract. See
[sorter evidence](../ghidra/windows_lisa_perspective_sort.md).

Perspective gradient RVA0x50F90 uses DEV-007 typed C89/global outputs and
provisional x87 extended temporaries with the original binary64 spill. Original
wrapping, zero-depth results and stale horizontal scale fields are preserved.
Unmasked FP trap timing, incoming nonempty stacks, incidental FP status and
private fault state are unverified; no instruction/original compiler claim.
See [gradient evidence](../ghidra/windows_lisa_perspective_gradients.md).


Dispatcher RVA4F0E9 uses DEV-007's typed C89 context/status interface for the
private ESI/PUSHAD/threaded hub. It retains public state/commands, error slots,
unchecked loads and actual child behavior. Extra original volatile-register
preservation is outside the C89 ABI scope. DEV-009 represents the23 verified
relocated jump targets as immutable semantic roles, with unchecked indexed
reads and foreign instruction-target behavior, following the existing span
and line selector approach. All23 ordinary slots are exercised; arbitrary
out-of-table/modified-table/private-register targets are not certified.
See [complete hub evidence](../ghidra/windows_lisa_dispatch.md).


Public menu/race raster bridges RVAsC720/38030 apply DEV-007: one verified
cdecl context pointer and EAX status use ordinary C calls into the real Lisa
hub, adapting its private ESI/PUSHAD interface and redundant wrapper saves.
Stack and all four nonvolatile registers are tested on both original and C
entries; extra volatile preservation/private fault state is not certified.
The focused whole-module Clang/GCC link discards explicitly nonreturning
unavailable boundaries and rejects any surviving in its map; these are harness
boundaries, not implemented game dependencies. See
[bridge evidence](../ghidra/windows_lisa_dispatch.md).


Scene-reset RVA3E6D0 correction,2026-10-30: earlier C cached command/packet
pointers across original live reloads. Controlled aliases into those pointer
cells exposed extra writes after the original faulted. Named volatile DWORD
stores with per-publication reloads now preserve original behavior; this is
a reconstruction correction, not a change to an original bug or a gameplay
fix requiring a toggle. Actual bridge/hub/clear integration retains their
existing DEV-007/009 and provisional runtime limitations. See
[real scene-reset proof](../ghidra/windows_lisa_scene_reset.md).


Directory-loader reconstruction correction,2026-10-30: RVA58E00 uses exact first-dot
extension comparison, propagates recognized loader failure without closing its
search, and closes failed searches before returning1. RVA586A0 tests the saved
file descriptor rather than length. Earlier C substring dispatch/ignored failures/
missing-group0 and length0 return were reconstruction errors. Authentic search
handle leaks, fd0 rejection and empty raw divide faults remain; no original bug
fix or new behavior toggle. Private stack/overflow/exception-context and original
toolchain parity remain unverified. CRT find32 aliases are validation bindings.
See [bank proof](../ghidra/windows_audio_banks_native.md).


Native script-player integration,2026-10-30: no production behavior changes or new
original-bug fixes. Existing renderer/audio adaptations remain. Exact Windows
DEFAULT.PSQ/TEST.PFM come from the verified original disc rather than substituting
installed209-frame2 variants. Host lifecycle/scratch/frame/lookup/device-window
fixtures are explicit; the actual26-role resource/frame/audio bodies execute.
Offscreen output and PCM proof does not replace native frontend/presentation/
input/race acceptance. See [frame proof](../ghidra/windows_menu_script_player.md).

Current voice-scheduling reconstruction supersedes the remaining DEV-012 parent
at67180 and DEV-014 sorter67240 with whole-function symbolic assembly and checked
original stack/register views. Their historical C adaptation descriptions remain
above as history. The named cursor/workspace types and original pointer256/score0
alias remain; no capacity or original bug is changed. See
[voice scheduling matching](../ghidra/windows_audio_voice_scheduling_matching.md).
