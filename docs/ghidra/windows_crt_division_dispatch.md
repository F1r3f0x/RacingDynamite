# CRT division dispatcher and shared remainder data

The authenticated Windows image contains the 2,054-byte division portion of
i386/adj_fdiv.asm at RVA 0x6D370. The existing crt_fmod owner retains the next
two entries at RVAs 0x6DB76 and 0x6DD7C. Ghidra reads of the complete three
regions, their incoming references and the writable storage agree with the
[locked library component analysis](windows_crt_power_dependency_boundaries.md).
The region has private register and x87 entry contracts, including a dispatcher
taking its operation in EAX, invalid operations trapping through INT 6, and
memory wrappers that consume the caller's argument. The assembly exception
preserves the original control flow and stack cleanup at each entry.

The crt_fmod translation unit defines the shared 352 bytes at VA 0x4BBD50.
Two 16-byte risk tables, three binary32 factors, five binary64 values and
one extended value precede the dispatch table at offset 94. Each of its 64
relocated pointers targets a distinct instruction inside the division region.
Two zero bytes follow the final pointer. A byte-address declaration for the
external code symbol lets VC++ 4.2 retain the individual addends in static
initializers. Casting a function pointer to a byte pointer before adding the
offset compiled but silently produced 64 zero addends in a complete-unit trial.

All 695 original instruction boundaries survive recompilation. At offsets
292, 303, 314 and 326 both operands of FDIV or FDIVR refer to ST(0).
VC++ 4.2 selects alternate two-byte encodings there. Eight bytes remain
different after all seven COFF relocations resolve. The remainder helpers
retain their complete relocation-aware matches.
