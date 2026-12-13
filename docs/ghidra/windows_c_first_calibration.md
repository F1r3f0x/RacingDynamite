# C-first selector recovery and compiler calibration

Scope is menu-owned Menu_FilterCarIndex, RVA E690,27 original bytes, ordinary
cdecl int32_t(int32_t). Target IGN_WIN.EXE remains915968 bytes, base400000,
SHA-2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Original body SHA-256 is bc19ba605213a23de3a83c16b2a87055b0b1a00698903f67b3994e8de82b2e99.

Fresh identity-first read-only Ghidra evidence is
build/c-first-selector/original-evidence.json, SHA-256
0cde20fece219f2676435cd6f4add74bccdff59b4bc5bd4134369996e51b7fd0.
All14 responses were authenticated: the complete body, ten direct caller windows
and the existing selected-index view at63A45C. That last view is in the original
virtual zero tail; its zero bytes are checked against authenticated PE virtual/raw
bounds and the existing shared-zero ownership, not claimed file-backed bytes.
The Ghidra copy was opened read-only and all analysis changes discarded.

## C experiments and adopted behavior

Complete production menu.c is compiled with pinned CL10.20.6166 and unchanged
production flags. Initial cached-local/conditional/register forms emit27 bytes but
reverse the CMP operands (one byte differs); early-return/ternary/goto forms emit38.
Unsigned difference controls retain one differing opcode/operand byte. They are
unfinished, not matches. Trial sources, commands, hashes and full comparisons are
retained in build/c-first-selector/trials and difference-trials.

Reusing the parameter for the live selected index while keeping the original
argument in the return variable restores the native compare order. All three
parameter-reuse controls match the complete27 bytes; the simplest ordinary C form
is adopted. Evidence is in build/c-first-selector/parameter-trials/results.json.
No inline assembly, empty ordering barrier, forced opcode, padding, synthetic local
or helper is added. The previous naked assembly body is removed from production
and retained in Git history.

Zero returns one fresh selected-index read. Nonzero compares one fresh read with
the original argument; equality returns0 and inequality returns the original value.
Negative values and arbitrary32-bit indices remain unchecked. There are no new
global definitions, addresses, data initializers, ABI changes or layout-assertion
removals. Original FPO remains(27,0,1,0); ordinary C produces it directly.
The same strict comparison is required before counting this as C-only recovery.

## Calibration scope

The twelve C-only corpus cases and six complete owners are recorded in
../c_first_matching.md and decomp/compiler_calibration.json. Fresh calibration
artifacts remain separate from production matches and historical profile claims.
A reproducible subset does not prove original translation-unit structure, compiler
settings for every function, final executable layout or byte-for-byte image equality.


The first preservation pass rejects four consumers because the C definition changes
compiler-private numeric names. All25 current menu numeric correspondences are
renewed from actual definitions with identical type/storage, source offsets, complete
readonly contribution bytes and protected consumer sites. Three conflicting legacy
names have no definition or consumer in any baseline production owner; their old
bindings stay in historical evidence, while current names follow actual emissions.
Both CDP literal roles remain mandatory under their new names. No numeric backing,
code operand, layout assertion or comparison is altered to accommodate this change.
The qualification is retained in build/c-first-selector/private-proof.json.
