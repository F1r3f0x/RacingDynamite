# Rejected pool-release and positioned-read compiler experiments

Owner memory: Mem_Free RVA5B000/127 and Mem_DestroyPool5B080/182;
owner file: File_ReadAt57420/123. Both complete production units were preflighted.
Identity-first original instructions/decompilations/callers are retained in
`build/pool-release-file-compare-ghidra.json` (13 successful requests).
Target SHA256 is7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

The native free routine initializes the page counter before its root load and
uses EBX/page cursor, EAX/block cursor, EDX/block index, ESI/records,
EDI/record index and EBP/caller pointer. Current C emits different register and
initialization scheduling despite the same127-byte extent.32 deterministic local
declaration permutations, each with ordinary/register parameter variants, do not
recover a match. Moving initialization before root selection, declaration-time
initialization, combining root selection with the loop, a real cached pointer
alias and a page assignment gate also fail. These are reproducible rejected
compiler experiments, not a historical source-order claim or new matching proof.

Reports: `build/pool-free-declaration-trials.json` (64 trials) and
`build/pool-free-lifetime-trials.json` (five trials). Both scripts restore the
original complete source. Mem_DestroyPool retains its previously documented
181-versus182 difference. Previous rejected forms are not promoted to matches.

Fresh complete-unit /G3,/G4,/G5,/GB trials for memory and file are recorded in
`build/pool-file-processor-trials.json`. None adds a match. Memory/G5 regresses
12 of its17 established matches and is rejected; other candidates preserve the
old matches without resolving the remaining differences. File retains eight
matches and its positioned-read CMP operand difference. No CPU override remains.

Both production sources and all headers are byte-identical to the337a8ce baseline.
No comparison normalization, copied instructions, assembly exception, changed
extent/address, new behavior, extra cleanup or new guard is retained. These
functions remain unfinished. Continue with independent authenticated work while
keeping their concrete scheduling/register constraints recorded.
