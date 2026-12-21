# Lisa3D Software Rasterizer Architecture

## Verified Windows renderer behavior

The renderer's object grid allocates heads, free slots and 42-byte object records.
It attaches all three allocations before checking for failure and writes the
unchecked terminal slot even for signed-negative counts. Native controls use
real allocations and the menu's actual call/cleanup span, with a bounded
continuation. [Allocation ordering, wrap behavior and coverage limits](../ports/lisa-object-grid.md)

The indexed triangle producers reject wholly outside geometry, XOR wrapped winding with the entire mask word, preserve untouched packet words and reload live polygon/cursor state during publication. Original/C fault and alias checks and native scene controls verify packet construction, without claiming raster output. [Indexed packet layouts, read order and limits](../ports/lisa-indexed-triangles.md)

The five Windows point/line producers preserve packet layouts, variable polygon advances and the original indirect scene dispatch. Their biased depth branch clamps negative values; their unbiased branch can address below the bucket array after overflow. Native caller controls verify packet bytes and complete bucket chains; raster pixels remain outside that coverage. [Packet schedules, evidenced negative indices and limits](../ports/lisa-point-line-producers.md)

The Windows renderer groups draw commands by depth. `Lisa_EmitTexturedPolygonBatch` (RVA `0x4BB90`) emits packet words for visible polygons and links the packets into depth buckets. In the native caller test, two visible polygons separated by a culled one produce two packets. The bucket links put the later packet first. [Textured batch observations and fixtures](../lisa_batch_port.md)

`Lisa_FlattenDepthBuckets` (RVA `0x4B570`) walks those buckets from 5999 down to zero, emits the packet words and appends a final zero. A zero packet word in a list is valid. A null link ends the list. The output can also overlap a list node: writing a packet can redirect the link that the traversal reads next. The fixture tests this case on readable, finite lists. Fault order on unreadable memory and final display output remain outside its coverage. [Depth bucket observations and fixtures](../ports/lisa_depth_buckets.md)

Image and geometry loaders share `Gfx_AppendResourceId` (RVA `0x636B0`) to grow caller-owned ID arrays. The Windows contract preserves growth in 50-word steps, forward copy, publication after freeing old storage and the final store-before-increment order, including tested aliases and unchecked failures. [Resource ID-array observations and limits](../ports/gfx-id-list.md)

The graphics pointer-table iterator (`0x5F770`) searches after the current ID against a cached signed limit. The tracked release routine (`0x5F5F0`) clears the first matching slot before raw free, then observes the live cursor. Their C contracts preserve the original guarded reads, duplicate behavior and tested effects. [Pointer-table operations and coverage limits](../ports/gfx-table-walk.md)

Windows race initialization builds a 64 KiB transparency table. Source index zero preserves the destination index. Nonzero source indices replace it. The generator writes each destination byte before any source overwrite, and the race initializer publishes the table after filling it. [Transparency table observations and coverage limits](../ghidra/windows_color_generate_transparency.md)

The palette shading builder uses a truncated RGB midpoint. The blend builder weights each RGB channel with a signed alpha, wraps its intermediate result to 32 bits, and divides by 256 toward zero. Both leaves read the second palette byte before the first and store a full component before advancing. [Palette arithmetic, alias behavior and evidence](../ports/color-rgb.md)

The blend and shading builders traverse their output tables in column order. Palette stepping writes forward with a signed per-byte step. The retained bank calculator uses a 64 KiB window and can fault or repeat for unusual divisors. [Windows color routines and test coverage](../ports/color-builders.md)

The sprite-page allocator requests 64 KiB of pixel storage aligned to 64 KiB. Its allocator stores the raw heap pointer immediately before the aligned result, so page release can free the original block. The page head is published after the pixel pointer is stored and the old head is repaired. [Aligned allocation and page lifecycle](../ports/gfx-aligned-allocation.md)

The square-distance table publishes its center before filling both halves. Each mirrored value is read back from the just-written positive entry. Sprite packing setup clears its template and 257 buckets before publishing an empty page list. [Initialization behavior and caller coverage](../ports/table-initializers.md)

Windows memory startup selects backend zero. The selector publishes the surface dispatch table before sprite dispatch and repeats installation on later zero requests. Workspace counts reset on reinstallation while the allocated buffers remain in use. [Ordered graphics startup and native caller](../ports/startup-backend.md)

The resource color cube uses its own mirrored square table. A centered table bypasses repair. The search keeps the first palette entry at equal distance. [Resource cube and repeated-call behavior](../ports/resource-cube.md)

Copying a live sprite clears two ownership words after the forward copy. A default copy retains both. Name lookup publishes the index before reloading the ID. [Sprite and lookup observations](../ports/resource-lookup.md)

Creating a sprite allocates its own name and pixels. Copying the pixels uses cached row addresses and live source dimensions. [Constructor, string and pixel fixtures](../ports/sprite-creation.md)

Graphics pointer tables grow by 1,000 entries. Name tables double and count reinsertions, which can trigger nested growth. [Original and native growth cases](../ports/graphics-growth.md)

