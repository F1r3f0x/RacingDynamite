# Native file reader and shared read-mode ownership

Target IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline 2aa85a9: 518 relocation-aware function matches,510 differences,one
blocked mapping among1029 reconstructed functions. Exact executable equality
and a complete production link remain unfinished.

File owns File_ReadAt RVA57420 and its loader consumer574A0. The shared binary
read-mode consumers are menu1000,LISA48620 and audio582B0/584D0/586A0/587D0.
Original source filenames and definition/link order are unknown. Preflight
covers all four owners; complete production translation units are retained.

## Authenticated instructions and compiler exception

Identity-first read-only Ghidra requests in build/file-read-mode-ghidra.json
retain complete disassembly,decompilation,xrefs and caller windows for all eight
functions. The reader occupies all123 bytes at457420..45749A and has23 direct
caller references. The mode operand at45742A is a HIGHLOW relocation to47C040;
the loader and six other consumers refer to the same three bytes,72 62 00.
That address is in the writable original .data section.

The native wrapper opens filename in binary mode and returns2000 on null stream.
After opening,it reloads the signed32-bit offset,uses CDQ and stores both halves
of the64-bit file position. It ignores fsetpos status,then reloads the caller's
size and buffer while the two seek arguments are still on the stack. It reads
size elements of one byte. CMP ESI,EAX tests the retained size against fread's
return word; mismatch returns2010 without closing. Success closes,ignores the
close result and returns1. There are no new checks or cleanup paths.

The previous C implementation had the same123-byte extent but encoded CMP
EAX,ESI at457478. Nineteen fresh complete-unit condition variants in
build/file-read-compare-candidates reproduce the remaining instruction-selection
limit; none matches. Earlier hybrid/compiler experiments are documented in
windows_file_pool_matching.md. The new human-readable assembly reconstructs
this whole routine through the pinned compiler. There are no copied instruction
arrays,raw encodings,forced instruction lengths,padding or comparator changes.
A borrowed36-byte FileReadFrame names the existing saved registers,position,
return address and four caller slots. All15 layout conditions remain active
in two assertion groups; this type allocates no storage.

## One physical mode string

The compiler previously emitted the pooled rb literal in four COFF units.
A file-only named array would coexist with the other pooled contributions in
a future link,so that trial is rejected. File now owns one writable char[3]
initialized semantically as r,b,NUL. The existing file loader and six other
consumers use that same g_fileReadMode. Block-scope external declarations keep
the physical extent explicit without changing established public headers.
All four old literal contributions disappear; the named array replaces the
file contribution. Object-level initialized data decreases by nine bytes,
with one three-byte backing remaining. Moving the writer also changes the
order of its wb contribution relative to rb+ in file.obj; both complete
initializers and their symbol ownership are preserved. This is ownership reconstruction,not
certification of final section placement or of all executable data.

The ordinary C writer body is unchanged and remains after the search-path
opener in this compiler experiment. Complete-unit order trials in
build/file-read-state-order-candidates show that this placement preserves all
eight other file bodies after resolving the renamed mode reference. Other
placements regress established matches and are rejected. Frame grouping trials
retain all15 conditions; no dummy declarations or runtime backing are added.
The unsupported /alternatename trial is also rejected: pinned LINK4.20 reports
LNK4044 and leaves the semantic name unresolved. No such directive is retained.

Block-scope mode declarations in menu and LISA shift compiler-private $T names
by one. Their complete readonly section bytes,section-relative offsets and
symbol types/storage authenticate the new identities; existing original VAs
are transferred by that identity,never guessed from numeric names. The old
pooled-literal correspondence remains available for historical/unreconstructed
consumers. The build/file-read-state-private-aliases.json receipt lists these
renames. No public header,original range,asset or unrelated source body changes.
Eight still-different C bodies change register selection under the pinned
compiler (three audio,two LISA,three menu); their C logic is unchanged. Those
remain unfinished and receive no match claim. All95 unrelated runtime units
and all eight other file bodies/resolved references are identical. The68
private-data renames preserve content and offsets; only the notification-zero
correspondence was configured,so one configured alias changes from $T28666 to
$T28665 with the same original VA479140.

## Validation scope

Focused and full comparisons cover complete extents and actual relocations.
The full workflow records519 matches,509 differences and one blocker,adding
the reader's123 matched bytes (45656 total matched code bytes). The staged gate
rebuilds the actual index and must independently preserve all518 baseline matches.
The component probe covers1624 paired cases (636 open failures,640 unequal read
counts,348 successful closes),including1221 mutation-mode cases and988
independent CMP-flag checks. It executes the complete reader with explicit fopen,fsetpos,
fread and fclose fixtures; it checks signed positions,caller-slot reloads,
ignored statuses,short-read leaks and ABI/call state. These fixtures do not
execute a native filesystem or certify the complete game.

The separate discontiguous LISA perspective mapping remains blocked. Missing
production definitions,data/layout reconstruction,two clean linked images and
native startup/menu/input/audio/race/shutdown acceptance remain required. The
fresh pinned-link diagnostic remains at12 unresolved symbols,zero duplicate
definitions,99 production code objects,eight DLL libraries and one code-free
SEH metadata object; shared-mode ownership adds no unresolved dependency.
