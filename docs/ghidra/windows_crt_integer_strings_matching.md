# Native 32-bit integer string conversion

Authenticated IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline076f0cb:260 relocation-aware matches,418 different,1 blocked among679
reconstructed functions and1084 candidates. Owner crt_integer_strings, complete
production decomp/src/crt_integer_strings.c and shared typed header. Affected
RVAs78850/60 bytes (_itoa),78890/96 (xtoa),788f0/47 (_ltoa),78920/30 (_ultoa).
Established extents and fingerprints are unchanged. Wrapper names are semantic
SDK-compatible identities; original filenames/debug symbols remain unknown.

Read-only Ghidra get_program_info precedes inspection in
build/crt-integer-strings-ghidra.json. The saved project has no function at4788f0;
read_memory/get_xrefs_to fallback after get_program_info is retained separately
in build/crt-integer-strings-raw-ghidra.json. No analysis project changes.
Independent complete original decoding and seven inventoried direct caller
contexts are in build/crt-integer-strings-original.txt and -callers.json.
Pinned STDLIB.H declares _itoa(int,char*,int), _ltoa(long,char*,int) and
_ultoa(unsigned long,char*,int). Native pushes and stack cleanup establish the
shared cdecl xtoa(unsigned long,char*,unsigned int,int) contract. It has no
defined result used by these wrappers; they independently return buffer.

Only signed decimal wrappers request a minus sign. The helper writes that sign,
negates the unsigned value modulo2^32 and generates at least one lowercase digit
by unsigned remainder/division. It terminates then reverses the digit subrange,
including the native unconditional first swap for a one-character result.
INT_MIN therefore has a representable unsigned magnitude. Nondecimal negative
inputs use their full unsigned bit pattern. _ultoa never requests a sign.
There is no radix, pointer or capacity validation: radix0 retains hardware DIV
failure, radix1/nonzero retains the nonterminating overflowing writer, and values
above36 retain the native byte arithmetic. No modern error path is introduced.

No new global data, guessed addresses, instruction blobs, assembly, padding,
extent changes or comparator exceptions. The previous __itoa external binding
must be replaced by the source definition only after confirming its original VA.
All existing matches and width assertions remain protected. Function matching
does not prove a complete production link or exact executable equality.

The first complete-TU comparison53a25b73ff8c4396af9a61ba34fad938 matches _itoa,
xtoa and _ultoa. _ltoa is47 bytes with nine register-operand differences: native
radix/value/negative ECX/EAX/EDX versus rebuilt EAX/EDX/ECX. Explicit local/branch
forms do not change this. Moving the complete _ltoa definition before _itoa
recovers all four matches without modifying any body or flags; report
c70a7d6bd2c44b6a8b0b89bafabdb02a preserves the other three. Declaration history is
a compiler constraint, not evidence of original source or linker ordering.
The helper is an unrelocated96-byte raw instruction match; wrappers require
their verified call relocation to that source-built helper. No new externals.
Read-only raw fallback for _ltoa succeeds in all three requests.

A fresh pinned-compiler Wine integration check links the complete production
object from that report with a standalone kernel32-only driver, no default CRT,
stubs or original instruction bytes. build/crt-integer-strings-native/result.json
records1468 independent Python-divmod vectors /4404 calls across all three
wrappers: zero, unsigned/signed limits including INT_MIN, all valid bases2..36,
1000 seeded random inputs and unchecked bases37/256/80000000/ffffffff. Every
output byte, returned buffer pointer and surrounding guard bytes agree. A separate
radix0 run catches the native integer-divide fault c0000094; radix1's unbounded
writer is intentionally not executed. This checks source behavior, not original
executable provenance or the unimplemented production linker. The normal109-test
suite also passes. Full completion/staged gates must preserve all260 HEAD matches
and independently recheck the four new matches before publication of tracking.
