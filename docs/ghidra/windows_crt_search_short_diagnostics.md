# Shared character-search branch diagnostics

Existing complete owners crt_byte_strings and crt_substring. Windows target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baselinea236ef5b has845 matches,264 differences,zero blockers and21 unreviewed.
No search source,header,range,map,profile,storage or comparison change is retained.

Fresh identity-first discard-only Ghidra inspection and independent PE checks bind
seven reads,155 instructions and three direct inventoried transfers. Scope is the
complete188-byte character entry6F6B0,the128-byte substring entry69CA0,the5-byte
shared return6F6A0 and original204-byte search span. Original prefix-hit JE46F6CD
reaches46F6A0; the substring private jump reaches character entry+6. The original
11-byte gap is three CS-prefixed MOV EAX,EAX instructions plus MOV EAX,EAX; it is
not ordinary linker CC padding. No such bytes are copied into a source producer.

Eight complete-owner anchor diagnostics test the authenticated16-byte entry
separation using public/private/current/branch-local expressions under default
and local size optimization. All compile to192 bytes, retaining near conditional
branches. Several arithmetic-label forms also emit absolute DIR32 fixups rather
than the required relative conditional transfer. These are uninstalled encoding
diagnostics, not behaviorally equivalent candidates or new matches. The initial
private-label diagnostic is retained separately. Source assembly also uses
alternate byte-register CMP encodings, so reducing branch size alone is not proof
of188-byte identity. No layout-dependent branch is installed without valid source
encoding and independent actual linked-target checks.

Full sources,objects,commands/logs and strict reports are retained in
build/crt-search-short-anchor-trials and crt-search-short-trial.json. Original
204-byte library identity and shared ABI ownership remain documented in
windows_crt_shared_search_abi_matching.md. The conditional encoding,byte CMP
selection and original alignment instructions remain concrete unfinished work.
No original region is sliced or omitted,opcode emitted,address guessed,original
archive code installed,or comparison relaxed. Independent work proceeds with
the menu spatial arithmetic kernels; the production searches remain unchanged.
