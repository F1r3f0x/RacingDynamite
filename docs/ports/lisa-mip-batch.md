# LISA mip-selecting textured batch

[Lisa_EmitMipTexturedBatch](../../tracking/behavior/0x4c610.json) is the
1,160-byte, zero-argument cdecl leaf at retail VA `0x44c610`. The
[handler selector](lisa-scene-handler-selection.md) places it in slot 17
when texture expansion and scene reset are nonzero and camera option 8 is
clear. The [submesh iterator](lisa-visible-submeshes.md) dispatches through
that slot using a signed opcode byte. The complete C definition remains in
`lisa3d.c`.

The emitter reads 44-byte polygons. It first checks the first projected vertex
against all four inclusive clip bounds using wrapped subtraction. A first
vertex outside the clip uses the three-vertex bounding box. A batch that
rejects a box continues at the full box check. A winding or depth decision
restores the first-vertex check. The winding uses signed coordinates shifted
right by four, two wrapped products and an orientation XOR. Emission requires
a positive masked result (reloaded from live scratch after the depth check)
and a wrapped depth sum greater than 600.

Each accepted polygon writes a 36-byte opcode-17 packet with six projected
coordinates (publishing `x1` before `y0`) and a pointer to the polygon's
original UV words. It then selects one of three mip words from wrapped
shoelace areas on coordinates shifted right by eight. The screen shoelace sum
is multiplied by three with 32-bit wrap, arithmetically shifted right by one,
and converted to wrapping 32-bit magnitude. The UV shoelace sum is converted
to wrapping 32-bit magnitude directly, retaining `INT32_MIN` as negative.
Signed `screen > uv` selects `mip[-5]`; otherwise the emitter reloads screen
area, republishes the UV metric, and checks wrapped `(screen << 2) <= uv`
to choose `mip[-3]`, else `mip[-4]`. It overwrites the UV scratch cell with
the selected negative index and writes the wrapping sum of `mip[index]` and
the polygon texture offset to `packet->texture` before reading the object
option and writing the next-packet pointer.

The signed depth sum shifts right by four. Signed object option 210 subtracts
84, and other options at least 100 subtract 92. This bias path clamps at zero
and all paths cap at 5999, retaining repeated depth-scratch stores. The
emitter publishes the command cursor and links the command at the head of its
depth bucket. As in the default batch, it reads the next polygon's low opcode
byte before advancing the cursor and decrementing the remaining count, and
adds one back to the remaining count on exit for the outer iterator's final
decrement.

The [differential fixture](../../tests/lisa_mip_batch/oracle.py) compares 125
identical inputs on the authenticated retail entry and the independent VC4.2
`/TC` owner body. It records external read/write order and width, fault
prefixes, complete image and arena digests, and cdecl return checks on
successful paths. It covers all three mip levels, exact `screen == uv` and
`screen * 4 == uv` thresholds, zero-area subpixel triangles, `INT32_MIN` UV
wrap, `screen * 3` and `screen << 2` 32-bit wrap, wrapped indices/count/depth/
texture, mixed runs, and selected aliases. The
[native fixture](../../tests/lisa_mip_batch/caller.c) calls the linked submesh
iterator with `g_lisaTextureExpansionMode = 1`, `g_lisaSceneResetState = 1`,
and a visible/rejected/visible/visible batch selecting `mip[-5]`, `mip[-4]`,
and exact-threshold `mip[-3]`. Changing the `screen * 4 <= uv` boundary test
to `<` shifts the third emitted polygon's mip word from `-3` to `-4` and fails
both the differential suite and the native fixture.

The review covers selected pointer faults and aliases in the emulator.
Asynchronous mutation, arbitrary corrupt inputs, downstream raster output,
and whole-game image, timing and audio fidelity remain beyond these fixtures.
