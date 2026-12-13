# Complete accumulator-driven vehicle coordinator

Direct owner `race_collision_coordinator` covers the complete3989-byte function
at RVA22680, SHA256
`8f6a120bb1889e5b124359e01c423522cd7223983c721a90e55a946355b7418d`.
The authenticated original has1010 instruction starts and24 direct callees, all
with production source. Sole dispatcher caller417657 passes one binary64 elapsed
quantity. Identity-first read-only/discard Ghidra transcripts are retained in
`build/race-collision-coordinator-ghidra.json` and
`build/race-collision-coordinator-caller-ghidra.json`. Historical decompiler
names/annotations do not prove original filename, language or a72-Hz time unit.
Original source/translation-unit boundaries remain unknown. The unused22680
prefix moves from the older race_dynamics ownership entry to this direct owner;
all existing source definitions and other ownership rules remain intact.

## Original schedule and frame exception

The accumulator54F948 adds the argument before frame allocation and stores that
sum before deciding whether to step. Each step requires a value strictly above
0.5; exact equality, smaller values and unordered comparisons return. Each full
step subtracts exactly0.5 and repeats while strictly above0.5. The physical unit
of the argument remains unproved. Infinity can preserve the native endless loop;
no retry cap, timer reinterpretation or final forced step is introduced.

The36-byte packed borrowed frame has a player offset0, reused integer/binary64
work4, next-pair12, volume16, first racer20, player/racer cursor24, second racer28
and first camera offset32. All1010 starts have consistent propagated ESP depth.
Physical float and binary64 outgoing arguments lie outside this frame. Layout
assertions describe only observed offsets and widths, without buffer capacities.

An original-evidence symbolic assembly exception preserves the whole native
frame/access/flag/private-x87 schedule. Extended FCOS/FSIN/FPATAN values and FTOL
inputs retain original register order, spill points and live pointer/count reads.
The pinned C long double is binary64 (asserted); ordinary C value arguments and
spills cannot express those extended operands. Measured whole-C counterexamples
in `windows_race_dynamics_leaves.md`, `windows_race_collision_leaf.md` and
`windows_race_player_hud.md` also constrain the borrowed-frame/fault schedule.
No whole-C candidate or C match is claimed for this coordinator. Source names
actual instructions, typed offsets, real production callees and semantic C data;
there are no copied opcode arrays, emits, invented padding, section truncation,
substitute helpers, added guards or changed comparison rules.

## Four native passes and canonical state

The first pass computes point scale, routes local/remote contact consumers,
updates repeated-hit audio, camera pitch/roll, integration, landing/body state and
rotated point publications. Standings and optional elimination follow. The
second pass clears final per-racer collision words, visits unordered racer pairs,
retains narrow transformation/owner gates and emits actual collision response,
impact particles and sound. The third pass publishes signed road visibility and
camera/config state, rebuilds visibility, uses movement-cached clearance and runs
scenery response/audio before clearing its native flags. The fourth pass
normalizes/publishes camera motion, extended point deltas, signed-zero bit tests,
front/rear FPATAN angles, owner-gated wrapping and alternating AI/control work.
Selected-racer advancement and optional ghost recording precede accumulator
subtraction and the complete parity-word XOR1. Repeated live reads, original
unchecked strides, signed comparisons, zero/NaN behavior and bugs remain intact.

All mutable literal operands reuse existing canonical state, including the
two-word accumulator54F948 and shared zero-region backing. No new mutable storage,
zero label or existing source/header change is needed. Twenty-one distinct
readonly binary64 operands479A50..479B10 become semantic numeric C initializers:
0.5,0.004545454545454545,1,8192,4096,0.4,30,200,70,25,15,400,120,500,150,5,
2500,21.76,3.6,170,-1. Their complete168 bytes authenticate against the original
PE and raw Ghidra data. Gaps and unrelated numeric cells are not reconstructed as
invented padding. The native immediate binary64 turn argument also remains exact.

## Verification scope

The default pinned profile emits the complete3989-byte isolated COMDAT with210
verified references; no owner-specific compiler override is needed.213 paired
cases use four actual source functions (coordinator, FTOL, radians normalization
and range wrapping) with21 explicit service-boundary models for the remaining
callees. All1010 coordinator,16 FTOL,28 normalizer and41 range-wrapper instruction
starts are observed. There are199 returns,12 matching memory faults and two
bounded native loops (infinite accumulator and infinite heading). Full compared
data, heap, normalized stack, events, GPR/flags/ESP and x87 state agree, with no
private CPU differences or original-instruction fallback.713 independent cdecl,
accumulator, parity and pair-clear oracles pass.24 compiled numeric data records
authenticate192 bytes: all168 new bytes and24 existing scalar-helper bytes. These
models do not execute the complete24-callee game closure or native game.

Full complete-function comparisons, paired original/source experiments,
all-prior-source/data/history audits, native shared-zero observation, database and
both dashboard exports, production linking and the normal actual-index gate are
recorded with the batch. Service boundaries, unobserved instructions and existing
differing callees remain explicit limits. A successful source link is only
`linked_unverified`: it does not establish original section order/absolute layout,
complete original metadata, whole-file equality, build reproducibility or native
startup/menu/input/audio/race/shutdown acceptance. Those remain required work.

The first successful whole-production link and measured remaining layout/import
gaps are recorded in [windows_source_link_candidate.md](windows_source_link_candidate.md).
