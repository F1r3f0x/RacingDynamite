# Shared racer-state storage and menu radar reads

Authenticated target IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Ownership: menu owns Menu_DrawDebugTrackRadar RVA14c70/303 bytes; platform owns
the existing g_pGameRacerStates pointer. No original source/TU filename is known.
Radar's complete routine hash is
ed93297b461c84a66f2228d769beea0ffeeaa280d3665361ddee59ab234dc3bb.

## Original shared cell and bug recovery

Read-only Ghidra identity, complete radar metadata/disassembly/decompile and the
racer-average caller queries are retained in build/racer-pointer-sharing-next-ghidra.json.
Radar's Ghidra inferred no-argument signature is not used as ABI evidence: its
original stack reads and established FPO record supply the actual int32 index.
No radar xrefs are returned by this project; that does not prove unreachable code.
The complete original/compiled decode is build/racer-pointer-radar-original-next.txt.
Prior layout/plot documentation is windows_menu_debug_plots.md.

Radar loads5daffc at414cc8 for the left rail and414d0d for the right rail, for
EACH node. Racer averaging427d70 loads the SAME cell at427d81/427d9d. Its actual
Game_StateDispatcher caller is417637. This is one original process address,
not two independent pointer values. The existing platform definition supplies
that backing. The old menu definition g_Vehicles was another C storage cell,
read only by radar. It could remain NULL while platform/game state was published.
Remove that definition and use the compatible volatile external canonical pointer.
No replacement storage, copied pointer, initialization shim or linker address guess
is introduced. The matching address binding for the canonical cell already exists.

Fresh component execution also exposed old reconstruction deviations. Original
414c99 loads a section-list pointer, then414c9c dereferences it without a NULL
guard. A NULL section faults; only an empty NODE list is skipped. The old source
added a section guard and loaded racer X/Z before knowing a node existed.
Original414cc5 reads left Z before loading the racer base,414cd5 reads racer Z,
and414ce9/414ced read left X/racer X after the first conversion. The right side
repeats this ordering at414d07/414d0d/414d17/414d2b/414d2f. Current source follows
that order, holds a base only within a point, and reloads it for the right point.
It reloads the spline table at the next-node lookup (original414d49..414d58),
and observes the live section count after each section (414d70). No NULL/bounds
safety checks, cached coordinate substitution or new numerical clamp is retained.
All paths still finish with the original center marker only when no fault occurs.

Normal C with explicit volatile input views expresses the recovered reads; no new
assembly, helper or original instruction-byte patch is used. The actual plotter
is the original one-byte no-op body, not a replacement test stub. Floating-point
conversion remains the actual production _ftol dependency. Current complete
radar output331 versus303 original remains DIFFERENT (prior323). More faithful
state/fault sequencing does not establish a closer extent or whole-function match.

## Data and comparison boundaries

The complete initialized runtime data and relocation arrays in the menu object
remain byte-identical. Removing one DWORD definition shifts17 existing public
zero-initialized symbols by4 bytes within the same72-byte zero block; the block's
remaining high DWORD is compiler padding. Its full bytes/extent are retained,
not trimmed. No padding is added to source. This does not recover final image
section/symbol placement. The old _g_Vehicles definition disappears, with exactly
one current _g_pGameRacerStates storage definition in platform. All other owned
data, COMMON extents and initial values are preserved. The affected symbol moves
are audited explicitly rather than describing the entire symbol table as unchanged.

Compiler identifier/flow changes also alter other currently differing menu bodies;
full actual scope is retained in build/racer-pointer-final-scope.json. All affected
RVAs are preflighted, including original ranges inspected in the prior/source
scope evidence. Existing341 matches must survive the full and actual-index gate.
No prior matched function can be downgraded to accept these effects.

The unchanged99-byte notification driver needs a reauthenticated anonymous zero:
current $T28508 replaces $T28510. Both define the same immutable8-byte zero at
readonly offset1072 in the unchanged1520-byte section. Original FCOM at4043a5
still references479140. The actual old/new complete definitions and reference
operands are checked, and all66 foreign complete units are checked for name
collisions. This is definition/reference evidence, not temporary-number arithmetic.
No comparison, region mapping, original extent or layout assertion is weakened.

## Fresh component evidence

build/racer-pointer-component/f90c90fc604e4f2c8dc6cfc8863b10ef retains210 cases,
3630 checks,120 old-source failures,60 original/recovered NULL-section fault pairs,
and30 live-base/table mutation cases. Current tested complete menu object is
34931b8de49b4059ad91ef408ee326e9, SHA256
6c53c4f16e52b53c1418e9cb2494c64b04b0d2d9c99ec7afb5d41d1c084cc9f2.

The component loader uses actual complete COFF menu/platform data sections and
actual symbol offsets, plus correctly sized COMMON input storage. In the old
negative control it deliberately keeps the two source definitions distinct, as
a normal link does, instead of mapping both names to the same original address.
Publishing into the actual platform cell reaches the actual compiled average
routine and corrected radar; it leaves the old menu-only cell at zero. Both
consumers now use one actual definition. This catches a defect that relocation-
aware function comparison alone cannot certify away.

Full original radar/average execution is compared with actual complete-TU source
bodies, actual compiled constants, actual one-byte plotter and actual complete
production _ftol. Plot entry observers record arguments and then execute the
real body; they do not supply callee implementations or return values. Input
fixtures cover positive/zero section counts, empty and NULL lists, multiple nodes,
base publication between calls and observer changes between left/right plots and
next-node lookups. Current outputs/fixture state/faults agree; old private storage
fails in120 positive-section cases. ABI/stack/DF and x87 control are checked.

Limits: component emulation and synthetic input publication are not native debug,
FX/game, arbitrary FP/spline/private/concurrent-state history, full production
link/layout or executable equality. Inactive external data relocations in the
component loader are not executed or certified. Current full/staged complete
objects must equal tested runtime material, and both dashboards/database exports
must be refreshed from the same current snapshot.
