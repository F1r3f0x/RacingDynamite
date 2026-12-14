# Windows DirectDraw access machine contracts

The [current C behavioral contracts](../ports/surface-blit-shutdown.md) cover the installed surface blit and shutdown dispatch. The historical compiler and native evidence follows.

Owner: complete decomp/src/surface.c; original filename unknown. Authentic standard
Windows target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline dcd94a7/run556:718 relocation-aware matches,366 differences,zero blockers,
1084 reconstructed functions,172217 unique matched code bytes. Historical native
surface receipts use other toolchains and do not establish these matching claims.

Fresh identity-first read-only/discard Ghidra original/caller evidence is retained
in build/surface-access-ghidra.json and surface-access-collateral-ghidra.json.
Independent complete original/compiled decoding is surface-access-original-compiled.txt.
Preflights declare5C6D0,5C4B0,5C160 and unchanged collateral5C1D0, all in surface.
No shared header, compiler option, global correspondence, range, runtime backing,
asset or unrelated source changes are made. Every existing assertion is retained.

Palette5C6D0/83 guards the existing volatile palette cell512448 before RGB reads.
It copies256 adjacent triplets into the separate1024-byte bank512450, preserving
all fourth flag bytes. Reads and stores interleave in the original order even
when input overlaps the output bank. After copying it pushes the bank address,
then reloads the palette exactly once, then calls SDK SetEntries slot18 with
flags0,start0,count256. Only HRESULT0 returns1. The source retains the original
volatile interface/bank declarations and named SDK PALETTEENTRY fields.

Presentation5C4B0/98 checks storage_kind==1 then active!=0, allocates precisely
four bytes, and calls GetCaps slot38. It ignores HRESULT and tests bit10 of the
output byte even when the callback leaves that local unwritten. Each Flip slot2C
attempt pushes flags0, reloads the target surface, then reloads the primary interface
from50E7A4. It repeats only for8876021C. No retry cap, error repair or initialized
caps value is introduced. A checked private16-byte frame view derives all stack
operands without emitting storage. Original saved registers and final flags remain.

Blit5C160/108 reads the source argument before allocating its16-byte RECT and
saving ESI/EDI. Source/destination active checks share the original inactive return.
Rectangle stores and argument reads retain their interleaving, unsigned wrap and
unchecked values. The real SDK BltFast slot1C receives destination_x,destination_y,
source interface,RECT and DDBLTFAST_WAIT. Only HRESULT0 returns1. A checked private
60-byte frame view derives the original offsets; it emits no extra object or bound.

Complete-unit pinned C trials are retained in build/surface-access-c-trials.
Twelve palette variants retain4/5 differences in83 bytes. Eighteen presentation
variants retain97 bytes versus98. Twelve blit declaration/control-flow/order
variants emit108/110/116/118 bytes; the108-byte forms still differ45 bytes.
Two further palette variants match only after casting away the existing volatile
interface qualifier; those diagnostics are explicitly rejected and never installed.
The three installed symbolic assembly exceptions preserve the complete original
load/push/frame/return contracts. No byte directives, copied instruction blobs,
padding, instruction patches or comparator exceptions are used.

Fresh paired Unicorn execution covers206 cases:186 returns,20 access faults,
177 independent palette/call/coordinate oracles,10 overlap/frame aliases, both DF
states, and all113 original instruction starts. Four complete pinned-compiled
external COM fixture callbacks execute341 calls; no production helper is replaced.
Those callbacks are explicit input objects, not native DirectDraw acceptance.
Full registers/flags, initialized shared-state window,64KiB fixture arena,64KiB
stack, callback state and ordered memory traces agree between original and source.
Cases include null guards, partial palette reads/stores, preserved palette flags,
unwritten GetCaps output, ignored HRESULT, target mutation after GetCaps, busy Flip
retries, wrapped/negative coordinates, invalid object/vtable/argument reads and
stack aliases. An initial observer run had an unmapped return sentinel and falsely
classified successful exits as fetch faults; that diagnostic log is retained and
superseded by the corrected mapped, non-executed sentinel. Production was unchanged.
No native execution or whole-game claim is made by these emulated fixtures.

The full comparison must preserve all718 existing matches and add289 unique bytes:
721 relocation-aware matches,363 differences,zero blockers,172506 matched code bytes.
Unedited pixel-copy5C1D0 remains529 versus original497; its changed scheduling is
explicit collateral, not a match. All1083 other physical function/reference tuples
and all runtime storage, flags, public offsets and COMMONs remain unchanged.
The normal staged gate rebuilds all120 complete code owners and both numeric
producers. Required253 tests, tracking/export and preservation/layout audits must
pass; authoritative SQLite, SQL, inventory, registry and both dashboards are updated.

The production diagnostic retains/verifies all1087 compiled bodies, all114 original
import lookups,122 complete TUs and three code-free metadata objects with no
unresolved/duplicate definitions. Original absolute layout, remaining363 different
and46 unreviewed functions, full non-code recipes, two clean identical builds and
native startup/menu/input/audio/race/shutdown acceptance remain unfinished.
Relocation-aware function matching is not byte-for-byte executable equality.

## Palette reference superseded by qualified C recovery

The historical palette assembly reference is now replaced by ordinary C after
complete-owner controls of the pointer-cell declaration. Its exact83-byte body,
post-copy reload and untouched flag bytes remain mandatory. The earlier rejected
cast diagnostics are historical; the current source consistently declares the
ordinary cell and changes no object through an incompatible volatile-removing
cast. Presentation/blit references remain protected unfinished C/C++ recovery.
See [the current palette recovery](windows_surface_palette_c_recovery.md) for
canonical controls, constructor scheduling effects and full-gate limitations.

## Presentation reference superseded by qualified C recovery

Presentation5C4B0 now uses the real SDK call in ordinary C with consistent primary
record declarations. Complete canonical and copied-context owners retain all733
matches, original storage/publics and38 surface assertions; the natural four-byte
local/ESI frame agrees with the native0x104 record. The still-different constructor
scheduling effect and language/type controls are documented in
[the presentation recovery](windows_surface_present_c_recovery.md). Blit and other
assembly references remain protected unfinished C/C++ recovery; failed older trials
did not establish original assembly.
