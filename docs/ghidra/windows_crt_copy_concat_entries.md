# Shared strcpy and strcat entries

The locked intel/strcat.asm member and Ghidra reads of VA 0x477480 through
0x47756F establish two public entries and one private tail. The 7-byte strcpy
entry jumps to offset 113. The 97-byte strcat prefix starts at offset 16. It
scans for the first NUL, preserves the original aligned word reads and sends
the resulting destination in EDI to the same 127-byte tail. Three cases jump
there and one falls through. Both return the original destination pointer.
[Original component and caller evidence](windows_crt_copy_concat_section.md)

The complete crt_byte_strings unit emits three whole COFF contributions.
Both entries have 16-byte alignment. Size optimization on the tail gives it
one-byte alignment while preserving every instruction. The two short-jump
expressions refer to the original contribution sizes. Production linking must
retain all three anchors at the evidenced distances and match every byte of
both public routines. The nine alignment bytes after strcpy are outside both
routine extents and are compared separately in the link report.

The original inventory extents and fingerprints remain intact. For strcat
the comparison uses the entire 97-byte prefix plus the complete independent
tail already mapped by strcpy. Both parents compare the tail. The linker
retains it once. No object section is sliced. A paired execution of original
and pinned-link component images checked 1,536 copy and append cases across
alignments, source lengths, empty inputs and differing prefix lengths. The
observer checked the destination, return value, saved EDI, stack cleanup,
condition flags and surrounding destination bytes.
