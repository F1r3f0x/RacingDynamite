# Per-instance resource draw caller

The direct call at VA 0x45e858 passes a 96-byte secondary record, a 44-byte
camera descriptor and a DWORD. Its caller copies the two records onto the
stack using 24 and 11 DWORD moves and removes 144 argument bytes after return.
The independent FPO extent at RVA 0x5e880 covers 412 bytes through the RET.
All eight calls use existing production definitions in graphics_resources.c.

The routine negates the three camera phases with DWORD wrap, builds an
inverse camera rotation and subtracts the camera position from the instance
position in binary64. The three translated coordinates are rounded to
binary32. Each column sums the Y and Z products before adding the X product.
The second matrix call reuses the matrix destination with object phases first
and the three inverse camera phases last. It copies the object and camera
primitive descriptors into distinct 60-byte stack slots. Kind 1 projects
and queues the mesh using one captured draw node cursor. Both paths release
the object descriptor followed by the camera descriptor.

The 24 complete-unit C variants produced 386 to 449 bytes. Five mixed
C and assembly trials changed frame allocation or introduced an EBP frame.
The symbolic assembly producer uses the existing checked record types and
a typed frame with 180 local bytes. At the by-value call boundaries,
576 paired emulated cases over six x87 settings agreed on arguments,
translation values, matrix bytes, dispatch and release order. The two
matrix callees ran their authenticated instructions in this diagnostic.
Descriptor acquisition, projection, queue and release used controlled call
boundaries. The diagnostic does not establish whole-game behavior.

The producer emits 411 bytes. Its first saved negative phase at VA 0x45e88c
uses the shorter ESP-relative encoding without an explicit zero displacement.
Decoding after relocation yields the original operations and operands;
the one-byte shift changes subsequent relative call displacements. The
strict extent comparison remains different.

The [reviewed C implementation](../ports/resource-instance.md) preserves the by-value cdecl call and compares the instance at its dependent call boundaries. The native scene fixture projects a supplied mesh before reaching a deliberately invalid later slot.
