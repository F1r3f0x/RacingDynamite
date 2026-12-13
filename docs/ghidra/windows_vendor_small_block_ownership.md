# Whole pinned small-block allocator

The authenticated target is IGN_WIN.EXE, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The user authorized pinned default libraries and removal of superseded runtime
code. This batch adopts the complete sbheap.c member, retaining the existing
heap initialization/shutdown source and all shared region/page assertions.

| Native entry | RVA | Whole bytes |
| --- | --- | ---: |
| __get_sbh_threshold | 0x6af10 | 6 |
| __set_sbh_threshold | 0x6af20 | 31 |
| ___sbh_new_region | 0x6af40 | 368 |
| ___sbh_release_region | 0x6b0b0 | 94 |
| ___sbh_decommit_pages | 0x6b110 | 215 |
| ___sbh_find_block | 0x6b1f0 | 81 |
| ___sbh_free_block | 0x6b250 | 70 |
| ___sbh_alloc_block | 0x6b2a0 | 635 |
| ___sbh_alloc_block_from_page | 0x6b520 | 380 |
| ___sbh_resize_block | 0x6b6a0 | 200 |
| ___sbh_heap_check | 0x6b770 | 460 |

## Fresh original evidence

Identity-first Ghidra reads authenticate all eleven bodies, the protected57-byte
Crt_HeapInit at0x6ae90 and58-byte Crt_HeapShutdown at0x6aed0, and the complete
2080-byte initialized state at0xbb408. Caller xrefs and64-byte windows were read
for eight entries. The34-response,5439-byte receipt is retained locally at
`/tmp/ignition-vendor-sbh-evidence.json`, SHA-256
`444cb915f6e9625c728d62c38777eee49d45205e76cf93361baa145316f11cfb`.
Independent decoding of inventoried complete bodies confirms calls from calloc
at4692fd, free at4693c7/4693de, Crt_HeapAllocRaw at469489, heap initialization
at46aeab, allocator internals and realloc at477204/47722f/477246/477285/4772de.
Missing Ghidra function analysis is not treated as absence of callers.

The native diagnostic has a28-byte local frame, repeated cursor reads, signed
cached-run comparisons, the missing lower cursor bound and unchecked trailing
free run. All error returns-1 through-9, page scans, integer wrap, partial
register writes and historical allocation/resize failure behavior are retained.
The prior manual diagnostic is461 bytes against original460; the other ten
allocator functions already match. The two lifecycle source functions remain
byte-identical. No replacement checks or instruction payloads from the target
enter the build.

## Whole library member and state

The pinned LIBC.LIB hash is
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`.
Its unique8052-byte sbheap.c member at archive offset347164 has SHA-256
`55bdec3a58e440be651ff922671d01ed6aea2e2079f02d6e28f05a81348dd754`.
It supplies eleven complete isolated code COMDATs, eleven native FPO rows and
one complete eight-byte-aligned initialized data contribution. All2540 code
bytes and all2080 data bytes are accounted for; no member section is clipped.

The semantic initializer has two list self pointers at0/4, first map sentinels
at0x10/0x410, the current-region self pointer at0x814, zero empty-page count
at0x818 and threshold480 at0x81c. All other bytes are zero. Raw relocations at
0/4/0x814 target the public whole-member region head. Existing authored global
correspondences independently bind all four fields to0x4bb408/0x4bbc1c/
0x4bbc20/0x4bbc24. The threshold C APIs retain their existing uint32_t and int32_t
prototypes and cdecl calling convention; the two previously unspecified ABI
records are qualified without changing any code extent.

The only external bindings are the independently evidenced heap handle and four
named KERNEL32 IAT slots: HeapFree@12, VirtualFree@12, HeapAlloc@12 and
VirtualAlloc@16. Import recipe identity is checked against authenticated target
metadata. Addresses are never inferred from instruction operands.
The1020-byte pinned heapinit.c member at340426, hash
`62279a7952474ca46e137b65f28d76d066e8fb0c2bddcf056776f85969f2c66b`,
defines __crtheap as a four-byte common symbol. The vendor map reports it as
<common>; the checkpoint keeps its existing windows_zero_fill.obj backing from
decomp/zero_fill.json. The typed extern remains declared in crt_heap.c. Both must
be writable zero storage at the independently named map address. The fresh full
checkpoint map confirms the zero-region owner; declaration ownership is not
treated as storage ownership.

## Metadata conversion and preserved checks

Checkpoint metadata binds __crtheap to the existing heap handle, retains the
whole initialized state in its existing .RTEXT$Y0 ordering group, and adds four
public field labels plus two legacy threshold API labels. Native public keys,
private data definitions, symbol indexes, entry values, types/storage, section
flags, payloads, relocation records and FPO rows remain intact. Raw and derived
hashes are reported separately. The default vendor image uses the raw member.
Two explicit object-region mappings select the whole native threshold COMDATs;
all inventory extents and the normal comparator remain unchanged.

The private cursor/count offsets derive from the complete member's own defined
symbols relative to its public region head. The whole initialized backing and
public threshold anchor must agree in the real linked image. No function call
operand supplies a private address. Both link paths check all2540 code bytes,
all64 original inter-function padding bytes, eleven frames,48 raw code HIGHLOW
sites and all three state HIGHLOW sites, rejecting duplicates, wrong kinds and
missing sites. The checkpoint's existing4489-byte neighboring-data layout checks
remain enforced with the exact new allocator owner.

The old allocator bodies and duplicate state initializer are removed. The two
CrtSbhPage offset assertions move verbatim into the code-free ABI compiler unit;
all eight CrtSbhRegion assertions remain included through the retained shared
header. The private resize header remains used by crt_heap.c. Absolute original
placement, remaining function differences, whole executable equality and native
release certification remain unfinished.
