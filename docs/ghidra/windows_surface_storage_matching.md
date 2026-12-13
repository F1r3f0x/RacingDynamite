# Surface storage and bounded record initializer matching

Owner: existing complete surface translation unit, using the pinned unchanged
VC4.2 C profile. Original target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first read-only receipts are build/surface-storage-ghidra.json and
build/surface-storage-consumers-ghidra.json. They contain complete original
initializer172, open1575, rebuild745, restore179, unlock71 and palette83-byte
bodies plus data and xref/caller windows. Historical behavioral investigations
remain in windows_surface_lifecycle/access/palette/open/rebuild.md; their old
compiler/native scopes are not fresh byte-matching proof.

## Five existing storage owners

| COFF symbol | Original VA | Existing complete storage |
| --- | --- | --- |
| _g_nativeType1Surfaces |50E688|5 records x48 =240 bytes |
| _g_nativePrimarySurface |50E778|one48-byte record |
| _g_nativeType2Surfaces |50E7A8|20 records x48 =960 bytes |
| _g_nativePaletteEntries |512048|256 four-byte entries =1024 bytes |
| _g_nativeRebuildPaletteEntries |512850|256 four-byte entries =1024 bytes |

These3296 bytes are existing source-defined COMMON objects; no new allocation,
merged arena or guessed extent is added. All are in the PE loader-zero tail,
beyond the authenticated raw end and within the virtual section extent. Native
record-loop starts/end comparisons establish1/5/20 records and48-byte stride,
not neighboring-symbol spacing. Stores cover all12 fields and publish type0/1/2
at word10. Native palette setup writes the first RGB triple, then loops from
base+4 to base+1024 in4-byte steps while preserving every flag byte. The real
CreatePalette call receives the corresponding base. Constructor/rebuild buffers
remain separate from the already bound SetEntries bank512450.

Ghidra's propagated data references include pointer-cursor and one-past loop
addresses, including a claimed type2 write at the primary loop store456A47.
The raw instructions and loop bounds determine actual writes; a propagated xref
is not accepted as a literal operand or ownership boundary. Authenticating all
read bytes is separate from validating those analysis claims. Final executable
placement/adjacency of independently compiled banks is not established here.

## Complete ordinary-C producer

Gfx_InitSurfaceRecords56A40/172 now uses three typed pointer loops with an
explicit end derived from each bank's own extent. This includes a one-record
loop for primary storage, retaining the native pointer/CMP/store schedule.
Four complete-unit C forms (do, early increment, for and explicit end) each match
all172 bytes with real DIR32 addends; receipts are in
build/surface-storage-candidates. The selected explicit-end form uses real
record/end variables and preserves every field/type/layout assertion. It adds
no helper, assembly, instruction bytes, padding or comparator exception.

The complete-unit compiler context also recovers the unchanged ordinary-C
Gfx_SurfaceUnlockNative5C680/71. It retains nonzero-active/nonzero-locked gates,
the original Unlock(this,&record.surface) argument quirk, zero-only HRESULT
success, and clearing locked then lock_mode only after successful Unlock.
All prior594 matches must survive both full and actual-index builds.

Of23 surface functions,19 other instruction/reference tuples are unchanged.
Two unchanged-source different functions receive compiler-context choices:
Gfx_SurfaceOpenNative remains1610 versus1575 original bytes; Gfx_SurfaceLockNative
remains323 versus326. Other complete units, headers, existing data/COMMON,
bindings, profiles, original ranges/fingerprints and historical evidence remain
unchanged. Palette setting remains83 bytes with four differing bytes: its cached
interface load precedes the first argument PUSH rather than following it. This
fault/scheduling difference is unfinished; no local success is extrapolated to
constructor/rebuild/restore/lock/palette or whole-backend completion.

## Fresh validation limits

Comparisons use complete production units and whole COMDATs. Paired execution
checks all initializer/unlock instructions, native partial-store prefixes,
normal/fault register/flags/x87 state, ordered memory, complete fixture banks and
stack. Independent raw-layout oracles verify all26 records/312 words, retained
outside bytes, Unlock argument/return behavior and callback mutation effects.
Only the COM Unlock boundary is modeled; the initializer has no modeled callees.
No real DirectDraw service, native game, complete source-to-image link/layout or
exact executable equality is certified. Full workflow,171 tests, storage/history/
fidelity/export audits and the normal staged rebuild gate remain required.
