# Private arithmetic processor qualification

Baselinec4d0da6 has452 relocation-aware matches,469 differences,one blocker and
98 complete production units. Owner crt_arithmetic: the existing complete
crt_arithmetic.c, with signed divide69680, multiply69730, unsigned divide72010
and unsigned remainder72080. Original extents170,52,104,117 remain strict.
Authenticated Windows target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

The documented assembly exception and native algorithms are already established
in windows_crt_signed_arithmetic_matching.md and
windows_crt_unsigned_division_matching.md. No source body, raw bytes, padding,
header, address correspondence, function region or comparator is changed here.

The default profile emits four three-byte explicit-count shifts/rotates in each
divider's normalization loop. The original has four two-byte count-one forms.
The complete extents therefore differ by four bytes:174/170,108/104,121/117.
The processor experiment applies only to this full owned unit and must preserve
all52 multiply bytes. It is an experimental compiler setting, not a recovered
historical build claim. Fresh identity-first Ghidra evidence is retained in
build/crt-arithmetic-processor-ghidra-next.json. Full original instructions and
callers are independently authenticated from the PE during the batch audit.

The complete-unit trials are retained in
build/crt-arithmetic-processor-trials-next.json. /G4 and /GB preserve the default
longer encodings and add no matches. /G5 emits all443 original bytes across four
complete COMDATs, with no function relocations: signed divide170, multiply52,
unsigned divide104 and unsigned remainder117. This adds three whole-function
relocation-aware matches totaling391 bytes and preserves the multiply match.
The unchanged source and full data/common material remain mandatory audit checks.

The related complete x87 conversion unit was also tried with /G4 and /G5
(build/crt-ftol-processor-trials-next.json). Both leave41 bytes versus original39,
with its compiler-generated stack frame/epilogue unresolved. Neither setting is
retained for that unit. No assembly frame rewrite or opcode patch is introduced.

Fresh native validation links the actual /G5 production arithmetic object from
build/matching/65938502487e49f099b6ffe89ff6a1cf with the pinned compiler/linker,
Kernel32 and /NODEFAULTLIB. It passes5715 independent integer vectors,22860
primary operations and46794 assertions, plus three actual divide-by-zero faults
(unsigned quotient/remainder and signed quotient). Compiler-generated operators
reference all four actual production helpers; three cdecl/stdcall adapters check
caller cleanup. Python generates expected quotients/remainders, wrapped low64
products and signed truncation, including INT64_MIN/-1 wrapping. There is no
replacement helper, default CRT or copied original instruction data. The unique
receipt is retained under build/crt-arithmetic-processor-native/.

The final full and actual-index builds must retain the complete native-tested
code/data, preserve all452 pre-batch matches, refresh SQLite and all exports, and
pass163 tests and provenance/fidelity checks. These whole-function matches do
not establish production link completion, original layout, native complete-game
acceptance or exact executable equality.
