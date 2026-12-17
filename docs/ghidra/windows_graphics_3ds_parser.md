# 3DS chunk reader and loader

See the [current behavioral C review](../ports/mesh-inputs.md) for mesh
loader implementation, ordering, reviewed cases and limitations. Older
byte comparisons and implementation status below are historical.

## Reviewed Windows wrapper

[The C wrapper](../../decomp/src/graphics_mesh_reader.c) clears each five-word list and count record, initializes the two append pointers and acquires primitive template 7. The parser handles one root chunk. After releasing the template, the wrapper walks the object list and then the material list. For each node it frees the name, loads the next pointer and then frees the node. The list heads can retain freed addresses until the next load resets them.

The [comparison](../../tests/mesh_reader/contract.py) changes the next pointer at each release boundary to distinguish the two reads. It also checks the order of the list resets, partial faults, and the forward copy of the five result words, including an overlapping destination. On 32-bit Windows the caller supplies the result address before the four explicit arguments. The function returns that address in EAX. The position and offset arguments are unused in this wrapper.

The [native caller](../../tests/mesh_reader/caller.c) enters through format 4 with a synthetic material, indexed TGA file and one triangle. It checks the image, named and primitive IDs, then loads an empty root to verify that stale lists are cleared. Starting at the first child instead of the root loses the object and fails this test. The [verdict](../../tracking/behavior/0x62440.json) covers the wrapper. The emulated tests use controlled primitive and heap services, selected synthetic parser results and the original name reader. They exclude general malformed meshes, heap implementation details, every recursive parser case and rendering.

## Original instruction evidence

The historical [live-input and name-order follow-up](windows_graphics_live_inputs_and_name_order.md)
records the selected graphics C fidelity improvements and bounded exclusions.
This analysis predates the behavioral review of the wrapper.

The authenticated parser at RVA `0x62540` covers 3,280 bytes including its
inline jump and index tables. Its direct outer caller is the 247-byte wrapper
at RVA `0x62440`. The format dispatcher at `0x61ba0` invokes the wrapper for
format 4 and uses its five-DWORD return value. The dispatcher at `0x61a90`
selects format 4 for the 3ds extension.

The wrapper clears two 20-byte records and installs the input, prefix and
two append links. It requests primitive descriptor 7, parses one root chunk,
releases the descriptor and walks two temporary lists. Node allocations of
48 and 20 bytes, forward links at offsets 44 and 16 and the captured links
across free establish the object and material layouts.

The parser saves the header address before reading its unsigned 16-bit tag
and 32-bit length. Every path publishes header plus length back to the
cursor, even after a child consumed a different number of bytes. Containers
test the cursor as an unsigned address. Original code retains the current
material on a failed name lookup and rewrites the file extension in the
mutable input. Its backward scan can pass the beginning of a malformed name.

The basis consists of nine separately addressed binary32 variables. Face
indices occupy four DWORDs per face and texture coordinates occupy six. The
reader clears the material array through parameter offset 28 while reading
vertices. Each pivot dot product is negated, converted through the CRT x87
integer return, narrowed to its low signed DWORD and stored as binary64.

The table lists the starts of writable fields referenced by native DIR32
operands in the two complete regions. Aggregate member operands and pointers
passed to the real descriptor and resource-list routines establish the field
offsets. The name buffer has no authenticated capacity. VA `0x47af80` is
the binary64 operand of FMUL at `0x462e53`, followed by the binary32 store
to `0x51fcf4`. Both functions remain subject to strict whole-region comparison.

| Original VA | Source label |
| --- | --- |
| `0x51aaa0` | `g_gfxMeshPivotZ` |
| `0x51aaa8` | `g_gfxMeshSecondary` |
| `0x51aad8` | `g_gfxMeshIndex` |
| `0x51ab3c` | `g_gfxMeshBasis7` |
| `0x51ab40` | `g_gfxMeshSecondaryId` |
| `0x51ab48` | `g_gfxMeshLists` |
| `0x51fb68` | `g_gfxMeshBasis6` |
| `0x51fb78` | `g_gfxMeshCurrentId` |
| `0x51fb7c` | `g_gfxMeshObjectAppend` |
| `0x51fb80` | `g_gfxMeshPivotY` |
| `0x51fb84` | `g_gfxMeshMaterialAppend` |
| `0x51fbf4` | `g_gfxMeshBasis2` |
| `0x51fbf8` | `g_gfxMeshValue` |
| `0x51fc30` | `g_gfxMeshCounts` |
| `0x51fcf0` | `g_gfxMeshParameters` |
| `0x51fcf4` | `g_gfxMeshMaterialAngle` |
| `0x51fd10` | `g_gfxMeshUv` |
| `0x51fd14` | `g_gfxMeshBasis3` |
| `0x51fd28` | `g_gfxMeshName` |
| `0x51fe2c` | `g_gfxMeshPrefix` |
| `0x51fe4c` | `g_gfxMeshBasis0` |
| `0x51fe50` | `g_gfxMeshPrimitive` |
| `0x51fe94` | `g_gfxMeshBasis8` |
| `0x51fea8` | `g_gfxMeshBasis4` |
| `0x51ff48` | `g_gfxMeshBasis1` |
| `0x51ff4c` | `g_gfxMeshFaceMaterial` |
| `0x51ff50` | `g_gfxMeshPivotX` |
| `0x51ff54` | `g_gfxMeshFaceIndex` |
| `0x52035c` | `g_gfxMeshObjectCurrent` |
| `0x520394` | `g_gfxMeshObjectHead` |
| `0x520398` | `g_gfxMeshMaterialHead` |
| `0x52039c` | `g_gfxMeshMaterialCurrent` |
| `0x5203b0` | `g_gfxMeshBasis5` |

## File entry, publication and cleanup at RVA 0x62440

The 247-byte wrapper has a cdecl hidden result pointer before the input
cursor and prefix. After saving ESI and EDI it reads the input from
ESP+16 between the first and second count stores, then the prefix from
ESP+20 before the third. The two list heads are cleared between pushes
of the primitive initializer's arguments. ESI stays zero across primitive
initialization, recursive chunk parsing and primitive-field cleanup.
The object-head test compares EDI with that saved zero. Each list frees
the name, reads the next link, then frees the current node. The final
five-DWORD copy returns the original result address in EAX.

The previous complete-unit C implementation produced 247 bytes with 51
different bytes after address correspondence. Alternate C argument
lifetimes, publication expressions, scheduling barriers, and compiler
processor settings failed to reproduce the original read and call setup.
The register implementation retains those observable stack reads and the
hidden result convention. List fields use the existing typed layouts.

## Fixed transform arguments in the format dispatcher

The dispatcher at RVA 0x61BA0 calls the text loader at VA 0x461BF7
and the 3DS loader at VA 0x461CAD. Both receive a result-buffer pointer
before their explicit cdecl arguments. The text path supplies the input,
position and offset. The 3DS path also supplies the prefix immediately
after the input. The caller releases 16 and 20 bytes respectively.

The original frame records independently specify four and five argument
words, including the result pointer. Fixed signatures reproduce those
counts. Both loaders leave the transform pointers unread. After each call
the dispatcher applies them to the returned secondary resources. The
original local size and prologue flags remain open for the text loader,
and the 3DS prologue flags still differ.
