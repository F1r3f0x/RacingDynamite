# Default descriptor-copy fault ordering

Owner graphics_resources, complete production decomp/src/graphics_resources.c.
Authenticated Windows image SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Scope: default constructor60CB0/63 bytes and string-copy callee60480/72 bytes.
This batch does not establish a new function match or executable equality.

Identity-first read-only instructions/decompilation/xrefs are retained in
build/graphics-default-copy-ghidra.json. Independent authenticated inventory-range
call decoding in build/graphics-default-copy-callers.json finds four default
constructor transfers and eight string-copy calls, with surrounding instructions.
Ghidra omits initializer default calls at460BF1/460C1D; its two returned default
xrefs are not treated as an exhaustive caller list. No analysis is modified.

## Retained partial correction

The existing63-byte constructor has15 differing bytes. It restores EDI before
the final owned-name store and ESI before the final owned-parameter store. The
native code stores owned-name(+37), restores EDI, stores owned-parameters(+41),
then restores ESI. Early POP changes saved-register/stack state at write faults.

One instruction-free __asm{} boundary between the two stores recovers this native
ordering. It emits no operation, padding, relocation or backing data; all machine
operations still come from the C body. Existing read-order barriers and every
layout assertion remain unchanged. This is the same evidenced compiler limitation
as the indexed constructor, with a narrower result: all63 bytes remain compared,
and nine still differ. The early name-load/LEA order and EAX/ECX temporary register
choices are unfinished. No differing byte is masked, normalized or called matching.

Twenty-seven default-constructor boundary/pointer-type/word-view candidates are
retained in graphics-default-copy-trials.json, -type-trials.json and -word-trials.json
under build/. None produces an accepted complete match. Only the tail boundary
is retained for its demonstrated native fault-order correction (15 to9 differing
bytes). The other candidate edits are discarded.

The string-copy candidate remains70 versus72 native bytes. Eight allocation-result
lifetime forms and nine typed-pointer/loop forms recover no accepted match; some
do-loop forms regress a protected match and are rejected. Concrete complete-TU
objects/results are in build/graphics-string-copy-refinement-trials.json and
graphics-string-pointer-copy-trials.json. Its complete C body remains byte-for-byte
unchanged from19d76d7. No return-register contract, guard or guessed address is
invented to fill the missing two bytes.

## Fresh component evidence and limitations

The fresh corpus executes four actual functions from one complete production unit
and uses one explicit Gfx_AllocBytes fixture service. It has2460 cases:1918 normal
returns,542 faults and1252 independent packet/descriptor/service oracles. Fixture
accesses, outputs, service calls and fault addresses agree, as do normal cdecl
preserved state and defined parameter-copy EAX results. Source code never falls
back to original code. This is not native allocator or whole-game execution.

Two new default-constructor cases protect only the final owned-name/parameter
store after allocation, allowing the initial77-byte copy and prefix updates to
complete. Both recover the captured native EBX/ESI/EDI/EBP/ESP state at the fault.
The retained baseline fails first at case2458 with saved-register/ESP differences;
see build/graphics-default-copy-before-barrier.log. Temporary EAX/ECX still differ,
so no full-register identity is claimed. Two prior indexed-constructor final-store
faults still compare all captured GPRs/EFLAGS/ESP exactly. Across the whole corpus,
1071 GPR/flags snapshots differ and remain explicitly recorded.

Fresh graphics-default-copy-paired.json binds the actual object and probe hashes.
Full and actual-index audits preserve all499 established matches, all75 sibling
bodies/references, runtime data/relocations/COMMON extents and98 other production
units. No default backing or source header changes. Required tests, fidelity,
provenance, exports, production link diagnostic and staged gate remain mandatory.
Both scoped functions remain different and unfinished; production linking,
original layout, native acceptance and byte-for-byte executable equality stay open.

## Complete-code return-contract follow-up

The remaining nine60CB0 bytes are now recovered by preserving its observed EAX
name-pointer result and moving the pure parameter-address statement after string
copy; see windows_graphics_default_return.md. The complete63-byte function now
compares as a relocation-aware match, with all previous matches preserved. The
source pointer result describes the observed register contract, not a recovered
historical C signature. Earlier partial results above are historical. String and
packet callees, native heap/game behavior and executable equality remain unfinished.
