# Palette conversion in C

RVA 0x47F10 converts exactly 256 three-byte palette entries. It copies red,
green and blue in order and leaves each fourth destination byte untouched.
Unaligned or overlapping pointers receive the same interleaved single-byte
accesses as the original. No pointer check precedes the first load, and EAX
returns zero after the final iteration. The current owner also defines the
filter selector at RVA 0x47F40.

The authenticated PE SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Fresh Ghidra reads verify the full 41-byte converter and 97-byte selector.
The converter has no reported caller. An independent scan finds no direct
rel32 call/jump encoding to its entry in the executable sections and no
absolute HIGHLOW relocation to the entry. The reachability of the converter
through a computed target remains unknown.

## Register and memory evidence

The converter reads its source argument into EDX before saving EBX. It
loads the destination into ECX before setting the 256-entry count in EAX.
In the loop it loads green into BL before decrementing EAX and stores green
before reading blue. Advancing the two pointers at different instruction
positions adjusts the green and blue displacements while retaining this
access order.

The C source takes both pointer values before initializing the real count.
It assigns the three bytes separately through the existing volatile views
and advances by the actual three- and four-byte strides. It keeps all the
existing stack, pointer-width and palette-layout assertions. The previous
assembly implementation remains available in Git, including revision
`a540c5a8`.

| Complete-owner experiment | Result |
| --- | --- |
| Typed cursor and count-lifetime controls | Some recover the entire loop but move the count before the destination load. The complete bodies still differ. |
| Separate pointer capture and count initialization | Four of the first eight three-channel record trials match all 41 bytes and preserve the selector. |
| Byte-pointer controls | 21 of 42 forms match both bodies. Ordinary channel assignments through the original byte pointer require no new aggregate type. |
| Unchanged source under /TP | Both public names use C++ linkage. |
| /TP with explicit C linkage | Both complete code and relocation tuples match. |
| Pinned production /TC | Both complete code and relocation tuples match, with identical public definitions and runtime storage to the preceding production owner. |

The native FPO entry records 41 code bytes, zero local words, two argument
words and attribute word 0x0105. The five-byte prologue includes the EBX save.
The previous assembly object and linked image emitted zero for that word.
The compiler now emits 0x0105 directly. The selector retains its 97 bytes,
eight argument words and zero attribute word.

An isolated instruction-level comparison executes the original and C-produced
converter on identical fixtures. The 46 normal cases cover separated and
overlapping buffers, both directions of overlap and both DF states. The
34 guarded source/destination cases compare faults and preceding writes.
The runs agree on ordered memory events, final registers, flags and the full
data fixture. Successful output also agrees with an independent sequential
byte-copy oracle.

The complete trial sources, objects, commands, frame records and fixture
results are retained under `build/palette-channel-lifetimes`. The C and
C++ controls leave this owner's historical source language unresolved.
