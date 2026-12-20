# Authentic Windows menu script-player resource/frame integration

Target: standard IGN_WIN.EXE, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
image base0x400000. Local complete routine bytes/FPO, initialized data and fresh
Ghidra frame/resource instructions corroborate the roots below. Ghidra active
program identity remains the user-provided authentic-target assumption. Original
translation-unit filenames and compiler configuration remain unknown.

## Recorded public roles

All use Win32 x86 cdecl. Native owned threads verify public ESP and EBX/ESI/EDI/EBP;
void/incidental volatile returns are not compared as meaningful status.26 roles
have actual direct or selected hardware entry counts. These counts are watched
entries, not total calls or independent scenario counts. Base sample ownership
also executes; its additional entry is not promoted into this contract's scope.

| Routine | RVA | VA | Bytes | SHA256 |
| --- | --- | --- | ---: | --- |
|Menu_RenderScriptPlayerFrame|`0xc740`|`0x40c740`|207|`6a7d4791be036b83c5ea37f96059febd069862cecb8012435a9aefe4e972ab6a`|
|Menu_UpdateAudio|`0x3e70`|`0x403e70`|15|`afcce4a13fb40ceb5f63564aba5fc03d42b14e2e25f69820995b2cba5c6f5a70`|
|Menu_LoadModelChunks|`0xffe0`|`0x40ffe0`|397|`169f095b3352d6d7e613103b20071b372ad2d53cf81b84edb6f5d2434c6afe57`|
|Menu_UpdateModelBufferSizeA|`0x101f0`|`0x4101f0`|28|`70f61a5d32b8ce17c2ae0efeafa6ad52d8d992fb18c0230d8309db999b136873`|
|Menu_UpdateModelBufferSizeB|`0x10210`|`0x410210`|25|`e4862559774b42bbe7f4f93f47aa853d1a11736fad6555367ac3d53e2afa5a7a`|
|Menu_ParseModelChunks|`0x10170`|`0x410170`|123|`91c97ad1e50d89a5f7a325ebb9fe28f6c94ce644b4a0d0e3c48affe24c9acd81`|
|Menu_ParseModelChunkSingleTable|`0x10230`|`0x410230`|242|`c99dc700968b50692382a37b7863374d81b7943f2670810bae40a9fd4d9c7929`|
|Menu_ParseModelChunkDualTable|`0x10330`|`0x410330`|270|`67e235f87849ca5a8ac131c0af914e49a19654faed44214ded68d6dadf892af6`|
|Menu_LoadTexturePages|`0xcd60`|`0x40cd60`|145|`3d736142178d7dd0bcc742597392fd14fa50618cb448a6bcca105dfedae277f8`|
|Menu_LoadShadeTables|`0xce00`|`0x40ce00`|133|`16fc8f1b57126075e381e1931bdaa5342c60be686955d818e5923c1afff7158b`|
|Menu_InitRasterizer|`0x2be0`|`0x402be0`|27|`37592fa9bbdb9645c1bdfa7eef5d8eda42a6f0ce146facdf652c2b0aae9b255a`|
|Menu_BuildScriptFrameCommands|`0x10440`|`0x410440`|1241|`c692d7916a5e2ce0fe7effbd3f5789aad422e441904264194e2ba3fbf70c1c10`|
|Menu_ExecuteRasterCommands|`0xc720`|`0x40c720`|32|`ed481d7acc1c5079ea26a65369e1b8b7bd9057dc3b451a86be825b2749b03817`|
|Lisa_ExecuteRasterCommands|`0x4f0e9`|`0x44f0e9`|250|`578f6ca114d1b14b1bacbbc0acb81292b6eb78033e65ec76d141f3fd56217ac5`|
|Audio_InitSoundSystem|`0x577a0`|`0x4577a0`|237|`91f50fdf46ede172c85be89c2e51354447a89e998ddaf6eb88a924626f0cf2a4`|
|Audio_ShutdownSoundSystem|`0x578d0`|`0x4578d0`|52|`759c92a7a752db27e62ce6c331eafb39befaf5d2a090673fa038e7ca1147d2ea`|
|Audio_SetMasterVolume|`0x57ae0`|`0x457ae0`|40|`7e8c6b075e695c1e8349e414a24080bf6259e73002aeee48cde5f34fb542e19d`|
|Menu_PlaySound|`0x3d40`|`0x403d40`|96|`d4bf7c2a1ba6672dc4778d09af3e70fae8a2876c8a222c3b87c0412550aa4a9f`|
|Audio_LoadSampleBank|`0x59140`|`0x459140`|481|`85b40b330460d4ae00783e470be3e6407edc119f4625a797c0448f32c755c0f4`|
|File_GetSize|`0x57630`|`0x457630`|47|`74b545b88eaa717b908b4d812074e28954eb30ea5fc0560f0810492515a5d19f`|
|File_ReadAt|`0x57420`|`0x457420`|123|`36a70e26ad888272691cc85c8761d1b0c72388e5cd760f047b6963b57a868025`|
|Mem_InitPools|`0x5ad50`|`0x45ad50`|35|`4dde71fdc49b5480369eec8adf5b12a9a74ad3aeb97921330f412e22acc3b627`|
|Mem_ShutdownPools|`0x5b140`|`0x45b140`|41|`caa0affb689af0a88ea17b0af2829cec7f498ea2613b8ede871badc5afff2444`|
|Menu_DestroyPool|`0x10920`|`0x410920`|15|`3fab2d601faf4562d00ec658f09122a61b13b425a7bd6d98d230628d056a5306`|
|Lisa_InitRasterizerTables|`0x4f070`|`0x44f070`|121|`c7271e8c8013c7f263c67bfbfa4962bcceb32942cf41a1a7d3d5c66065963941`|
|Audio_MixCallback|`0x57890`|`0x457890`|64|`4220ca93d19cf045f4f5ba9065d1d19848e34106d3fe086ca54341d8d56c5bb3`|

