# Sprite packing gap search and bucket experiments

Owner graphics_resources, complete decomp/src/graphics_resources.c. Changed
RVA61870/62 bytes; bucket616C0, link61690, page617E0 and caller61530 are context.
Authenticated Windows SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline ba7b441 has503 relocation-aware matches. Gap search emits64 bytes
against62 original. Identity-first read-only Ghidra records are retained in
build/graphics-packing-gap-ghidra.json, graphics-bucket-allocation-ghidra.json
and graphics-bucket-allocation-caller-ghidra.json. Both direct gap calls,
46158D and4616E9, pass signed size and first child using ordinary cdecl cleanup.
All three complete native instruction extents are independently authenticated.

## Accepted gap representation

Native returns FFFFFFFF for a null first node or signed first.range_start >= size.
Otherwise each iteration reads next, uses next.range_start or256 as its limit,
subtracts current.range_end with32-bit wrapping, and compares the signed result
with size. A large enough gap returns current. Otherwise MOV EAX,EDX precedes
the next-null test; a null successor returns zero. No range validation, sorting,
allocation, cycle detection, overflow repair or null-pointer safety is added.

Use a do/while search with the unsigned difference directly in the signed
less-than test. Advance current in that branch and return current in its else;
return zero after exhaustion. Retain the existing local declarations. The complete
62-byte COMDAT matches, including signed CMP/JGE direction and exhaustion MOV/test.
No assembly, addresses, extents, flags, backing or layout assertions change.

Trials in build/graphics-packing-gap-{trials,conditions,expressions,declarations,
assignment}.json record complete-unit experiments. A direct do/while leaves two
comparison bytes different. Inline subtraction can recover the target but some
source forms disturb established sibling matches; those candidates are rejected.
The last executed inline-limit-inverse form preserves all47 prior module matches.
The compiler renames two private switch-table labels in other functions; their
code bytes and section-relative label offsets remain identical. The audit resolves
these labels explicitly; it does not relax production matching or ignore bytes.
All75 sibling code bodies and98 other runtime units remain unchanged.

## Rejected bucket experiments

Bucket616C0 remains different:226 source bytes versus273 original. Its native
branches each allocate24 bytes and copy the six-DWORD template with REP MOVSD.
Scalar-to-aggregate alone emits217 bytes; branch-local copies emit241; search and
structured forms reach270 but still differ, and several regress protected matches.
Flow, condition and empty scheduling-boundary trials are retained in
build/graphics-bucket-allocation-{trials,branches,search,flow,structured,boundaries}.json.
None is retained in production. No guessed padding, copied instructions, weaker
extent comparison or invented address is used to force the273-byte layout.
This function remains unfinished; its control-flow placement, comparison scheduling
and fault-state details require further evidence-backed source refinement.

## Fresh components and scope

The gap corpus executes the actual complete production helper against the original
for2997 bounded acyclic fixtures:2946 normal returns and51 memory faults. It checks
all captured EAX/EBX/ECX/EDX/ESI/EDI/EBP/ESP/EFLAGS states, ordered fixture reads,
faults and unchanged fixture data. Each normal case has an independent signed,
wrapping gap/return oracle. Cases include null/bad/partial pointers, first-start
sentinel decisions, signed endpoints, unsigned subtraction wrap, terminal256 limits
and one-to-five-node chains. There are no service models or original-code fallback.
The old64-byte body fails the register/flags check at case88; see
build/graphics-packing-gap-before.log. This is a bounded integer-state emulator
check, not cycle termination, full CPU/FPU, native game or final image certification.

Rerun the existing624-case five-function allocation/page/free component on fresh
full and actual-index production objects, preserving all its assertions and two
explicit malloc/free service models. Fresh paired JSONs bind both probe and object
hashes. Full audits protect all503 established matches and admit only61870 as a
new62-byte match. Required tests, fidelity/import/data audits, current database and
both dashboard exports, fresh link diagnosis and normal staged rebuilding remain
mandatory. The executable is not byte-identical or release-certified.
