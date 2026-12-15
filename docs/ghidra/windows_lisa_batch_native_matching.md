# Native polygon batches, depth blending and contiguous entry layout

The assembly/byte-layout work below is historical. `Lisa_EmitPolygon4CB20` now
has a complete C implementation with a [behavioral contract and explicit
limits](../ports/lisa-depth-blend.md). Its former borrowed-frame description
does not constrain the C stack. The other two producers remain separate work;
consult `python tools/port_status.py --remaining` for qualified live status.

`decomp/src/lisa3d.c` owns three complete Windows producers:

| RVA | Function | Bytes | Original SHA-256 |
| --- | --- | ---: | --- |
| 0x4C2E0 | Lisa_EmitPolygon4C2E0 | 815 | 6333c02ff7ef7b699f6b8fbdd143316e953ca68cafdc0240a16dc54ff606d5a5 |
| 0x4C610 | Lisa_EmitPolygon4C610 | 1160 | 941e65d53dbcc551b9a75c2813ba04415775a496d43ffc70de018fb0cc65a91a |
| 0x4CB20 | Lisa_EmitPolygon4CB20 | 989 | ea8aaf53b5fdd73799f20fc8f4ac11d9962be2605f7e38c648d8edcfe952ad54 |

The target remains the authenticated915968-byte Windows executable, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

## Instructions, callers and data identities

An identity-first read-only Ghidra session authenticates4024 bytes across nineteen
responses: all three complete regions, the213-byte scene selector,239-byte submesh
dispatcher,96-byte dispatch table and incoming-reference neighborhoods. The1160-byte
region is read as1024+136 contiguous bytes. The retained evidence is
`build/lisa-batch-native/original-evidence.json`, SHA-256
`cbf2922460dedad0e06b07e10394f5d833d10d790e370fb1bf25ed802b140535`.
No original executable or analysis project is modified.

The default and mip variants occupy the existing writable slot17. The selector
chooses the existing variant using original camera state. The dispatcher still
sign-extends the opcode byte, calls that slot, and decrements the remaining count
once after the handler returns. The four existing textured wrappers call4CB20
with the real lookup pointers and bias0/80. No caller, interface, table slot or
runtime storage is added. The three bodies decode completely to233/336/286
instructions, with58/66/24 verified COFF references. Every referenced global/callee
already has an authenticated correspondence; no new address is guessed or mapped.

## Original behavior retained

The two opcode17 batches retain their fast first-vertex outcode and ordered full
bounds fallback. Rejected runs continue through the full-bounds path; accepted
runs return to the fast path. The native code peeks at the next opcode before
advancing the polygon cursor by44, decrements the live remaining count, and continues
only for opcode17 with a positive count. Each of the two return paths reloads and
increments the live count before restoring the remaining saves. That compensation
is required by the outer dispatcher's decrement. It is not an extra processed polygon.

Both preserve signed comparisons, arithmetic coordinate shifts, low32-bit winding
products and depth sums, orientation XOR, unchecked state and original reload/store
order. Opcode0x11 packets are36 bytes, with six coordinates, a pointer to the live
polygon UV words and the selected texture address. Mip selection retains wrapped
screen/UV area arithmetic, absolute-value overflow, the native single-bit SAR,
negative table indexes and the overwritten scratch publications. Options at least100
select the original depth reduction:84 for option210,92 otherwise, followed by the
original lower and upper clamps. Live scratch, packet/cursor publication and bucket
writes keep their fault and alias exposure. All original NOPs remain.

The shared4CB20 emitter retains signed bounds/winding/depth rejection and the
original object/camera/opcode tests that choose direct or expanded depth packets.
Its interpolation path divides the wrapped sum by three, keeps the binary32
coefficient at47AEA0 in extended x87 precision, retains the factor across the first
two real `_ftol` calls and consumes it on the third. The actual ST(0)-input,
EDX:EAX-result callee remains the hash-locked vendor routine; it is not a replacement
conversion model. The direct opcode0x12 packet is40 bytes; expanded opcode0x15 is72.
UV copying/pointers, lookup pointer, caller bias, depth adjustment/clamps, bucket
publication and both44-byte polygon-consuming exits remain in native order.

Seventy-one added compile-time assertions bind the36/40/72-byte packet views,
borrowed36/44/64-byte stack views, every named field, UV array and local extents.
They allocate no storage. All pre-existing named types, data backing and layout
assertions remain. Both retired C vertex macros and the superseded C bodies are
removed; no duplicate producer is retained.

## Compiler evidence and symbolic producer

Four complete-owner pinned VC4.2 C controls cover the current source, global
optimization, size optimization and ordinary vertex views. Their complete extents
remain different:4C2E0 produces1437/772/772/1437 bytes;4C610 produces2153/1086/1090/2153;
4CB20 produces892/892/852/863. The trial records are retained under
`build/lisa-indexed-native/next-trials/`.

The documented assembly exception spells native operations, branches, canonical
globals, the real conversion callee and named borrowed-frame constants. Removing
the old G-off C workaround allows the assembler's normal branch shortening. Keeping
it produces differing879/1229-byte batch bodies. With normal optimization the mip
body remains1161 bytes because its single-bit SAR uses the three-byte immediate
form; the existing size assembler mode produces the original two-byte form and
complete1160-byte match. This configuration is qualified by the entire body and
all earlier owner matches, not claimed as the historical source/flag choice.
No translation-unit profile or compiler-lock override is introduced.

All three complete symbolic trials preserve93 prior LISA matches. The production
forms add named views/constants and semantic labels, so fresh complete-owner and
full-queue verification remain required. There are no `_emit` directives, opaque
instruction arrays, original instruction payloads, extra runtime wrappers, arbitrary
padding or comparisons that trim the extents.

## Mandatory native frame and placement gates

The existing `tools/lisa_scene_packet_frames.py` registry requires every prior
scene frame and these three additions. Independent original instruction and FPO
checks derive four/six/nine local words, four saved registers, prologue lengths
25/25/14 and argument counts0/0/2. Both batch exits must perform the exact live
counter compensation; both shared-emitter exits must consume44 polygon bytes.
Cache and count identities are required. The compiler's two-argument FPO placeholder
for4CB20 cannot be replaced with a zero-argument row. Production changes only the
qualified debug local-count/flag fields on complete-owner copies. Linked game-code
and FPO audits require actual retained bodies, all operands and native frames.

`tools/lisa_scene_placement.py` merges the old wrapper and shadow groups with the
new bodies into one18-entry group at4C2E0..4F070:11785 bytes including153 INT3 gap
bytes. The four newly joined gaps are1 byte after4C2E0,8 after4C610,15 after4CB00
and3 after4CB20. All five groups together require59 entries and427 gap bytes.
Full native comparisons qualify only COFF alignment flags; pinned LINK supplies
padding. The linked checks require actual16-byte entries, every original relative
displacement and every gap byte. No instruction/data/relocation payload is patched.

Tests damage entry sequences, either exit, compensation, return counts, original
FPO fields, argument placeholders, canonical cache/count addresses, group members,
map entries and every original/linked inter-entry gap. Missing fresh complete owners,
partial frame sets, changed data/code and altered placeholders fail closed.
Original absolute RVAs, native scene/game acceptance and exact executable equality
remain unfinished; the remaining differing functions retain that status.
