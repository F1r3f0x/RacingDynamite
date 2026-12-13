# CRT small-block heap metadata

The pinned LIBC member defining `___sbh_threshold` contains an entire
2,080-byte initialized data section. The public region head is at offset
zero. The private starting-region pointer and decommittable-page count
are at offsets 2,068 and 2,072. The public threshold follows at 2,076.
The three DIR32 relocations target the region head.

In the authenticated image the span starts at VA 0x4BB408. Both list
links and the starting-region pointer initially refer to the head. The
first byte of each 1,024-byte page map is 0xFF. The remaining cells,
region base and decommittable-page count are zero. The initial allocation
threshold at VA 0x4BBC24 is 480 bytes. The allocation paths in calloc,
realloc and the raw heap allocator read the same threshold that the
small-block threshold setter updates.

The earlier production image placed the threshold in crt_heap.obj,
2,008 bytes before the head. The full region, cursor, page count and
threshold now belong to crt_small_block.obj. The linker verifies the
three base relocations, their targets, the four field locations and
every initializer byte against the original layout.

The next 44 bytes extend the verified span through VA 0x4BBC53. Six
consecutive startup callback cells at 0x4BBC28 through 0x4BBC3C initially
point to Crt_UninitializedFloatingEntry (0x471530). The startup code at
0x469570 assigns the runtime handlers. The conversion routines use the
byte at 0x4BBC40, the exponent at 0x4BBC44 and the rounded flag at
0x4BBC48. All twelve bytes including alignment are initially zero.
The narrow and wide null-string pointers read by _output at 0x46C2F0
occupy 0x4BBC4C and 0x4BBC50. Their original targets are 0x47B050 and
0x47B040. The production link checks both strings, all eight additional
HIGHLOW sites, and the ownership and placement of every field.

At RVA 0xbb400 the CRT allocation policy word (__newmode in the pinned
LIBC.LIB) starts as zero. The following four bytes at RVA 0xbb404 hold
the public unsigned int _amblksiz, initialized to 4096. The archive
member at file offset 340426 defines __amblksiz as its sole initialized
data, with no relocations. Its __heap_init and __heap_term reproduce all
57 and 58 code bytes at RVAs 0x6ae90 and 0x6aed0 after binding the
heap, region and imported service operands. The VC4.2 MALLOC.H confirms
the public type. HeapCreate receives the immediate 4096 independently.

The allocation policy TU contributes the two DWORDs before the eight-byte
aligned small-block data in the same ordered subsection. The production
link verifies both symbol owners and offsets, both values, absence of
base relocations in the prefix, and the previously verified heap and
format data through RVA 0xbbc53. This gives a 2132-byte relative layout.

The 176-byte inverse-trig descriptor contribution begins at RVA 0xbbc60,
twelve zero bytes after the wide null-string pointer. The pinned LIBC.LIB
87triga member (archive offset 825302) defines the four descriptor tables
at offsets 0, 32, 64 and 96 in a paragraph-aligned writable COFF section.
The two initially null temporary stream buffers follow at RVA 0xbbd10.
The archive member at offset 623908 defines the eight-byte __stdbuf array.
Eight alignment bytes separate it from the classifier at RVA 0xbbd20.
That 45-byte 87disp member (archive offset 817434) also specifies paragraph
alignment. Both archive data sections have characteristics 0xC0500040.

VC4.2 C emits these initializers with weaker alignment and rejects the
align(16) declaration. Two empty, paragraph-aligned COFF contributions
carry the original alignment requirement into LINK. The initializer and
pointer bytes come from the complete C units. Production verification
joins the heap, four descriptors, stream buffers, classifier and division
table through RVA 0xbbeaf. It checks all relocation positions across the
2736-byte span alongside the individual member and pointer-target checks.

The next 1753 file-backed bytes, from RVA 0xbbeb0 through 0xbc588, hold
the SEH debugger notification, signal exception table and information
pointer, wide/ANSI environment backend selectors, multibyte tables and
codepage state, invalid I/O descriptor, fatal messages, OS error map
and character classifications, followed by the multibyte width and decimal point. The original environment functions at
0x46e8a0 and 0x46eaa0 select the wide and ANSI cells in that order.
The five codepage records occupy 240 bytes starting at RVA 0xbc080.
The table at RVA 0xbc178 contains eighteen code/string pairs. Both
classification pointers at RVAs 0xbc378 and 0xbc37c point two bytes
into the 257-entry table, past the EOF entry.

The production link verifies all field placements relative to the end
of the division table, the twenty HIGHLOW operands and their independent
map targets, all eighteen NUL-terminated strings and every initializer
byte including alignment. These contributions extend the consecutive
relative layout from RVA 0xbb400 to 0xbc589 (4489 bytes, end exclusive).

The verified 0x860-byte displacement from the start of this CRT block
to the paragraph-aligned asin descriptor requires the block itself to
start on a paragraph boundary. Before placing the race tables, that
alignment occurred incidentally. With the additional race data the old
link placed the start eight bytes into a paragraph and failed the asin
placement check. A zero-length ordered contribution immediately before
the block now carries the alignment flags from the same pinned asin
archive member. It supplies no initializer bytes or absolute address.
