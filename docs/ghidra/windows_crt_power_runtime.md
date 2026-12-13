# CRT power, logarithm and exponential entries

The 68-byte entry group at VA `0x46a980` belongs to i386/87ctran.asm.
The private 519-byte kernel at `0x470930` and writable 244-byte storage
at `0x4bc5a0` belong to i386/87tran.asm. Whole-member identity, original
relocations and private symbols are documented in
[the boundary evidence](windows_crt_power_dependency_boundaries.md).
The source calls the original intrinsic dispatchers, Pentium division
workaround and _powhlp. The resource shading caller uses the x87 _CIpow
entry. The eight entries preserve four real jumps into preceding entry tails.

The kernel inherits EBP, CL, CH and the x87 stack from the dispatchers.
Its conditional sign changes, exception classification and exponent
handling use the original x87 operations. The special-power path saves the
x87 environment across the real _powhlp and restores it before returning.
The original status and error exits target interior entries of the shared
CRT handlers. The power descriptor has sixteen slots. The three unary
descriptors have four each.

## Instruction and data placement

The pinned compiler moved two return blocks and emitted two additional
short jumps. The full kernel comparison remains different, 523 bytes
against 519. The linked placement proof accounts for every original
instruction and both additional transfers. Relative branches and actual PE
base relocations use their mapped instruction or data destinations.
The two additional unconditional jumps at compiled offsets 260 and 352
must reach the original fallthrough successors at offsets 260 and 267.

| Original instruction offset | Compiled instruction offset |
| --- | --- |
| Through 258 | Same offset |
| 260 | 345 |
| 265 | 350 |
| 267 | 262 |
| 272 through 349 | Original offset minus 5 |
| 350 through 518 | Original offset plus 4 |

The descriptor targets for the exponential infinity handler and _powhlp
path therefore use compiled offsets 332 and 473. Their original offsets
are 337 and 469. All 28 pointers are real linked HIGHLOW fixups. The link
check also verifies the entire writable data record, all 186 original
kernel instructions, and physical adjacency and contents of the eight
public entries. Ordinary object comparison still covers the entire
original kernel as one extent.

## Adjacent writable data

The original CRT data from RVA 0xBC589 through 0xBC6C7 contains the
decimal-point length, the two scanner sets, the 244-byte power dispatch
contribution, default commit flags, and both binary conversion descriptors.
The pinned LIBC member at archive offset 524494 defines the maximum
multibyte width, decimal point and decimal-point length at offsets 0, 4
and 8 in one 12-byte section. The original width starts at VA 0x4BC584.
The DWORD at 0x4BC58C is initialized to one. The two input sets start at
0x4BC590 and 0x4BC598. The power member at archive offset 821652 has
16-byte alignment and starts at 0x4BC5A0. Its last dispatch slot ends
immediately before the commit flags at 0x4BC694. Double and single format
descriptors occupy 24 bytes each from 0x4BC698 and 0x4BC6B0.

The production link checks the 75 adjacent bytes and their absence of
relocations alongside the existing 244-byte power check and its 28
independently resolved code pointers. The source locations of the scanner
sets and commit flags preserve the pinned compiler's code generation for
the complete input and I/O owners. The next eight bytes before the locale
handles remain unattributed.
