# Windows shadow-triangle producer in C

`Lisa_EmitShadowTriangle` (RVA `0x4CF00`) is a complete zero-argument cdecl
function in [the C production owner](../../decomp/src/lisa3d.c). Original scene
dispatch slot 20 consumes a 20-byte polygon and emits a 36-byte opcode-19
packet. The original `Lisa_RenderVisibleSubmeshes` caller supplies projected
vertices, calls the handler indirectly, decrements its polygon count and
terminates the command list. [Behavioral review](../../tracking/behavior/0x4cf00.json).

Signed X bounds precede signed Y bounds. The first X is read before the third
index; second and third coordinates are reread during bounds and winding.
The second Y precedes the first Y. Winding uses wrapped 32-bit products on the
unshifted coordinates, XORed with the full orientation word. Third, second and
first Z are read before the wrapped signed sum must exceed 600 and winding
must be positive. Neither a Boolean orientation flag nor the depth-blend
helper's four-bit coordinate shifts implement this rule.

The packet stores first X **before** opcode 19, then second X, first Y and
second Y. Third X/Y are reread; a fresh polygon pointer supplies the payload,
and the live shade pointer is stored before the payload. The active object
is read before that payload store, but its signed word at offset 30 is read
afterwards. Input/packet aliases can therefore change later results.

Depth is the wrapped sum shifted right four. Signed material at least 100
subtracts **76**, then lower-clamps to zero; other materials do not take that
branch. Both paths upper-clamp to 5999. The next packet pointer is published
before the bucket-global read; cursor publication precedes the previous head
read and insertion. Every exit reloads the shared polygon pointer and advances
it by 20. The helper leaves outer count consumption to its real caller.

[The oracle](../../tests/lisa_shadow/oracle.py) authenticates the complete
original body, eleven shared data roles, caller, opcode dispatch and original
table slot. It compares full supplied PE/RAM state, ordered reads/writes,
wrapped indices, mask/depth boundaries, aliases and first pointer/protection
faults. Native controls use
[1,120 whole-original caller cases](../../tests/lisa_shadow/original_controls.py),
with one or three polygons, intervening rejection, all 176 supplied packet
bytes, every command word, all 6000 buckets, counters and list termination.
The X-store mutation must fail both differential and native packet checks.
The [native binder](../../tests/lisa_shadow/native_calls.py) binds the tested
body/relocations, complete real caller and all 24 initialized dispatch identities.

The native original-reference owner was separately authenticated against all
492 original bytes before linking.
[Authentication](../../build/lisa-billboard-next/authenticated-reference.json) and
[retained original/C/mutation controls](../../build/lisa-shadow-next/controls-da9108a68be141798b891648146ce3ae/result.json).
These returning native controls supplement emulated malformed-memory cases.
Private code/stack aliases, arbitrary concurrency, exception recovery,
exhaustive geometry, actual shade loading and raster-consumer pixels are not
verified. The paired game checkpoint at `3de9ae4` predates this conversion;
no timing, pixel or audio fidelity verdict follows. Live counts are available
through `python tools/port_status.py`.