## Exact Windows assets, not the installed alternate sequence

The installed BALTAZAR directory has DEFAULT2.PSQ/TEST2.PFM:132 bytes/1,294,365
bytes and209 frames. The authentic caller at RVA CA60 requests DEFAULT.PSQ and
TEST.PFM. Those exact files exist inside the bundled game.gog data track:288
bytes/5,831,571 bytes,24 sequences and1,124 frames. The disc's IGN_WIN.EXE is
byte-for-byte identical to the primary target. Disc SHA256:
`c807b05a06b8e0ec2b4efc72e07d98e31db62b79d60c51e186b968bb8d3fc179`.

`tools/windows_assets.py` reads the MODE1/2352 ISO9660 data track without mounting
or modifying it. It checks raw-sector sync/mode, bounds, both-endian extents,
directory records and the embedded Windows executable hash. Unsupported extended,
interleaved and multi-extent entries are rejected. Fixed-hash installed files are
copied when present; missing files are copied from the authenticated disc only
into disposable build/runtime paths. No original asset or filename is overwritten,
renamed or redirected. Source provenance and all copied bytes are archived and
rechecked after execution. Five asset-reader tests include path/destination,
sector crossing/mode, record/extent/endian and executable-identity rejection.

| Exact resource | SHA256 |
| --- | --- |
|`BALTAZAR/DATA/DEFAULT.PSQ`|`180e7a420131b72b15c34ff69da61c363fcf34e4f9a7bc07461e288f9e7fa679`|
|`BALTAZAR/DATA/TEST.PFM`|`ed235c32cc6e68c27776f579e9e02477ce3364d3a97ba226859c517ef179ac42`|
|`BALTAZAR/DATA/MENU.TAB`|`065de6460a46be38320c0ea013249be3480f0dc2cf2db17b1c1e96d3fc9e7ad4`|
|`BALTAZAR/DATA/MENU.COL`|`3c4304b709ac3686fb1fa4333889fa504a3e3c6000e562592209d4cfcedae36b`|
|`LEVELS/CANADA/CANADA.SHD`|`b52206280bf8d88983dcbc46ee23a89b06cd404a67e09fa387b028e26552625c`|
|`BALTAZAR/DATA/TEXTURES/CANADA.TEX`|`0680b806cc9c31542a605c2e880b4f1d6c816166e074f15ba870307848bab1fe`|
|`BALTAZAR/DATA/TEXTURES/CARS.TEX`|`72e7d673dced1f689b034423a774508b3dc869aa53803b8581852a16c21a421a`|
|`BALTAZAR/DATA/TEXTURES/DIVSPR.TEX`|`0886deb33ce76f3cc557403d615930bfe0f9eb6721c5febab0d5a8e580f141a1`|
|`BALTAZAR/DATA/TEXTURES/LIGHT.TEX`|`15b13ac44bfe3b2c76f37f74065fe16b15d0ad2216a997f62b352fd5d0b5b86e`|
|`BALTAZAR/DATA/TEXTURES/SMOKE.TEX`|`fd25dd33f003fd05db9e1faacb6e6d4323f2d39dfdad76b3c336abc2a81cbba5`|
|`BALTAZAR/DATA/TEXTURES/DARKSMOK.TEX`|`bb6d0afcc9a3dd45c9197aee4fbee75d9d470544331ebf5c2d7c5521e479832d`|
|`BALTAZAR/DATA/TEXTURES/BOOM.TEX`|`e2cf61b7d1ec5567599c4c6a03649183ab0681020351673336b3a57d479f7276`|
|`BALTAZAR/DATA/TEXTURES/EXSMOKE.TEX`|`cb03cf08dbf21b11a441c69bcc15082408843f59bf4a9c1d137f782d10472f18`|
|`BALTAZAR/DATA/SOUND/0_GRP0/0_SEL.WAV`|`cc0fa1056e0192041db6c20a8e046821cb4c88ea5d6182e3ab09cee685f3b138`|
|`BALTAZAR/DATA/SOUND/0_GRP0/1_FLIP.WAV`|`6acd7075dd4ddde9406b36c838ad0af1b0834e54d17209409b52d83d8b762b4f`|
|`BALTAZAR/DATA/SOUND/0_GRP0/2_NO.WAV`|`0b578ddab4b4419fd6d0791bce2cbdccb3c43beddda3b0764fed84504b1854ce`|
|`BALTAZAR/DATA/SOUND/0_GRP0/3_INTRO.WAV`|`bbbc798afc1790b7544d4315116faf79a93888033471ac75e2b6267c731880f9`|

