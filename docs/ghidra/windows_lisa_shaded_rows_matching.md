# Native shaded-triangle row kernel

Owner: `decomp/src/lisa3d.c`, Lisa_DrawShadedTriangleRows, RVA0x535AB,
complete485-byte private-register leaf. Original routine SHA-256:
`549d1a8264013c437e9dcd6d766415b152204d091be093af0dd3555d08536432`.
Authenticated Windows target SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The starting committed source snapshot has993 relocation-aware matches,
106 differences and zero blockers. Neither this function match nor a successful
production link establishes whole-executable equality or native game acceptance.

## Instructions and actual caller

An identity-first read-only Ghidra session authenticates the complete485-byte
kernel and complete1760-byte shaded-triangle parent at452ECB. All2245 bytes
agree independently with the PE. Five responses are retained at
`build/lisa-shaded-rows-native/complete-evidence.json`, SHA-256
`bf5fc53b593ef93bb9207b9eb55d41a3498a14c582148709c16f4ca09f97cc6f`.
The project reports no stored xrefs for this kernel. Independent complete-parent
decoding finds the five actual calls at4532EB,45336D,4533C6,4534B7 and4535A0.
These are five sites in one parent, not five different callers. The original
binary, assets and analysis project are unchanged.

The old complete C producer is798 bytes and has an ordinary typed cdecl frame.
The original107 instructions have no stack locals, saves, calls or parameter
reads: ESI supplies the color packet and the leaf clobbers EAX/ECX/EDX/EBX/ESI/EDI,
preserving EBP and returning with ordinary RET. Ordinary C's stack-argument and
callee-saved register contract does not implement this native interface.
The documented symbolic assembly exception recovers every original instruction
through the unchanged complete-extent/reference comparator. No opcode arrays,
emit directives, copied instruction payloads, padding or comparison mask is used.

## State, arithmetic and retained edge behavior

All state reuses existing typed views and the already-authenticated9764-byte
writable shaded-state producer. No new persistent backing or inferred capacity
is introduced. Existing metadata checks and header layout assertions remain.
New compile-time guards bind the108-byte work,16-byte row, packed six-byte X
views, +2 integer DWORD, +4 extension WORD, and packet color at+52. VC4.2 cannot
fold nested union-member offsetof as a constant expression. Complete six-byte
packed member sizes, member widths and declaration order prove the same +2/+4
positions; the full native instruction comparison independently checks the
actual compiled field addends.

The leaf keeps both partial WORD clears and unaligned overlapping DWORD reads.
Top and bottom clipping reload live bounds, preserve signed wrapping and leave
original negative-row exits intact. Row construction retains true signed IDIV
and its faults. A zero horizontal difference leaves the previous shade-step
slot untouched. The clipping path preserves the live quotient and original
one-operand IMUL behavior rather than sanitizing widths or coordinates.

Rows retain exact frame-delta publication and all original increments/reloads.
The draw loop selects the byte at ESI+52, combines it with the live lookup
pointer, rotates shade/step and keeps the native ADC carry chain. The first
carry comes from advancing the row cursor by16; it is not replaced by an
unconditional zero. DEC CX changes only the low WORD and preserves carry.
The inclusive signed-WORD loop, unchecked row/color/frame accesses, stale
slots and hardware fault prefixes remain. No clamp, guard, CLD or fallback is
added. The superseded C loop and its now-unused rotate macro are removed.

## Inline bridge for the still-adapted parent

The single C parent always builds g_lisaShadedTrianglePacket and formerly
passed its copy pointer at each of its five row calls. Each call now expands to
PUSHAD, MOV ESI,offset g_lisaShadedTrianglePacket, CALL native_leaf, POPAD.
This preserves the C parent's complete register contract, sets the real native
input, balances its stack and introduces no new runtime wrapper function.
All five compiled instruction groups and both exact relocations per group
are mandatory checks in `tools/lisa_shaded_rows.py`. Every complete compiled
function is also checked for foreign, noncall or unadapted references to this
private entry; debug metadata references are verified separately.

The parent remains different and retains its existing C statements and typed
views around these necessary bridges. Its full1760-byte original remains the
comparison target. No parent match, threaded-dispatch completion or game execution
claim follows from the kernel match. The public declaration is address-only and
states the actual ESI interface; it no longer advertises a normal C parameter.

## Authenticated original state bindings

The native checker independently requires these existing correspondences and
uses the normal complete-function comparator, including all DIR32 addends.
No address is inferred from a candidate relocation site.

| Existing source symbol | Original VA |
|---|---|
| g_lisaShadedTrianglePacket | 0x4B3CE8 |
| g_lisaShadedTriangleWork | 0x4B3D20 |
| g_lisaShadedTriangleRows | 0x4B3D8C |
| g_lisaRasterCommandFrame | 0x49C9F0 |
| g_lisaRasterCommandLookup | 0x49C9F8 |
| g_lisaRasterCommandClip | 0x49C9FC |
| g_lisaRasterizerWidth | 0x49CA3C |

