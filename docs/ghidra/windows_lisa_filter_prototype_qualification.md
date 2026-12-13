# LISA filter prototype qualification for VC4.2 C++

## Scope and original evidence

The existing `lisa` owner remains complete `decomp/src/lisa3d.c`, with its C
production frontend and unchanged headers/flags except three formal-object
qualifiers in `decomp/include/lisa3d.h`. Roots are FilterTexture2x2 at
RVA47FB0/575 and FilterTextureBlock at481F0/1069, with their seven/eight-word
cdecl interfaces and the original mipmap caller47280. No function body, caller,
parameter order/count, pointee qualification, layout assertion, data definition,
address correspondence, runtime library or assembly exception changes.

Authenticated Windows SHA-256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first, discarded Ghidra reads retain both complete bodies and direct
caller windows in build/lisa-filter-prototype-qualification/original-evidence.json,
SHA-2568f4a35503da4058804e5ba6b16a36e4052f280f1d53a4367f0d749a7e728298f.
Each memory response is independently checked against the authenticated PE.
Original stack phases and argument-slot writes remain described in
windows_lisa_texture_2x2_schedule.md, windows_lisa_texture_block_schedule.md
and windows_lisa_texture_filters.md. Reconstruction names and the selected C
frontend do not establish the original language.

## Specific compiler failure and correction

The definitions already qualify the 2x2 source/destination pointer objects and
the block destination pointer object as volatile. Their header declarations omit
those three top-level qualifiers. VC4.2 treats the differing spellings as overloads
in the observed C++ compilation: raw C++ reports two C2244 ambiguous assembly-call
references; an explicit existing-game-C-interface hypothesis reports two C2733
conflicts as well as those two C2244 errors. This is a measured compiler behavior,
not a claim that top-level parameter qualification changes the machine ABI.

Make the three declarations spell the existing definitions exactly:

| Routine | Formal pointer object now qualified in the prototype |
|---|---|
| Lisa_FilterTexture2x2 | source and destination |
| Lisa_FilterTextureBlock | destination |

The existing `const volatile uint8_t` source bytes and `volatile uint8_t`
destination bytes keep their pointee qualifiers. All other formal parameters
remain identical. No cast, overload alias, new declaration, helper or instruction
supplies a match. Both filters retain their protected assembly references.

## Complete-owner controls and header context

Seven complete-owner header controls preserve actual commands, sources, copied
headers, objects, logs, raw frame records and strict full-range comparisons under
build/lisa-filter-prototype-qualification. Native SDK headers precede the
experimental game C linkage, so the SDK's genuine C++ math overloads stay outside
it. An earlier broad wrapper wrongly enclosed those SDK overloads; its errors
are recorded as an experimental setup limitation, not a language finding.

The unchanged copied-header C control changes five already-different instruction
bodies relative to canonical production. It loses no accepted match. This is why
its explicit unchanged control is mandatory: copied include paths cannot silently
stand in for production header paths. The initial audit's stronger assumption of
raw canonical equality failed and is retained. Relative to that exact control,
the corrected copied header leaves every one of106 physical function bodies and
reference tuples, all frames, complete non-code storage, public identities and
code flags identical. All96 accepted logical owner matches and nine differences
remain. There are105 logical owner functions; the physical count also includes
the retained helper. An initial audit confused these two counts and was corrected
without changing any byte comparison.

With the same SDK/interface context, C++ changes from four compiler errors to a
successful complete-owner compilation. Both filters keep their exact575/1069-byte
bodies, references and source FPO argument counts7/8, and both pass original
relocation-aware comparison. The broader C++ owner still reports83 matches,
13 functions blocked by private const-data identities and nine differences. Those compiler
private names are not guessed to original addresses, and no production frontend
switch is selected. Historical source language remains unknown.

After adopting the declaration spellings at their real production path, the
canonical production C trial retains all106 raw bodies/references, all frames,
section flags, complete storage and public identities. Its only changed input
is lisa3d.h; its manifest and independent review remain under
build/lisa-filter-prototype-adoption. Full-queue preservation must independently
retain all804 physical bodies,791 frames,1909 publics and425670 code bytes,
all733 accepted matches and the source-built executable. Required tests,
calibration, audits/exports, production/independent links, fresh smoke and the
normal actual-index/commit gates determine acceptance.

## Cleanup remains unfinished

The independent memory-family investigation at46C30/104 retains21 complete-owner
controls under build/lisa-cleanup-frontend-current-controls. The earlier indexed C
still emits106 bytes. A real byte cursor reaches104 with30 differences; placing
its initialization in the admitted positive-count branch reaches104 with16
differences beginning at offset19. Comparison direction, SIB roles and restore
interleaving remain different. G4/G5 controls offer no gain. Correctly qualified
C++ cleanup still emits106 bytes, or104 with the byte cursor and differing code.
Five additional ordinary-global-view controls still differ by59/70 bytes in
104-byte extents. Seven zero-return controls test the observed all-path EAX zero
with an explicit int32 return and a typed assembly control. Both original callers
discard EAX. The high-level return hypothesis retains the same failures; neither
caller nonuse nor the incidental zero determines the historical return type.
Those controls remain under build/lisa-cleanup-ordinary-global-views and
build/lisa-cleanup-zero-return-controls. Keep the current void declaration.
None replaces the protected assembly reference. Finite failed trials establish
neither original assembly nor an original language.

Expected production accounting is unchanged:733 relocation-aware matches,
350 C/C++ without assembly,21 hybrid and362 assembly-backed,70 differences and
zero blockers. Original absolute executable layout, remaining code/data/metadata
and literal executable equality are unfinished. Compiling the C++ hypothesis is
not production source recovery or original executable equality.

## Subsequent const-data ABI control

Five complete-owner controls under build/lisa-const-export-cpp-controls test
explicit extern on the14 actual initialized const definitions. Paired C controls
retain all106 code/reference tuples and all frames/storage/publics. Qualified C++
retains the existing public data identities and all backing, resolving the13
blocked comparisons without an address alias or guess:96 matches, nine differences,
zero blockers. This does not qualify a production frontend switch or original
source language. The seven already-different bodies changed by the C++ context
and its actual frame changes remain in the retained conclusion. Later source
trials use this qualified control; see
[the filter continuation](windows_lisa_texture_filter_c_hypotheses.md).
