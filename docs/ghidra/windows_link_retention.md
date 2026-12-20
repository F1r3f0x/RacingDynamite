# Complete source-function retention in production diagnostics

This batch owns production linking and its post-link audit. Evidence scope is
File_Rename, file.c, RVA57680/34, and rename, crt_stdio.c, RVA69FD0/53.
Their source, authenticated extents, symbol correspondences and established
relocation-aware matches remain unchanged. No production source or data changes.

## Original instructions and caller evidence

Identity-first Ghidra inspection authenticated SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The complete original34-byte File_Rename pushes both arguments and calls rename
at45768A, then maps success to1 and failure to2070. The complete53-byte rename
calls KERNEL32!MoveFileA indirectly through64C340, queries GetLastError through
64C338 on failure, and passes the error to the existing CRT mapper. Both complete
functions already match with all references; neither needs a replacement caller.

Raw reads and identity are retained in build/link-retention-xrefs-ghidra.json.
The project has no analyzed function at these two starts: get_function_xrefs
failed, and get_xrefs_to returned empty lists. Those lists do not prove absence
of original callers. The decoded complete File_Rename provides its actual direct
rename call. The original import recipe independently records MoveFileA.

## Controlled linker experiment

Baseline87f62cd compiled119 complete code owners containing1086 physical complete
functions. Its actual-index diagnostic at
build/production-link/048867cbcae84fa4b9204ca455d0362e/result.json retained832,
discarding254, including223 of653 established function matches. The count uses
explicit object_regions mappings for decorated/multi-region symbols.

The controlled experiment at
build/link-retention/79de47d28ba042618ed6a0da5357e7f6/result.json uses those
identical compiler objects, metadata and eight import libraries, changing only
output/map paths and adding /OPT:NOREF. Pinned LINK4.20.6164 then retains all1086
physical complete functions and all653 matches. Both rename functions and their
MoveFileA thunk/IAT binding appear. All114 original import lookups across eight
DLLs are restored; the candidate is979456 bytes. This flag is an experimental
retention policy, not a recovered historical linker command or layout recipe.

## Required post-link checks

Production diagnostics explicitly use /OPT:NOREF. tools/linked_code.py requires
every complete compiled function in the linker map with its actual object owner,
coherent PE section/address, full file-backed extent and nonoverlapping placement.
It checks complete linked bytes, including actual DIR32/REL32 addends, against
the compiler output. Addresses come from linker publics, consistent public anchors
within the same compiled section, and independently validated absolute SEH metadata.
It never infers an unknown target from the instruction operand under test.

Of1086 functions,1080 have complete independently bound linked-byte proofs.
Six remain explicitly blocked by unanchored private data operands:
Audio_InitDirectSound (audio.c), Game_StateDispatcher (game_state.c),
Joystick_InitDevices and Joystick_PollDevices (joystick.c),
Network_DialogCreateSession (network.c), and Race_UpdateRacerMidpoint (race_midpoint.c).
All other bytes in those six are still checked. An unresolved operand never
receives a verified result. These are source-to-linked-image proof blockers,
separate from the original comparison's one LISA complete-region blocker.

The post-link import check requires the exact authenticated DLL/name-or-ordinal
lookup multiset, including multiplicities. It does not certify original IAT
placement. Missing functions, changed resolvable bytes, conflicting map anchors,
unsupported references, wrong owners, overlap or missing imports fail validation.
Result reports bind image, map and detailed linked-code report hashes.

The653 relocation-aware matches,430 differences and one original-region blocker
are unchanged. Original function/data placement, resources, STACK/code, complete
metadata, reproducibility and native game acceptance remain unfinished. Successful
linking remains linked_unverified; exact executable equality is false.
