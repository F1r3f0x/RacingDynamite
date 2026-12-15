# Windows surface locking and pixel transfer matching

The [current C behavioral contracts](../ports/surface-clear-restore.md) cover clear and lost-surface recovery through installed dispatch. The investigations below retain the historical compiler and native evidence.

The [surface lock review](../ports/surface-lock.md) covers the live COM calls, descriptor layout, and pre-HRESULT stores.

The [surface pixel-copy review](../ports/surface-pixel-copy.md) covers both directions, ordered access widths, temporary locks, and the production race presenter.

Owner: complete decomp/src/surface.c; original filename unknown. Authenticated
standard Windows target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline864aa25/run557 has721 relocation-aware matches,363 differences,zero
blockers and172506 unique matched code bytes. Historical behavioral/native
receipts do not establish current pinned-compiler matching or arbitrary DF behavior.

Preflight declares lock5C530/326, clear5C3D0/210 and copy5C1D0/497 in surface.
Fresh identity-first read-only/discard Ghidra instruction/caller evidence is
build/surface-pixels-ghidra-v2.json; independent full decoding is
surface-pixels-original.txt. The first inspection stopped on an xref with no
containing function; its diagnostic log is retained, then the corrected read-only
inspection completed. All named headers, record/SDK types, assertions, runtime
backing, bindings, ranges, compiler profiles and unrelated sources remain.

Lock5C530 retains exactly108 descriptor bytes, initialized only at dwSize. It
checks active before reading mode, returns1 for locked==1/same mode, and otherwise
passes address-of-interface-field to the actual Unlock slot80. A successful mode
change clears lock_mode while retaining the original locked-field behavior.
IsLost slot60 equal887601C2 causes Restore slot6C and marker1 even if Restore fails.
Modes1/2/3 call Lock slot64 with17/1/33 flags, publish the descriptor pixel pointer
before checking HRESULT, then either clear pointer/locked fields on failure or
publish mode,pitch,locked on success. Invalid modes still perform lost/restore and
descriptor-size work before returning0. The checked132-byte private frame view
includes saved registers/argument words and emits no new storage or initialization.
Original pointer reads, partial publication and fault-visible save/pop order remain.

Clear5C3D0 retains initial mode capture, actual lock/unlock dependencies, repeated
live signed width/height/pitch reads, cached pixel pointer and original cleanup
returns. The SDK byte pitch is deliberately used as a DWORD index: address is
pixels+4*(pitch*row+column). No repair to byte indexing, bounds, null state,
negative dimensions or callback errors is introduced.

Copy5C1D0 retains the48-byte EBP frame and every original local/argument offset
through a checked92-byte private frame view. Address/coordinate arithmetic wraps;
pitch is captured before the write pointer. Aligned source/stride and width
multiple160 choose the unchecked do/while fast branch. Each group performs five
DWORD prefetch reads at0/32/64/96/128 then REP MOVSD40. This branch preserves incoming
DF, including backward copies and corresponding row/stride updates. The generic
branch derives leading/trailing bytes and signed truncated middle DWORD count,
skips only nonpositive height, and executes CLD before its REP byte/DWORD/byte
transfers. Zero/negative counts, overlap propagation, partial REP faults and mode
restoration remain original; no memmove, guard, clamp or forced-forward rewrite.

Fresh Unicorn counterexample build/surface-pixels-baseline-df-gap.json executes the
actual authenticated original497 and baseline pinned-C529 bodies without helper
or SDK calls: cached mode3,aligned width160,height1,stride/pitch640,incoming DF1.
Both return1 and leave DF set. Original writes destination-156..destination+3;
baseline scalar C writes destination..destination+159. The old forward-only claim
was therefore incomplete. The installed body recovers the actual DF contract.

Complete-unit pinned C trials are retained under surface-pixels-c-trials and
surface-clear-allocation-trials. Twelve lock variants emit323/335 versus326.
Twelve clear flow/declaration variants emit186/192/195/201/204/210; the210-byte
forms retain13 register-encoding differences.24 further meaningful local-name,
declaration and index-expression variants remain different. Four mixed C/REP copy
trials emit574/576 versus497 and do not establish complete frame/DF equivalence.
The three installed symbolic exceptions preserve complete original bodies. No
instruction blobs, byte directives, padding, instruction patches or comparator
exceptions are used. The existing ordinary-C unlock5C680/71 remains unchanged.

Paired original/source Unicorn execution covers560 cases:486 returns,71 access
faults,three bounded prefixes,zero control escapes,352 independent metadata/clear/
transfer oracles,four record/stack aliases,both DF states and all482 instruction
starts across these three roots plus the actual unchanged unlock helper. Four
complete pinned-compiled external COM fixture callbacks execute1112 calls. They
are explicit input objects, not production replacements or native DirectDraw.
Full raw registers/flags,64KiB arena,64KiB seeded stack, callback state and ordered
memory traces agree. Four independent fast-DF-set and24 generic-CLD transfer
oracles use distinct source/destination patterns; patterns include address-page
entropy to avoid a vacuous identical-buffer copy check. Bounded zero/negative
count prefixes are not successful-return claims. Initial missing-coverage runs
are retained; explicit initially-unlocked failure and unlock-already-unlocked
cases cover the previously missing returns. No native execution claim is made.

Full completion must preserve all721 established matches and add1033 bytes:
724 relocation-aware matches,360 differences,zero blockers,173539 matched code
bytes. All1084 other physical function/reference tuples and runtime data/flags/
public offsets/COMMONs remain unchanged. Required253 tests, fidelity/provenance/
export and preservation/layout audits, and the normal staged gate must pass.
SQLite, SQL, inventory, registry and both dashboards share the current snapshot.

The separate production link retains/verifies all1087 compiled bodies and114
original import lookups, with122 complete TUs and three code-free metadata objects.
Original absolute image layout, remaining360 differences/46 unreviewed functions,
full non-code recipes,two clean identical builds and native complete-game acceptance
remain unfinished. Relocation-aware matches do not establish exact executable equality.
