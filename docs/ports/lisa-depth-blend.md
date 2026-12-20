# Windows lookup-triangle depth blending in C

`Lisa_EmitDepthBlendTriangle` at RVA `0x4CB20` is a complete cdecl
`void(void *lookup, int32_t bias)` function in
[the C production owner](../../decomp/src/lisa3d.c). It consumes one 44-byte
polygon. Four real wrappers occupy scene dispatch slots 18, 19, 22 and 23:
transparency/shade lookup with bias 0/80. The real
`Lisa_RenderVisibleSubmeshes` caller supplies projected vertices, invokes the
wrapper, decrements the remaining count and terminates the command list.
[Reviewed acceptance](../../tracking/behavior/0x4cb20.json).

The helper first rejects triangles wholly outside signed left, right, top and
bottom bounds. Crossing a bound alone does not reject them. Index reads occur
second, first, third before the vertices-global read; the second vertex's
coordinates are reread during bounds and emission. All winding operands are
arithmetic-shifted right four bits before the two wrapped products and sum.
The full orientation word is XORed into that result; it is not a Boolean flag.
The third, first and second Z words are read before requiring a positive signed
winding and wrapped signed Z sum greater than 600.

Depth is that signed sum shifted right four. Expanded output requires depth
at most 720, signed object material below 100, equal to 200 or in 300–302,
a nonzero camera option at offset `0x58`, and polygon high word other than
`0x004D`. Other paths emit a 40-byte opcode-18 packet containing X/Y values,
a pointer to polygon UVs, the mip texture base plus polygon offset, and lookup.
Expanded output is a 72-byte opcode-21 packet with three X/Y/Z triples, six
copied UV words, texture and lookup. The types assert each field offset.
These facts describe production of packets, not their raster consumers.

Expanded depth at most 480 copies Z words. Depth 481–720 computes signed
`mean = sum / 3` and interpolates each wrapped signed displacement using
`(720-depth) * coefficient`. The original coefficient at `0x47AEA0` is float
word `0x3B888889`. The factor has at most 31 significant bits and fits binary64;
the displacement product can require extended precision before truncation.
The C expressions send each product directly to the pinned, authenticated
`_ftol` helper. They do not publish the separate batch producer's float blend
global. The second Z is reread after the first interpolated packet store.

A supplied valid wrapped-Z case uses words `[1082809902,2565,3212162525]`:
sum 7696, depth 481, mean 2565. At x87 precision 64, its first displacement
product truncates to 1078295695; rounding the product to binary64 first would
produce 1078295696. Complete-function tests cover this boundary at all three
precision settings and four rounding modes, rather than requiring matching
instructions or register allocation.

Publication subtracts the wrapper bias, reloads the active object, stores the
next packet pointer, then rereads signed material. Material at least 100
subtracts 92. **Both branches** lower-clamp negative depth to zero, then
upper-clamp to 5999. This differs from the point/line depth rule. The bucket
and cursor are reloaded in original order, with cursor publication before old
bucket-head access. Every exit consumes the cached polygon plus 44; the helper
does not decrement the outer polygon count. Packet/input aliases can affect
later rereads; the C implementation preserves the tested access order.

[The differential oracle](../../tests/lisa_depth_blend/oracle.py) authenticates
the complete original body, coefficient, data roles and locked compiler helper.
It compares full supplied PE/RAM state, ordered shared accesses and conversions,
first pointer/protection faults, aliases, thresholds, wrapped arithmetic and
returning caller ABI. It seeds x87 controls and live payloads; at first faults,
private live x87 temporaries are excluded as compiler allocation. Exception
recovery, private code/stack aliases, arbitrary concurrency and exhaustive
inputs are not verified.

[Native controls](../../tests/lisa_depth_blend/original_controls.py) derive
numeric packets from the authenticated whole-original caller. All four wrappers
are exercised with one or three polygons, intervening rejection, every packet
and command word, all 6000 buckets, counters and list termination. Native images
bind the tested helper, locked `_ftol`, complete real caller and all 24 original
dispatch identities. Reference FP exception outcomes are frozen in
[the matrix-bound fixture](../../tests/lisa_depth_blend/native_status.json),
derived from a retained complete owner whose relocated helper is byte-for-byte
the original; the assembly reference is private evidence, not production code.
[Authentication](../../build/lisa-blend-next/authenticated-reference.json),
[raw native controls](../../build/lisa-blend-next/controls-01aed45d253a4276ad99c574e6b69a0e/result.json)
and [reviewed CRLF-safe FP status comparison](../../build/lisa-blend-next/fp-status-v2.json).

The X-store mutation must fail both differential and native checks. A separate
volatile-float factor mutation checks rounding sensitivity. A nonvolatile float
trial did not force rounding and earns no mutation credit; its artifacts and
the original exploratory parser report remain retained.
[Exclusion and replacement](../../build/lisa-blend-next/float-mutation-v1-exclusion.json).

Native controls use returning inputs; malformed storage and seeded live x87
payloads are emulated. Raster pixels, asset interpretation, timing and general
visual/audio fidelity are outside this function's verdict. The paired game
checkpoint at `688be15` predates this helper. Live progress is reported by
`python tools/port_status.py`.
