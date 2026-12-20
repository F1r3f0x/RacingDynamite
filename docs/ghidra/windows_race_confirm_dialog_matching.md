# Race confirmation dialog in C

The [C owner](../../decomp/src/race.c) measures the restart prompt for type 2
and quit for type 1. Other values pass the previous contents of the stack
word below the return address to the background builder. This deliberate
uninitialized read depends on pinned VC4.2 code generation. The same slot
later sequences the font read before shade and width, and height before
width after the blit. A first C build reordered those reads.

The [comparison](../../tests/confirm_dialog/run.py) checks both prompt
types across six language indices, changes the prompt and font between
measurement and drawing, seeds two stale widths, and checks each DWORD
of the 32,000-byte clear in both directions. A guarded case faults after
four stores. The [native caller](../../tests/confirm_dialog/caller.c)
uses the real background, text and blit routines with synthetic graphics
callbacks. Changing scratch dispatch height from 480 to 481 must fail.
See the [review](../../tracking/behavior/0x38880.json) for hashes and
limits. These checks do not establish pixel fidelity or a race finish.

## Historical instruction matching

The following notes describe the retired assembly implementation and its
frame and layout checks.


Owner: `decomp/src/race.c`, `Race_DrawConfirmDialog`, RVA0x38880,
complete466-byte cdecl entry. Original routine SHA-256:
`10eeb71287da0e39d931295ac64fb0984ac1f1552e74db42b1029bb7c68230ac`.
Authenticated IGN_WIN.EXE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The starting committed snapshot has992 relocation-aware matches,107 differences
and no blockers. Historical EXACT comments and component receipts are not current
instruction-match or executable-equality evidence.

### Original instructions and callers

The identity-first project-local Ghidra session reads the complete466-byte entry
and all three caller windows in Game_StateDispatcher at417C22/417C74/417C88.
All658 read bytes independently agree with the authenticated PE. Six responses
are retained in `build/race-confirm-native/original-evidence.json` (SHA-256
`73be0f9d6a9a2154468cbd7a0f375867f80201c16c143a7a9fda36f6a6ffcbb5`).
The analysis project and original executable remain unchanged.

The existing C producer is432 bytes. Three complete-owner C controls restore
live reads and the unset-width path, change width volatility or change the font
reload expression. They remain463,460 and471 bytes respectively. Their pinned
commands, source hashes, objects and full comparisons are retained under
`build/race-confirm-native/`, indexed by `results.json`. No flag change is adopted.
The documented symbolic assembly exception recovers all466 bytes through the
unchanged complete-extent relocation-aware comparison. No instruction payload,
emit directive, new callee alias, range change or comparator exception is used.

### Preserved behavior and bugs

The existing scratch surface starts at the live surface pointer plus0x25800.
Configure its original dispatch, publish the color lookup and clear8000 DWORDs
with REP STOSD. There is no added CLD: original incoming direction-flag behavior,
including a reverse walk when set, is retained. No scratch capacity is inferred.

Prompt type2 measures the restart text and type1 measures the quit text, using
fresh font/language reads. Other prompt values read the unset stack DWORD at+12.
The previous initialized zero width is removed. No default geometry, range check,
null check or new validation repairs that original bug. Signed division and
wrapping subtraction retain the native background-box calculation. All three
real background-node/render/clear callees remain in their original order.

Reload font and prompt before publishing centered alignment. The type2 draw
uses that font value; the type1 alternative reloads prompt/font/language. Text
comes from the existing six30-byte rows. Reload the font for alignment reset,
read the shade pointer and width before that reset, then read height and perform
the real eleven-argument shade blit. The final dispatch setup reads height then
width once and reuses width for pitch. Finally reload and publish the shade table.
No font or settings backing is duplicated; the language operand uses the existing
packed `g_gameSavedSettings.menu_setting_difficulty` field, including its unaligned
DWORD access at639933. Existing public types and layout assertions remain intact.

The original NOPs at438A2B and438A4A remain at their original offsets427 and458.
They are authenticated instructions, not inserted alignment to hide a length
mismatch. The superseded C body and its unused locals are removed.

### Frame and relative layout

