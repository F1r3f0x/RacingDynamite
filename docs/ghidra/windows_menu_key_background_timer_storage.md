# Distinct key and background timer storage

Owner: `menu`, complete `decomp/src/menu.c`. Primary roots are Menu_ProcessPageKey,
RVA `0x9610`, and Menu_DrawPageBackground, RVA `0xB820`. The complete-owner compiler
also changes instructions in the already-different Menu_InitConfiguration,
Menu_DrawTrackRecords and Menu_DrawPageFrame. Those changes are declared and
inspected rather than hidden as reference-only changes. Contextual numeric names
change in the matched siblings at RVAs `0x3DF0`, `0x4380`, `0xC520`, `0x115B0`,
and the differing siblings at `0x10440`, `0x10D80`.

## Original instructions, data and callers

The identity-first, discard-only Ghidra session is retained in
`/tmp/ignition-menu-key-timers-expanded-evidence.json`. It reads all eleven complete
original roots, actual available caller contexts and both numeric regions.
Reads are independently checked against the authenticated PE, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The missing frame function metadata does not change its complete FPO extent.
No original code or data file is modified.

The key handler compares its credit timer with the binary64 1080 cell at
`0x479190`, using FCOMPm64 at `0x40964E`. Its preview test uses binary64 1278
at `0x479198`, using FCOMPm64 at `0x40969B`. These adjacent doubles form exactly
16 observed bytes. The following gap and separate 200 cell are not included
or assigned invented fields.

The background has its own binary64 1080 cell at `0x479270`. FCOMPm64 reads occur
at `0x40B883`, `0x40BBBC`, `0x40BBF5`, `0x40BCDD`; FSUBm64 occurs at `0x40BAB5`.
The frame's existing timer span at `0x4791B0` remains separate from both regions.
The original two regions are readonly initialized data without pointer fixups.

Previously, one private source constant represented both the key and background
1080 values. One flat correspondence could not describe those two original cells.
The 1278 private constant was also still unmapped. This batch separates the
source storage and recovers both identities without a contextual address override.

## Ordinary C view and complete-owner trials

`MenuPageKeyTimers` has two double fields, credit_time and preview_time. Its
assertions require size16 and preview offset8. A const volatile ordinary C
initializer emits `{1080.0, 1278.0}` under the pinned VC4.2 compiler. Both key
uses issue actual FCOMPm64 reads at field addends0/8, matching the original
primitive reads and their identities. The original boolean expressions, timer
word stores, short-circuit conditions, return paths and callees are retained.
No assembly exception is added.

The remaining private 1080 constant now belongs only to the background. Its
current name `$T28490` is bound to `0x479270` after checking its exact eight-byte
initializer, all five source m64 operands and all five original instructions.
It is not assigned the key or frame address merely because their values agree.

Eleven complete-owner trials are retained under `build/menu-key-timers-trials/`:
global const/volatile aggregates, ordered local captures, global arrays with
normal/late assertions or late definitions, and local arrays/aggregates.
The selected global const volatile aggregate and its const variant produce
identical instruction/reference tuples. Ordered capture adds unnecessary code;
local and array forms also change already-different bodies and offer no broader
code preservation. The selected form retains both native FCOMPm64 field reads.
No dummy declaration, compiler flag, padding or comparison change is introduced.

The constructor, background and frame compiler schedules also change because
of the complete translation-unit declaration context. Their C source statements
are unchanged. These functions were different before the batch and remain so;
their original scheduling is unfinished. Recompilation does not certify their
behavior, exception timing or machine state. The other 109 menu bodies and all
other complete production owners retain their instruction bytes. Every existing
relocation-aware function match must survive full completion and the staged gate.

| Root RVA | Original bytes | Before bytes | Current bytes |
| --- | ---: | ---: | ---: |
| `0x4A60` | 19362 | 19219 | 19207 |
| `0x9610` | 2272 | 1963 | 1963 |
| `0x9FB0` | 6127 | 6001 | 6001 |
| `0xB820` | 2481 | 1953 | 1951 |
| `0xC1E0` | 819 | 523 | 523 |

