# Shared debugger notification entries

The original ECX entry at RVA 0x6E1C9 saves EBX and ECX, loads the notification
record address and jumps to RVA 0x6E1DC. The EBP entry at RVA 0x6E1D2 performs
the same saves and reads ECX from EBP+8 before falling through. Both write ECX,
EAX and EBP at offsets 8, 4 and 12 of the record at VA 0x4BBEB0, restore ECX
and EBX and return with RET 4. The two callers of the EBP entry retain the
original register and stack-marker convention. The Ghidra reads cover the
complete 33 bytes and incoming references to each entry and the shared tail.
[Original SEH scope and caller evidence](windows_crt_seh_scope_matching.md)

The complete crt_seh unit emits the 9-byte ECX entry, 10-byte EBP prefix and
14-byte tail as separate one-byte-aligned contributions. The existing EBP
extent and fingerprint still cover all 24 bytes. The ECX entry retains its two
original code ranges. Both comparisons inspect the complete shared tail.
Production linking verifies all three map anchors, both relocated operands
and every instruction byte. An original/compiled comparison exercised 128
register and stack configurations, checking the written record, preserved
registers and stack cleanup for both entries.
