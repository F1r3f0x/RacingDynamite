# Primitive descriptor copy: complete C match

Owner graphics_resources,unchanged complete production unit
decomp/src/graphics_resources.c. RVA5FE30 covers464 bytes:432 code bytes and
the complete32-byte,eight-entry compiler switch table. Target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline f2b0a43 records788 relocation-aware matches,300 differences,zero
blockers and42 unreviewed candidates. The original behavior and earlier
reconstruction remain documented in
[the projection/copy evidence](windows_primitive_projection_dispatch.md).

Fresh identity-first,discard-only Ghidra reads authenticate the full dispatcher
and its real callers. Evidence is retained in
build/primitive-descriptor-copy-ghidra.json and independently checked against
the authenticated PE in build/primitive-descriptor-copy-authentication.json.
The caller set includes the now-matching text-mesh loader461F1C and the native
binary/resource paths. No callee is replaced by a probe/service implementation.

The previous complete C producer had36 differing bytes. The native kind1 path
reuses ESI for the live destination parameter-pointer slot,then publishes the
ownership index8 between the last slot reload and the storage28 read. Moving
the C index assignment after the final owned-auxiliary store lets VC4.2 retain
that exact register lifetime;the entire extent then has only five differences.

Those five bytes come from the kind3 counter increment. The native argument
sequence is PUSH slot,read live source parameter,PUSH input,INC ESI,CALL.
The earlier C producer hoisted INC ahead of the first PUSH and the volatile
read. Its source-writeback behavior was correct,but the fault/register schedule
was not identical. The retained ordinary C uses the equivalent ownership-slot
address with postincrement:old_index*4+12 instead of (++index)*4+8. Unsigned
32-bit arithmetic and the resulting live ownership index are preserved. The
pinned compiler emits the complete original sequence with no new assembly.

The full464-byte comparison includes the table pointer and all eight entries,
using existing scoped COFF LABEL resolution and actual relocation addends.
No instruction bytes,padding,range edits,guessed targets or opcode normalization
are supplied. The volatile views,all layout assertions,compiler flags,source
ownership,initialized data and global correspondences remain unchanged.

Retained experiment directories are primitive-descriptor-copy-C-trials,
primitive-descriptor-kind3-C-trials,primitive-descriptor-kind3-C-trials-types-fixed
and primitive-descriptor-counter-C-trials under build. They record73 attempts,
61 successful complete production-TU compilations and12 rejected exploratory
type forms. Every successfully compiled candidate checks all69 previous
graphics-owner matches;the accepted candidate preserves them all.

IDs below0 or outside the live table clamp to builtin0. Builtins0..7 retain
all five kinds and the100/10000/100000 capacity tiers. Higher valid IDs copy
all60 descriptor bytes without a NULL-slot guard,clone the name,and independently
reload the live kind for each payload branch. Kind1 retains all seven owned
allocation mirrors. Kind3 deliberately writes its cloned parameter pointer
back to the SOURCE descriptor;the destination still holds its prior shallow
parameter pointer. Kind5 remains shallow. No ownership or safety bug is fixed.

Validation uses the complete production link and real source-built heap,
constructors,name/payload copiers and cleanup. Native cases cover all eight
switch arms,invalid-ID clamping,higher-ID copies,ownership mirrors,and the
kind3 writeback/kind5 shallow aliases. Hardware-debug/guard-page checks cover
the last kind1 mirror read,the kind3 argument read before INC,and an unchecked
NULL table record. Existing text-mesh,scanner and hidden-result fault cases
remain in the same complete closure. These are component checks,not whole-game
acceptance or a claim about every alias/callback/malformed-input state.

Full workflow completion and the actual-index gate must preserve all788 prior
matches and all1090 other complete function/reference tuples. The new queue is
789 relocation-aware matches,299 differences,zero blockers and42 unreviewed;
unique matched code grows464 bytes to187578. The121 code owners,1091 complete
code bodies/fragments,four numeric data producers,five code-free metadata
objects and114 imports remain unchanged. SQLite,exports and both dashboards
come from the same fresh snapshot. Original executable layout,two clean
identical builds,native game acceptance and exact executable equality remain
unfinished.