Windows surface clear uses the original DWORD-scaled DirectDraw byte pitch. The restore pass checks the primary surface and both record banks in order, and marks an attempted recovery even when the DirectDraw method reports an error. [Dispatch behavior and coverage](../ports/surface-clear-restore.md)

Surface lock publishes the descriptor pixel word before checking the DirectDraw HRESULT. A failed call clears the published pointers and locked flag, but keeps the pitch from the previous lock. [Lock modes and verification coverage](../ports/surface-lock.md)

The Windows framebuffer transfer uses byte coordinates. Aligned 160-byte groups follow the incoming x86 string direction. Other rows copy forwards and keep the original leading, middle, and trailing transfer sizes. [Pixel-copy paths and caller coverage](../ports/surface-pixel-copy.md)

In windowed mode the constructor allocates 640 × 480 offscreen surfaces while storing the configured dimensions in the game records. If attaching the clipper fails, opening returns success before restoration and showing the window. [Constructor behavior and verification](../ports/surface-open.md)

A display rebuild resets the type-1 records without releasing their interfaces. It uses the live backbuffer count as it walks the fullscreen flip chain, and preserves the flags bytes in its separate palette buffer. [Rebuild behavior and verification](../ports/surface-rebuild.md)

The race HUD notice path reloads the layout and font ID after drawing. The viewport mirror rereads the right bound after its first pixel store, including when the first store changes that bound. [Viewport and HUD evidence](../ports/race-viewport-effects.md)

The resource scene draws occupied slots before flushing descending buckets. The Windows queue backing overlaps the secondary table, and the fixture reproduces the same first fault after a reset. [Resource scene evidence and limits](../ports/resource-scene.md)

The sections below describe the broader engine from earlier reconstruction work.

## 1. Overview

*Ignition* (1997) uses UDS's proprietary software rasterizer **"Lisa 2 Development System"** (implemented in [`decomp/src/lisa3d.c`](../../decomp/src/lisa3d.c), [`decomp/src/renderer.c`](../../decomp/src/renderer.c), and [`decomp/src/color.c`](../../decomp/src/color.c)).

The rasterizer targets **8-bit indexed color framebuffers** (`320×200`, `640×480`, `800×600`) presented via **DirectDraw** ([`decomp/src/surface.c`](../../decomp/src/surface.c)). Instead of a per-pixel hardware or floating-point Z-buffer, Lisa3D sorts emitted polygon packets into **6,000 depth buckets** (`g_lisaDepthBuckets`, VA `0x0063B5E8`) and flattens them back-to-front via `Lisa_FlattenDepthBuckets` (RVA `0x4B570`).

---

## 2. Pipeline Overview

```text
 [3D Mesh Geometry (.MSH, .PLC, .POS)]
                   |
                   v
     [World & Object Grid (g_lisaSpatialObjects, 42 B)]
                   |
                   v
     [Camera Transform (LisaCamera, 168 B) & Projection]
                   |
                   v
     [2D Winding / Bounds Rejection & Handler Selection]
     (g_lisaScenePolygonDispatch, opcodes 0x11..0x17)
                   |
                   v
     [6,000-Bucket Depth Sorting -> Lisa_FlattenDepthBuckets]
     (Textured, cutout, .SHD lookup, billboard, point & line packets)
                   |
                   v
     [8-bit Span Rasterizer (renderer.c / lisa3d.c)]
     - Sequential 64 KB 256×256 .TEX pages
     - 64 KB .TAB shading & 64 KB .SHD blend lookup tables
                   |
                   v
     [DirectDraw 8bpp Surface Presentation (surface.c)]
```

## 2.1 Backface Culling & Depth-Bucket Producer

For the authenticated Windows helper at `0x44CB20`, the reviewed rule is signed
rectangle rejection followed by wrapped integer winding on coordinates shifted
right four bits, XOR with the full orientation word, and a strictly positive
result. It also requires the wrapped signed Z sum to exceed 600. There is no
floating area tolerance in that helper. [C behavior and verification limits](../ports/lisa-depth-blend.md).

## 2.2 Depth-Bucket Flattening & Opcode Routing

The Windows `0x44CB20` producer reads the **signed 16-bit object word at offset
30**, rather than applying a 12-bit mask itself. Eligible materials select
opcode 21 only when depth is at most 720, camera option `+0x58` is nonzero and
the polygon's high word is not `0x004D`; otherwise it emits opcode 18. Four
wrappers supply transparency or shade lookup pointers and bias 0 or 80.
[Reviewed producer contract](../ports/lisa-depth-blend.md).

During track loading, `Race_InitTrackSegments` (VA `0x0041B360`, [windows_race_init_track_segments.md](../ghidra/windows_race_init_track_segments.md)) unpacks bits `12..31` of each `.PLC` `model_type` DWORD into `g_TrackSegmentTable` and masks `model_type &= 0x0FFF` in place.

---

## 3. Verified Windows Renderer Sub-Components

