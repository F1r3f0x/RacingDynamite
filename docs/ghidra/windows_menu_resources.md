# Windows menu scene resource initialization

The [current C startup review](../ports/menu-engine-setup.md) supersedes
earlier implementation and verification status here. Original observations
and historical code comparisons below are retained.

The source is the standard Windows `IGN_WIN.EXE`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
base00400000. Local Ghidra12.2 MCP identity and independent PE/Capstone checks
agree. Menu_InitSceneResources is RVA0xCA60 / VA0x0040CA60,760bytes, FPO
`(760,0,0,5124)`, SHA-256
`d69fbcc27ff1192a47e216a88ba70901d0652e0bd1addf885f191ad300135caf`.
It is a no-argument cdecl routine with ignored EAX at both verified callers:
MenuTick calls at VA00403756 and FUN00409610 at VA00409B96. Reconstruct it as
void; original source filename and compiler remain unknown.

The complete root has22 direct calls checked in exact order. It allocates
scratch1DFFFF and shade2FFFF bytes, reads `baltazar\data\default.psq` and
`test.pfm`, calls the existing texture, shade and model-chunk loaders, then
reads `menucar.plc`, `menucar.msh`, `menucar.tex`. PSQ capacity is signed
truncation(size/4)*4; PFM/PLC/MSH add4 with DWORD wrapping; TEX adds10000h
and aligns the published sheet pointer upward to64KiB. These unsafe original
rounding and unchecked allocation/file results are preserved. Files and palette
state remain owned by the existing menu/file/Lisa modules.

The existing mipmap producer executes with levels0, tiles64x64, height100,
progress500 and existing palette/lookup cells. Its published identity is
binding+20, not the beginning of its84byte descriptor. Eleven32byte object
descriptors receive position(1000,1000,1000), zero parameters and meshes at
MSH +4*PLC[1+5*i], with the actual dynamic object constructor and flagsFFFFFFFF.
The caller's model-array constructor at RVA2980 now calls recovered Crt_New,
matching its original call VA004694B0. See [CRT policy](windows_crt_heap_policy.md)
for new-handler behavior and DEV-015 raw-heap boundary.

Camera writes reuse the sole168byte LisaCamera storage. Verified double-word
views preserve the original paired stores: positions1000/1100/800, zoom1.0,
opaque runtime DWORDs+112/+116/+120=1000 and+124=0, center+156 signed
resolution width/2. The preview phase at VA004BF570 is cleared through two
DWORD stores; related Windows xrefs add frame delta and wrap it, but its units
remain unclassified. Camera and descriptor pointer cells are volatile so repeated
loads can observe child changes as in the original. No duplicate camera or
expanded shade-state backing is introduced: the model-chunk loader stops at
the first NULL in the existing shade pointer list.

`tools/verify_menu_resources.py` compiles the complete C89 shared modules and
compares100 complete root emulation pairs with six fault prefixes and an
independent camera/descriptor/allocation oracle. File/allocation/child behavior
is explicitly modeled there. Full8MiB heap/64KiB RAM, ordered writes/calls,
public stack/nonvolatile ABI, signed size/width extremes, NULL paths, child
mutations and12 control words are covered; private fault scratch is not a
returned-state guarantee.

The native probe executes the real original and rebuilt CA60 and all actual
file/memory/texture/shade/model/mipmap/object children in three menu resolution
profiles. It checks all five direct files, the authentic1MiB texture-page clamp,
29 texture pages, shade data,1124 parsed frame descriptors, eleven objects and
mesh radii/backreferences, full camera and binding identity. Profile0 executes
all1124 original and rebuilt script frames at320x200:71,936,000 paired indexed
pixel bytes, sequence wrapping and sentinels. Profiles1/2 validate resources and
camera, not mode-specific frame rendering. The independent asset oracles use
checked game.gog ISO files whose Windows executable matches this target; source
assets remain unchanged. Host code supplies palette/lookup, pool/engine/grid/
camera prerequisites, offscreen buffers and cleanup. Audio is disabled through
the authentic flag. There are no successful child replacements or code patches.

The paired native CRT policy checks are15/33/11; see their separate evidence.
Original and rebuilt images are relocated separately and invoked directly,
avoiding the Wine suspended-thread APIs that block unrelated full contracts.
These tests prove focused resource/script integration, not real MenuTick,
window presentation, input, audio/music, game-state dispatch or races. No
playable rebuilt executable, original compiler/Win95, raw/instruction/linked
equivalence or arbitrary alias/concurrency/OOM proof is claimed.

Run after activating the documented Linux toolchain:

```sh
source ../retomar.sh
uv run tools/verify_menu_resources.py --record
```

Full fidelity/export/staged certification is required for this increment. The next
functional work is the actual MenuTick RVA2C00 and game dispatcher RVA172B0,
resolving their verified dependencies toward authentic startup and menus.


## Scene-state storage evidence at7904f14e

The behavioral commands above are historical and retired. See
[scene state correspondences](windows_menu_scene_state_correspondences.md) for the
current authenticated CA60 evidence:21 operand/path correspondences,16 canonical
zero views and727 total labels. All1112 current complete bodies remain unchanged;
scene initialization remains801/760 bytes and different. The new2048 native cases
validate typed storage reads/writes,not execution of the scene initializer. Original
shade/tab adjacency and full executable equality remain unfinished.


## Complete source-built scene schedule

The current [scene initializer evidence](windows_menu_scene_initializer_schedule.md)
qualifies the complete760-byte CA60 root and134-byte writable path span. The four
whole default/scene/texture/shade functions plus natural linker gaps reproduce the
original1664-byte prefix.48 complete real-source fixture calls cover264 successful
object constructions and264 real exhausted-queue results. There are853 relocation-
aware matches;configuration4A60 and full executable equality remain unfinished.
The older behavioral commands and801/760 observations above are historical.
