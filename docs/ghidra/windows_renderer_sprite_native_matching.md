# Native sprite request, rasterization and transformed preparation

Renderer owner; baselinea2c158f has691 relocation-aware matches,393 differences
and zero blockers. Complete contiguous original bodies: request57370+167,
ESI/PUSHAD rasterizer65BB5+474, ESI transformed preparation68C70+631. Target
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first readonly build/renderer-sprite-native-ghidra.json retains all three
bodies, original caller4571B0,114-byte descriptor-copy callee4612E0, xrefs and
initialized data. Earlier windows_sprite_submit.md/windows_sprite_packet.md/
windows_transformed_sprite.md describe historical contracts; retired behavioral
receipts do not establish current matches.

## Interfaces and symbolic exception

Request allocates64 local bytes and saves ESI. It publishes position/coefficients,
captures the handle, calls the real cdecl descriptor copier with the local address
and image ID, then publishes origins, UV bounds, texture and live render lookup.
It sets ESI to the existing packet and calls the native rasterizer. No source
adapter, synthetic original RVA or replacement descriptor service is introduced.

Rasterizer consumes ESI and saves/restores all GPRs through PUSHAD/POPAD. The
transformed branch publishes four live input fields and calls the real ESI
preparer. The ordinary branch preserves byte replacement for the source address,
signed shifts, wrapped clipping arithmetic and flags. Only executed clipping
subtractions can reject nonpositive extents. There is no unconditional size guard;
row DEC/JNE can wrap from zero or negative initial height. Grouped pixels prefetch
lookup operands before one DWORD store, then descend through byte tails. Source,
frame and lookup aliasing, low-WORD replacement, live width/stride row rereads,
partial faults and incoming DF are retained. No REP or direction repair is added.

Preparation preserves EDI but clobbers other working registers, including EBX,
ESI and EBP. It publishes scratch parameters, uses real signed IMUL high/low
products and MOV AX,DX/ROL16 for product bits16..47, wraps every intermediate,
adds translations through live input reads and prepares two real triangle calls.
The second packet rereads shared scratch after the first call. Neither triangle
callee is replaced or claimed matched. Existing C declarations are address-only
private-entry declarations; all current callers in this three-function chain and
its graphics_sprite parent use the authenticated native interfaces. Headers,
named types and every layout assertion remain unchanged.

The ordinary C bodies emitted182/972/1496 bytes and adapted the native register
contracts. Symbolic assembly restores them; no code bytes become C initializers.
The first complete-unit assembly trial matched167 and631 bytes, while C2 rotated
the rasterizer loop and emitted470 bytes. Scoped optimization/loop options,
current-location branches and assembly-block placements are retained as measured
rejected trials. Separate assembly blocks at the original C labels preserve the
actual474-byte native schedule, without extra instructions, filler, altered flags,
relative-address tricks or changed compiler options. All three complete extents
and every operand agree in build/renderer-sprite-native-blocks/labels/.

## Missing data names

Seven correspondence entries bind existing source definitions to original decoded
operands. No storage, initializer, numeric recipe or typed extent changes.

| COFF name | Original VA | Existing typed bytes | Operand examples |
| --- | --- | --- | --- |
| _g_spriteBlitSource |004BAD28 |4 |465BF6 store,465CDF read |
| _g_spriteBlitWidth |004BAD2C |4 |465C0A store,465CE5 read |
| _g_spriteBlitHeight |004BAD30 |4 |465C1E store,465CD9 read |
| _g_transformedSpriteInput |004BAD34 |20 |465BC1/+12,465BC9/+16,465BD1/+4,465BD9/+8,465BDE address |
| _g_transformedSpriteScratch |004BAF1C |116 |468CBC base store;468C77/+32;468DFD/+56 packet address |
| _g_spritePreparedStorage |004BA758 |32 |4573A0 base store,457403/+28 |
| _g_spriteRasterPacket |004BA778 |16 |45737B/+4,457384/+12,457408 base address |

The original32-byte blit/input span and116-byte transform scratch are initialized
zero data. Current separate source storage and section placement still require
layout reconstruction; original relative/absolute placement is not certified.
Prepared storage's32 zero bytes and raster packet's4/null/prepared/null fields
retain their existing source initialization and live pointer relocation.

## Scope and validation boundaries

Only these three functions and two previously differing unchanged workspace C
siblings change old code/reference tuples. The ordinary workspace C sibling emits
2230 to2247 bytes; its clipped sibling retains1981 bytes with a changed schedule/
reference tuple. All118 other owners, non-code material, COMMON, headers, ranges,
processor/getter choices and1090 of1095 old tuples must stay unchanged. No helper
is added. Full completion and the normal actual-index gate must preserve all691
prior matches, update SQLite and both dashboards and authenticate all fresh code,
numeric producers and support artifacts. Expected totals694 relocation-aware
matches,390 differences,zero blockers,161550 unique matched bytes (+1272).

Paired execution must compare authentic originals and actual complete source
objects with instruction-start GPR/flags/physical-x87, stack/data and ordered
access/fault observations. Independent integer/framebuffer oracles cover bounded
normal geometry. Aliases/faults compare exact original/source traces. Explicit
triangle/descriptor call boundaries and post-call continuations are bounded
observations, never modeled production callees or a full downstream proof.

Native observations link all119 production code owners, two numeric producers,
three code-free metadata objects and real imports with pinned LINK/NODEFAULTLIB.
They exercise real source descriptor copy, rasterization and offscreen transformed
triangles with independent outputs, register preservation and access faults.
They do not prove complete triangles or native game acceptance. The strict
production COFF-companion proof must verify all1095 retained functions/114 imports;
the observer's six unrelated private-symbol audit blockers remain separate.
Tests, fidelity/export/audits and material/reference preservation are required.
Original layout, two clean identical builds and exact executable equality remain
unfinished. Compiler-layout trials and bounded validation do not change that scope.

The [reviewed C request and transformed preparation](../ports/renderer-sprite-preparation.md) compare ordered shared state, aliases, faults and child continuations. The intervening rasterizer still has an assembly body; its single caller now passes the packet through a stack adapter after the original saves. This boundary change does not claim a C rasterizer acceptance.
