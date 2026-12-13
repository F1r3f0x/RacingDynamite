# Compiler-private unsigned64 division and remainder

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline22eaa01:249 relocation-aware matches,414 different,1 blocked among664
reconstructed functions and1082 candidates. Owner crt_arithmetic: complete direct
production decomp/src/crt_arithmetic.c and private ABI header crt_arithmetic.h.
Original filenames remain unknown. No existing production unit is split or trimmed.

## Boundaries and callers

Two absent-FPO candidates are independently authenticated: _aulldiv RVA72010,
104 bytes through RET16 at472075..77; _aullrem RVA72080,117 bytes through RET16
at4720f2..f4. Trailing INT3 bytes are outside both bodies. The first next starts
472080; the second is followed by INT3 until472100. Read-only Ghidra inspection
(get_program_info first) and independent complete original instructions/callers
are retained under build/crt-unsigned-division-*. The formatter has real calls
46c8d8 to quotient472010 and46c8c0 to remainder472080. Its complete pinned compiler
build emits actual __aulldiv and __aullrem references for unsigned64 / and %.
These are additional candidates, not resized existing functions or reused padding.

## Assembly exception and ABI

These bodies service compiler-generated calls, with low/high dividend then low/
high divisor at the four stack argument DWORDs. They return EDX:EAX and pop16
argument bytes themselves. They preserve EBX (and ESI in the quotient helper),
leave ordinary volatile registers/flags unspecified, and must retain hardware DIV
faults for zero divisor. Normal cdecl cannot express this cleanup; normal stdcall
adds @16 decoration to a parameterized C symbol rather than defining the actual
compiler-private __aulldiv/__aullrem names. No compiler operator can implement the
same helper directly without recursively referring to it. A naked assembly body
is the explicit private ABI exception, as with the compiler stack probe. The void
cdecl source spelling supplies its COFF name only; no ordinary C call prototype
is exposed. Callers invoke compiler arithmetic operators, never that C spelling.

The source is a documented arithmetic algorithm, with named branch labels and
32-bit DIV/MUL/carry operations; no raw instruction byte array, copied code blob,
layout padding, altered comparison or link-time code patch is used. The exact
native algorithm and fault behavior, rather than a portable substitute, are
required. Full production-unit compilation and whole-extent comparison remain
mandatory. Width assertions retain DWORD and64-bit operand assumptions.

## Arithmetic algorithm

When divisor high DWORD is0, use two unsigned32 DIV operations: divide dividend
high by divisor low, then dividend low with the first remainder as EDX. Quotient
returns first quotient as high and second as low. Remainder returns final remainder
in EAX with EDX0. Zero divisor reaches the first DIV and faults without validation.

For a wide divisor, shift divisor and dividend right together until divisor high
is0, then estimate the quotient with unsigned DIV. Multiply the trial quotient by
the original full divisor, retaining carry and compare the product to original
dividend. Quotient decrements the estimate if the product exceeds the dividend.
Remainder corrects an excessive product by subtracting the original divisor, then
subtracts original dividend from that product and negates the result as a two-DWORD
quantity. Preserve native carry-dependent correction paths and stack access order.

Production linking/layout, other missing runtime bodies, Lisa mapping and exact
executable equality remain unfinished. No whole-image certification is claimed.

## Complete-unit comparison and runtime evidence

Both complete Ghidra bodies independently concatenate to the authenticated104/
117 original bytes, including final RET16 and excluding following INT3. All five
read-only requests succeed. Four inventory-range direct calls are saved in
build/crt-unsigned-division-callers.json: two from _output and two from x64toa
(4789bc remainder,4789d7 quotient). No established inventory extent overlaps.

Focused build/matching/df0908c2b0d64419ba616458fcbe19ef/comparison.json records
both DIFFERENT:108 versus104 bytes and121 versus117. The retained compiler emits
four explicit imm8-count SHR/RCR instructions per normalization loop, each one
byte longer than the native implicit-count-one encoding. Omitting the count
produces C2414 illegal-number-of-operands errors in the pinned inline assembler;
that probe is discarded and the compiling explicit-count form retained. No _emit,
raw opcodes, instruction injection, padding or comparison relaxation forces a match.
Both bodies remain unfinished byte reconstruction, despite the runtime checks.

build/crt-unsigned-division-native/result.json records a separately linked Wine
integration check using the actual complete production object, pinned compiler
and linker, and kernel32 import library only. Its retained probe.c contains3291
Python-oracle vectors (6582 quotient/remainder operations), combining zero/maximum/
32/64-bit boundaries, near-multiple correction cases and3000 deterministic random
pairs (seed49474e). Expected quotient/remainder are Python arbitrary-precision
divmod results. The C driver invokes the real compiler-generated helper calls;
it neither declares them as ordinary C functions nor embeds original bytes.
All operations pass. Two additional runs verify that divisor0 triggers Win32
integer-divide-by-zero exception c0000094 for quotient and remainder; an actual
exception filter validates the code. No default CRT is linked. This checks the
private stack cleanup, arithmetic and fault integration through real callers;
it is not native Windows game smoke evidence or executable-layout certification.

The same pinned compiler creates two normal C ABI probe functions: cdecl symbol
_CrtArithmeticCdeclAbi ends RET, stdcall _CrtArithmeticStdcallAbi@16 ends RET16.
Both unsigned64 / bodies reference __aulldiv. Thus direct C arithmetic in the
helper recurses, and normal stdcall uses a different symbol. COFF identities and
return instructions are recorded in the runtime report. The production source
keeps the documented naked private ABI exception and exposes no C call prototype.

Full-queue and staged gates must preserve all249 HEAD matches, record the two
actual differing results, and refresh authoritative DB/SQL/inventory and both
dashboards. Two new authenticated candidates bring the inventory to1084. The
current blocker is still Lisa's complete multi-region object mapping, not these
compiling but different arithmetic bodies.