Native sprite draw scales an integer recovered from the first conversion, publishes cosine before sine and stores the same positive sine in both off-diagonal slots. Its installed dispatch and supplied ordinary/transformed pixel closure are exercised separately from the wider numerical comparison. [Reviewed sprite draw behavior and limits](../ports/graphics-sprite-draw.md)

The four textured triangle parents retain presort X bounds, the original Y tie order, strict clipped rejection and live row/header/workspace reads. The workspace A parent reads maximum X before publishing its initial minimum. [Reviewed C parent behavior, original pixel evidence and limits](../ports/renderer-triangle-parents.md)

LISA left-edge continuation compares X1 and the right bound as signed words, returns on equality, and rereads the endpoint/bound before publishing a final bound reload. The otherwise unused distance still performs observable reads. [Reviewed clamp, real caller pixel cases and limits](../ports/lisa-left-right-clamp.md)

LISA left-edge initialization uses the saturated reciprocal for heights zero through two, a 2^32/height reciprocal through 65,536, and signed division above that unsigned threshold. It rereads Y0/X0 and the published step before the initial-coordinate correction. [Reviewed arithmetic, aliases and native pixel limits](../ports/lisa-left-edge-step.md)

The raw LISA left-edge builder skips only zero integer-row counts. Its emitter captures the step once and preserves the fractional carry; nonpositive initial counts emit one row, including signed-minimum decrement overflow. All nine ordinary-left sites now call the C builder directly. [Reviewed rows, three-parent pixel evidence and limits](../ports/lisa-raw-left-edges.md)

The clipped LISA left-edge builder publishes its cursor after the first emission, runs a continuation only for enabled word one, and leaves the second cursor unpublished. Viewport interpolation preserves paired-division faults and endpoint rereads; the emitter clamps by wrapped subtraction sign, including overflow. [Reviewed C behavior and limits](../ports/lisa-clipped-left-edges.md)

Ordinary LISA packets are laid out V/U/integer-X, but stores occur U then V then X, with live step reads between them. U/V initial corrections multiply before shifting, while X shifts its step first. The builder leaves header word zero untouched. [Reviewed packet behavior, ABI and limits](../ports/lisa-raster-packets.md)

LISA gradient setup preserves correction slot zero, uses the original negative sign-XOR threshold and reuses its small-span reciprocal. Packed sampling steps use cached negative gradients after publication; six original byte reads remain. The entry selects its backing itself, so incoming EBX is not a parameter. [Reviewed state order, native caller words and limits](../ports/lisa-raster-gradients.md)

Clipped textured packets retain V/U/X vertical clipping order, distinct crossing/interpolation and wholly-outside gradient compensation, and a count-only header. Their second continuation emission leaves the shared cursor at the first emission end. [Reviewed C viewport/clamp/builder behavior and native payload limits](../ports/lisa-clipped-raster-packets.md)

LISA compositing combines destination/texture bytes through a caller-supplied lookup page, preserving pipelined right-to-left accesses and the last lookup byte in its packed counter. Its C cursor replaces the composited parent's register adapters; opaque dispatch remains open. [Reviewed pipeline, patterned native buffers and limits](../ports/lisa-composited-spans.md)

The LISA composited triangle parent captures each endpoint pair before publishing it, reads frame before pitch, and preserves workspace/header reloads across both halves. Its complete C child closure and real threaded dispatcher lists are checked independently of whole-game fidelity. [Reviewed parent behavior and limits](../ports/lisa-composited-triangle.md)

LISA scene handler selection caches the camera/depth, publishes the signed quarter-depth word before reading expansion mode, and preserves two slot-17 writes in the nonexpanded reset branch. Expanded batch selection skips the reset read. [Reviewed selection, aliases and native caller limits](../ports/lisa-scene-handler-selection.md)

The Windows lookup-triangle helper consumes one 44-byte polygon, producing a
40-byte direct or 72-byte expanded packet. Expanded depths 481–720 interpolate
around the signed mean with the original float coefficient and extended x87
products; a product rounded to binary64 can change the emitted integer. Bias
and material adjustment precede a lower clamp in both branches. Its four real
wrappers and scene caller are exercised with packet, bucket and FP controls.
[Reviewed C behavior and limits](../ports/lisa-depth-blend.md)

The Windows shadow-triangle producer emits opcode 19, preserves live coordinate,
shade and payload reads, and subtracts 76 only in its signed-material branch.
Its first-X store precedes the opcode store; both exits consume a fresh polygon
pointer. [Reviewed shadow packet behavior and limits](../ports/lisa-shadow-triangle.md)

The two Windows billboard producers retain their 68-byte opcode-7 packets and
36-byte polygon consumption. Extended ratio precision is observable: at Z=201,
width input 201 produces word 4, while a binary64 ratio spill produces 3.
Their distinct depth lifetimes, material/texture ordering and unchecked negative
bucket behavior remain. [Reviewed billboard arithmetic, native FP controls and
limits](../ports/lisa-billboards.md)
