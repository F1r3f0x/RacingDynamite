# Compiler-managed small renderer span bridges

Owner: `renderer`, complete `decomp/src/renderer.c`; baseline `0c56f5f7`.
The selected C frontend, production header paths, linkage and CPU profile remain
unchanged. Historical source language and original translation-unit boundaries
remain unknown. No address, extent, storage or layout assertion changes.

| Function suffix after Gfx_ | RVA | Complete bytes | Original FPO fields, excluding entry |
| --- | --- | ---: | --- |
| SetWorkspaceATriangleSpanState | 5D7E0 | 20 | 20,0,3,0x101 |
| SetTriangleSpanState | 5C990 | 24 | 24,0,4,0x101 |
| DrawClippedTriangleSpan | 5C9D0 | 28 | 28,0,4,0x303 |
| DrawWorkspaceAClippedTriangleSpan | 5D820 | 28 | 28,0,4,0x303 |
| DrawTriangleSpan | 5C9B0 | 32 | 32,0,5,0x303 |
| DrawWorkspaceATriangleSpan | 5D800 | 32 | 32,0,5,0x303 |

The authenticated standard Windows target SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first read-only Ghidra responses, complete adapters/private callees,
incoming references and caller windows are retained in
`build/renderer-small-bridges-20261129/original-evidence.json`,
`build/renderer-small-bridges-20261129/clipped-evidence/original-evidence.json`,
and `build/renderer-small-bridges-20261129/span-evidence/original-evidence.json`.
Their authentication receipts bind every read and routine fingerprint to the PE;
unsaved analysis is discarded. Original FPOs are independently read from the
authenticated 1012-row debug table. These authenticated fields supersede the older provisional Workspace A
zero-field summaries.

## Private calls and actual source recovery

The state adapters take three/four real stack words and transfer them into
EAX/EBX/ECX, plus EDX for the lookup word, before calling cores 68030/67F1C.
The cores consume these registers and modify EBX directly; they are not ordinary
C stack-argument calls. The clipped adapters take four stack words and pass
EDI destination, ESI count, ECX packed UV and EBX integer U to 67F97/680C6.
The ordinary span adapters also transfer their fifth stack argument, the left
edge pointer, into EAX before calling 67F42/68050. These narrow
register-transfer/call blocks remain necessary to this authenticated
private interface. No new assembly block or exception is introduced.

Replace literal ESP-relative argument operands with the existing named parameters.
Remove naked attributes and manual saves/pops/RET. C supplies each original
register-save sequence and epilogue: 34 instruction bytes across 164 complete bytes;
the existing 130 private transfer/call bytes remain assembly. This moves six
whole assembly functions to hybrid. It adds no assembly-free C/C++ matches and
no new relocation-aware function matches. Prior implementations remain in Git.

All 44 logical/physical renderer functions retain identical instruction/reference
tuples, initialized/zero backing and public/undefined identities in the complete
owner controls. Only six raw FPO payload flags change from 0 to 0x101 or 0x303, now
equal to the original prologue and saved-register fields. There is no metadata
patcher: the pinned compiler emits these records naturally. All other frame
fields and records remain protected.

`renderer_state.verify_span_bridge_frames` requires complete strict source matches,
unique original/compiler records, exact fields, relocations and section flags.
Completion and the staged gate call it on the actual current renderer object.
`verify_linked_span_bridge_frames` requires real renderer owners, full executable
extents and unique exact native FPOs at actual linked RVAs. Production linking
calls it unconditionally alongside existing code/data/layout audits. Missing
evidence, old placeholders, altered bodies or fields, removed/duplicate records,
overlaps, wrong owners and non-executable placement fail closed.

## Priority, qualification and limits

The earlier 15-byte private callbacks and high-product primitive, 18-byte double
division primitive, 23-byte EAX-input leaves and 27-byte private initializer
bridges retain concrete ABI/compiler blockers and retry triggers in
`build/renderer-small-bridges-20261129/scope.json` and `expanded-scope.json`.
The additional 29/30/32-byte blockers and retry triggers are in `family-scope.json`.
They remain high-level recovery work; finite failures prove no historical source
language or universal assembly necessity. These six related adapters are handled
in ascending size within one coherent owner batch.

Fresh focused/full comparisons, 25-case calibration, required tests, audits,
exports, production linking and normal actual-index/commit gates are required;
actual proof files are retained under `build/renderer-span-frame-adoption-20261129`.
Expected matched source forms are 352 C/C++, 30 hybrid and 351 assembly functions,
with 733 total matches, 70 differences and no comparison blockers. The 164-byte
form transfer leaves the 269104-byte matched union unchanged. The six corrected
native frames do not certify original absolute layout, literal executable
equality, two clean original-identical outputs or native whole-game acceptance.

The [behaviorally reviewed span adapters](../ports/renderer-texture-spans.md) now use compiler-generated C frames with typed cdecl kernel calls. Original frame records above remain provenance for the previous assembly implementation.
