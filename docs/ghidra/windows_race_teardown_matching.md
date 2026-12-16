# Windows race teardown and settings persistence

The settings child now has a [reviewed complete C port](../ports/race-settings-persistence.md)
and [behavioral contract](../../tracking/behavior/0x225d0.json). Tests preserve
cached/fresh shuffle counts, both input captures before publication, full file
payloads and ignored write results. Native completion-caller controls execute
real production file/RNG providers, including successful writes and existing-
directory failures. This does not qualify native teardown resource release.
The matching measurements and source requirements below are historical; current
acceptance follows the scoped behavioral workflow.

Authenticated target SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Fresh Ghidra identity, instructions, decompilation and callers are retained in
`build/race-leaves-next-ghidra.json` and
`build/race-cache-release-next-ghidra.json`. Every retained instruction and range
is independently authenticated from the target. RVA20870 is273 bytes, called at417CB7 by game-state dispatch;
RVA225D0 is172 bytes, called at4208AF and4225BF. Existing Ghidra cache-loader/save
labels do not describe their actual behavior. Source ownership is `race_teardown`,
with canonical storage retained in platform/race owners; original filename unknown.

The teardown sets the palette, clears480000 surface bytes and presents, stops CD,
releases spatial/HUD/spline/LISA/audio resources in original order, saves settings,
frees the loaded picture, unloads nine font IDs, clears menu item groups, writes
the settings again, clears/presents the same surface and destroys the live pool.
Results from these services are ignored, including both file writes. Font values
reuse the canonical49-word race HUD-handle backing at5285E0, at indices
17/23/26/18/24/27/19/25/28. No duplicate font-ID aliases are introduced.

The settings child conditionally performs racer-count random transpositions in
the packed saved-order area starting at6394D3. It requires nonzero mode, initial
count greater than1 and network-state word552F10 equal2. The first random index
uses the count cached before its call; the second uses the fresh count after its
random call. A fresh count is captured between the two swap stores and controls
the next iteration. No shuffle bound/clamp is added. The child then stores live
screen-size563C6C and resolution552FC0 into settings offsets107/10B, and writes
all1431 (0x597) settings bytes to the exact NUL-terminated `ign_win.btz` literal at47E940.
Settings reuse the existing packed1431-byte platform-owned object at6393A0.

## Shared surface correction

Both original clears use REP STOSD with count1D4C0 (120000 DWORDs), starting at
563DB0. The canonical platform surface was declared64000 bytes. It is corrected
to480000 in the shared header and definition; its actual COMMON logical extent
must grow by416000 bytes with no file payload. All previous layout assertions
remain, and the new owner asserts the full clear and settings-field extents.
The original interval563DB0..5D90B0 lies wholly in loader-zero `.data` and does
not overlap another configured canonical object. The first64000 bytes remain
the same surface; no second backing, clipped clear or synthesized payload is used.
Original linker ordering/complete data placement remains unfinished.

## Matching and validation scope

The complete source functions, actual canonical object definitions and full
original instruction ranges are compared without trimming or padding. Existing
72 complete units and800 code definitions must preserve runtime material, apart
from the explicitly corrected COMMON surface extent. No stubs, original code
bytes, new assembly exception or guessed addresses are introduced. Complete
reconstruction comparisons, component evidence and remaining limitations follow
in this document after fresh validation.

Focused full comparison reports a relocation-aware match for the entire273-byte
teardown, SHA256 `8cc1bf07ce5a3b3fb2b986174694a0f8bdc0205a9ff2bd9cb69900b32e76118b`.
The child source is171 bytes versus172 original (original SHA256
`57f9eaa98e4c07ff02ef184a61fa53f70cf65ac8b4e54461dfa05f27c5e1e2ff`), so it remains
**different**. No NOP is inserted to equalize extents. Its integer multiply/load,
register allocation and nonaliasing final screen/resolution read scheduling differ.
Arbitrary alias/concurrent reads and enabled floating exceptions remain unqualified.

`build/race-teardown-component/cc443dfcd8b440eba624d78e7a80aa28/result.json` and
its retained probe compare192 original/source pairs with1824 checks. They execute
the real settings child, Random_GetUnitFloat, Crt_Random and CRT signed64 `_ftol`:
300 actual random calls and300 conversions. Actual complete-TU COFF definitions
and COMMON extents supply the full480000-byte surface,768-byte palette,1431-byte
packed settings,49-word handle array and all other state. The first surface clear
is checked at presentation; modeled file writes dirty the buffer so the second
full clear is independently checked. Service return values include failure and
are ignored. Mutated handle/picture/pool cells test later live loads; the font
unload sequence and two settings snapshots retain the original order.

A separate seeded integer oracle validates the complete saved ordering, all
settings bytes and final real RNG state. Both273/172-byte original bodies and
complete compiled bodies, argument snapshots, mapped state, call order and normal
ABI/control-word preservation agree for the tested cases. Cases cover disabled
shuffle gates, negative/zero/one through eleven racers, two masked x87 precision
settings, service failures and mutations. The file/graphics/audio/font/menu/LISA/
heap boundaries are explicitly modeled, not substitute production implementations.
There is no actual native game, heap release or persistent settings write claim.
Malformed counts beyond the packed object, arbitrary alias/concurrent state,
enabled FP exceptions and original COMMON/linker placement remain unfinished.

The65/81-byte control/effect coordinators inspected alongside this batch
remain unsourced: their unreconstructed control and effect callees must be recovered
before those paths can be added as complete production behavior. The HUD-update label at20E60 is not adopted as behavior or ABI evidence.

## Settings shuffle and shared filename

A fresh read of all 172 bytes at RVA 0x225D0 and both direct callers confirms
the count and x87 instruction order. After the first random call the routine
stores the cached racer count on its four-byte stack slot and uses FILD and
FMULP before calling _ftol. On the second call FILD reads the live global
directly. Between the two indexed swap stores, the routine reloads the live
count for the next iteration. The original NOP follows the initial mode test.

Eight complete-owner C trials (packed member access, operand ordering and
floating type spelling) emit 169 or 171 bytes and use FIMUL with a stack
operand. The documented symbolic assembly producer retains the actual count
loads, x87 operations, preserved registers and arithmetic flags. Its offsets
and persisted length come from the existing packed C type and layout checks.

The sole file-backed NUL-terminated lowercase filename in the authenticated
image is at VA 0x47E940. HIGHLOW operands at RVAs 0x20952 and 0x2266A refer to
this same address in the two File_Write calls. The existing menu-owned writable
12-byte definition contains exactly those bytes. The other eight code operands
in the menu and the data pointer at RVA 0x94AD8 also reference that address.
Both race routines now use that storage. The allocation, byte count, ignored
write result and caller ABI are preserved.

A paired Unicorn run executed the authenticated original and the production
linked image at their own mapped virtual addresses. The 192 cases passed
1,824 checks of settings payloads, random state, calls, preserved registers,
stack and x87 control word. Both images executed their own RNG and _ftol
routines. Graphics, audio, heap and file services were modeled, including
write failure and state changes between the parent's two writes.
