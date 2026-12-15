# Projected resource triangle queue

RVA 0x5f030 is the 853-byte graphics_resources routine
that consumes projected points. The direct call at RVA 0x5e9ef passes four
arguments and removes 16 bytes. The first argument is the kind-1 mesh view,
and the fourth addresses 12-byte signed projected points. The routine does
not read the middle two argument slots. The FPO extent ends at 0x5f385.

Each iteration advances the face record by 16 bytes, material ID by four
and UV data by 24. It shifts each screen coordinate right by three before
comparing the two signed, wrapped cross products. Equal products survive.
All three depths must be positive. Absent material IDs skip the face.
Once copied, a named primitive is released on both the accepted and rejected
paths. Accepted materials have a parameter pointer and parameter word 1
equal to one. Word 2 selects the sprite descriptor.

The depth sum wraps in a DWORD before its arithmetic shift by seven.
Buckets 0 through 511 remain unchanged. Negative results select bucket 0,
and every other out-of-range result selects bucket 1023. Original operands
at RVAs 0x5f1f2, 0x5f201, 0x5f214 and 0x5f219 establish the 0x51feac
bucket array and interleaved link storage beginning at 0x51fef0, 17 pointer
words beyond its start. A link contains a previous head and a packet word
index. The source uses an addend on the existing canonical bucket label.
Packet word and vertex cursor accesses remain live throughout publication.

Six texture coordinates are converted in order. Each x87 operation takes
a binary32 UV, multiplies by the signed sprite dimension and then the
binary32 256.0 scale at VA 0x47af04. All six original scale operands carry
HIGHLOW relocations. The real CRT conversion helper consumes ST(0). The
two color offsets come from the low bytes of the packed sprite color.
Each destination pointer is reloaded after conversion, and after the final
store the routine advances the cursor by 32 bytes.

The complete-unit C trial emitted 659 bytes, using a loop for six distinct
conversion and publication sites and changing the access order. The symbolic
assembly exception retains the 172-byte frame, original integer and x87
operations, branch conditions and global reloads. In a diagnostic with
controlled descriptor call boundaries, 192 C trial fixtures agreed on queue
and vertex output. The fixtures cover winding, missing materials, depth
boundaries, signed wraparound and empty counts. The strict comparison
independently checks every instruction and all 39 COFF relocations.

The [reviewed C queue](../ports/resource-triangle-queue.md) preserves ordered packet links, vertex stores and CRT conversions. The native fixture reaches the submission from a real resource instance.
