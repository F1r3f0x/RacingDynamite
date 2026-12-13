# Native sprite, viewport and palette correspondence recovery

Authenticated original IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owners: complete renderer and surface production translation units, with their
existing shared-header layouts and assertions. Original source filenames and
translation-unit boundaries remain unknown. Baseline183 relocation_match,
396 different,40 blocked among619 reconstructed functions. Historical behavioral
receipts do not establish matching. Fresh authenticated instructions/callers,
actual operand correspondences and complete pinned-compiler comparisons follow.

## Authenticated instruction and caller evidence

Fresh Ghidra program identity, instructions and xrefs are retained in
build/gfx-adapter-ghidra.json; complete local PE decoding and inventoried
callers are build/gfx-adapter-original.txt and gfx-adapter-callers.json.
View-distance410d70 is15 bytes, storing its sole stack DWORD at4c4e5c then
returning1; eight menu call sites corroborate ordinary cdecl use.
Sprite configuration456f60 (187 bytes), clip457020 (225), state read457110
(92) and state write457170 (63) use original shared integer/fixed bounds,
framebuffer and metrics. Configuration/clip dual-write sprite and triangle
views; state write calls configuration at457188 then clip at4571a0 without
adding return checks. Sprite installation456e60 supplies the corresponding
dispatch slots. No nonzero-state validation, mode normalization, changed
shift behavior or additional guards are introduced.

Original triangle view writes identify a36-byte object at63f2b0:
fixed-top+0,bottom+4,top+8,right+12,left+16,fixed-bottom+20,stride+24,
fixed-left+28,fixed-right+32. Height63f2ac and framebuffer63f2d4 are separate
objects. State packet457110 writes width0,height4,option8,left12,top16,
right20,bottom24,stride28,format32=3,pixels36. Its stride read precedes
format/stride stores. State write reads individual fields around the two
calls, retaining possible live input aliases.

Palette upload45c6d0 (83 bytes) guards palette512448 before RGB reads,
then copies256 triplets into separate bank512450, leaving each fourth flag
byte unchanged. It reloads the palette cell after copying and calls actual
SDK SetEntries at vtable18 with flags0,start0,count256,bank512450. Only
HRESULT0 returns1. The original end pointer512850 is bank+1024, not a
misidentified base. Constructor/rebuild banks are distinct and not rebound
from adjacency. Surface installation45b690 binds this backend into slot50eb98.

The framebuffer cell4ba6f8 is file-backed zero, independently checked against
the authenticated raw PE. The other18 objects are in the .data loader-zero
virtual tail. Their definitions use uninitialized storage instead of explicit
file-backed zero initializers; no runtime value, field or initialization write
changes. Existing ABI/layout assertions remain and are extended by named
sprite-state/viewport/palette field checks after the production bodies.

## Original symbol addresses

| C symbol | Original VA |
| --- | --- |
| g_spritePixels | 0x4ba6f8 |
| g_spriteClipLeftFixed | 0x50ebf0 |
| g_spriteStride | 0x50ebf4 |
| g_spriteClipRightFixed | 0x50ebf8 |
| g_spriteClipTopFixed | 0x50ec00 |
| g_spriteClipBottomFixed | 0x50ec04 |
| g_spriteClipLeft | 0x50ed20 |
| g_spriteClipTop | 0x50ed24 |
| g_spriteClipRight | 0x50ed28 |
| g_spriteWidth | 0x50ed2c |
| g_spriteClipBottom | 0x50ed30 |
| g_spriteConfigOption | 0x50ed34 |
| g_spriteHeight | 0x50ed38 |
| g_triangleViewportHeight | 0x63f2ac |
| g_triangleViewportFramebuffer | 0x63f2d4 |
| g_triangleViewportState | 0x63f2b0 |
| g_viewDistance | 0x4c4e5c |
| g_nativePalette | 0x512448 |
| g_nativeSetPaletteEntries | 0x512450 |

## Actual focused result and unfinished instruction recovery

The complete renderer/surface TUs retain all13 previously established matches.
View-distance10d70 now matches its full15 bytes and sprite state read57110
matches92 bytes, resolving two former blockers into relocation-aware matches.
Configuration56f60 resolves into different:187 bytes with72 differing bytes
from+32, chiefly fixed-coordinate register allocation/scheduling. Palette5c6d0
resolves into different:83 bytes with four differing bytes from+32, because the
palette reload and bank-argument push are scheduled in the opposite order.
All four address blockers are resolved; the two different routines are unfinished.
No operand masks, shortened extents, ignored instructions or original code bytes
are used. The former blockers were not treated as completed reconstruction.

Clip57020 emits226 versus225 bytes. State write57170 retains63 bytes with20
load/push scheduling differences; unlock5c680 retains71 bytes with five register
encoding differences. Both53-byte slope helpers retain one/two CMP/Jcc encoding
differences respectively at5d7a0/5e5d0. Their original wrapped subtraction/shift,
signed IDIV and hardware division-fault behavior are not replaced by clamps.
Read-only Ghidra identity/instructions/callers for slopes and unlock are retained
in build/gfx-adapter-math-ghidra.json. Equivalent local/branch/argument rewrites
that did not improve complete comparisons were discarded; original function
implementations are preserved in this batch. Different results remain explicit.

## Compiler CPU-target investigation

The pinned CL10.20.6166 help reports /GB as default, with /G3,/G4,/G5 supported.
The raw help is build/vc42-compiler-options.txt. Isolated full production-TU
probes use the same sources, headers, target, lock and actual compiler, with only
the CPU flag added in separate build/compiler-probes roots. Their original
objects, manifests and comparisons remain under those roots, summarized in
build/gfx-adapter-cpu-probe.json. No probe was recorded as canonical passing proof.

/G3 and/G4 each retain the15 focused matches and add none. /G5 retains14,
regresses state read57110 and adds none; it also changes unlock/palette extents.
No CPU-profile change is adopted, and no original build flags are claimed.
Current default candidate flags and the unqualified profile remain unchanged.

## Data and ABI verification

The file-backed framebuffer pointer is checked as four complete zero bytes.
Eighteen separate loader-zero objects total1124 bytes: sprite scalar state,
view distance, the36-byte viewport, separate height/framebuffer cells, palette
interface cell and1024-byte RGB/flag bank. Actual COFF common sizes and original
PE virtual-tail boundaries are checked, with no overlapping views. The result
is retained in build/gfx-adapter-data-check.json; this is storage-class/view
agreement, not final link-placement or full executable certification.

Thirty new compile-time field/ABI checks retain the40-byte sprite packet and
36-byte viewport member offsets, four-byte SDK palette entries and their flag
byte,1024-byte bank,32-bit pointers/integers, SetEntries slot18 and Unlock slot80.
They follow the production bodies, with every existing layout assertion retained.
The original Unlock address-of-interface-field argument is not corrected into
a pixel pointer. No new failure validation, state normalization or native behavior
model is inserted. Existing unrelated renderer/surface routines remain unfinished.

Expected completion count:185 relocation_match (+2),398 different,36 blocked (-4),
619 reconstructed. The full comparison and staged gate verify actual counts and
protect every established match; source-built production linking, remaining
code/data mappings and exact executable equality remain open.
