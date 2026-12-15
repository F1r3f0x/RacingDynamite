# Windows DirectDraw surface rebuilding

The [current C behavioral review](../ports/surface-rebuild.md) supersedes this historical byte-matching work for the production rebuild body.

Owner: complete decomp/src/surface.c; original source filename unknown.
Authenticated standard Windows target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baselinefc44179/run560:726 relocation-aware matches,358 differences,zero blockers,
173947 unique matched code bytes. Original/caller evidence is retained in
build/surface-rebuild-ghidra.json and surface-rebuild-original-compiled.txt.
Fresh identity-first read-only/discard global inspection is
surface-rebuild-globals-ghidra.json; complete decoded constructor/rebuild and
resolution-setter operands are surface-rebuild-global-evidence.json.

Original display settings at4BA6E0/E4/E8/EC are writable file-backed int32 values
640/480/8/1. Rebuild reads them at45BDFA,45BDFF,45BE06,45BE48 and throughout
publication/attachment logic; constructor and resolution setter independently
read/write the same fields. Original messages at4BAC94 and4BACB4 are terminated
"Backbuffer couldn't be obtained" and "The maximum amount of backbuffers is exceeded".
MessageBoxA receives those addresses at45C003 and45BECD. Both lie in the original
writable .data section. These six correspondences use original decoded instruction
starts and data bytes, not inferred candidate operands. Existing C definitions,
qualifiers and storage are retained in this code batch; their grouped original
initialized placement and writable message backing remain unfinished data-layout
work. A relocation-aware function match does not certify those data properties.

Rebuild5BD70/745 preserves the primary/type2 release loops, live fullscreen and
interface reloads, retained type1 leaks during reset, actual172-byte record
initializer, SetDisplayMode order and all original early returns. Its checked
136-byte frame view derives four saved registers, attachment word,caps word and
108-byte descriptor within the original116-byte area. REP STOSD27 inherits DF;
there is no added CLD, descriptor initialization guard or fault repair. With DF1,
clearing proceeds backward into saved registers/locals instead of the full positive
descriptor extent. The original caller-visible effects remain.

Fullscreen creation publishes primary fields and checks the signed backbuffer
count once against5, then uses a live count during attachment traversal. The
interface-field cursor is not bounded to the five-record bank after callbacks
change that count; original overwrites of primary/type2 views remain. First caps4
and later caps16, partial success/failure state, reused descriptor fields, RGB-only
palette writes preserving all flag bytes, real restoration and final ShowWindow
are retained. Windowed rebuilding still clears records without recreating the
primary surface. No leak fix, count clamp or new allocation bound is introduced.

Sixteen complete-unit C role-splitting, release-walk, declaration and publication
variants compile to756..771 bytes and remain different. Their actual source,
objects, compiler commands/hashes and logs are surface-rebuild-c-trials. The
symbolic assembly exception retains the original private/register/access contract.
The first assembly diagnostic emitted REL32 calls to imported IAT names; explicit
indirect calls through the declared imports correct that semantic error before
matching is claimed. Rejected source/objects remain archived. No instruction blobs,
byte directives, padding, instruction patches, changed flags or comparison
exceptions occur. Every pre-existing type/layout assertion remains.

Paired original/source Unicorn execution covers258 cases:232 returns,26 faults,
232 independent ownership/publication/API/descriptor oracles,59 configured mutation
cases,41 DF-set cases,two late-count-growth cases beyond5, and all352 instruction
starts across745-byte rebuild plus actual172-byte initialization and179-byte
restoration. Ten complete pinned-compiled external COM/ShowWindow/MessageBox input
callbacks execute3787 calls. They are fixtures, not production replacements or
native API/game acceptance. Raw registers/flags,all1900416 original writable-data
bytes,64KiB arena,64KiB seeded stack,complete callback state and ordered memory
traces agree. Descriptor expectations independently cover inherited DF and unwritten
contents; all returned cases have state/call-policy oracles. The first coverage run
missed primary-lost restoration; explicit primary-lost/failed-Restore cases cover
those six starts without altering production. No bounded prefixes/control escapes
or native execution claims are included.

Full completion must preserve all726 established matches and add745 unique bytes:
727 relocation-aware matches,357 differences,zero blockers,174692 matched code bytes.
All1086 other physical function/reference tuples,runtime data bytes/flags/public
offsets/COMMONs,headers,compiler flags,toolchain and code ranges remain unchanged.
Constructor5B740 remains1610 versus1575 and is unfinished. Original grouped
initialized data and writable message backing remain separate unresolved layout
work even though the six original operand correspondences are authenticated.

Required253 tests, fidelity/provenance/export and preservation/layout audits and
the normal literal actual-index staged gate must pass. SQLite,SQL,inventory,
registry and both dashboards share the current snapshot. Production linking must
retain/verify all1087 compiled bodies and114 original import lookups from122
complete TUs and three code-free metadata objects, with no unresolved/duplicate
definitions. Original absolute executable layout,357 differences/46 unreviewed
functions,two clean identical builds and native complete-game acceptance remain
unfinished. Relocation-aware matching is not exact executable equality.
