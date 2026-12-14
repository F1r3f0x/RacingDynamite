# Windows surface lifetime and DirectDraw state matching

The [current C behavioral contracts](../ports/surface-blit-shutdown.md) cover the installed surface blit and shutdown dispatch. The historical compiler and native evidence follows.

Authenticated standard Windows target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner: complete decomp/src/surface.c; original filename unknown. Baseline3665803,
run558:724 relocation-aware matches,360 differences,zero blockers,173539 matched
code bytes. Fresh read-only/discard Ghidra program identity, original instructions
and callers are retained in build/surface-lifetime-ghidra.json and
surface-lifetime-state-ghidra.json. Independent original/compiled decoding and
actual operand windows are surface-lifetime-original-compiled.txt and
surface-lifetime-state-instructions.txt.

Original shutdown5C060/229 uses clipper4BAC8C at45C06B/45C074, releasing it via
IUnknown slot8 and deliberately retaining its global pointer. Constructor5B740
passes4BAC8C to CreateClipper at45BCA7/45BCB1, then reads it at45BCD7/45BCF7 for
SetHWnd and attaching to the primary surface. All are decoded instruction starts.
The original four-byte field is writable file-backed zero, and the existing sole
C initialized clipper pointer remains unchanged.

Original DirectDraw state512C50 is the output pointer passed to DirectDrawCreate
at45B7BF/45B7C6. Constructor/rebuild repeatedly reload it for actual COM methods;
shutdown reads it at45C11F/45C128, calls Release and clears it at45C133. The
original writable PE section puts all four bytes in its loader-zero tail, exactly
at rebuild-palette512850+1024. Complete original pointer/global evidence precedes
adding either correspondence; neither address is inferred from candidate operands.

The unchanged numeric zero-region producer/backing now owns one additional typed
DirectDraw pointer label. Surface uses an extern declaration instead of its
separate initialized-zero definition. All666 prior labels and all1634848 region
bytes remain unchanged; no region or game array is enlarged. Clipper and other
initialized state retain their contents. Original absolute placement and other
unrecovered initialized/non-code data remain unfinished.

Restore5C730/179 checks active==1, visits primary then five type1 and twenty type2
records, reloads each interface after IsLost, and publishes marker1 after Restore
even when that API fails. Its return is1 only if no lost surface was encountered.
Shutdown5C060/229 releases clipper only in windowed mode and retains the clipper
cell, tests fullscreen live for primary and each type1 record, always visits all
type2 interfaces, releases palette only in fullscreen mode, then releases draw.
It clears released interface/active fields after each callback, ignores release
results and returns1. End expressions derive from existing48-byte record/array
sizes and interface offsets, without new capacities or end-address bindings.

Complete-unit C field-cursor/declaration/publication/return trials remain under
build/surface-lifetime-c-trials:24 restore variants emit186..195 versus179;
eight shutdown variants emit251/256 versus229. Existing C emitted178/231.
The installed symbolic exceptions preserve original register/push/load/flag order,
including MOV-zero and both original traversal tails, without byte directives,
opcode blobs, padding, instruction patches or comparator exceptions.

Fresh paired Unicorn execution covers254 cases:241 returns,13 access faults,
241 independent ownership/state/call-order oracles,96 configured mutation cases,
both DF states and all138 instruction starts. Three complete pinned-compiled
external COM input callbacks execute5526 calls; these are fixtures, not production
substitutes or native DirectDraw acceptance. Comparisons include raw registers/
flags, all1900416 original writable-data bytes,64KiB arena,64KiB seeded stack,
callback state and ordered memory traces. Cases cover all26 records, noncanonical
active/fullscreen words, absent interfaces, duplicate/live interface state,
failed Restore, callback mutations of fullscreen/clipper/draw/current interface/
future active/marker cells, and read/write/stack faults. Every returned case has
an independent high-level ownership/call policy oracle. No native execution claim.

Full completion must preserve all724 established matches and add408 unique bytes:
726 relocation-aware matches,358 differences,zero blockers,173947 matched code
bytes. All1084 other physical code/reference tuples remain unchanged; unedited
constructor5B740 changes scheduling but remains1610 versus original1575. Rebuild
5BD70 remains763 versus745. All old zero labels, runtime contribution flags,
header types/assertions and compiler settings remain. The sole initialized-data
change removes draw's four-byte zero prefix; all remaining32 initialized surface
bytes retain contents, with public offsets reduced by four. The new canonical
pointer has no duplicate storage. These changes are explicitly audited.

Required253 tests, fidelity/provenance/export and preservation/layout audits and
the normal actual-index staged gate must pass. Authoritative SQLite, SQL,
inventory, registry and both dashboards share the current snapshot. The production
diagnostic must retain/verify all1087 compiled bodies and114 original import
lookups,122 complete TUs and three code-free metadata objects, with no unresolved
or duplicate definitions. Original absolute layout,358 differences/46 unreviewed
functions, full non-code recipes,two clean identical builds and complete native
game acceptance remain unfinished. Relocation-aware function matching is not exact
executable equality.
