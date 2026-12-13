# Native 64-bit integer string conversion

Authenticated IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baselinec3c50d8:264 relocation-aware matches,418 different,1 blocked among683
reconstructed functions and1084 candidates. Existing crt_integer_strings owner,
complete production decomp/src/crt_integer_strings.c and typed shared header.
Affected RVAs78940/61 bytes (_i64toa),78980/160 (x64toa),78a20/32 (_ui64toa),
plus all four protected32-bit conversions78850/78890/788f0/78920 in the same TU.
All established original extents/fingerprints and layout assertions remain intact.

Read-only Ghidra get_program_info precedes disassembly/xrefs in
build/crt-integer64-strings-ghidra.json. Independent complete instruction decoding
and inventoried caller contexts are retained in -original.txt and -callers.json.
Pinned STDLIB.H declares the cdecl _i64toa and _ui64toa signatures; names are
semantic identities, not recovered original debug symbols. Wrapper pushes, lack
of post-call stack adjustment and complete helper RET14h establish ordinary
stdcall x64toa(unsigned __int64,char*,unsigned int,int),20 argument bytes.
An explicit object_regions entry maps its one complete COMDAT _x64toa@20 to its
one complete original range; this does not split, truncate or pad any code.
Its decorated callee correspondence is the same authenticated VA478980.

The signed decimal wrapper requests a prefix for a negative input. Crucially,
unlike32-bit xtoa, this native helper never negates that input: it emits '-' then
digits of the unchanged unsigned64 bit pattern. Thus signed decimal-1 produces
"-18446744073709551615". Preserve this observed behavior rather than substitute
a modern library implementation. Other bases and the unsigned wrapper request
no prefix. The helper widens the radix once, generates at least one lowercase
digit using __aullrem472080 and __aulldiv472010, appends NUL and reverses only
the digit span with an unconditional first swap. Original call instructions and
the prior private-ABI division reconstruction establish both dependencies.

No radix/pointer/capacity validation, invented errno handling, copied code,
assembly, padding, masks or comparison exceptions. Hardware divide-zero and
radix1's nonterminating writer remain native behavior. The source-built division
helpers remain different by their documented four one-bit-shift encodings; these
callee differences are not hidden by a relocation-aware conversion match.
Complete production linking, original layout and exact executable equality remain
unfinished, independently of any individual function result.

Initial complete-TU comparison769877003c6b479ba85db7f1e79e4682 matches both new
wrappers, but adding wide declarations to the32-bit header regresses xtoa by ten
register operands; the64-bit helper has its full160-byte extent with39 differing
bytes concentrated in early radix initialization. Both failures are explicit and
discarded. The final crt_integer64_strings.h contains typed wide declarations and
the8-byte assertion, included in the same production TU after the existing32-bit
definitions. This preserves established declaration history without extracting or
conditionally compiling any body. Widening the radix after prefix handling and
capturing the digit-start cursor recovers the native initialization schedule.
Report9b5c0e48b5214e80bc815784cd3e3878 matches all seven complete functions.

The project has no saved function objects for either wrapper. The four failed
disassembly/function-xref requests are replaced by successful read-only
get_program_info/read_memory/get_xrefs_to evidence for the full61/32-byte regions
in build/crt-integer64-strings-raw-ghidra.json, without creating functions.

Fresh pinned-compiler Wine integration links the complete integer-string object
from9b5c0e48b5214e80bc815784cd3e3878 and the complete production arithmetic object
frome0c8144342f6407b9c81c1fde4a50e40 with a kernel32-only driver, no default CRT,
stubs or original instruction bytes. build/crt-integer64-strings-native/result.json
records2663 Python-divmod vectors /5326 calls across both wrappers: all valid
bases2..36, unsigned/signed boundaries,2000 seeded random inputs and unchecked
bases37/256/80000000/ffffffff. Exact output bytes, return pointer and buffer guards
agree, including the observed negative decimal prefix without magnitude negation.
A separate radix0 run catches native integer-divide exception c0000094. Radix1's
unbounded writer is not executed. This validates integration with the differing
source-built arithmetic helpers; it does not certify instruction or image equality
for those helpers. All109 repository tests pass. Full completion/staged gates must
independently preserve all264 established matches and recheck these three additions.
