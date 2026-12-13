# Windows inverse-trig entries and shared assembly region

Owners crt_inverse_trig and crt_inverse_trig_entry. Baselinebf1fa67 has426
relocation-aware matches,464 different,two blocked among892 reconstructed rows,
with23 unresolved production-link symbols. This batch reconstructs all four
inverse-trig descriptors, eight ordinary/private entry wrappers, the complete
original162-byte multi-entry kernel region and three shared return/NaN helpers.

Target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
build/crt-inverse-trig-library-identity-next.json authenticates all290 new code
bytes, all176 descriptor bytes and18 numeric bytes against locked LIBC members
815816(i386/87ctriga.asm),825302(i386/87triga.asm),817434(i386/87disp.asm).
The kernel base46CDB0 is the original ASIN descriptor operand, not an assumed
neighbor of the469652 intrinsic wrapper. Complete archive sections, public/local
entry labels, decoded control flow and unchanged original instructions establish
boundaries; no instruction blob or original library object enters production.

Declared original extents are asin69630+10,acos6963A+7,atan69641+7,atan269648+10,
CIasin69652+10,CIacos6965C+7,CIatan69663+7,CIatan26966A+10,
shared-region6CDB0+162,return-top-domain6D293+10,unary-NaN6D2B2+43,
change-sign6D363+7. The162-byte comparison unit is the whole original assembly
text section, explicitly NOT a newly guessed single conventional function.
It preserves the ASIN/ACOS/ATAN/ATAN2 entries0/9/18/28, radicand subroutine60,
return entries108/117/146/152 and unreachable original bytes. It is represented
by one isolated source COMDAT with explicit guarded code-address aliases.
It is not split, padded, truncated or counted once per interior entry.

Identity-first raw instruction/data/caller receipts are
build/crt-inverse-trig-ghidra-next.json. Earlier function-analysis queries in
build/crt-asin-region-ghidra-next.json retain undefined-entry errors; those are not
function-boundary evidence. Ghidra independently identifies the48-byte radicand
subroutine at46CDEC and7-byte sign helper46D363. The archive's complete162-byte
region includes that nested subroutine; no extra overlapping match is claimed.

Assembly exception: private x87 stack state, classifier CL/CH sign bits, inherited
EBP error/scratch fields, nonlocal radicand-domain return and multiple original
entry aliases cannot be expressed as ordinary C value calls without changing ABI.
Use symbolic assembly plus semantic descriptor/numeric initializers, compiling
complete new translation units. Existing source is not split. The descriptor
unit uses the established external code-address view technique for VC4.2 static
interior-address initializers; it defines and reads no instruction bytes.

The original shared half-pi/one group4BBD2A is one packed18-byte numeric record,
with80-bit pi/2 at0 and binary64 one at10. Descriptor objects are32/32/32/80 bytes
at4BBC60/4BBC80/4BBCA0/4BBCC0. Source-defined CIasin replaces its identical explicit
address correspondence. Existing fmod helpers and classifier/error units retain
their canonical backing and complete comparisons. Real inherited EBP/x87 behavior
and all established matches must be preserved.

Focused comparison build3dca922fcbd24fbc852f0860931d2b23 has eight
relocation-aware matches covering262 original bytes, including the single
162-byte multi-entry region. Four wrappers remain different: acos, atan,
CIacos and CIatan emit10 bytes for their original7-byte extents. VC4.2 emits a
near external jump across COMDATs despite SHORT; their original shared-tail
short jumps require unresolved original placement/compiler treatment. Complete
comparisons remain strict. Symbolic XCHG CH,CL selects the original symmetric
encoding; no instruction bytes are copied or patched.

Compiled data is checked independently against all194 original bytes with all28
pointer relocations and interior addends resolved. There is no new COMMON backing.
Full workflow completion and the actual-index gate must preserve every established
match and regenerate the authoritative database and all dashboard exports.
This batch has no new native execution claim; byte comparisons and compiled data
identity establish the stated scope. No whole-executable equality, completed
original link layout, native game or complete math-library claim is made.
