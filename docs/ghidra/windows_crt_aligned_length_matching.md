# Aligned CRT string length

Owner crt_byte_strings; complete production decomp/src/crt_byte_strings.c.
Primary RVA77400/123 bytes, strlen. Baseline e36de28 has538 relocation-aware
matches,490 differences,one mapping blocker among1029 reconstructed functions;
all99 complete production units compile. Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

The locked LIBC.LIB member at719244 identifies intel/strlen.asm. Its single public
_strlen starts at offset0 of the complete123-byte text section, with no relocations.
All123 bytes equal the authenticated original. Read-only archive identity and
hashes are in build/crt-aligned-length-library-identity.json/log. No library object
or original instruction byte array is used in production. This establishes the
assembly provenance of this routine, not the historical toolchain of the game.
Identity-first readonly Ghidra bytes/xrefs are in -ghidra.json/log; independent
complete decoding and the one inventoried direct _strdup caller are in
-original.json. Original ranges and fingerprints remain unchanged.

Preserve prefix byte reads until DWORD alignment, including early NUL return,
then the7efefeff/81010100 detector and separate candidate-word reload. False
positives resume scanning. Each terminal path reloads the caller's source word
before subtracting it from the terminator address. The entry is a leaf and does
not save registers or write stack storage. The previous100-byte C form preserves
normal lengths but caches the source word and has different read/register/fault
states. The source retains all byte/word/pointer width assertions.

The original word loop begins at477420, offset32 from the16-aligned entry. Its
preceding alignment path executes one five-byte ADD EAX,0, which also affects
flags before a possible aligned-word read fault. Plain or DWORD-qualified ADD0
emits three bytes and leaves the complete candidate at121; ALIGN4 emits119.
The standard source ALIGN16 directive emits the original five-byte ADD and the
full123-byte function, without manual byte encoding or extra filler instructions.
This recovers original loop alignment and its actual instruction semantics; no
section slicing, extent trimming, comparator change or copied-code patch is used.
Four complete-unit variants and compiler logs are retained under
build/crt-aligned-length-candidates. Only strlen changes; the four other bodies
and references, noncode/COMMON state, all headers, profiles and address maps stay
unchanged. Search and the shared copy parent still differ and remain unfinished.

A fresh4378-case original/source/prior component checks full GPR/EIP/flags,
physical x87 state, complete stack/input storage and ordered accesses/faults:
4298 returns and80 faults agree. Independent checks cover4266 ordinary/boundary
byte lengths,16 candidate-reload mutations,16 caller-word mutations and4378 live
x87/input-read-only observations. All four alignments, lengths0..257, longer random
strings, every nonzero byte value, high-bit false positives, NUL positions at the
protected page end, prefix-to-aligned transitions, candidate reread and caller-word
read faults are covered. Caller-word mutation is an explicit machine-state fixture,
not an added C API contract. Prior C differs in all4378 ordered/terminal states,
including dead stack storage, and16 mutated-caller return values. The source lane
executes its actual complete COFF body without helper/service models or fallback.

Fresh native Wine validation builds both previous/current byte-string and substring
complete production units with pinned CL/LINK, /NODEFAULTLIB and only kernel32.
Each source lane passes3098 independent read-only/all-byte/alignment/guard-boundary
length cases and seven real access violations. Native candidate fault GPRs/EIP/ESP
and read addresses agree with authenticated-original emulation at the actual linked
address. The prior native source is checked against its own complete source code.
Full native exception flags are retained, but are not certified against the emulator;
the separate paired component covers full instruction flags. Actual executable strlen
bytes, imports, object/observer/executable hashes and raw results are checked and
retained under build/crt-aligned-length-native. No default CRT, replacement helpers,
synthetic production backing or original instruction bytes enter the native image.
Only the reference emulator reads original instructions. These are primitive checks,
not native original-game differential execution or whole-image certification.

Full workflow completion, required tests, audits/exports, fresh production linking
and actual-index rebuilding remain required. The sole LISA disjoint-region mapping,
12 production-link definitions, original executable layout, two clean complete links
and native game acceptance remain unfinished. Relocation-aware function matches are
distinct from exact executable equality.