## Actual executed architecture

The original image maps30000000 with standard HIGHLOW relocation; the host is
20000000 and reserving10000000 forces rebuilt relocation. Original heap6AE90,
descriptor6EF10 and stdio6A6A0 helpers execute against real KERNEL32 APIs, following
[existing CRT evidence](windows_crt_startup.md). Original and modern FILE/heap
objects remain separate; no opaque object is passed across runtimes. No instruction
patches, assembly or successful game-child substitutes are used.

Complete menu/memory/file/audio/surface C89 modules compile directly with Clang;
Lisa uses the existing GCC/x87 compiler configuration. The existing sealed shared
builder cache may supply the identical Lisa object; this contract records native
evidence, not an invented fresh compilation result. All six production objects,
compiler configurations, link map and real imports are archived. Only real external
CRT/OS libraries bind live dependencies. All nonreturning unavailable link boundaries
must disappear from the final map. Modern CRT32 find-name aliases retain their
checked public ABI. Existing DEV-007/008/009/011/012/013/014 limits remain applicable.

Actual File_GetSize/File_ReadAt read the exact PFM/PSQ and menu lookup. Actual
Menu_LoadTexturePages loads eight files and publishes29 pages. Actual shade loading
reads CANADA.SHD and constructs the identity/row lookup. Actual model loading creates
its real pool, sizes buffers, parses1,124 descriptors and1,597 texture/59 quad
records, then reloads after actual pool destruction. Every descriptor word and
resource binding is checked against independent format metadata. Rasterizer setup
runs its actual constructors; no replacement command producer or renderer exists.

The full24-sequence cycle invokes the actual Menu_RenderScriptPlayerFrame1,124
times in each image. It calls actual Menu_UpdateAudio, Audio_MixCallback, the real
frame producer, menu bridge, Lisa hub and drawing handlers. Root plus three rotated
hardware breakpoints observe the producer's actual frame argument, audio/update
and bridge/hub entries. All sequence advances and final wrap are checked independently.
Every one of71,936,000 indexed framebuffer bytes is compared directly original/C,
with a tail sentinel. All1,124 frames contain changing rendered data. Representative
PNG captures map actual indexed output through MENU.COL; they are offscreen output
views, not native game-window/presentation screenshots.