## Native absence of an FPO row

No authenticated original FPO interval overlaps this frameless register kernel.
VC4.2 still emits a zero-frame placeholder `(0,485,0,0,0)` for the naked source.
A source-only optimize("y",off) control did not omit it and is not adopted.
The production compiler flags and all other source pragmas remain unchanged.

The pinned LINK control at
`build/lisa-shaded-rows-native/fpo-link-control/results.json` uses a synthetic
one-RET metadata fixture, not a game routine. It confirms that IMAGE_SCN_LNK_REMOVE
omits the16-byte FPO contribution while normal linking retains it. Both commands
use the locked compiler/linker and enabled default libraries; no fixture enters
the production image or source-progress totals.

`tools/lisa_shaded_rows.py` requires the authentic target, complete485-byte
match, original FPO absence, exact compiler placeholder, owning symbol and DIR32NB
relocation. On a link-only complete-owner copy it adds LNK_REMOVE to that sole
.debug$F section:0x42101048 becomes0x42101848. Exactly one non-runtime section-header
byte changes. Function code, symbols, data, sections, relocation records and all
other debug payloads remain intact. No instruction or debug payload is copied
from the original.

Completion and the normal actual-index code-order gate require the complete
kernel and all five bridges. Both source/debug and vendor-image FPO audits
recognize only this fully qualified omission and reject foreign sources, symbols,
flags, extents, changed code or malformed placeholders. Other FPO records remain
mandatory. The production linked check additionally rejects any FPO interval
inside the actual kernel and retains the normal whole game-body and state audits.

Original absolute placement, remaining adapted raster parents/dispatch, the
unproduced175 renderer fragment bytes, complete image layout and executable
certification remain unfinished. Historical behavioral receipts do not establish
current instruction equality.


## Shared-header preservation

The first ordinary void declaration changed complete-owner compiler context in
other modules: five references lost their contextual private names and three
prior C matches changed instruction selection. That candidate is rejected.
The existing native-kernel convention uses a named, address-only entry type.
LisaShadedTriangleRowsEntry is used by its external declaration and represents
the actual zero-stack-parameter interface without a fake C argument or unused
padding declaration. A fresh complete113-owner comparison with that convention
preserves all993 prior matches, gains only the485-byte kernel and resolves every
reference. Its index is
`build/lisa-shaded-rows-native/candidate-regression-proof.json`. No global address,
private-name correspondence, compiler flag or unrelated C body is changed.

## Pure C behavioral port (`0x535ab`, `0x52ecb`)

Replaced the naked assembly `Lisa_DrawShadedTriangleRows` (`0x535ab`, 485B) and
the five inline `LISA_DRAW_SHADED_TRIANGLE_ROWS()` bridges in
`Lisa_DrawRasterShadedTriangle` (`0x52ecb`, 1760B) with pure assembly-free C
under pinned VC4.2 `/TC`, passing `&g_lisaShadedTrianglePacket` as an explicit
typed `const volatile LisaRasterShadedTriangleWorkPacket *` parameter.

Preserved behaviors:
- Partial/overlapping 6-byte fixed-point clears and reads, top/bottom clipping,
  signed 32-bit `IDIV`, stale `shade_step` preservation when `diff == 0`, and
  live `EAX` (`right_shade` or quotient) used during right-clip adjustment.
- 16-bit signed horizontal clip compares, unaligned lookup table high-byte
  masking, `ROR 8` + `ADC` carry rotation, and inclusive 16-bit `DEC CX` loop.
- Complete triangle vertex clamping, sorting, flat-top/flat-bottom/all-flat
  branches, `> 15000` height early exit, and all shared global packet/work
  outputs in `Lisa_DrawRasterShadedTriangle`.

Verified against `build/production-link/5bf7644a52084a0785963d1603548ffe/result.json`:
- `lisa-shaded-rows-v1` (`0x535ab`): 10/10 passed, 10/10 detected the
  `row->right_shade = live_eax + 256u` mutation, native exit `0` / `86`.
  Evidence: `build/lisa-shaded-rows/e6bd62fabcd04c5282f129c98d94b7cf/result.json`.
- `lisa-shaded-triangle-v1` (`0x52ecb`): 10/10 passed, 10/10 detected the
  `copy->color_index_word = packet->color_index_word ^ 1u` mutation, native
  exit `0` / `86`.
  Evidence: `build/lisa-shaded-triangle/a934eedd47744d2ca41fc1967b6d3c5f/result.json`.

Exclusions: end-to-end gameplay and unmasked hardware fault contexts.
