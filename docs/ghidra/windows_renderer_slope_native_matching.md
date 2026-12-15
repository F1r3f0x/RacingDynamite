# Native renderer slope leaves

Existing owner `renderer`, complete `decomp/src/renderer.c`. Affected complete
ranges are RVA5d7a0/53 (Gfx_ComputeTriangleEdgeSlope) and RVA5e5d0/53
(Gfx_ComputeWorkspaceATriangleSlope). There are no callees, global references,
new mappings, new storage, changed headers or changed layout assertions.
Both source-built complete COMDATs now match all original bytes,106 bytes total.
These are relocation-aware function matches, not executable equality.

## Authenticated evidence and compiler limitation

Identity-first read-only Ghidra evidence is retained in
build/renderer-slope-native-ghidra.json; caller windows are separately retained
in build/renderer-slope-native-callers-ghidra.json. The target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Whole-function fingerprints are respectively
fee5ce3932998c6905816c67a42acfbc80612edfa7abc7d724cc90fec87f3bb2 and
3a5ff8a33d3695a02677653fd016253eea225ac790ae027f3de712cf1f890890.
Four original ordinary/clipped parent calls per leaf occur at45cd04/45cd29/
45d1fc/45d221 and45db4c/45db71/45e034/45e059. Caller argument windows preserve
four-word cdecl ordering; those rasterizer parents remain different.

The prior complete C bodies produce53 bytes each. Pinned CL10.20.6166 reverses
the first leaf's register CMP at offset9 and the workspace sibling's memory CMP
and signed branch at offsets22/26. The archived complete-unit C form/name trials
in build/triangle-slope-form-trials.json, triangle-slope-name-trials.json and
font-slope-c-order-trials-next.json do not recover those encodings. This is a
compiler-output limitation of the tested forms, not proof that all C is impossible.

The documented assembly exception uses symbolic MOV/PUSH/CMP/Jcc/SUB/SHL/CDQ/
IDIV/POP/RET instructions, named local branches and actual cdecl stack operands.
There are no emit directives, instruction arrays, padding, copied archive members,
truncated extents or comparison changes. Three fresh complete-unit default/g-off/
y-on trials in build/renderer-slope-native-trials show that default/y-on match
both leaves but removing the old C declarations perturbs14 already-differing
sibling bodies. The g-off trial produces61-byte leaves and is rejected.

Retaining the two existing numerator_word/denominator_word declarations preserves
C2's complete-unit symbol context. They allocate no storage and generate no
instructions in these naked bodies. The accepted complete-unit trial in
build/renderer-slope-retain-locals-trials retains every sibling function tuple,
all runtime data/COMMON and the existing compiler profile. The preceding broad
code-generation perturbation is not installed. These are existing declarations,
not added frame space or instruction padding.

## Behavior and fresh checks

Both leaves preserve ESI, return0x80010000 for equal Y and signed x1<x0, otherwise
0x7fff0000 for equal Y. Unequal Y wraps x0-x1 to32 bits, shifts its low word
left eight and divides the signed result by wrapped signed y0-y1. There is no
wide numerator, overflow guard, saturating quotient or substitute helper. The
INT_MIN/-1 case faults at the actual IDIV. The two equal-Y comparison orientations
remain distinct, including flags visible in instruction-boundary observations.

The manifest-bound /tmp/probe-renderer-slope-native.py executes both complete
original and fresh source leaves across4,252 paired observations:4,152 returns,
84 genuine divide interrupts and16 guarded stack-access faults. Independent
word arithmetic verifies every returned quotient/sentinel and each overflow;
ordinary stack cleanup, nonvolatile registers and the exact saved-ESI stack write
are checked. Every one of the40 original instruction starts executes. Ordered
accesses, faults, full GPR/flags at each executed instruction start, final stack
bytes and physical x87 state agree. No source-lane original-code fallback, data
substitution or service model is used. This is a controlled leaf experiment,
not asynchronous process execution or complete triangle rendering.

The fresh native observer /tmp/native-renderer-slope-native.py archives all99
complete production units and invokes pinned LINK with eight authenticated import
libraries, the code-free absolute SEH metadata object, no default CRT and no
substitute helpers. Its actual dependency closure remains blocked by the same12
missing game definitions as the production link; it is not executed. The intended
independent sentinel/quotient and native divide-fault cases therefore have no native
pass claim. Unique manifest-bound link logs/results record those exact failures.

Full completion preserves all570 prior matches,39 owner sibling tuples,98 other
complete runtime units and every existing datum/COMMON/header/map/range/assertion.
Two differences become matches:572 relocation_match,462 different and1 blocked
among1,035 reconstructed functions. Matched code grows by106 to59,839 bytes;
95 inventory entries remain unreviewed. All171 tests, fidelity, audits and export
checks pass. SQLite and both dashboards use the fresh full report.

The fresh production-link diagnostic retains12 unresolved definitions, zero
duplicates,99 complete source objects, eight import libraries and one code-free
SEH metadata object. The LISA disjoint-region blocker, missing game definitions,
original section layout, native game acceptance and exact executable equality
remain unfinished. The small-block heap checker remains461 versus460 original
bytes after the separate documented32 rejected pure C frame experiments.

The [reviewed C slope leaves](../ports/renderer-edge-slopes.md) preserve the signed wrapped calculation and divide exception. The authenticated raster callers discard the flags when discarding the argument words.
