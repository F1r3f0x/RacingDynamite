# Unfinished car mesh-change caller

Race-owned RVA269A0 has a complete403-byte authenticated original extent.
Target IGN_WIN.EXE SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
No production source or replacement storage is added for this routine.

All nine identity-first requests in `build/car-mesh-unlink-ghidra.json` inspect
this body and the existing spatial-unlink leaf47150. The car caller's complete
instructions and two incoming references are authenticated independently against
the PE. Call sites422BF7 and4264D1 belong to collision resolution and the physics
tick. Ghidra's Car_ChangeMesh name and old EXACT comment are analysis labels,
not original source/compiler evidence; its decompiler omits live x87 expressions.

The routine selects a model through the existing76-byte player and canonical
11-entry model-pointer table5DB000. It forward-copies DWORDs while the live signed
wrapped bound3*vertex_count+11*polygon_count+2 remains above the counter; both
header counts are reloaded after each store. It then scales each source vertex
into per-car scratch, using binary64 constants1.2,0.2 and1.6 at479D60/68/70,
actual x87 multiplication and signed64 conversion with low32 stores. The original
retains a NOP at4269B7; no future C result may manufacture it with padding.

The real seven-argument447070 call receives descriptor[index], the changed mesh,
auxiliary1, low16(index)+100, option_b0, radiusFFFF and option_c0. The EAX high
word is preserved across the low16 addition; narrowing in the mesh updater is
part of the native boundary. Nonzero status logs the original error. The routine
then truncates racer Z and X, converts those integer results to binary32 and
calls the existing spatial sound wrapper with bank0/group2/sample6, loops0,
volume65536, frequency22000 and priority0. There is no sanitized geometry,
new bounds guard, copied instruction body or no-op audio call.

Concrete unresolved storage prerequisite: changed-car mesh scratch starts603AE0,
with8000-byte car stride and coordinates at603AE8. Neither live player counts,
nearby symbols nor the two consumers establish the static allocation end.
`build/palette-lookup-raw-ghidra.json` authenticates the24 coefficient bytes and
all six Ghidra address references to603AE0, including the second consumer26B40.
An independent original scan finds four exact603AE0 operands and two603AE8
operands, all in269A0/26B40. This is not allocation-size evidence. Do not guess
an eight/ten-car array or add an undersized buffer to remove a link dependency.
Canonical player/model/descriptor/racer backings already exist and must be reused.
The complete parent remains analyzed and unsourced; the recovered447070 leaf
alone does not complete it. Continue independent work while this remains open.
