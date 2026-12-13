# Character-search relative-branch diagnostics

Owners crt_byte_strings and crt_substring. Original character search RVA6F6B0
has188 bytes;substring69CA0 retains128 bytes plus the separate live5-byte return
at6F6A0. Target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first discard-only Ghidra reads in build/crt-search-short-ghidra.log are
independently authenticated:seven reads,155 root instructions and three direct
inventoried transfers/callers. No analysis database or original image is changed.

The required prefix delta is16. Original intervening11 bytes are three CS-prefixed
MOV EAX,EAX instructions and one ordinary self-MOV;natural linker CC bytes would
remain different. No replacement alignment bytes are introduced. Five complete-
owner diagnostics test assembler-local entry-minus16,location counter,size mode
and parenthesized expressions. Four compile to192 bytes and retain a near
conditional with an absolute local-label fixup. One parenthesized form is rejected.
These results do not supply a valid short-branch producer. Full objects,commands,
source and comparisons are in build/crt-search-short-trials. All source changes
are restored;the original192-byte production body remains different. Its whole
188-byte comparison and substring's complete128+5 mapping remain mandatory.

The successful unconditional short-jump producer used by inverse-trig entries
does not resolve this conditional-branch compiler constraint. Substring retains
its ten CMP-encoding differences;the live5-byte fragment is never counted as a
separate function match. No copied instructions,patched operands,guessed address,
weaker comparison or dropped range is adopted. Independent reconstruction proceeds
in the vehicle teardown batch. Exact executable equality remains unfinished.
