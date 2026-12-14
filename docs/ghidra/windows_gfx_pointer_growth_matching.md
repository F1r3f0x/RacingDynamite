# Complete pointer-table growth and preservation of its consumers

See the [production C tests for pointer-table growth](../ports/graphics-growth.md) for current behavior and limits. Earlier matching results below describe historical builds.

Authenticated standard IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline17241e9/run592 has753 relocation-aware matches,331 different,zero blocked.
Owner graphics_resources retains its complete production translation unit and
unchanged geputget.h. Scope is root5F560/133 plus preserved string-copy60480/72
and named-descriptor60CF0/117. The declared full-owner contextual scope contains
all78 reconstructed functions; see build/gfx-pointer-growth-declared-scope.json
and build/gfx-pointer-growth-preflight.log. Historical filename identity is unknown.

Fresh identity-first read-only Ghidra inspection is retained in
build/gfx-pointer-growth-ghidra.json/log,
build/gfx-pointer-growth-consumers-ghidra.json/log and
build/gfx-pointer-growth-named-ghidra.json/log. Independent original byte and
caller authentication is retained alongside them. Original/current complete
instruction decoding is build/gfx-pointer-growth-disassembly.txt. The root has
seven authenticated direct call sites into six control packets. Caller argument
cleanup can follow intervening instructions; two sites do not immediately ADD ESP.
No caller range, original address or global alias is invented.

## Original behavior and complete source producer

Growth captures old records before reading capacity and calls actual malloc with
(capacity*4+4000) modulo2^32, including zero. It immediately publishes the result,
then copies old live DWORDs while rereading the live signed capacity and records
pointer each iteration. The original loads records into EBP before advancing ECX;
the C emitter reversed those two operations, changing state at a load fault.
Explicit symbolic addressing also retains original EBP/EAX SIB roles.

Clearing captures the live capacity start and signed-tests wrapping start+1000
before any store. Every admitted iteration reloads records, advances its wrapped
index, writes zero, then reloads capacity for the next signed bound. The final
capacity addition is live and the captured old pointer is always passed to real
free. Negative, overflowing, aliased, failed-allocation and partial-publication
behavior is retained without a guard or repair. All four saved registers, stack
phases, condition flags and allocator calls remain authentic.

A checked24-byte borrowed saved/caller view defines no runtime backing. Existing
pointer-table16/capacity8/records12 assertions remain; the additional frame guard
checks saved registers0/4/8/12, return16, argument20, four-byte words and the
1000-record/4000-byte increment. Every new enum is used by the actual producer or
its layout check. The complete133-byte naked function uses symbolic mnemonics,
actual stack/field constants and labels. No instruction bytes, alignment filler,
unused scheduling declaration, alternate compiler or comparison change is used.

## Complete-owner trials and preservation

All trials use complete graphics_resources.c with pinned CL10.20.6166 and its
unchanged production flags. Sources, actual commands/manifests/objects/logs and
strict comparisons remain in these build directories:

- gfx-pointer-growth-candidates: eight C forms including the control, plus the
  minimal symbolic producer. C extents132..154 remain different; the symbolic
  root matches but initially regresses three established functions.
- gfx-pointer-growth-frame-candidates: eight legitimate frame/assertion/placement
  forms. The selected local frame retains the root match and reduces losses to
  string-copy60480 and occupied-ID iterator5F770.
- gfx-pointer-growth-preservation-candidates:32 C capacity/guard/live-local
  declaration arrangements preserve neither required sibling combination.
- gfx-pointer-growth-native-preservation: four isolated symbolic preservation
  forms. Preserving the exact72-byte string-copy alone also preserves the old
  iterator, leaving a reversed CMP/Jcc pair in named-descriptor60CF0.
- gfx-pointer-growth-descriptor-candidates: eight complete-owner C guard/cache/
  goto forms still differ or change extent; none is installed.
- gfx-pointer-growth-final-candidate: symbolic preservation of the descriptor's
  complete117-byte body restores all61 old owner matches and adds the root.

The two preservation exceptions retain their previous full code/reference tuples.
String-copy retains live byte scanning, unchecked real allocation, original
null-path EAX and pre-store POP order, byte-copy schedule and returned count.
Descriptor copy retains original signed guards, captured ID, null/default paths,
19 DWORDs plus one byte with caller DF, real name/packet copies, two live pointer
reads and final stores around POP EDI. All old77/33/37/41 data-layout assertions
remain. These are preservation of established matches, not new function counts.
Earlier C remains in Git and all rejected current candidates remain evidence.

Ten of1087 physical function/reference tuples change: the new root, seven
unchanged-source already-different siblings (5F7B0,5F950,60150,604D0,61210,61530,
618B0), and two same-offset local-LABEL renamings (5FE30,60060). The other1077
tuples, both preserved consumer tuples, every runtime data/COMMON contribution,
header, original assertion, profile, original extent and correspondence remain.
The seven context-sensitive functions remain unfinished; no previous match is
downgraded, no body is trimmed, and the strict comparator is unchanged.

## Verification scope

Focused installed whole-owner comparisons report62 matches/16 different among78
functions. Fresh full completion and the normal actual-index gate must protect
all753 baseline matches. SQLite remains authoritative, matching history and notes
append-only, and both dashboards/inventory/SQL are exported from one snapshot.
All284 tests, fidelity, database/export and preservation checks accompany the batch.

Fresh production links retain all1087 complete source functions/fragments, all
three numeric data producers/four code-free metadata objects, original code order,
114 original imports, private numeric bindings and existing relative data layouts.
Native component receipts use those exact code objects and real source CRT heap
initialization, malloc/free and resource helpers under Wine with NODEFAULTLIB.
Independent pointer/zero/prefix/string/descriptor oracles, all six original controls,
multiple growth rounds and ABI checks cover successful nonnegative allocations.
No allocator/API model or original instruction fallback enters that native link.
This bounded probe does not certify arbitrary aliases, allocation failures, faults,
original native game execution or the seven differing context-sensitive siblings.
Original absolute layout, all unmatched/unreviewed code/data, two clean identical
builds, full native game acceptance and exact executable equality remain unfinished.
