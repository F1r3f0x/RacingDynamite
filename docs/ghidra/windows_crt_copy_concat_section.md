# Shared copy and concatenation section evidence

Owner crt_byte_strings. This is authenticated ownership/layout evidence and failed
source experiments; production source/mappings and matching claims are unchanged.

Locked LIBC.LIB member716118, intel/strcat.asm, contains a complete240-byte text
section with public _strcpy at0 and _strcat at16. Its entire section is identical
to authenticated IGN_WIN.EXE RVA77480..7756F, SHA256:
4d3802d18fc0c1a7c64e381ebd662c1df971201712e43ffaab337c2b399b8988.
The archive/object/source-label hashes and original equality are retained in
build/crt-copy-concat-section-library-identity.json. No library object or original
instruction blob enters production. Identity-first readonly Ghidra reads all240
bytes and both entry references before separate lookup inspection, in
build/crt-copy-concat-section-ghidra.json/log. Full independent decoding/geometry
is in -original.json.

Existing strcpy ranges remain7 bytes at77480 plus127 at774F1. Its106-byte hole is
exactly nine alignment bytes77487..7748F plus the97-byte strcat scan77490..774F0.
The existing strcat range is224 bytes at77490, including the same127-byte tail.
The shared tail begins at section offset113. Three CS-prefixed MOV EAX,EAX
instructions occupy the nine-byte gap. These are genuine original instructions;
the compiler's ALIGN16 currently emits a different nine-byte sequence here.
No range is extended, truncated, reassigned or counted as another function.

Three complete-unit combined-section experiments emit242 bytes with default
optimization or322 with global/all optimization disabled. The default retains
both public-entry instruction sequences but emits different alignment bytes and
moves the five-byte word-write block, adding a back jump. It does not match240.
The disabled variants expose the concat label at16 but expand branches. Three
additional existing-tail experiments emit129,159 or165 rather than127 bytes.
All full source/object/log receipts are retained under build/crt-copy-concat-section-
candidates and build/crt-copy-tail-order-candidates. None is installed. No filler,
prefix bytes, section slicing, symbol alias patch or comparator exception is used.

The production copy remains two complete COMDATs:10-byte adapter versus original7,
and129-byte tail versus127. The current mapping cannot claim a combined section
as either smaller routine. Reconstructing exact shared placement/public aliases
and every original alignment byte remains unfinished; this evidence does not
resolve either function or alter existing strict complete-region comparison.

Follow-up after3f4ed80: a C label on the existing word-write target fixes the
separate private kernel to127 identical bytes. The public adapter remains10
versus seven and the whole240-byte shared source member/aliases/alignment remain
unfinished. See windows_crt_copy_tail_anchor_matching.md; no combined section,
original alignment bytes or new function match is installed by this refinement.
