# Character-search external short branch remains unfinished

Existing owner crt_byte_strings;RVA6F6B0/188. Target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Fresh identity-first read-only Ghidra evidence in build/crt-strchr-ghidra.json
authenticates the complete body,its real callers and the live five-byte return
at46F6A0. Independently checked reads/callers are retained in
build/crt-strchr-authentication.json. See the existing
[shared ABI evidence](windows_crt_shared_search_abi_matching.md).

The source producer remains unchanged. A fresh complete-unit experiment adds
explicit SHORT to the external prefix-hit conditional branch. Pinned CL10.20.6166
still produces a192-byte COMDAT,including a six-byte conditional branch with
REL32 relocation,instead of the original two-byte short branch. The full report
is build/crt-strchr-explicit-short-result.json. No8-bit displacement is patched,
no bytes omitted,no body sliced and no comparison weakened. The shared return
and every existing width assertion,profile,range and mapping remain intact.

The function remains DIFFERENT,not a new match or a compilation blocker. The
existing shared copy/concatenation placement and alignment constraints also
remain;their evidence is in windows_crt_copy_concat_section.md. Independent
reconstruction continues while these concrete compiler/layout issues are open.
