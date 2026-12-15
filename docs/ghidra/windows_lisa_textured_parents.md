# Windows Lisa textured command parents

The current composited parent and its row interface are complete pinned-VC4.2 C.
See the [reviewed whole-parent closure, ABI and limits](../ports/lisa-composited-triangle.md).
Earlier reconstruction and matching trials below remain historical evidence.
The wrapped/textured parents and opaque dispatch dependency remain open.

The primary target is authentic `Ignition/Ignition/IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
preferred base VA400000. Ghidra8080 is available; the active authentic program
is the user's operating assumption, not an automated fingerprint check. Its
queries have no defined function at these entries. Independently decoded local
CFGs establish complete contiguous bodies with four RET paths each, no padding,
indirect branches or unreachable decoded bytes:

| Command role | RVA / VA | Bytes | SHA256 |
| --- | --- | ---: | --- |
| Composited texture, opcode18 | 4FF60 /44FF60 | 1741 | 11132969f9f3d02763f89cbc46531ba739663da5e6268dfc3d6bcf1f59ba28e8 |
| Wrapped14-bit UV, opcode22 | 52050 /452050 | 1815 | 0d4ea5fc35d62641bb992d7d99ff430b22a00a60696062cb742e4f2d8890eb3d |
| Raw UV texture, opcode17 | 52800 /452800 | 1723 | 2145370f6c1a5fb664b4fe5c8bd8cec7671f2daaa5e1a477913ef72043360b8d |

Original dispatcher wrappers44F1C2/44F1B5/44F1A8 push the ESI packet as a
cdecl argument, preserve the list cursor and rejoin44F17D. Each parent uses a
standard stack packet argument and preserves EBX/ESI/EDI/EBP. Incidental EAX,
caller-saved registers and flags are not public C outputs under DEV-007. No
original translation-unit filename or original compiler is established.

Each original body contains22 direct calls: twice the actual gradient routine
64E000, three ordinary left builders64E240, three ordinary packet builders
64E200, three clipped left builders64E380, three clipped packet builders64E270
and eight span calls. Opcode18 uses4558C0; the others4559A8. All these children
already have independently reconstructed Windows bodies. No renderer dependency
is replaced. These are distinct from renderer.c's5CA50/5D170 triangle parents.

## Packet, state and behavior

The36-byte common packet has opcode, three8.8 screen X/Y pairs, a pointer to
three U/V pairs at28 and texture-page pointer32. The40-byte composited form
adds lookup-page pointer36. Raw/composited parents copy U/V words unchanged;
the wrapped parent applies `(word & 0x3FFF)*4` separately to all six words.

New parent state is minimum X63B4E0, the32-byte mutable edge input63B4F0..50F,
saved frame row63B510, last sorted index63B514, middle index63B550 and maximum
X63B554. Original loader values are zero. First sorted index is **existing
dispatch array word4**,63B530: an initializer-preserved table gap reused by
these parents. Workspace A63B51C/B63B518, the12-word dispatch table, triangle
4BA584..5B0, gradient/edge/continuation views, texture4BA5BC, compositing4BA580,
frame49C9F0, width49CA3C and clip49CA2C/30/34/38 must be shared with their
current owners; no duplicated cells or invented adjacent storage.

Bounding/sort state retains signed comparisons and tie ordering. Clip decisions
OR the signs of **wrapped subtractions**, not mathematically widened tests.
An outside rejection publishes only the observed bounding/sort state. Accepted
parents copy sorted vertices and UVs in original read/store order, compute real
gradients, then build the two halves in the denominator's signed orientation.
Clipped builders mutate the shared edge input, so specific endpoint reloads
before the next builder are required. Span outputs carry packet/left cursors
and frame row to the second half. Only the unclipped positive path writes the
saved-frame-row global. Zero/negative half counts retain real helper behavior.

## Original-only starting evidence

Before reconstruction, original emulation and native observations executed all
three real parents with their actual children and a controlled64x64 packet.
The triangle `(2,2),(30,8),(8,27)` writes331 pixels in bounding box2,2..28,25.
Raw/wrapped paths sample uniform texture11h; compositing samples uniform77h.
Original initializer allocations are7208 and2408 bytes. Full4096-byte native
frames equal independent original emulation hashes. Emulation models only the
existing CRT malloc/control boundaries; native executes actual CRT heap init
6AE90, cdecl raster wrapper2BE0 and its actual callbacks. These observations
do not validate C parents that did not yet exist and are not native game parity.

Actual reconstruction/verification and its final limitations are pending.

## Shared writable placement

The three triangle parents use the same 32-byte edge input. In the textured parent, VA `0x4529B7` loads its base `0x63B4F0` into ESI. Stores at `0x4529CB` and `0x4529CD` write the first coordinate pair. All three parents address the eight DWORDs at byte offsets 0 through 28 and reload the same base across edge-builder calls. The textured parent saves the frame row to `0x63B510` at `0x452A5C` and reloads it at `0x452A8A`.

The shared zero-filled region supplies the minimum and maximum X values, the edge input, the saved frame row, and the last and middle indices at the addresses listed above. The two workspace pointers and the dispatch table retain their original positions relative to these six fields. Each complete parent has 63 COFF references to the six fields.