The storage-free20-byte borrowed frame asserts saved EDI/ESI/EBX, unset width
at+12 and return address, alongside the existing1600-byte font slot/+4 alignment,
30-byte text-row and packed settings offsets. The existing
`tools/transition_wave_frames.py` registry now requires the complete matching
dialog, derives the twelve-byte prologue/three saves/one local/no arguments,
and checks original FPO `(0x38880,466,1,0,780)`.

Completion and the normal actual-index code-order gate require that proof.
The existing production frame-binding path changes only three compiler FPO debug
payload bytes on a complete-owner link copy. Instructions, symbols, sections,
relocations and data remain intact. The linked game-code and debug-overlay
checks verify the complete body and final native frame. The existing relative
layout audit additionally requires the original fourteen INT3 bytes before the
next source owner, Race_UpdateResultsUi. Original absolute placement remains open.

### Compiler-private numeric identities

Changing the complete race owner renumbers seven private doubles. Their original
addresses, all3544 readonly contribution bytes, numeric offsets and public anchors
are retained. Only the contextual COFF names
are refreshed; no dummy declarations or padding force old names. The existing
spatial timer checker follows its new identity and retains all thirteen operand
checks and complete32+8-byte numeric layout checks.

| Previous name | Current name | Source offset | Existing original VA | Value |
|---|---|---:|---|---|
| $T30064 | $T30058 | 3456 | 0x47A950 | 1/60 |
| $T30066 | $T30060 | 3464 | 0x47A958 | 100 |
| $T30115 | $T30109 | 3472 | 0x47A9B8 | 250 |
| $T30158 | $T30149 | 3480 | 0x47A848 | 0.5 |
| $T30159 | $T30150 | 3488 | 0x47A850 | 204.796875 |
| $T30160 | $T30151 | 3496 | 0x47A858 | 327.675 |
| $T30230 | $T30221 | 3520 | 0x47A860 | 120 |

The complete unchanged readonly contribution SHA-256 is
`963999e82f8a220b682df7cf243249828841ce4c231c0c3447aa2fed7c85407a`.
The original/source evidence index is
`build/race-confirm-native/private-numeric-evidence.json`. A separate identity-first
Ghidra session reauthenticates the full114/1066/1015/673-byte consumers at407C0,
40C90,3E2A0 and3E710, their caller contexts and all seven original cells:24 responses,
3628 read bytes, `build/race-confirm-native/numeric-original-evidence.json`, SHA-256
`96b076ee0df2e107c5b0b5019100e52cfc60580fcea6e00c06ce65dce7a94e22`.
These are unchanged address correspondences, not new guessed destinations.

### Complete-owner preservation

The first in-place assembly candidate changed the x87 operand order in two
previously matching C functions: heading29280/64 and easing358E0/43. It is rejected.
A fresh identity-first session reauthenticates both complete original functions
and caller windows: eight responses,299 read bytes,
`build/race-confirm-native/math-original-evidence.json`, SHA-256
`bf4a741a67cc801bb135379b94950df12ca038afe32f289ae3dc8a7ee967a7d7`.

Additional complete-owner C/inline-expression, volatility, binding, optimization
and placement controls are retained in the math/easing trial directories. None
of the failed compiler overrides, qualifier changes, local declarations,
relative-branch expressions or alternate math bodies is adopted. In particular,
a naked C-local experiment addresses EBP without establishing the native frame;
it is rejected rather than treated as an encoding workaround.

Placing the complete dialog definition and its checked borrowed view at the end
of the same production race translation unit preserves both existing C functions
verbatim, including every body byte and relocation. The full105-function owner
comparison preserves all60 prior matches and gains only the dialog, giving61
matches and44 differences in that owner. The placement controls are indexed by
`build/race-confirm-native/placement-trials/results.json`.
Original source order is unknown. The existing authenticated LINK order recipe
continues to establish function order independently of C definition order; no
new translation unit, per-function compiler input, dummy declaration, artificial
padding or removed assertion is introduced.

The formatting, standings and spatial-sound raw bodies and their operand sites
are unchanged after the private-name refresh. The already-differing graphics
initializer remains878 bytes against1015 original, with a compiler allocation
change; its source statements are unchanged and no new match is claimed.

Full source regression, workflow checks, tests, fidelity, exports, production
link audits and the normal staged/commit gates remain required. A function match
and bounded relative placement do not establish exact executable equality,
complete original layout or native game acceptance.