Actual Audio_InitSoundSystem, real menu sound-bank loading, Menu_PlaySound and
Audio_ShutdownSoundSystem exercise the resource/device path. A controlled valid
config selects latency3,mono and two voices, with master65536 and quarter-volume
selection effect at22050Hz. The first frame's actual submitted device PCM is read
back and checked byte-for-byte against independent sample/resampling/format math;
playback cursor advancement is observed. Source duration/timing and byte counts
are recorded per side, not forced equal. Later callbacks run through the whole
cycle. This does not prove subjective audibility, music or integrated game timing.

## Independent artifact oracles and limits

Post-execution Python checks every loaded PFM byte, all1,966,079 provided texture
bytes and196,607 shade bytes, including untouched A5 fixture tails. They independently
reconstruct the29-page packing and shade pattern, compare both complete frame streams
and check per-frame hashes/nonempty rendering. They independently recheck the first
frame's actual PCM and cursor results from archived native bytes/observations. Full
source/fixture manifests, native binaries/objects/header/logs, all17 assets, frame
streams and captures are retained in the ignored native result archive.

Run `uv run python tools/verify_menu_script_player.py --record`; asset guards run
with `uv run python -m unittest discover -s tests -p test_windows_assets.py`.
The formal contract requires fresh native execution. Full123-contract/fidelity/
export/staged checks are required before completion. Existing unit contracts retain
separate compilation and modeled emulation responsibility; no full-frame emulation
or instruction equality is manufactured from the native result.

The host supplies scratch, lookup and320x200 framebuffer storage and orchestrates
public lifecycle calls in owned threads. It clears the frame to index5A for each
comparison. The device HWND is a host fixture. Outer resource initializer CA60,
its3D children47280/46D90, complete Menu_Shutdown and native frontend/event/input/
presentation/game-loop behavior remain open. This is the menu's scripted scene,
not interactive race simulation or a playable rebuilt executable. Other resolutions,
incoming FP modes, private heaps/registers/fault contexts, malformed/OOM/alias/
concurrent inputs and original compiler/Win95/raw/instruction/linked fidelity remain
unverified. Copied-source/archive hashes bind this proof; staged freshness cannot
certify arbitrary later changes to ignored installation/disc assets. Counts remain
489 reconstructed /590 pending of1,079 incomplete inventoried candidates.

## Native frame driver comparison

Identity-first Ghidra and independent PE decoding agree on all 55
instructions in the frame driver. The direct call at VA `0x40a474` is
inside the menu page renderer. The pinned complete menu C build emits
209 bytes. The symbolic implementation restores the original schedule
for advancing the sequence and clearing its frame offset, publishing
the command list and borrowed buffer, and passing the inclusive raster
bounds. The three saved registers are published in the original FPO
row. The link checks the single padding byte and next entry relative
to this complete body.

The revised complete menu owner renumbers eight private binary64
constants. Their original consuming operands and complete compiled
initializers identify the following bindings.

| VC++ 4.2 symbol | Original VA |
| --- | --- |
| `$T28467` | `0x479110` |
| `$T28469` | `0x479128` |
| `$T28468` | `0x479140` |
| `$T28640` | `0x479278` |
| `$T28642` | `0x479280` |
| `$T28590` | `0x4793a8` |
| `$T28591` | `0x4793c0` |
| `$T28505` | `0x479200` |


## Current C script-frame cycle

The assembly-free `Menu_RenderScriptPlayerFrame` at RVA `0xC740` is reviewed in
[the script-frame behavior and limits](../ports/menu-script-frame.md). It builds
the captured old frame while advancing counters with equality-only wrap, then
publishes the raster context in the original shared-read/store/call phases.
The native frame CALL control executes the real audio wrapper, script builder
and empty raster dispatcher. It does not establish populated script commands,
full frame routing, audio mixing or whole-game presentation fidelity. Other
roles in the historical table above retain their current individual dispositions
from `python tools/port_status.py`.

## Current pinned command-producer review

The [C command-producer contract](../ports/menu-script-build.md) separately
reviews the complete `Menu_BuildScriptFrameCommands` under the pinned VC4.2
production `/TC` build. It preserves original packet values and live table-read
phases, and exercises the complete current frame caller with populated generated
streams and actual raster dependencies. Its scoped fixtures and retained evidence
are distinct from the historical asset/native integration above. Neither review
accepts the remaining private-ABI raster bridge/dispatcher as pure C.
