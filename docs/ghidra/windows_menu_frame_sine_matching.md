# Menu frame sine intrinsic recovery

Owner: existing complete `menu.c`; original source filename/TU unknown.
Affected routine: Menu_DrawPageFrame RVA9fb0, original6127 bytes, SHA256
0d09bece523009cde67c9e57367a23a615430b0853e7f2cba72b64715402934f.
The unchanged notification driver RVA4380/99 bytes also needs its anonymous
constant label correspondence reauthenticated after compiler renumbering.

Target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Read-only Ghidra identity and attempted frame queries are retained in
`build/menu-frame-sine-next-ghidra.json`. The project has no function defined
at409fb0: metadata, decompile, disassembly and function-xref queries explicitly
return FUNCTION_NOT_FOUND. They provide no successful frame analysis evidence.
The established authenticated FPO extent and complete PE decode in
`build/menu-frame-sine-original-next.txt` supply the frame instructions instead.
Notification metadata, disassembly and caller evidence are retained in
`build/menu-frame-notification-zero-next-ghidra.json`; its actual caller is
4038c9 within Menu_Tick402c00. Existing callback/configuration ownership is
described in windows_menu_frame.md. Original relocation-bearing configuration
page callback pointers identify409fb0; their semantic source records still
name Menu_DrawPageFrame. No Ghidra project changes are made.

## Original operation and pinned compiler

The original moving-car paths contain eight FSIN instructions, at VAs40abba,
40abf5,40ac3e,40aca7,40ad51,40ad86,40adf0 and40ae3b. Each consumes the signed
integer phase from4be87c multiplied by the binary64 coefficient at4791f8
(0.00392699081698725). Direction-specific copies of the control flow account
for eight original sites versus six shared C expressions. There is no external
sine call in these paths. Full instruction/caller evidence, not an inferred CRT
address, establishes the operation.

The old source's six `__builtin_sinl` calls are GNU-only. The pinned VC4.2
compiler treats the undeclared function as returning int: actual complete COFF
code calls `___builtin_sinl`, moves EAX to a local and FILDs that integer before
subsequent floating arithmetic. This both prevents linking and fails to express
the original sine result. It is not an original callee that needs an address.

Use the declared standard C `sin` operation through the already included math.h.
Under the unchanged pinned candidate profile it emits six hardware FSIN
instructions, with no sine helper calls and no argument/result stack round-trip
around FSIN. This needs no new assembly exception, source helper, invented
callee/global, modern compiler or instruction-byte patch. VC4.2 uses binary64
long double, as before; no new source precision type is asserted.

Complete focused build94f26ba7d36140a2a05966686dec239f emits6335 frame bytes,
versus6465 before and6127 original. It remains DIFFERENT. Shared C control flow,
other conversions/guards, register selection, spill rounding, stack and x87
scheduling still need reconstruction. Six versus eight FSINs is not reported
as instruction equality or whole-function behavioral certification. Native menu
execution remains unavailable through the unresolved production-link closure.
Historical modeled/native component receipts do not validate this revision.

## Reauthenticated notification constant

Original FCOM qword at4043a5 references479140, eight immutable zero bytes.
Current compiler-local `$T28510` and former `$T28511` both define the same
complete8-byte zero at offset1072 in the unchanged1520-byte readonly section;
no relocations overlap that scalar. The driver code and all other references
remain identical; its offset39 DIR32 operand names only the renumbered zero.
The mapping is replaced based on these actual definitions and the authenticated
original operand, not a numeric label-shifting rule. There is no arbitrary
fallback for unknown constants. Other compiler-local labels are audited by
their actual section/value definitions; comparisons themselves are unchanged.

The full workflow must rebuild all complete production TUs, preserve every
HEAD match, refresh authoritative SQLite and both dashboards, and run the normal
actual-index gate. Relocation-aware function matches remain distinct from a
complete linked executable, its original layout or exact executable equality.

## Focused execution and preservation audit

The full original extent and the complete-TU compiled body were loaded into
Unicorn for bounded execution from phase preparation through FSIN. Across4740
phase/delta/control-word cases, all eight original spans and six compiled spans
agree on the complete extended x87 ST0 result (61,620 comparisons). This includes
12 precision/rounding control words, five finite delta values, signed32-bit
boundaries, usual animation phases and64 seeded random signed phases. The
actual compiled immutable section and actual phase/delta/table relocations are
used. No substitute sine helper or production code patch is involved. The
saved script and result are under `build/menu-sine-span-emulation/`; source
object SHA256 is b1dde906a640f9a4404b4b968d73620850cfe60acd8cb7a2ee23d66dc22e49ee.

This focused emulation masks exceptions and compares only ST0. It does not
establish other x87 stack entries, status flags, unmasked trap ordering,
downstream conversion/rounding, rendering or native whole-frame acceptance.
The existing conversion guards and shared C scheduling remain different.

All110 other menu function bodies have identical complete instruction bytes
and actual relocation target definitions: only local compiler label names
change, while their section/value/storage/type identities remain equal. The
complete non-debug data sections, logical extents, initializer relocations and
COMMON allocations are checked without masking runtime data. Full rebuilding
and actual-index capture must agree with the tested complete menu object;
other64 complete translation units must remain unchanged.
