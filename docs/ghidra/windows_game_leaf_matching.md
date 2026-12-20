# Game-dispatch average and spatial visibility leaves

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Original source filenames/TUs unknown. Both are new complete production units,
not extracted partial builds of existing source. Existing raw C symbol names
and caller declarations remain compatible; no old source/header/asset is edited.

| Entry | Owner | Original extent | Original routine SHA256 |
| --- | --- | --- | --- |
| Race_UpdateRacerMidpoint | race_midpoint | RVA27d70/74 | f10209ecc5a92cc400ca5a3a8bf4f1fd086297696909bafefb15a274187005fc |
| Lisa_RemoveObjectFromCell | lisa_object_visibility | RVA47150/112 | 14d67fc9d73ef8c4289f7959cd0bc8e21f7a07ec0196f693022dfce6a2d147a4 |

Read-only Ghidra get_program_info authenticates the same target before successful
metadata, decompile, complete disassembly and caller queries in
build/unresolved-game-leaves-next-ghidra.json. Ghidra labels the first routine
Car_UpdateAxleSpeeds and the second Lisa_DeleteDynamicObject. Those analysis
labels are not original symbol/source evidence. The source names retain the
existing compatible dispatch interfaces while the observed operations are
recorded precisely here. Neither routine calls another function.

## Paired racer averages

Game_StateDispatcher calls427d70 at417637, once per current racer. A record has
the existing18508-byte/484c stride; the original shift/LEA sequence computes that
wrapped offset, not a new inferred complete racer struct. The first binary64
result at record+640 is (record+58 + record+78)*0.5. The second at+648 is
(record+80 + record+60)*0.5, in that load order. Physical meaning of these four
scalar fields is not established here; no guessed axle/coordinate type is added.

Both operations use inherited x87 state, FADD, FMUL and FSTP; there is no source
helper, clamp, conversion, zeroing or precision/control-word change. The normal
C temporary stays in x87 with no intermediate floating-point spill in the actual
pinned output. The base pointer5daffc is loaded again after the first store,
which matters if publication aliases/mutates that pointer. Source uses the
existing platform-owned g_pGameRacerStates backing; no duplicate array/pointer.
Unsigned offset multiplication retains original32-bit wrap for every index.
Explicit pointer/word/double layout assertions are retained in the new unit.

Current complete source emits74 bytes. The source profile, all references and
immutable data must be checked before claiming a relocation-aware match; its
extent alone is not sufficient and is not an executable equality claim.

## Spatial visibility removal

Game_StateDispatcher calls447150 at417741 after testing a car-name handle's
state. Additional original callers include Race_RenderViewport437b6c/437dde,
FX_UpdateTransparentSpriteObject42e58c and other FX/obstacle routines; all32
function xrefs are retained in the Ghidra result. The caller diagnostic text
identifies the operation as LI_HIDEOBJECT, while the body unlinks without freeing.

Only runtime_state==1 at descriptor+28 enters the body. Other values return0
without reading the object pointer. For an active descriptor, object+20 and+12
are signed Z/X, each divided by256 with truncation toward zero, then combined
with the existing signed grid-column multiplier. The DWORD cell address wraps
as in the actual x86 scaled addressing. Grid cells and columns reuse existing
Lisa globals, descriptor32-byte layout and spatial-object42-byte layout.
All relevant sizes and offsets are checked explicitly in this complete unit.

The object is removed from its bucket's head or predecessor link at packed
object+38. The predecessor search reloads links in the original traversal order.
No NULL/missing-member/cycle guard, free-list insertion, deallocation, object-link
clearing, coordinate clamp or bounds check is introduced. Invalid lists can fault
or loop forever. After a successful unlink only descriptor state is cleared.
Every normal path returns0, preserving the caller's otherwise unreachable error
log branch. The current source body is111 versus112 bytes; it remains different.

## Four new address correspondences

These map actual original operands/data to existing backing and one semantic
immutable literal. No address is selected from a source comment alone.

| COFF reference | Original VA | Instruction evidence |
| --- | --- | --- |
| _g_pGameRacerStates | 5daffc | repeated pointer loads427d81/427d9d |
| $T106 | 479e08 | FMUL qword operands427d91/427dad; full binary64 half |
| _g_lisaGridColumns | 63c5b8 | signed multiplication447175 |
| _g_lisaGridCells | 63b5ec | bucket-base load447189 |

The three existing global cells initially contain four zero bytes each. Original
479e08 contains000000000000e03f, exactly the compiled immutable8-byte0.5, with
no relocations. The new literal's complete definition and both references are
checked. All65 prior complete objects were inspected for the same private
$T106 name and none define it; no guessed temporary-number remapping or generic
fallback resolves references. Final layout must still reconcile shared original
state/address aliases across the broader reconstruction; this adds no backing.

Focused/full completion and staged gates must preserve all340 existing matches,
verify the complete new owners, check current tests/audits/exports and refresh
SQLite and both dashboards. Unmatched bodies, malformed-state native behavior,
complete production linking/layout and exact executable equality remain unfinished.

## Current measured validation

Focused complete build091f57694bf54c9e891f0aa765e68445 records the racer average
as a74-byte relocation_match with all references resolved, and visibility removal
as DIFFERENT at111 versus112 bytes. Source layout assertions are true constraints,
not code padding. No NOP, address guess or comparison mask closes the difference.
Earlier normal-C pointer-expression/temporary variants are retained only as
build experiments; the production source stays direct and uses existing raw APIs.

Fresh complete-object execution is retained in
build/game-leaf-emulation/a3bf0edc916a4fe48c27e3b0e26c0150:3582 paired cases and
32038 checks (1157 math,2425 visibility), including22 fault pairs and3 closed-cycle
cases stopped at a diagnostic read limit. There are no substitute callees, partial
C builds or source jumps into original code. The source uses its actual compiled
half initializer, with separate execution placement; original bytes are only an
execution oracle, never production output.

Math includes12 masked precision/rounding controls, inherited x87 depth0/1/7/8,
signed/unsigned wrapped indices, signed zeros, boundary/subnormal/NaN/infinite
binary64 values, exact writes/FPU state, and first/second output faults. Changing
the actual base cell at the first-publication observer verifies a live second
load; a separate natural alias case publishes over that base cell and faults on
the subsequent dereference. No unmasked native x87 trap claim follows.

Visibility includes signed division boundaries and wrapped grid arithmetic,
head/middle/tail removal, every active/bypass state class, invalid object bypass,
descriptor/cell aliases, missing/empty lists, protected writes and closed cycles.
Descriptor, bucket and object pages are distinct for the protected-state case,
so successful unlink precedes the real descriptor-write fault. Full fixture
bytes and ordered reads/writes/fault addresses agree. Source ABI registers,
stack, DF and always-zero return are checked on normal returns. Cycles are
unfinished original behavior, not converted to a successful return.

These are current component-emulation receipts for the actual complete objects.
They do not qualify native caller histories, renderer/FX/game integration, full
link/layout or executable equality. All65 prior complete translation units and
792 existing function definitions must remain unchanged in both full and actual
staged-index builds, including runtime data and references. The new owners add
only two source definitions and one immutable numeric constant, with no duplicate
production global storage. Both dashboards and the database must share the same
current exported snapshot after completion.
