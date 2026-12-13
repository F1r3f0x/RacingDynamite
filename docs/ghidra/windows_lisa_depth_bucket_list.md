# LISA depth bucket list and neighboring leaves

The authenticated Windows image has three separate FPO records at RVAs
0x4B330, 0x4B470 and 0x4B570. All have zero argument words. The first two
have zero local words and each consists of XOR EAX,EAX followed by RET.
The complete three-byte regions are identical but occupy distinct addresses.
Their historical roles are unknown. Their placement in the LISA source follows
the adjacent visibility matrix and polygon handler functions in the image.

The third record covers 107 bytes, uses one local word and returns zero.
At 0x44B573 it reads the existing depth-bucket pointer at 0x63B5E8. It
advances to bucket 5999 and loads the output pointer at 0x63C5BC once.
For each nonempty bucket, it copies the node's packet word and traverses the
next link at offset 4 in list order. The head's next link is tested before
the first output store and read again on traversal. This access order matters
when output aliases the list. It clears each visited bucket, including empty
buckets, walks down through bucket zero and terminates the output with a zero
word. The packet word itself can be zero. There is no output capacity check.

The neighboring render path in Lisa_RenderScene contains a similar traversal.
It reads the output base at different points. No direct call from that path
was identified. Identity-first Ghidra xrefs and an independent file-backed
PE scan for E8/E9 transfers and literal entry addresses found no callers for
these three routines. Computed transfers remain possible.

Two complete VC++ 4.2 C builds emitted 100 and 115 bytes. Both loaded
the head's next pointer before the packet. A fault on the first read would
then occur at node+4 instead of node. The production routine uses symbolic
x86 assembly and the existing LisaDepthCommand fields to preserve that order,
including the link reload after publishing the head packet. The compiler
encodes its immediate store to the stack counter in seven bytes. The original
uses eight with an explicit zero displacement. The 106-byte result differs
from the complete 107-byte extent.