The last row also changes register allocation despite unchanged length. The key
and frame likewise retain their lengths while differing instructions remain.
An extent gap is not a count of differing bytes. No function gains a match from
these storage identities.

## Private-name qualification and actual linked operands

All current private numeric names are qualified from their complete eight-byte
readonly definitions, actual current m64 consumers, previous owner/payload
identities and authenticated original cells. The background's previously
unshared identity is separately checked against its complete native root.
Foreign production references and conflicting owners fail the source proof.
Reused compiler spellings receive current evidence instead of stale addresses;
the append-only matching history retains their earlier input-bound meanings.

| Current private name | Original VA | Current consumer |
| --- | --- | --- |
| `$T28093` | `0x479110` | Menu_GetDeltaTime |
| `$T28095` | `0x479128` | Menu_GetDeltaTime |
| `$T28094` | `0x479140` | Menu_DrawNotifications |
| `$T28213` | `0x4793a8` | Menu_GetVehiclePreviewDeltaTime |
| `$T28214` | `0x4793c0` | Menu_GetVehiclePreviewDeltaTime |
| `$T28263` | `0x479278` | Menu_FormatLapTime |
| `$T28265` | `0x479280` | Menu_FormatLapTime |
| `$T28490` | `0x479270` | Menu_DrawPageBackground |
| `$T28523` | `0x4791c8` | Menu_DrawPageFrame |
| `$T28524` | `0x4791d0` | Menu_DrawPageFrame |
| `$T28526` | `0x4791d8` | Menu_DrawPageFrame |
| `$T28124` | `0x4791e0` | Menu_DrawPageFrame |
| `$T28528` | `0x4791f0` | Menu_DrawPageFrame |
| `$T28529` | `0x4791f8` | Menu_DrawPageFrame |
| `$T28131` | `0x479200` | Menu_DrawPageFrame |
| `$T28532` | `0x479218` | Menu_DrawPageFrame |
| `$T28533` | `0x479220` | Menu_DrawPageFrame |
| `$T28534` | `0x479228` | Menu_DrawPageFrame |
| `$T28535` | `0x479230` | Menu_DrawPageFrame |
| `$T28536` | `0x479258` | Menu_DrawPageFrame |
| `$T28537` | `0x479260` | Menu_DrawPageFrame |
| `$T28540` | `0x479238` | Menu_DrawPageFrame |
| `$T28541` | `0x479240` | Menu_DrawPageFrame |
| `$T28542` | `0x479248` | Menu_DrawPageFrame |

The CDP proof now requires `$T28094` and `$T28131`, retaining exactly the same
zero/centisecond addresses `0x479140`/`0x479200`, values, storage, widths and native
FCOM/FADD evidence. Its checks are neither removed nor broadened. The mandatory
rotation proof still requires nine unspilled pairs, five documented conversions
and the complete matching real helper; the frame remains different.

Fresh source/link proofs are retained under `build/menu-key-background-timers/`.
They bind all 125 complete owners, all 1155 source bodies, the five changed bodies,
24 private identities, both new public fields and the complete 568-byte readonly
contribution. Independent public anchors must agree. General production checks
still require all actual source bodies and import/data components without stubs.

After separation, a fresh audit can require no unmapped compiler-private numeric
names in current code. This is only a names/identity audit; previously known
bindings in differing functions still require scrutiny. It does not establish
complete address recovery, original data ordering or executable equality.

Original key/background code schedules, caption writability, absolute placement,
native game acceptance and exact executable equality remain unfinished. The two
new source cells are not adjacent to the frame's span at their original spacing;
no extra gap is guessed or inserted to make an unsupported layout claim.

## Independent key-delay threshold

The page-six key handler also compares signed delay with the original readonly
binary64 200 at VA `0x4791A8`. It is a separate eight-byte C object,
`g_menuPageKeyDelayLimit`; the existing sixteen-byte key timer pair remains
unchanged and the intervening eight bytes are not folded into it. The
[callback review](../ports/menu-page-key.md) links original data inspection,
modelled FILD/FCOMP accesses/status and native readonly-value authentication.
These observations do not establish other consumers or adjacent bytes.
