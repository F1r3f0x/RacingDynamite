# Windows palette-expansion loop refinement

## Historical C loop refinement (current register update below)

Authenticated original SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner math3d, complete production unit. Scope preflights all18 math entries,
beginning with palette expansion65030; original121-byte region stays intact.
Only the outer C loop changes; no source/header ABI, layout assertion, flag or
original asset changes. Retained source is121 bytes instead of124, with25 differing
bytes beginning at2Ah. This is unfinished reconstruction, not a new match.

The configured private float nameT639 is stale at HEAD: the committed object
actually referencesT643. The retained loop referencesT642 at the same immutable
object-data offset32. Native MUL operands target47AEF8; the complete4-byte
initializer remains65536.0f. All six source reference sites and raw modulation
bytes are unchanged. The repaired correspondence usesT642; old/compiler temporary
numbers are not original address evidence. The validation scope and remaining differences are recorded below.

The original tests signed height before computing pitches, then counts rows down
at the loop tail. The retained C uses that tail countdown after the existing
height guard. Signed width tests, wrapped pitch arithmetic, and interleaved palette
reads and RGB writes are preserved, including overlapping buffers. The remaining
instruction differences include palette/column register allocation and increment
placement. They are not masked by the comparison.

The fresh read-only Ghidra inspection authenticates the image, original function,
callers, modulation function and light application function (14 requests). Complete
original instructions and direct callers for all 18 math entries are retained in
`palette-original-callers.json` in the batch build. Six original FMUL instructions
at VAs 464C32, 464C5E, 464C79, 464C94, 464D98 and 464DAE address 47AEF8.
The corresponding unchanged modulation relocation offsets are 82, 135, 162, 189,
426 and 448. The complete readonly section hash is
452587f4cb41bbac2a2c4e67c64f9bba642f417926d9eeed1acbf4483d51759a.
Private symbol numbers are compiler output, not recovered original symbol names.
The light-application and modulation bodies are unchanged; their numeric temporary
names move with the compilation. No global storage or data initializer changes.

Seventy-four complete-unit palette compiler trials and eight independent color
counter trials produced no new match. Color source was restored. Only the small
outer-loop refinement is retained. All 17 other math definitions have identical
code and references after auditing private numeric references to unchanged data
locations; the strict production matcher itself is unchanged.

Current-batch component validation compares original, retained and committed
baseline entries in 416 cases, including live buffer/palette aliases and all 256
indices. It checks 30,327 byte stores and ordered data-access traces, 145 strict
no-access early returns, and nine paired memory faults. There are 271 cases with
scratch-register differences, explicitly retained as limitations; flags agree.
The x87 registers, control, status and tags remain unchanged. This test establishes
bounded behavior, not instruction equality or equivalent fault register state.

Native validation of the complete current math and float-conversion units passes
594 cases (99 fixtures under six x87 controls), against an independent live-byte
oracle for the whole buffer. It uses pinned VC++ 4.2 and LINK with real kernel32
imports, no CRT or service models. The test-only unreferenced fltused datum does
not substitute for a production runtime. The tested math object SHA256 is
15748cdc569f34a79049a5bfe74cde0798e3877df3b87cb7b2f5df6982ca9219.
Receipts are in build/matching/7681c1e3e9564103a3c221594ec25837 and
build/palette-expand-native/a539781b25de468185ed8883a47ea109.

Full completion and the staged gate must preserve every established relocation
match and export the authoritative database to both dashboards. This refinement
adds no match and resolves neither outstanding region-mapping blocker. Production
linking and byte-for-byte executable equality remain unfinished.


## Current complete121-byte register reconstruction

Fresh identity-first read-only `build/palette-register-ghidra.json` authenticates
the image SHA256 above, all46 instructions of the complete121-byte leaf and the
sole recorded call at464734, with72 surrounding caller bytes. It also authenticates
the complete996-byte original modulation function and existing four-byte coefficient
at47AEF8. No pipeline/caller body or original data is modified.

The actual prior C object from commita6b5c72 retains25 operand differences. It
advances the source before its byte read and uses different palette/column scratch
registers. Nine fresh source/palette/store fault fixtures reproduce concrete prior-
C GPR differences at identical faults, with equal partial data. Historical failed C
trials remain diagnostics, not reused proof of current source behavior.

The documented register/read-lifetime exception preserves the public seven-argument
cdecl signature, signed gates, wrapped skips and row countdown. Native EAX remains
on the current index until that read succeeds, ECX advances before the read, and
EDX retains the palette while ESI counts columns. Palette reads and output stores
are interleaved per channel; aliases can change later reads within the same pixel.
For nonpositive width, each row still adds src_stride-width and dst_stride-3*width
without pixels. Caller argument slots remain unchanged; this differs from the
inverse-palette helper's native slot updates and is not unified away.
The entire121-byte COMDAT matches, with no relocation, helper call, padded/trimmed
range, instruction-byte directive, copied instruction payload or new backing.

A typed60-byte borrowed frame describes four saved registers, three local words,
return address and seven parameters. All offsets/widths/extent are asserted; the
type allocates no storage. Nineteen complete-unit declaration candidates in
`build/palette-frame-candidates/` identify a grouped assertion form that preserves
all17 other instruction bodies. The final combined assertion retains every checked
parameter offset. Five private immutable spellings rename by one, but all operand
positions, section offsets, data and public ownership remain unchanged. This is a
pinned-compiler stability constraint, not historical source attribution; there is
no dummy local, emitted padding, altered profile or removed layout assertion.

The65536.0f correspondence remains VA47AEF8 under actual `$T639`, replacing dead
`$T640`. This spelling is accepted from the current object and fresh binary operands,
not from the older historicalT639 record. Native FMULs at464C32/464C5E/464C79/464C94/
464D98/464DAE name47AEF8. The complete compiled four-byte cell is readonly, has no
relocations, retains its data offset and has one owner across all99 fresh objects.
The old spelling is absent. No other address/range/profile mapping changes.
Modulation's complete976-byte source instructions remain unchanged and still differ
from native996; this correspondence update is not a modulation match.

Fresh isolated execution installs only the actual compiled or authenticated121-byte
leaf at its verified placement. It has no helper/service models or original-code
fallback. All648 cases agree on ordered CPU accesses, faults, full fixture data,
stack, GPR/EFLAGS/EIP and physical x87 state:31 faults,617 ordinary returns,567
independent live-buffer/unchanged-argument oracles,337 final-cursor and332 no-pixel-
access oracles. All256 indices and7328 pixels are covered, with deterministic
within-palette channel feedback, buffer/source aliases, signed/extreme dimensions,
negative/overlapping strides, partial/readonly faults, guarded arguments, stack-
overlapping data, flags and six x87 controls/four physical depths. Ordinary fixtures
have independent live-byte/cursor oracles; guard/stack-overlap fixtures are direct
paired checks. Each new receipt binds its actual current manifest/object/probe.
This is bounded component evidence, not native full-lightmap/game acceptance or
source-built executable layout/equality certification.

Full and actual-index audits protect all511 established matches,98 other runtime
units,17 other math instruction bodies, all data/COMMON and headers. Only five
private immutable reference spellings change, with proven identical data targets.
The authoritative database and both dashboards are regenerated together. This leaf
adds121 matched code bytes. The existing region blocker, differing lighting
routines, eleven unresolved production-link symbols and final executable identity
remain unfinished.
