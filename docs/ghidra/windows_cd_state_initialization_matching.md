# Windows CD-state initialization matching

Target standard IGN_WIN.EXE SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner complete decomp/src/audio.c; original filename unknown. Baseline d10783f:
735 relocation-aware matches,349 differences,zero blockers. Complete affected
regions Audio_CheckCDMediaPresent57B50/402 and Audio_InitCDTracks57DA0/267.
Fresh identity-first read-only Ghidra evidence, full bodies, caller contexts and
original command data are retained in build/cd-state-ghidra.json/-ghidra.log,
with declared scope in -preflight.log and -expanded-preflight.log.

Media detection uses one cached MCI function pointer. First-call failure clears
media and returns0 after restoring ESI. First success publishes media1 even if
later calls fail. Preserve length-change publication, packed byte extraction,
live track reload, command formatting and elapsed-frame signed division order,
including partial writes/faults and inherited DF. Five status queries and the
real numeric/parser/playing/format callees retain their original interfaces.

Track initialization publishes signed count before querying length. Preserve
live count reloads, EDI increment before the parser call, unchecked scale-four
writes, appended end position, adjacent600-byte start/length tables, pointer-based
length differences and final start0 overwrite after restoring EDI/ESI. Do not
clamp count, sanitize negative results, repair overlapping storage or undo partial
initialization when MCI fails. All arithmetic retains original wrap/sign behavior.

Thirty-two complete-unit C trials remain different. They vary cached elapsed
values, barriers, division temporaries, pointer traversal and live-count comparison
forms. Commands, logs, objects and strict results are in build/cd-state-c-trials.json.
Symbolic exceptions preserve original schedules using named globals, SDK calls
and sizeof-derived table/word offsets; no copied opcodes, byte directives, padding,
range trimming, weakened comparisons or replacement production helpers.

Five original PUSH operands and numeric text bytes bind canonical writable command
arrays: current-track4BA86C,position4BA88C,length4BA8A4,media-present4BA8BC,
number-of-tracks4BA914. Existing literal contributions are writable .data COMDATs.
Named ordinary char arrays replace those five literal payloads without duplicate
text backing. Existing runtime data and public offsets must remain, with only
natural C alignment accompanying the appended producers. Their original absolute
placement remains unproven. Old code/data correspondences are retained.

Require all735 established matches, full completion, required tests/fidelity/
database/export checks, normal actual-index gate, code/data preservation and
fresh diagnostic link/layout verification. Controlled external protocol inputs
are diagnostic only and never linked into production. Actual native CD device,
full game acceptance, original absolute layout and exact executable equality
remain unfinished.

## Preservation follow-up

The full gate rejected two unedited C-context regressions:72-byte CD range57F10
reversed CMP operands/branch, and53-byte sample-group free594D0 changed register
allocation. Sixteen complete-TU preservation trials include eight distinct text
forms (one inert control toggle duplicated each); none preserves both together.
The complete prior original-matching instruction/reference tuples are restored
with documented symbolic exceptions. Fresh identity-first original bodies/callers
are retained in build/cd-state-preservation-ghidra.json/-ghidra.log and expanded
scope in -preservation-preflight.log. Keep signed range validation order, wrapped
indexed table loads and ignored play-child result; keep16 slots, skipped null
samples, real sample/group frees, no null group check, and original saved-register/
return behavior. No new match is counted for these already established routines.
All code still compiles as the complete production audio translation unit.


## CD track range recovery

The native playback definitions at RVAs `0x57EB0`, `0x57ED0`, `0x57F10`
and `0x57F60` form a contiguous group in that order. The first three call
`Audio_PlayCDFrames`. The range routine reads the signed track count at
`0x50F070`. It rejects a first track above that count, a first track below one,
and a last track below the first. The last track has no upper bound. The offset
into the adjacent 150-word start and length arrays is computed in 32 bits.
The range-start frame is read first, followed by the last start and the last
length. The addition and subtraction that produce the requested duration
wrap at 32 bits. The range routine returns one even when the frame player fails.

An earlier complete audio source revision (`22275579b5ad`) emitted the original
72 bytes under pinned VC4.2 C. Restoring its range body in the current owner
reversed the first comparison, even when the original header set and prior
track-count declaration were used. The original starts with a count-in-memory
comparison and a signed JL. A complete-unit trial produced a register-first
comparison and JG. Splitting out the playback family preserved the range bytes
in some controls but changed the mixer table routine. Keeping all 67 functions
in the existing owner, placing the four playback definitions in native order,
and reusing the validated first-track argument for the start frame preserves
all full function and relocation tuples. The checked source uses unsigned
duration arithmetic and derives the scale from the table element size.
The unchanged 106-byte mixer table and 53-byte sample release are among the
protected controls. The mixer still rereads its live step argument once per row.

All data and public definitions and every emitted audio FPO tuple agree with
the preceding complete object. The original range FPO has length 72, zero
local words, two parameter words and flags zero. Complete owner experiments
and the 125 authenticated Ghidra responses are in
`build/cd-transport-conditions`. The earlier assembly reference is in Git
at `1f519285`. The historical frontend and original translation-unit boundary
remain unknown.


In separate complete-owner compilations, the C default processor and `/G4`
both reproduce all 67 incumbent code-and-relocation tuples. Under `/G5`,
34 tuples agree, and the range routine differs. The natural C++ trial emits
67 decorated definitions. None has an independently established original
decorated identity. The C++ frontend with explicit C linkage matches 60 of
the 67 original ranges at the default processor and 33 with `/G5`. The range
routine differs in both C++ controls. The DirectSound interface is an SDK
interface and supplies no compiland-language evidence for this unit.

## Original version strings around the sound state

The writable interval from VA `0x004BA788` through `0x004BA84F` contains
the file version and modes, two further version strings surrounding the
signed sound-state sentinel, and the two frame counters and four MCI buffers.
The sentinel starts at `0x004BA7A4` with value -1. Eleven original HIGHLOW
operands in seven sound routines address that word. No such operand points to
the neighboring strings `1.00.1` and `1.0.1`. Their original authors and
compiland names remain unknown.

The source-built data unit preserves the public identities and the original
order across 200 bytes. VC4.2 emits contributions of 20, 18 and 160 bytes.
LINK aligns the third contribution to eight bytes, providing the two
original zero bytes after the second version string. A single ordinary
data contribution emitted 208 bytes. Both compiler frontends were tested
in complete audio units. Keeping the code owners' existing declarations
and moving the actual data definitions preserves their function bodies.
The file-mode and MCI checks retain their complete reference inventories.

The [reviewed C transport](../ports/cd-transport.md) uses the same live values and writable command fields. It preserves partial state on failed MCI requests and exercises the real CRT and game initializer with controlled MCI replies.
