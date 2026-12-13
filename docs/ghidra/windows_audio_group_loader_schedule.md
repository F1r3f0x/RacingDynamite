# Complete sample-group directory loader

Owner: audio, complete production translation unit decomp/src/audio.c.
Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Group RVA58E00/VA458E00 occupies832 bytes, original SHA256
71a02956737f12f0658f713c7f8dce6a6ba73e7356edf34d4efef80d1bd4bba4.
Identity-first discard-only Ghidra reads authenticate the complete function and
its complete bank caller; independent PE/Capstone checks verify the CALL operand.
See build/audio-group-loader-ghidra.log and authentication.json.

The original MOV at458E06 names g_soundSearchAll at4BA9DC. It reads a dword at
458E11 and a byte at458E14, before signed bank/group validation. Four fixed-width
CMPSB comparisons use g_soundExtensionWav at4BA9D4 (MOV459000,count5), Pat at4BA9CC
(MOV45904C,count5), Rw8 at4BA9C4 (MOV459087,count5) and Xi at4BA9C0
(MOV4590C2,count4). These five explicit correspondences bind existing source
objects; no new storage, guessed address, instruction bytes or duplicate text is
introduced. The original36-byte span4BA9C0..4BA9E4 and its writable non-code
section are authenticated independently. Source array widths4/8/8/8/8 already
exist and retain their actual initial bytes and relative offsets.

The local search copies five bytes, appends the first four and a hard NUL, and
ignores the fifth copied value afterward. Filename classification uses the first
dot and uppercase suffix. Fixed comparisons include their known width; mutable
non-NUL global terminators do not turn them into unbounded strcmp calls.
Numeric sample indices wrap in32 bits; no new capacity check is added. Missing
search calls close(-1) and returns1. A recognized child must return1; failure
returns0 without closing the live search. Existing path/extension overflow,
empty-path preceding-byte reads and the128-entry group-reset bug remain original.

The pinned complete audio unit emitted 828 bytes with the five-byte memcpy
and 818 bytes with explicit field copies for both tested extension widths.
Changing the search-loop conditions produced 868 or 869 bytes. The 828-byte
form changed the handle test, dot scan and argument scheduling. The assembly
exception uses named frame fields, relative branches and relocatable C symbols.
The focused comparison covers all 832 bytes and resolves every reference.
Absolute executable layout and native execution remain open.
