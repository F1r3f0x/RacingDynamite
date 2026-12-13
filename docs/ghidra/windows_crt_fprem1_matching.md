# Remainder and trigonometric entries in adj_fdiv.asm

The locked CRT archive member i386/adj_fdiv.asm contains 3,467 bytes of
text. Its matched instruction and data references place the member at
VA 0x46D370. The final six entries occupy 717 consecutive bytes. The
following byte at RVA 0x6E0FB is alignment before Crt_SehGlobalUnwind.

| Original member symbol | Member offset | Image RVA | Complete bytes |
| --- | ---: | ---: | ---: |
| __fprem1_common | 0xABE | 0x6DE2E | 518 |
| __adj_fprem1 | 0xCC4 | 0x6E034 | 181 |
| __safe_fprem | 0xD79 | 0x6E0E9 | 6 |
| __safe_fprem1 | 0xD7F | 0x6E0EF | 6 |
| __adj_fpatan | 0xD85 | 0x6E0F5 | 3 |
| __adj_fptan | 0xD88 | 0x6E0F8 | 3 |

The authenticated Ghidra read covers the six bodies, the preceding two
remainder entries and the shared 352-byte data contribution. The direct
calls at VAs 0x46E04F and 0x46E0D8 target the FPREM1 common entry.
The six-byte wrappers call 0x46DD7C and 0x46E034 respectively. The last
two entries execute FPATAN or FPTAN followed by RET.

The two 518-byte kernels have three instruction differences. At offset
0xE8 the FPREM kernel tests bit 1 of EDX and the FPREM1 kernel tests
bit 1 of EBX. At offsets 0x182 and 0x1A2 the latter executes FPREM1.
Both kernels execute FPREM for the intermediate reduction. In the adjustment
entry MOV EDX,0 preserves flags at the original zero initialization. Its
direct x87 fallback still executes FPREM. The source shares the instruction
bodies across the two implementations with the differing operations explicit
at each definition.

These assembly entries have private x87 stack and register contracts.
Their live control-word, status-word and 80-bit operand handling require the
original instruction sequence. The source retains the established assembly
exception in crt_fmod and the original numeric storage. Boundary evidence and
data ownership for the rest of the member are recorded in
windows_crt_power_dependency_boundaries.md and windows_crt_division_dispatch.md.

## Original member spacing

The dispatcher starts at a 16-byte boundary. Its eight successors begin at
the very next byte after the preceding entry. In complete-unit trials the
pinned compiler's size optimization gives each successor byte alignment
(COFF alignment field 1). Every instruction and COFF operand matches the
corresponding pre-alignment object. The production order places all nine
contributions together. The link audit compares the 21 absolute operands
by field offset in the data member, checks the eight entry offsets and
compares all 1,413 remainder bytes. It reports the differing-byte count
across the full 3,467-byte text member, including the division dispatcher.
