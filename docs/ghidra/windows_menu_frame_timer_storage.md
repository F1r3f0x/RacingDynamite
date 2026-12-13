# Frame-specific timer and zero storage

Owner: `menu`, complete `decomp/src/menu.c`. The frame root is RVA `0x9FB0`,
original 6127 bytes. Eight sibling bodies retain identical instructions but
receive requalified compiler-generated numeric names: RVAs `0x3DF0`, `0x4380`,
`0x9610`, `0xB820`, `0xC520`, `0x10440`, `0x10D80`, `0x115B0`.
No new function match or exact executable equality is claimed.

## Complete original evidence

The identity-first, discard-only Ghidra session in
`/tmp/ignition-menu-frame-timers-evidence.json` reads all nine complete roots,
the actual available caller contexts and the 24-byte span. All 15,172 read
bytes independently agree with the authenticated target. The program SHA-256
is `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Ghidra's missing frame function metadata does not change its complete FPO
extent; its complete instructions are independently disassembled.

The original readonly span begins at VA `0x4791B0`:

| Offset | Original VA | C value | Native instructions |
| --- | --- | --- | --- |
| 0 | `0x4791B0` | 1080.0 | FCOMP at 40A3C2/40A57E/40A865; FSUB at 40A50C |
| 8 | `0x4791B8` | 0.0 | FCOM at 40A920/40AA43 |
| 16 | `0x4791C0` | 1278.0 | FCOMP at 40A3EE |

There are no pointer fields or base relocations in the span. The separate
key/background timer cells and the notification zero cell remain distinct.
In particular, the protected notification routine still addresses its own zero
at `0x479140`; the frame no longer inherits that address through literal pooling.

## Ordinary C reconstruction and complete-owner trials

`MenuFrameTimers` has three double fields, with explicit size24 and offset8/16
assertions. The ordinary const aggregate initializer is `{1080.0, 0.0, 1278.0}`.
`g_menuFrameTimers` has one public, source-owned binding to the original span.
The frame retains four credit-time reads, two zero reads and one preview-time
read, using actual DIR32 addends0/8/16. No address is inferred from source size,
no original bytes are installed and no contextual address override is used.

Complete-owner trials are under `build/menu-frame-data-trials/`. Scalar zero,
three scalar cells, and a contiguous aggregate were compiled with pinned
CL10.20.6166 and the current complete-owner flags. Const and const-volatile
aggregate variants produce identical code and reference tuples; ordinary const
is retained to describe immutable numeric storage. Only the complete frame
body changes, from5863 to5858 bytes versus6127 original. All other113 menu
bodies remain instruction-identical. The entire readonly contribution grows
from544 to568 bytes because the key/background/notification literals still
have their own consumers. They are not deleted or aliased into the new span.

The two zero consumers now issue FCOMm64 reads from the field at+8. The source
still loads timer thresholds with FLDm64 before register comparisons, while
the original compares those memory operands directly with FCOMPm64. These
scheduling/opcode differences remain explicit unfinished reconstruction.
The thirteen source frame `_ftol` calls and the original fifteen-call schedule
are unchanged from the preceding batch.

## Contextual private-name requalification

The extra C declarations shift private compiler names throughout this owner.
The following25 identities are checked against exact complete eight-byte
readonly definitions and actual m64 source uses. Unchanged sibling instructions,
relocation offsets/kinds/addends and old/new payload equality preserve their
previously authenticated targets. Frame-only values are independently resolved
from unique numeric cells actually read by the complete original frame.
No other complete production owner references the new names. Nine previous
spellings are reused by the compiler for different frame constants; their
current bindings are requalified rather than retaining stale addresses.
Older evidence remains in Git and the append-only matching history.

The first full completion attempt correctly rejected the old contextual names
in the existing CDP numeric proof. That proof now requires `$T28088` and
`$T28125`, with the same authenticated addresses0x479140/0x479200, values0/.01,
readonly storage, widths and original FCOM/FADD instructions. No validation
condition is removed or broadened. The entire completion is rebuilt afterward.

| Current COFF name | Original VA | Current consumer |
| --- | --- | --- |
| `$T28087` | `0x479110` | Menu_GetDeltaTime |
| `$T28089` | `0x479128` | Menu_GetDeltaTime |
| `$T28088` | `0x479140` | Menu_DrawNotifications |
| `$T28207` | `0x4793a8` | Menu_GetVehiclePreviewDeltaTime |
| `$T28208` | `0x4793c0` | Menu_GetVehiclePreviewDeltaTime |
| `$T28257` | `0x479278` | Menu_FormatLapTime |
| `$T28259` | `0x479280` | Menu_FormatLapTime |
| `$T28517` | `0x4791c8` | Menu_DrawPageFrame |
| `$T28518` | `0x4791d0` | Menu_DrawPageFrame |
| `$T28520` | `0x4791d8` | Menu_DrawPageFrame |
| `$T28118` | `0x4791e0` | Menu_DrawPageFrame |
| `$T28522` | `0x4791f0` | Menu_DrawPageFrame |
| `$T28527` | `0x479208` | Menu_DrawPageFrame |
| `$T28529` | `0x479210` | Menu_DrawPageFrame |
| `$T28528` | `0x4791f8` | Menu_DrawPageFrame |
| `$T28125` | `0x479200` | Menu_DrawPageFrame |
| `$T28524` | `0x479218` | Menu_DrawPageFrame |
| `$T28532` | `0x479220` | Menu_DrawPageFrame |
| `$T28533` | `0x479228` | Menu_DrawPageFrame |
| `$T28534` | `0x479230` | Menu_DrawPageFrame |
| `$T28535` | `0x479258` | Menu_DrawPageFrame |
| `$T28536` | `0x479260` | Menu_DrawPageFrame |
| `$T28539` | `0x479238` | Menu_DrawPageFrame |
| `$T28540` | `0x479240` | Menu_DrawPageFrame |
| `$T28526` | `0x479248` | Menu_DrawPageFrame |

The compiler also renames local LABEL-class references in two differing sibling
bodies. Their storage class, complete owning body and section-relative label
positions are retained. They are not guessed global numeric correspondences.

Fresh source and linked proof reports under `build/menu-frame-timers/` bind all
125 complete owners, the1154 unchanged code bodies, every renamed operand,
the full568-byte source readonly contribution, the24 new initialized bytes,
all seven actual linked field operands and the preserved notification operand.
Independent public wave/tick anchors and the new public span anchor must agree.
The normal full completion, tests, audits, export check, staged gate and commit
hook continue to enforce every established function match.

## Remaining limits

The frame remains different. The source still folds composite rotation factors
and shares branches/calls differently. The key and background still pool their
1080 literal into one compiler cell although the original uses two cells.
The frame preview and zero cells are now separated, but this does not establish
all data identities in every differing routine. The language caption's storage
permissions, original absolute placement, native game acceptance and exact
executable equality remain unfinished.
