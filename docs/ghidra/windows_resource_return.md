# Resource entry at RVA 0x63720

The authenticated Windows FPO row records one byte of code, zero local
words and two parameter words. Disassembly at VA 0x00463720 gives a near
return with no immediate operand. Fifteen breakpoint bytes separate it from
the keyed allocation helper at 0x00463730. The previous FPO entry belongs
to the resource ID append routine. These neighbors establish the placement
in graphics_resources.c.

Ghidra reported no references to the entry. An independent scan found no
direct near call or jump targeting it in either original code section and
no HIGHLOW relocation to its address. Its historical name and argument
types remain unknown. The source represents the eight incoming bytes with
two unused 32-bit parameters and leaves the return registers untouched.
