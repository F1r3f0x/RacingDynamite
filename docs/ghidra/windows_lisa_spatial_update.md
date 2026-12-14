# Windows object spatial update

`Lisa_UpdateObjectSpatialGrid` is RVA **0x46F30**, VA **0x00446F30**
(image base 0x00400000), 318 bytes, in the standard Windows executable.
Target SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`;
body SHA256 is
`ca9764a0a066c10aaa403b4121628ad492b58fa9e7d5ce3fc04a9f79b442191f`.
FPO is `(318, 1, 1, 5136)`: one DWORD cdecl descriptor argument.
The body has no calls. The local Ghidra Windows project independently confirms
binary identity and disassembly. Original source filename remains unknown.

The menu model drawing parent RVA 0xC5A0 calls this function before scene rendering.
It shares the existing Lisa 32-byte descriptor and packed 42-byte object, including
the unaligned spatial link at offset 38. No new backing state is introduced.

The function reads the object's old X/Z before rejecting negative new X/Z or
positions beyond the world dimensions at VA 0x63C608/0x63C60C. Equality with a
world boundary is accepted. Accepted positions publish X/Y/Z and the low WORDs
of three parameters. A descriptor whose runtime state is not exactly one returns
without touching the lists. Cell coordinates use signed division by 256,
truncating toward zero, including old negative coordinates.

Only a cell change reads columns VA 0x63C5B8 and cells VA 0x63B5EC. The object
is removed from the old singly linked list (head or interior) and inserted at the
new head. Index arithmetic wraps at 32 bits. The original does not check for an
absent object or broken list: the reconstruction preserves resulting faults.
It returns -1 for rejected positions and zero for successful updates.

## Behavioral review

The [Windows comparison](../../tests/lisa_spatial_update/contract.py)
checks ordered reads and writes across position rejection, head and
interior removal, signed cell boundaries and different runtime states.
The routine reads runtime state after the final 16-bit parameter store.
It reads the new list head after unlinking the object, including when
the two computed indices coincide. An empty or broken old list can
fault after all six pose fields have been published.

The [native checkpoint test](../../tests/lisa_spatial_update/caller.c)
runs the [checkpoint update](../../decomp/src/race.c) at RVA 0x29A40.
A flying obstacle at X 300.25 misses the ground in an empty raycast cell.
Its X becomes 300 in the descriptor and object, and the renderer removes
it from the middle of the first list and inserts it ahead of the previous
head in the second. The [review](../../tracking/behavior/0x46f30.json)
excludes collision response, arbitrary cyclic lists, concurrent writers,
exception recovery and rendered visibility.

## Historical production verification

`uv run tools/verify_lisa_spatial_update.py --record` compiles the complete
`decomp/src/lisa3d.c` as strict C89 Windows PE32 with the existing Lisa compiler
configuration. It executes the authentic body and the production function in
separate emulators, comparing the entire 64 KiB fixture arena, ordered public
reads/writes, results and preserved cdecl registers/stack. All 1,012 pairs pass,
including 50 invalid-list faults. Cases cover boundary rejection/equality,
unchanged cells, runtime states, head/interior lists, negative old coordinates,
zero/multiple grid columns and deterministic random positions. The contract
checks binary fingerprint, FPO extent and absence of child calls.

This is compilation and differential emulation evidence. It does not establish
instruction equivalence, native execution, descriptor/object/argument aliases,
concurrent list mutation, the complete scene, the pending menu model parent,
interactive menus or a playable reconstructed executable.

Local continuation evidence is under `build/workflow/`: grid preflight,
Ghidra identity, the earlier model-grid disassembly and the production run logs.
Immutable recorded validation artifacts remain owned by the normal workflow.
